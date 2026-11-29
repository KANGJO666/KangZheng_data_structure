#include "external_sort.h"
#include "generator.h"
#include "verify.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
static int checks = 0;
#define CHECK(cond, what)                                   \
    do {                                                    \
        ++checks;                                           \
        if (!(cond)) {                                      \
            printf("  FAIL %s (line %d)\n", what, __LINE__); \
            ++failures;                                     \
        }                                                   \
    } while (0)

#define TEMP_DIR "build"
#define INPUT "build/test_ext_in.bin"
#define OUTPUT "build/test_ext_out.bin"

/* 检查临时文件都删干净了：前几趟、前几百个顺串的文件名都不应该存在。 */
static int temp_files_gone(void) {
    char name[256];
    unsigned pass;
    uint64_t i;
    for (pass = 0; pass < 8; ++pass) {
        for (i = 0; i < 300; ++i) {
            FILE *f;
            ext_run_name(name, sizeof name, TEMP_DIR, pass, i);
            f = fopen(name, "rb");
            if (f != NULL) {
                fclose(f);
                return 0;
            }
        }
    }
    return 1;
}

/* 生成数据 -> 外部排序 -> 校验有序、内容不变、临时文件已清理。 */
static int run_case(uint64_t n, GenDistribution dist, size_t memory, size_t block, size_t ways,
                    SortAlgorithm sort, MergeMethod merge, ExtSortReport *report) {
    GenOptions gen = gen_defaults();
    ExtSortOptions options = ext_defaults();
    FileSummary in, out;
    char what[160];
    int status;

    gen.count = n;
    gen.distribution = dist;
    gen.seed = n + memory;
    gen_write_file(INPUT, &gen);
    options.memory_items = memory;
    options.block_items = block;
    options.ways = ways;
    options.sort = sort;
    options.merge = merge;
    options.temp_dir = TEMP_DIR;
    status = external_sort(INPUT, OUTPUT, &options, report);
    snprintf(what, sizeof what, "N=%" PRIu64 " %s M=%u B=%u k=%u %s+%s", n, gen_distribution_name(dist),
             (unsigned)memory, (unsigned)block, (unsigned)ways, sort_algorithm_name(sort), merge_method_name(merge));
    CHECK(status == EXT_OK, what);
    if (status != EXT_OK) return status;
    verify_summarize(INPUT, &in);
    verify_summarize(OUTPUT, &out);
    CHECK(out.sorted, what);
    CHECK(verify_same_content(&in, &out), what);
    CHECK(report->items == n, what);
    CHECK(temp_files_gone(), what);
    return status;
}

/* 各种 N、M、B、k 和三种内排序、三种归并方法的组合都要排对。 */
static void test_combinations(void) {
    const uint64_t sizes[] = {0, 1, 99, 100, 101, 1000, 7777, 30000};
    SortAlgorithm sort;
    MergeMethod merge;
    ExtSortReport report;
    size_t s;
    for (sort = SORT_QUICK; sort <= SORT_MERGE; sort = (SortAlgorithm)(sort + 1)) {
        for (merge = MERGE_SCAN; merge <= MERGE_LOSER_TREE; merge = (MergeMethod)(merge + 1)) {
            for (s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
                /* M=100、B=10：内存很小，顺串很多。k=3 会归并好几趟，k=0 用最大的 9 路。 */
                run_case(sizes[s], GEN_RANDOM, 100, 10, 3, sort, merge, &report);
                run_case(sizes[s], GEN_DUPLICATES, 100, 10, 0, sort, merge, &report);
                run_case(sizes[s], GEN_DESCENDING, 120, 7, 2, sort, merge, &report);
            }
        }
    }
}

/* 用一个能手算的例子核对 I/O 次数：N=10000、M=1000、B=100、k=4。
 * 顺串 10 个；归并 10 -> 3 -> 1，共 2 趟。每一遍读写都是 100 块。 */
static void test_io_counts(void) {
    ExtSortReport r;
    MergeMethod merge;
    for (merge = MERGE_SCAN; merge <= MERGE_LOSER_TREE; merge = (MergeMethod)(merge + 1)) {
        run_case(10000, GEN_RANDOM, 1000, 100, 4, SORT_QUICK, merge, &r);
        CHECK(r.initial_runs == 10, "10 initial runs");
        CHECK(r.merge_passes == 2, "2 merge passes");
        CHECK(r.run_io.reads == 100 && r.run_io.writes == 100, "run phase: 100 reads, 100 writes");
        CHECK(r.merge_io.reads == 200 && r.merge_io.writes == 200, "merge phase: 200 reads, 200 writes");
    }
    /* 归并排序要一半内存当辅助数组，顺串变成 500 个数，数量翻倍成 20 个。 */
    run_case(10000, GEN_RANDOM, 1000, 100, 4, SORT_MERGE, MERGE_HEAP, &r);
    CHECK(r.run_capacity == 500 && r.initial_runs == 20, "merge sort halves the run size");
    /* 数据一次装得下：只有 1 个顺串，0 趟归并，退化成内部排序。 */
    run_case(1000, GEN_RANDOM, 1000, 100, 0, SORT_HEAP, MERGE_LOSER_TREE, &r);
    CHECK(r.initial_runs == 1 && r.merge_passes == 0, "fits in memory: no merge pass");
    CHECK(r.merge_io.reads == 0 && r.merge_io.writes == 0, "fits in memory: no merge I/O");
}

static void test_errors(void) {
    ExtSortOptions options = ext_defaults();
    ExtSortReport report;
    MergeMethod method;
    options.temp_dir = TEMP_DIR;
    options.memory_items = 20;
    options.block_items = 10;  /* M/B = 2，放不下 2 路输入 + 1 路输出 */
    CHECK(external_sort(INPUT, OUTPUT, &options, &report) == EXT_ARGUMENT, "memory too small is rejected");
    options = ext_defaults();
    options.temp_dir = TEMP_DIR;
    options.ways = 1000;  /* (k+1)*B 超过 M */
    CHECK(external_sort(INPUT, OUTPUT, &options, &report) == EXT_ARGUMENT, "too many ways is rejected");
    options = ext_defaults();
    options.temp_dir = TEMP_DIR;
    CHECK(external_sort("build/no_such_file.bin", OUTPUT, &options, &report) == EXT_IO, "missing input gives EXT_IO");
    CHECK(merge_parse_method("loser", &method) == 0 && method == MERGE_LOSER_TREE, "parse \"loser\"");
    CHECK(merge_parse_method("bubble", &method) == -1, "unknown name is rejected");
    CHECK(temp_files_gone(), "no temp files left after errors");
}

int main(void) {
    printf("test_external_sort\n");
    test_combinations();
    test_io_counts();
    test_errors();
    remove(INPUT);
    remove(OUTPUT);
    printf("  %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
