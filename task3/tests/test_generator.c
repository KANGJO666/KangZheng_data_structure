#include "generator.h"
#include <stdio.h>
#include <stdlib.h>

/* 测生成器：个数对不对、范围对不对、升序降序是不是有序、同一个种子结果是否一样。 */

static int fails = 0;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("  FAIL: %s\n", what);
        fails++;
    }
}

/* 把文件读进数组，返回个数。 */
static int load(const char *path, int a[], int max) {
    FILE *fp = fopen(path, "rb");
    int n;
    if (fp == NULL) return -1;
    n = (int)fread(a, sizeof(int), max, fp);
    fclose(fp);
    return n;
}

int main(void) {
    static int a[200000], b[200000];
    int sizes[] = {0, 1, 4095, 4096, 4097, 100003};
    int d, s, i, n;
    GenOptions opt;

    printf("test_generator\n");
    for (d = GEN_RANDOM; d <= GEN_DUPLICATES; d++) {
        for (s = 0; s < 6; s++) {
            int in_range = 1, ordered = 1;
            opt = gen_defaults();
            opt.distribution = (GenDistribution)d;
            opt.count = sizes[s];
            opt.min_value = -50;
            opt.max_value = 1000;
            check(gen_write_file("build/t_gen.bin", &opt) == GEN_OK, "write file");
            n = load("build/t_gen.bin", a, 200000);
            check(n == sizes[s], "count");
            for (i = 0; i < n; i++) {
                if (a[i] < -50 || a[i] > 1000) in_range = 0;
                if (i > 0 && d == GEN_ASCENDING && a[i - 1] > a[i]) ordered = 0;
                if (i > 0 && d == GEN_DESCENDING && a[i - 1] < a[i]) ordered = 0;
            }
            check(in_range, "range");
            check(ordered, "asc / desc order");
        }
    }

    /* 同一个种子两次结果一样，换种子就不一样 */
    opt = gen_defaults();
    opt.count = 50000;
    gen_write_file("build/t_gen.bin", &opt);
    load("build/t_gen.bin", a, 200000);
    gen_write_file("build/t_gen.bin", &opt);
    load("build/t_gen.bin", b, 200000);
    for (i = 0; i < 50000 && a[i] == b[i]; i++) {
    }
    check(i == 50000, "same seed same data");
    opt.seed = 2;
    gen_write_file("build/t_gen.bin", &opt);
    load("build/t_gen.bin", b, 200000);
    for (i = 0; i < 50000 && a[i] == b[i]; i++) {
    }
    check(i < 50000, "different seed different data");

    opt = gen_defaults();
    opt.min_value = 5;
    opt.max_value = 4;
    check(gen_write_file("build/t_gen.bin", &opt) == GEN_ARGUMENT, "min > max rejected");

    remove("build/t_gen.bin");
    printf("  %d failed\n", fails);
    return fails != 0;
}
