#include "generator.h"
#include <stdio.h>
#include <stdlib.h>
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

#define PATH_A "build/test_gen_a.bin"
#define PATH_B "build/test_gen_b.bin"

/* 把整个文件读进内存，*n 返回个数。测试用的文件都很小。 */
static int32_t *load(const char *path, size_t *n) {
    int32_t *data = NULL;
    size_t cap = 0;
    int32_t value;
    FILE *file = fopen(path, "rb");
    *n = 0;
    if (file == NULL) return NULL;
    while (fread(&value, sizeof value, 1, file) == 1) {
        if (*n == cap) {
            int32_t *bigger;
            cap = cap ? cap * 2 : 1024;
            bigger = realloc(data, cap * sizeof *data);
            if (bigger == NULL) break;
            data = bigger;
        }
        data[(*n)++] = value;
    }
    fclose(file);
    return data;
}

static void test_each_distribution(void) {
    /* 数量里特意有 0、1，以及刚好、差一个、多一个 4096（生成器缓冲区大小）。 */
    const uint64_t sizes[] = {0, 1, 2, 4095, 4096, 4097, 100003};
    GenDistribution d;
    size_t s, i, n;
    for (d = GEN_RANDOM; d <= GEN_DUPLICATES; d = (GenDistribution)(d + 1)) {
        for (s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
            GenOptions options = gen_defaults();
            int32_t *a;
            int in_range = 1, ordered = 1;
            options.distribution = d;
            options.count = sizes[s];
            options.min_value = -50;
            options.max_value = 1000;
            CHECK(gen_write_file(PATH_A, &options) == GEN_OK, "write succeeds");
            a = load(PATH_A, &n);
            CHECK(n == sizes[s], "file holds exactly count integers");
            for (i = 0; i < n; ++i) {
                if (a[i] < -50 || a[i] > 1000) in_range = 0;
                if (i > 0 && d == GEN_ASCENDING && a[i - 1] > a[i]) ordered = 0;
                if (i > 0 && d == GEN_DESCENDING && a[i - 1] < a[i]) ordered = 0;
            }
            CHECK(in_range, "values stay in [min, max]");
            CHECK(ordered, "asc/desc data is ordered");
            if (d == GEN_ASCENDING && n >= 2) CHECK(a[0] == -50 && a[n - 1] == 1000, "asc goes from min to max");
            if (d == GEN_DESCENDING && n >= 2) CHECK(a[0] == 1000 && a[n - 1] == -50, "desc goes from max to min");
            if (d == GEN_DUPLICATES && n > 0) {
                int32_t seen[17];
                size_t kinds = 0, j;
                for (i = 0; i < n && kinds <= 16; ++i) {
                    for (j = 0; j < kinds && seen[j] != a[i]; ++j) {
                    }
                    if (j == kinds) seen[kinds++] = a[i];
                }
                CHECK(kinds <= 16, "dup uses at most 16 distinct values");
            }
            free(a);
        }
    }
}

static void test_seed(void) {
    GenOptions options = gen_defaults();
    int32_t *a, *b;
    size_t na, nb;
    options.count = 50000;
    gen_write_file(PATH_A, &options);
    gen_write_file(PATH_B, &options);
    a = load(PATH_A, &na);
    b = load(PATH_B, &nb);
    CHECK(na == nb && memcmp(a, b, na * sizeof *a) == 0, "same seed gives same data");
    free(b);
    options.seed = 2;
    gen_write_file(PATH_B, &options);
    b = load(PATH_B, &nb);
    CHECK(memcmp(a, b, na * sizeof *a) != 0, "different seed gives different data");
    free(a);
    free(b);
}

static void test_edges(void) {
    GenOptions options = gen_defaults();
    int32_t *a;
    size_t n, i;
    int all_seven = 1;
    /* 默认取值覆盖整个 int32，升序的两端必须正好是最小值和最大值。 */
    options.count = 10;
    options.distribution = GEN_ASCENDING;
    gen_write_file(PATH_A, &options);
    a = load(PATH_A, &n);
    CHECK(n == 10 && a[0] == INT32_MIN && a[9] == INT32_MAX, "full-range asc hits INT32_MIN and INT32_MAX");
    free(a);
    /* 上下界相同：只能生成这一个数。 */
    options = gen_defaults();
    options.count = 5;
    options.min_value = options.max_value = 7;
    options.distribution = GEN_DUPLICATES;
    CHECK(gen_write_file(PATH_A, &options) == GEN_OK, "min == max is allowed");
    a = load(PATH_A, &n);
    for (i = 0; i < n; ++i) all_seven &= a[i] == 7;
    CHECK(n == 5 && all_seven, "min == max gives that value only");
    free(a);
}

static void test_errors(void) {
    GenOptions options = gen_defaults();
    GenDistribution d;
    options.min_value = 5;
    options.max_value = 4;
    CHECK(gen_write_file(PATH_A, &options) == GEN_ARGUMENT, "min > max is rejected");
    options = gen_defaults();
    options.count = GEN_MAX_COUNT + 1;
    CHECK(gen_write_file(PATH_A, &options) == GEN_ARGUMENT, "too many items is rejected");
    options = gen_defaults();
    options.distribution = (GenDistribution)9;
    CHECK(gen_write_file(PATH_A, &options) == GEN_ARGUMENT, "unknown distribution is rejected");
    CHECK(gen_write_file(NULL, &options) == GEN_ARGUMENT, "NULL path is rejected");
    options = gen_defaults();
    options.count = 10;
    CHECK(gen_write_file("build/no_such_dir/x.bin", &options) == GEN_IO, "unwritable path gives GEN_IO");
    CHECK(gen_parse_distribution("desc", &d) == GEN_OK && d == GEN_DESCENDING, "parse \"desc\"");
    CHECK(gen_parse_distribution("xx", &d) == GEN_ARGUMENT, "unknown name is rejected");
}

int main(void) {
    printf("test_generator\n");
    test_each_distribution();
    test_seed();
    test_edges();
    test_errors();
    remove(PATH_A);
    remove(PATH_B);
    printf("  %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
