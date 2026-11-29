#include "external_sort.h"
#include "generator.h"
#include "verify.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* 命令行入口，四个子命令：
 *   extsort gen    <file> [-n 个数] [-d random|asc|desc|dup] [-s 种子] [--min 下界] [--max 上界]
 *   extsort sort   <input> <output> [-M 内存] [-B 块大小] [-k 路数] [-a quick|heap|merge] [-m scan|heap|loser] [-t 临时文件夹]
 *   extsort verify <input> <output>
 *   extsort dump   <file> [个数]
 * 输出用英文，避免 Windows 终端的中文编码问题。 */

static void usage(void) {
    fprintf(stderr,
            "usage:\n"
            "  extsort gen <file> [-n count] [-d random|asc|desc|dup] [-s seed] [--min v] [--max v]\n"
            "  extsort sort <input> <output> [-M memory_items] [-B block_items] [-k ways]\n"
            "               [-a quick|heap|merge] [-m scan|heap|loser] [-t temp_dir]\n"
            "  extsort verify <input> <output>\n"
            "  extsort dump <file> [count]\n");
}

static int parse_u64(const char *text, uint64_t *out) {
    char *end;
    unsigned long long value;
    if (text == NULL || *text == '\0' || *text == '-') return -1;
    errno = 0;
    value = strtoull(text, &end, 10);
    if (errno != 0 || *end != '\0') return -1;
    *out = (uint64_t)value;
    return 0;
}

static int parse_size(const char *text, size_t *out) {
    uint64_t value;
    if (parse_u64(text, &value) != 0 || value > (uint64_t)SIZE_MAX) return -1;
    *out = (size_t)value;
    return 0;
}

static int parse_i32(const char *text, int32_t *out) {
    char *end;
    long long value;
    if (text == NULL || *text == '\0') return -1;
    errno = 0;
    value = strtoll(text, &end, 10);
    if (errno != 0 || *end != '\0' || value < INT32_MIN || value > INT32_MAX) return -1;
    *out = (int32_t)value;
    return 0;
}

static int command_gen(int argc, char **argv) {
    GenOptions options = gen_defaults();
    int i, status;
    if (argc < 3) return usage(), 2;
    for (i = 3; i < argc; i += 2) {
        const char *value = i + 1 < argc ? argv[i + 1] : NULL;
        int bad = value == NULL;
        if (!bad && strcmp(argv[i], "-n") == 0) bad = parse_u64(value, &options.count);
        else if (!bad && strcmp(argv[i], "-d") == 0) bad = gen_parse_distribution(value, &options.distribution) != GEN_OK;
        else if (!bad && strcmp(argv[i], "-s") == 0) bad = parse_u64(value, &options.seed);
        else if (!bad && strcmp(argv[i], "--min") == 0) bad = parse_i32(value, &options.min_value);
        else if (!bad && strcmp(argv[i], "--max") == 0) bad = parse_i32(value, &options.max_value);
        else bad = 1;
        if (bad) {
            fprintf(stderr, "bad option: %s\n", argv[i]);
            return 2;
        }
    }
    status = gen_write_file(argv[2], &options);
    if (status != GEN_OK) {
        fprintf(stderr, "gen failed: %s\n", gen_error(status));
        return 1;
    }
    printf("generated %" PRIu64 " %s integers in [%" PRId32 ", %" PRId32 "], seed %" PRIu64 " -> %s\n",
           options.count, gen_distribution_name(options.distribution), options.min_value, options.max_value,
           options.seed, argv[2]);
    return 0;
}

static uint64_t ceil_div(uint64_t a, uint64_t b) {
    return a == 0 ? 0 : (a - 1) / b + 1;
}

/* 理论趟数 ⌈log_k(R)⌉：每趟把顺串数变成原来的 1/k（向上取整），数要几趟才到 1。 */
static unsigned theory_passes(uint64_t runs, uint64_t ways) {
    unsigned passes = 0;
    while (runs > 1) {
        runs = ceil_div(runs, ways);
        ++passes;
    }
    return passes;
}

static void print_report(const ExtSortOptions *options, const ExtSortReport *r, double seconds) {
    uint64_t blocks = ceil_div(r->items, options->block_items);
    uint64_t runs = ceil_div(r->items, r->run_capacity);
    unsigned passes = theory_passes(runs, r->ways);
    uint64_t measured = r->run_io.reads + r->run_io.writes + r->merge_io.reads + r->merge_io.writes;
    printf("N=%" PRIu64 "  M=%" PRIu64 "  B=%" PRIu64 "  k=%" PRIu64 "  sort=%s  merge=%s\n", r->items,
           (uint64_t)options->memory_items, (uint64_t)options->block_items, (uint64_t)r->ways,
           sort_algorithm_name(options->sort), merge_method_name(options->merge));
    printf("run capacity      : %" PRIu64 " items per run\n", r->run_capacity);
    printf("initial runs      : %" PRIu64 "   (theory ceil(N/capacity) = %" PRIu64 ")\n", r->initial_runs, runs);
    printf("merge passes      : %u   (theory ceil(log_k R) = %u)\n", r->merge_passes, passes);
    printf("run phase I/O     : read %" PRIu64 ", write %" PRIu64 "   (theory 2*ceil(N/B) = %" PRIu64 ")\n",
           r->run_io.reads, r->run_io.writes, 2 * blocks);
    printf("merge phase I/O   : read %" PRIu64 ", write %" PRIu64 "   (theory passes*2*ceil(N/B) = %" PRIu64 ")\n",
           r->merge_io.reads, r->merge_io.writes, (uint64_t)passes * 2 * blocks);
    printf("total block I/O   : %" PRIu64 "   (theory %" PRIu64 ")\n", measured, (uint64_t)(passes + 1) * 2 * blocks);
    printf("comparisons       : internal sort %" PRIu64 ", merge %" PRIu64 "\n", r->sort_comparisons,
           r->merge_comparisons);
    printf("time              : %.3f s\n", seconds);
}

static int command_sort(int argc, char **argv) {
    ExtSortOptions options = ext_defaults();
    ExtSortReport report;
    clock_t start;
    int i, status;
    if (argc < 4) return usage(), 2;
    for (i = 4; i < argc; i += 2) {
        const char *value = i + 1 < argc ? argv[i + 1] : NULL;
        int bad = value == NULL;
        if (!bad && strcmp(argv[i], "-M") == 0) bad = parse_size(value, &options.memory_items);
        else if (!bad && strcmp(argv[i], "-B") == 0) bad = parse_size(value, &options.block_items);
        else if (!bad && strcmp(argv[i], "-k") == 0) bad = parse_size(value, &options.ways);
        else if (!bad && strcmp(argv[i], "-a") == 0) bad = sort_parse_algorithm(value, &options.sort);
        else if (!bad && strcmp(argv[i], "-m") == 0) bad = merge_parse_method(value, &options.merge);
        else if (!bad && strcmp(argv[i], "-t") == 0) options.temp_dir = value;
        else bad = 1;
        if (bad) {
            fprintf(stderr, "bad option: %s\n", argv[i]);
            return 2;
        }
    }
    start = clock();
    status = external_sort(argv[2], argv[3], &options, &report);
    if (status != EXT_OK) {
        fprintf(stderr, "sort failed: %s\n", ext_error(status));
        return 1;
    }
    print_report(&options, &report, (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}

static int command_verify(int argc, char **argv) {
    FileSummary in, out;
    int same;
    if (argc != 4) return usage(), 2;
    if (verify_summarize(argv[2], &in) != VERIFY_OK || verify_summarize(argv[3], &out) != VERIFY_OK) {
        fprintf(stderr, "verify failed: cannot read input or output (or size is not a multiple of 4)\n");
        return 1;
    }
    same = verify_same_content(&in, &out);
    printf("input  : %" PRIu64 " items\n", in.count);
    printf("output : %" PRIu64 " items, %s", out.count, out.sorted ? "sorted\n" : "NOT sorted");
    if (!out.sorted) printf(" (first bad position %" PRIu64 ")\n", out.first_bad);
    printf("content: %s\n", same ? "same numbers as input" : "DIFFERENT from input");
    printf("result : %s\n", same && out.sorted ? "PASS" : "FAIL");
    return same && out.sorted ? 0 : 1;
}

static int command_dump(int argc, char **argv) {
    uint64_t limit = 20, shown = 0;
    int32_t value;
    FILE *file;
    if (argc < 3 || argc > 4) return usage(), 2;
    if (argc == 4 && parse_u64(argv[3], &limit) != 0) return usage(), 2;
    file = fopen(argv[2], "rb");
    if (file == NULL) {
        fprintf(stderr, "cannot open %s\n", argv[2]);
        return 1;
    }
    while (shown < limit && fread(&value, sizeof value, 1, file) == 1) {
        printf("%" PRId32 "%c", value, (shown + 1) % 10 == 0 ? '\n' : ' ');
        ++shown;
    }
    if (shown % 10 != 0) printf("\n");
    fclose(file);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) return usage(), 2;
    if (strcmp(argv[1], "gen") == 0) return command_gen(argc, argv);
    if (strcmp(argv[1], "sort") == 0) return command_sort(argc, argv);
    if (strcmp(argv[1], "verify") == 0) return command_verify(argc, argv);
    if (strcmp(argv[1], "dump") == 0) return command_dump(argc, argv);
    usage();
    return 2;
}
