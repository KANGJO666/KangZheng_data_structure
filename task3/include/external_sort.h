#ifndef EXTERNAL_SORT_H
#define EXTERNAL_SORT_H

#include "block_io.h"
#include "internal_sort.h"
#include <stddef.h>
#include <stdint.h>

/* 外部排序：
 * 1. 生成顺串：每次读入最多一内存的数据，在内存里排好序，写成一个临时文件（顺串）。
 * 2. 多趟 k 路归并：每趟把每 k 个顺串合成一个，直到只剩一个，最后一趟直接写进结果文件。
 * 内存预算 M（memory_items 个数）的用法：
 *   生成顺串时整块拿来装数据；归并排序要一半当辅助数组，所以一个顺串最多 M/2 个数。
 *   归并时分成 k 个输入缓冲区 + 1 个输出缓冲区，每个一块（B 个数），所以 (k+1)·B <= M。
 * 堆、败者树这些只和 k 有关的小数组不算在 M 里。 */

typedef enum {
    MERGE_SCAN,       /* 顺序扫描 k 个开头挑最小，每次比较 k-1 次 */
    MERGE_HEAP,       /* 小顶堆，每次约 2·log2(k) 次 */
    MERGE_LOSER_TREE  /* 败者树，每次约 log2(k) 次 */
} MergeMethod;

typedef struct {
    size_t memory_items;     /* M：内存最多放几个数 */
    size_t block_items;      /* B：一块几个数 */
    size_t ways;             /* k：几路归并，0 表示内存允许的最大值 M/B - 1 */
    SortAlgorithm sort;      /* 生成顺串时用的内排序 */
    MergeMethod merge;       /* 归并时怎么挑最小 */
    const char *temp_dir;    /* 临时文件放在哪个文件夹 */
} ExtSortOptions;

typedef struct {
    uint64_t items;              /* N：一共排了几个数 */
    uint64_t run_capacity;       /* 一个顺串最多几个数 */
    uint64_t initial_runs;       /* 初始顺串个数 */
    size_t ways;                 /* 实际用的 k */
    unsigned merge_passes;       /* 归并了几趟 */
    IoStats run_io;              /* 生成顺串阶段读写了几块 */
    IoStats merge_io;            /* 归并阶段读写了几块 */
    uint64_t sort_comparisons;   /* 内排序比较了几次 */
    uint64_t merge_comparisons;  /* 归并挑最小时比较了几次 */
} ExtSortReport;

enum { EXT_OK, EXT_ARGUMENT, EXT_MEMORY, EXT_IO };

/* 默认：M = 100000，B = 1000，k 取最大，快速排序 + 败者树，临时文件放当前文件夹。 */
ExtSortOptions ext_defaults(void);

/* 把 input 排好序写到 output。成功和失败都会删掉自己创建的临时文件。 */
int external_sort(const char *input, const char *output, const ExtSortOptions *options, ExtSortReport *report);

/* 第 pass 趟的第 index 个顺串的文件名，例如 dir/extsort_tmp_p0_r000003.bin。 */
int ext_run_name(char *buffer, size_t size, const char *dir, unsigned pass, uint64_t index);

int merge_parse_method(const char *name, MergeMethod *out);  /* "scan" "heap" "loser"，不认识返回 -1 */
const char *merge_method_name(MergeMethod method);
const char *ext_error(int status);

#endif
