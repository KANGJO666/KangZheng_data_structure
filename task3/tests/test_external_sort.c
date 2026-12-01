#include "external_sort.h"
#include "generator.h"
#include "verify.h"
#include <stdio.h>

/* 测外部排序：生成数据 -> 排序 -> 校验，再看临时文件有没有删干净。 */

#define IN "build/t_in.bin"
#define OUT "build/t_out.bin"

static int fails = 0;

static int no_temp_files(void) {
    char name[100];
    int p, i;
    for (p = 0; p < 6; p++) {
        for (i = 0; i < 300; i++) {
            FILE *fp;
            snprintf(name, sizeof(name), "%s.p%d_r%d.tmp", OUT, p, i);
            fp = fopen(name, "rb");
            if (fp != NULL) {
                fclose(fp);
                return 0;
            }
        }
    }
    return 1;
}

static void run(long long n, int dist, int M, int B, int k, int sort_type, int merge_type, SortReport *rep) {
    GenOptions opt = gen_defaults();
    FileInfo a, b;
    opt.count = n;
    opt.distribution = (GenDistribution)dist;
    opt.seed = n + M;
    gen_write_file(IN, &opt);
    if (!external_sort(IN, OUT, M, B, k, sort_type, merge_type, rep)) {
        printf("  FAIL: sort failed, n=%lld M=%d B=%d k=%d\n", n, M, B, k);
        fails++;
        return;
    }
    file_info(IN, &a);
    file_info(OUT, &b);
    if (!b.sorted || a.count != b.count || a.sum != b.sum || !no_temp_files()) {
        printf("  FAIL: n=%lld M=%d B=%d k=%d sort=%d merge=%d\n", n, M, B, k, sort_type, merge_type);
        fails++;
    }
}

static void expect(int ok, const char *what) {
    if (!ok) {
        printf("  FAIL: %s\n", what);
        fails++;
    }
}

int main(void) {
    long long sizes[] = {0, 1, 99, 100, 101, 1000, 7777, 30000};
    SortReport r;
    int s, sort_type, merge_type;

    printf("test_external_sort\n");
    /* 各种大小、三种内排序、三种归并方法都试一遍。内存故意给得很小，顺串会很多。 */
    for (sort_type = QUICK; sort_type <= MERGE; sort_type++)
        for (merge_type = SCAN; merge_type <= LOSER_TREE; merge_type++)
            for (s = 0; s < 8; s++) {
                run(sizes[s], GEN_RANDOM, 100, 10, 3, sort_type, merge_type, &r);
                run(sizes[s], GEN_DUPLICATES, 100, 10, 0, sort_type, merge_type, &r);
                run(sizes[s], GEN_DESCENDING, 120, 7, 2, sort_type, merge_type, &r);
            }

    /* 能手算的例子：N=10000, M=1000, B=100, k=4。顺串 10 个，10 -> 3 -> 1 共 2 趟，每遍读写各 100 块。 */
    run(10000, GEN_RANDOM, 1000, 100, 4, QUICK, LOSER_TREE, &r);
    expect(r.runs == 10 && r.passes == 2, "10 runs, 2 passes");
    expect(r.run_io.reads == 100 && r.run_io.writes == 100, "run phase I/O");
    expect(r.merge_io.reads == 200 && r.merge_io.writes == 200, "merge phase I/O");
    /* 归并排序要一半内存当辅助数组，顺串只有 500 个数，数量翻倍 */
    run(10000, GEN_RANDOM, 1000, 100, 4, MERGE, MIN_HEAP, &r);
    expect(r.run_size == 500 && r.runs == 20, "merge sort halves run size");
    /* 一次装得下：不用归并 */
    run(1000, GEN_RANDOM, 1000, 100, 0, HEAP, LOSER_TREE, &r);
    expect(r.runs == 1 && r.passes == 0 && r.merge_io.reads == 0, "fits in memory");
    /* 参数不对要报错 */
    expect(!external_sort(IN, OUT, 20, 10, 0, QUICK, SCAN, &r), "M too small rejected");
    expect(!external_sort(IN, OUT, 100000, 1000, 1000, QUICK, SCAN, &r), "k too big rejected");
    expect(!external_sort("build/no_such.bin", OUT, 100000, 1000, 0, QUICK, SCAN, &r), "missing input rejected");

    remove(IN);
    remove(OUT);
    printf("  %d failed\n", fails);
    return fails != 0;
}
