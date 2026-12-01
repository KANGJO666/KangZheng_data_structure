#include "external_sort.h"
#include "generator.h"
#include "verify.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* 用法：
 *   extsort gen    文件 个数 [random|asc|desc|dup] [种子]
 *   extsort sort   输入 输出 [M] [B] [k] [quick|heap|merge] [scan|heap|loser]
 *   extsort verify 输入 输出
 *   extsort dump   文件 [个数]
 * 输出用英文，Windows 终端显示中文容易乱码。 */

static void usage(void) {
    printf("usage:\n");
    printf("  extsort gen <file> <count> [random|asc|desc|dup] [seed]\n");
    printf("  extsort sort <in> <out> [M] [B] [k] [quick|heap|merge] [scan|heap|loser]\n");
    printf("  extsort verify <in> <out>\n");
    printf("  extsort dump <file> [count]\n");
}

/* 在 names 里找 s，返回下标，找不到返回 -1。 */
static int find_name(const char *s, const char *names[], int n) {
    int i;
    for (i = 0; i < n; i++)
        if (strcmp(s, names[i]) == 0) return i;
    return -1;
}

static long long ceil_div(long long a, long long b) {
    return (a + b - 1) / b;
}

static int do_gen(int argc, char *argv[]) {
    const char *dists[] = {"random", "asc", "desc", "dup"};
    GenOptions opt = gen_defaults();
    if (argc < 4) {
        usage();
        return 1;
    }
    opt.count = strtoull(argv[3], NULL, 10);
    if (argc > 4) {
        int d = find_name(argv[4], dists, 4);
        if (d < 0) {
            printf("unknown distribution: %s\n", argv[4]);
            return 1;
        }
        opt.distribution = (GenDistribution)d;
    }
    if (argc > 5) opt.seed = strtoull(argv[5], NULL, 10);
    if (gen_write_file(argv[2], &opt) != GEN_OK) {
        printf("cannot write %s\n", argv[2]);
        return 1;
    }
    printf("generated %s numbers -> %s\n", argv[3], argv[2]);
    return 0;
}

static int do_sort(int argc, char *argv[]) {
    const char *sorts[] = {"quick", "heap", "merge"};
    const char *merges[] = {"scan", "heap", "loser"};
    int M = 100000, B = 1000, k = 0, sort_type = QUICK, merge_type = LOSER_TREE;
    long long blocks, runs, total;
    int passes = 0;
    SortReport rep;
    clock_t start;

    if (argc < 4) {
        usage();
        return 1;
    }
    if (argc > 4) M = atoi(argv[4]);
    if (argc > 5) B = atoi(argv[5]);
    if (argc > 6) k = atoi(argv[6]);
    if (argc > 7) sort_type = find_name(argv[7], sorts, 3);
    if (argc > 8) merge_type = find_name(argv[8], merges, 3);
    if (sort_type < 0 || merge_type < 0) {
        usage();
        return 1;
    }

    start = clock();
    if (!external_sort(argv[2], argv[3], M, B, k, sort_type, merge_type, &rep)) {
        printf("sort failed (check file names, and M, B, k: need (k+1)*B <= M)\n");
        return 1;
    }

    /* 理论值：顺串 R = ceil(N/顺串大小)，趟数 = ceil(log_k R)，每趟读写各 ceil(N/B) 块 */
    blocks = ceil_div(rep.n, B);
    runs = ceil_div(rep.n, rep.run_size);
    while (runs > 1) {
        runs = ceil_div(runs, rep.k);
        passes++;
    }
    total = rep.run_io.reads + rep.run_io.writes + rep.merge_io.reads + rep.merge_io.writes;

    printf("N=%lld M=%d B=%d k=%d sort=%s merge=%s\n", rep.n, M, B, rep.k, sorts[sort_type], merges[merge_type]);
    printf("initial runs   : %d (theory %lld)\n", rep.runs, ceil_div(rep.n, rep.run_size));
    printf("merge passes   : %d (theory %d)\n", rep.passes, passes);
    printf("run phase I/O  : read %llu, write %llu\n", rep.run_io.reads, rep.run_io.writes);
    printf("merge phase I/O: read %llu, write %llu\n", rep.merge_io.reads, rep.merge_io.writes);
    printf("total block I/O: %lld (theory %lld)\n", total, 2 * blocks * (passes + 1));
    printf("comparisons    : sort %llu, merge %llu\n", rep.sort_compares, rep.merge_compares);
    printf("time           : %.3f s\n", (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}

static int do_verify(int argc, char *argv[]) {
    FileInfo a, b;
    int ok;
    if (argc < 4) {
        usage();
        return 1;
    }
    if (!file_info(argv[2], &a) || !file_info(argv[3], &b)) {
        printf("cannot open file\n");
        return 1;
    }
    ok = b.sorted && a.count == b.count && a.sum == b.sum;
    printf("input %lld numbers, output %lld numbers, %s, sum %s\n", a.count, b.count,
           b.sorted ? "sorted" : "NOT sorted", a.sum == b.sum ? "same" : "DIFFERENT");
    printf("result: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}

static int do_dump(int argc, char *argv[]) {
    int x, shown = 0, limit = argc > 3 ? atoi(argv[3]) : 20;
    FILE *fp = fopen(argv[2], "rb");
    if (fp == NULL) {
        printf("cannot open %s\n", argv[2]);
        return 1;
    }
    while (shown < limit && fread(&x, sizeof(int), 1, fp) == 1) {
        printf("%d ", x);
        shown++;
        if (shown % 10 == 0) printf("\n");
    }
    printf("\n");
    fclose(fp);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        usage();
        return 1;
    }
    if (strcmp(argv[1], "gen") == 0) return do_gen(argc, argv);
    if (strcmp(argv[1], "sort") == 0) return do_sort(argc, argv);
    if (strcmp(argv[1], "verify") == 0) return do_verify(argc, argv);
    if (strcmp(argv[1], "dump") == 0) return do_dump(argc, argv);
    usage();
    return 1;
}
