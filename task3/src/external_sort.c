#include "external_sort.h"
#include "loser_tree.h"
#include "min_heap.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_SIZE 1024

static const char *const MERGE_NAMES[] = {"scan", "heap", "loser"};
#define MERGE_COUNT (sizeof MERGE_NAMES / sizeof MERGE_NAMES[0])

/* 归并时 k 路共用的工作区。这些数组只和 k 有关，很小，不算在内存预算 M 里。 */
typedef struct {
    BlockReader *readers;   /* 每路一个输入缓冲区 */
    int32_t *keys;          /* 每路当前开头的数 */
    unsigned char *done;    /* 每路是否已经取完 */
    HeapItem *heap_items;   /* 小顶堆用 */
    size_t *losers;         /* 败者树用 */
} MergeWork;

ExtSortOptions ext_defaults(void) {
    ExtSortOptions options;
    options.memory_items = 100000;
    options.block_items = 1000;
    options.ways = 0;
    options.sort = SORT_QUICK;
    options.merge = MERGE_LOSER_TREE;
    options.temp_dir = ".";
    return options;
}

int ext_run_name(char *buffer, size_t size, const char *dir, unsigned pass, uint64_t index) {
    int n = snprintf(buffer, size, "%s/extsort_tmp_p%u_r%06" PRIu64 ".bin", dir, pass, index);
    return n >= 0 && (size_t)n < size ? EXT_OK : EXT_ARGUMENT;
}

/* 删掉第 pass 趟里下标在 [from, to) 的临时文件，不存在的忽略。 */
static void remove_runs(const char *dir, unsigned pass, uint64_t from, uint64_t to) {
    char name[NAME_SIZE];
    uint64_t i;
    for (i = from; i < to; ++i) {
        if (ext_run_name(name, sizeof name, dir, pass, i) == EXT_OK) remove(name);
    }
}

/* ===================== 第一阶段：生成初始顺串 ===================== */

/* 把内存里排好序的 n 个数按块写成第 0 趟的第 index 个顺串。 */
static int write_run(const ExtSortOptions *options, uint64_t index, const int32_t *data, size_t n,
                     IoStats *stats) {
    char name[NAME_SIZE];
    size_t done = 0;
    int status = EXT_OK;
    FILE *file;
    if (ext_run_name(name, sizeof name, options->temp_dir, 0, index) != EXT_OK) return EXT_ARGUMENT;
    file = fopen(name, "wb");
    if (file == NULL) return EXT_IO;
    while (done < n && status == EXT_OK) {
        size_t items = n - done < options->block_items ? n - done : options->block_items;
        if (io_write_block(file, data + done, items, stats) != IO_OK) status = EXT_IO;
        done += items;
    }
    if (fclose(file) != 0) status = EXT_IO;
    if (status != EXT_OK) remove(name);
    return status;
}

static int make_runs(const char *input, const ExtSortOptions *options, int32_t *memory, ExtSortReport *report) {
    size_t capacity = (size_t)report->run_capacity;
    int32_t *data = memory;
    /* 归并排序要辅助数组，用内存的后一半。 */
    int32_t *temp = options->sort == SORT_MERGE ? memory + capacity : NULL;
    int status = EXT_OK;
    FILE *in = fopen(input, "rb");
    if (in == NULL) return EXT_IO;

    for (;;) {
        size_t n = 0;
        int reached_end = 0;
        /* 1. 分块读入：一块一块地读，直到内存装满或者文件读完。 */
        while (n < capacity) {
            size_t want = capacity - n < options->block_items ? capacity - n : options->block_items;
            size_t got = 0;
            if (io_read_block(in, data + n, want, &got, &report->run_io) != IO_OK) {
                status = EXT_IO;
                break;
            }
            n += got;
            if (got < want) {
                reached_end = 1;
                break;
            }
        }
        if (status != EXT_OK || n == 0) break;
        /* 2. 内存内排序。 */
        internal_sort(options->sort, data, temp, n, &report->sort_comparisons);
        /* 3. 写回磁盘，成为一个有序的顺串。 */
        status = write_run(options, report->initial_runs, data, n, &report->run_io);
        if (status != EXT_OK) break;
        ++report->initial_runs;
        report->items += n;
        if (reached_end) break;
    }
    fclose(in);
    if (status != EXT_OK) remove_runs(options->temp_dir, 0, 0, report->initial_runs);
    return status;
}

/* ===================== 第二阶段：k 路归并 ===================== */

static int count_less(int32_t x, int32_t y, uint64_t *comparisons) {
    ++*comparisons;
    return x < y;
}

/* 从第 i 路取下一个数放进 keys[i]，取完了就把 done[i] 置 1。出错返回 -1。 */
static int advance(MergeWork *work, size_t i) {
    int r = block_reader_next(&work->readers[i], &work->keys[i]);
    if (r < 0) return -1;
    work->done[i] = (unsigned char)(r == 0);
    return 0;
}

/* 方法一：顺序扫描，每次把 count 路的开头挨个比一遍。 */
static int merge_by_scan(MergeWork *work, size_t count, BlockWriter *out, uint64_t *comparisons) {
    for (;;) {
        size_t i, best = count;
        for (i = 0; i < count; ++i) {
            if (work->done[i]) continue;
            if (best == count || count_less(work->keys[i], work->keys[best], comparisons)) best = i;
        }
        if (best == count) return EXT_OK;  /* 所有路都取完了 */
        if (block_writer_put(out, work->keys[best]) != IO_OK) return EXT_IO;
        if (advance(work, best) != 0) return EXT_IO;
    }
}

/* 方法二：小顶堆，堆顶就是最小的；取走后用同一路的下一个数替换堆顶，再下沉。 */
static int merge_by_heap(MergeWork *work, size_t count, BlockWriter *out, uint64_t *comparisons) {
    MinHeap heap;
    size_t i;
    min_heap_init(&heap, work->heap_items, count, comparisons);
    for (i = 0; i < count; ++i) {
        if (!work->done[i]) {
            HeapItem item;
            item.key = work->keys[i];
            item.source = i;
            min_heap_push(&heap, item);
        }
    }
    while (min_heap_size(&heap) > 0) {
        size_t source = min_heap_top(&heap)->source;
        if (block_writer_put(out, work->keys[source]) != IO_OK) return EXT_IO;
        if (advance(work, source) != 0) return EXT_IO;
        if (work->done[source]) {
            min_heap_pop(&heap, NULL);
        } else {
            HeapItem next;
            next.key = work->keys[source];
            next.source = source;
            min_heap_replace_top(&heap, next);
        }
    }
    return EXT_OK;
}

/* 方法三：败者树，冠军就是最小的；取走后那一路换上下一个数，从那片叶子往上重新比。 */
static int merge_by_loser_tree(MergeWork *work, size_t count, BlockWriter *out, uint64_t *comparisons) {
    LoserTree tree;
    loser_tree_init(&tree, count, work->keys, work->done, work->losers, comparisons);
    loser_tree_build(&tree);
    for (;;) {
        size_t winner = loser_tree_winner(&tree);
        if (work->done[winner]) return EXT_OK;  /* 冠军都是“无穷大”了，说明全部取完 */
        if (block_writer_put(out, work->keys[winner]) != IO_OK) return EXT_IO;
        if (advance(work, winner) != 0) return EXT_IO;
        loser_tree_adjust(&tree, winner);
    }
}

/* 把第 pass 趟的顺串 [first, first + count) 合成一个，写到 target。
 * 内存划分：第 i 路输入缓冲区是 memory[i·B .. (i+1)·B)，输出缓冲区紧接在 k 路之后。 */
static int merge_group(const ExtSortOptions *options, size_t ways, int32_t *memory, MergeWork *work,
                       unsigned pass, uint64_t first, size_t count, const char *target, ExtSortReport *report) {
    size_t block = options->block_items;
    size_t opened = 0, i;
    int status = EXT_OK;
    char name[NAME_SIZE];
    BlockWriter out;

    for (i = 0; i < count && status == EXT_OK; ++i) {
        if (ext_run_name(name, sizeof name, options->temp_dir, pass, first + i) != EXT_OK ||
            block_reader_open(&work->readers[i], name, memory + i * block, block, &report->merge_io) != IO_OK) {
            status = EXT_IO;
            break;
        }
        ++opened;
        if (advance(work, i) != 0) status = EXT_IO;
    }
    if (status == EXT_OK) {
        if (block_writer_open(&out, target, memory + ways * block, block, &report->merge_io) != IO_OK) {
            status = EXT_IO;
        } else {
            switch (options->merge) {
            case MERGE_SCAN: status = merge_by_scan(work, count, &out, &report->merge_comparisons); break;
            case MERGE_HEAP: status = merge_by_heap(work, count, &out, &report->merge_comparisons); break;
            case MERGE_LOSER_TREE: status = merge_by_loser_tree(work, count, &out, &report->merge_comparisons); break;
            }
            if (block_writer_close(&out) != IO_OK) status = EXT_IO;
        }
    }
    for (i = 0; i < opened; ++i) block_reader_close(&work->readers[i]);
    return status;
}

/* 一趟一趟地归并：每趟把每 ways 个顺串合成一个。只剩一组时，这一组直接写进结果文件。 */
static int merge_all(const char *output, const ExtSortOptions *options, size_t ways, int32_t *memory,
                     ExtSortReport *report) {
    MergeWork work;
    uint64_t runs = report->initial_runs;
    unsigned pass = 0;
    int status = EXT_OK;

    work.readers = malloc(ways * sizeof work.readers[0]);
    work.keys = malloc(ways * sizeof work.keys[0]);
    work.done = malloc(ways * sizeof work.done[0]);
    work.heap_items = malloc(ways * sizeof work.heap_items[0]);
    work.losers = malloc(ways * sizeof work.losers[0]);
    if (!work.readers || !work.keys || !work.done || !work.heap_items || !work.losers) {
        status = EXT_MEMORY;
        remove_runs(options->temp_dir, 0, 0, runs);
    }

    while (status == EXT_OK && runs > 1) {
        uint64_t groups = (runs + ways - 1) / ways;
        uint64_t g;
        for (g = 0; g < groups; ++g) {
            uint64_t first = g * ways;
            size_t count = (size_t)(runs - first < ways ? runs - first : ways);
            char target[NAME_SIZE];
            if (groups == 1) {
                strncpy(target, output, sizeof target - 1);
                target[sizeof target - 1] = '\0';
                if (strlen(output) >= sizeof target) status = EXT_ARGUMENT;
            } else if (ext_run_name(target, sizeof target, options->temp_dir, pass + 1, g) != EXT_OK) {
                status = EXT_ARGUMENT;
            }
            if (status == EXT_OK) {
                status = merge_group(options, ways, memory, &work, pass, first, count, target, report);
            }
            if (status != EXT_OK) {
                /* 出错了：这一趟还没用完的、下一趟已经生成的临时文件全部删掉。 */
                remove_runs(options->temp_dir, pass, first, runs);
                remove_runs(options->temp_dir, pass + 1, 0, g + 1);
                if (groups == 1) remove(output);
                break;
            }
            /* 这一组合并完，它的几个输入顺串就没用了，马上删掉。 */
            remove_runs(options->temp_dir, pass, first, first + count);
        }
        runs = groups;
        ++pass;
    }
    report->merge_passes = status == EXT_OK ? pass : 0;
    free(work.readers);
    free(work.keys);
    free(work.done);
    free(work.heap_items);
    free(work.losers);
    return status;
}

/* 只有一个顺串时不用归并，直接把它改名成结果文件（不算 I/O）。
 * 改名失败（比如临时文件夹和结果不在同一个盘）就退回去复制一遍。 */
static int finish_single_run(const char *output, const ExtSortOptions *options, size_t ways, int32_t *memory,
                             ExtSortReport *report) {
    char name[NAME_SIZE];
    if (ext_run_name(name, sizeof name, options->temp_dir, 0, 0) != EXT_OK) return EXT_ARGUMENT;
    remove(output);
    if (rename(name, output) == 0) return EXT_OK;
    report->initial_runs = 1;
    {
        /* 复制就是“1 路归并”，借用 merge_group。 */
        int status;
        MergeWork work;
        BlockReader reader;
        int32_t key;
        unsigned char done;
        HeapItem item;
        size_t loser;
        work.readers = &reader;
        work.keys = &key;
        work.done = &done;
        work.heap_items = &item;
        work.losers = &loser;
        status = merge_group(options, ways, memory, &work, 0, 0, 1, output, report);
        remove(name);
        if (status != EXT_OK) remove(output);
        return status;
    }
}

int external_sort(const char *input, const char *output, const ExtSortOptions *options, ExtSortReport *report) {
    size_t memory_items, block, capacity, ways;
    int32_t *memory;
    int status;

    if (input == NULL || output == NULL || options == NULL || report == NULL) return EXT_ARGUMENT;
    memory_items = options->memory_items;
    block = options->block_items;
    if (block == 0 || memory_items / block < 3) return EXT_ARGUMENT;  /* 至少要 2 路输入 + 1 路输出 */
    if ((unsigned)options->sort > SORT_MERGE || (unsigned)options->merge >= MERGE_COUNT) return EXT_ARGUMENT;
    capacity = options->sort == SORT_MERGE ? memory_items / 2 : memory_items;
    ways = options->ways != 0 ? options->ways : memory_items / block - 1;
    if (ways < 2 || ways > memory_items / block - 1) return EXT_ARGUMENT;

    memset(report, 0, sizeof *report);
    report->run_capacity = capacity;
    report->ways = ways;
    memory = malloc(memory_items * sizeof memory[0]);  /* 整个程序用来放数据的内存，只申请这一次 */
    if (memory == NULL) return EXT_MEMORY;

    status = make_runs(input, options, memory, report);
    if (status == EXT_OK) {
        if (report->initial_runs == 0) {
            /* 输入是空文件：结果也是空文件。 */
            FILE *empty = fopen(output, "wb");
            if (empty == NULL || fclose(empty) != 0) status = EXT_IO;
        } else if (report->initial_runs == 1) {
            /* 数据一次就装得下：外部排序退化成内部排序，不需要归并。 */
            status = finish_single_run(output, options, ways, memory, report);
        } else {
            status = merge_all(output, options, ways, memory, report);
        }
    }
    free(memory);
    return status;
}

int merge_parse_method(const char *name, MergeMethod *out) {
    size_t i;
    if (name == NULL || out == NULL) return -1;
    for (i = 0; i < MERGE_COUNT; ++i) {
        if (strcmp(name, MERGE_NAMES[i]) == 0) {
            *out = (MergeMethod)i;
            return 0;
        }
    }
    return -1;
}

const char *merge_method_name(MergeMethod method) {
    if ((unsigned)method >= MERGE_COUNT) return "unknown";
    return MERGE_NAMES[method];
}

const char *ext_error(int status) {
    switch (status) {
    case EXT_OK: return "success";
    case EXT_ARGUMENT: return "invalid argument";
    case EXT_MEMORY: return "out of memory";
    case EXT_IO: return "file I/O error";
    default: return "unknown error";
    }
}
