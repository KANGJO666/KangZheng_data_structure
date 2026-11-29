#include "internal_sort.h"
#include <inttypes.h>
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

static const char *const DIST_NAMES[] = {"random", "asc", "desc", "dup"};

static uint64_t rng_state = 12345;
static uint32_t next_u32(void) {
    rng_state = rng_state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
    return (uint32_t)(rng_state >> 32);
}

/* 按四种分布填数组，和生成器的意思一样：随机、升序、降序、只有 16 种值。 */
static void fill(int32_t *a, size_t n, int dist) {
    size_t i;
    for (i = 0; i < n; ++i) {
        switch (dist) {
        case 0: a[i] = (int32_t)next_u32(); break;
        case 1: a[i] = (int32_t)i - 1000; break;
        case 2: a[i] = (int32_t)(n - i); break;
        default: a[i] = (int32_t)(next_u32() % 16) * 1000; break;
        }
    }
}

/* qsort 用的比较函数：用比较而不是相减，避免溢出。 */
static int compare_int(const void *x, const void *y) {
    int32_t a = *(const int32_t *)x, b = *(const int32_t *)y;
    return (a > b) - (a < b);
}

/* 用 algorithm 排一遍，再和 C 自带的 qsort 的结果逐个比较。 */
static uint64_t sort_and_check(SortAlgorithm algorithm, const int32_t *input, size_t n) {
    int32_t *a = malloc((n + 1) * sizeof *a);
    int32_t *expected = malloc((n + 1) * sizeof *a);
    int32_t *temp = malloc((n + 1) * sizeof *a);
    uint64_t comparisons = 0;
    char what[96];
    memcpy(a, input, n * sizeof *a);
    memcpy(expected, input, n * sizeof *a);
    qsort(expected, n, sizeof *expected, compare_int);
    CHECK(internal_sort(algorithm, a, temp, n, &comparisons) == 0, "internal_sort returns 0");
    snprintf(what, sizeof what, "%s sorts %" PRIu64 " items like qsort", sort_algorithm_name(algorithm), (uint64_t)n);
    CHECK(memcmp(a, expected, n * sizeof *a) == 0, what);
    free(a);
    free(expected);
    free(temp);
    return comparisons;
}

static void test_correctness(void) {
    const size_t sizes[] = {0, 1, 2, 3, 5, 10, 100, 1001, 5000};
    const int32_t extremes[] = {INT32_MAX, -1, INT32_MIN, 0, INT32_MAX, INT32_MIN, 1, -1};
    int32_t data[5000];
    SortAlgorithm alg;
    size_t s;
    int dist;
    for (alg = SORT_QUICK; alg <= SORT_MERGE; alg = (SortAlgorithm)(alg + 1)) {
        for (dist = 0; dist < 4; ++dist) {
            for (s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
                fill(data, sizes[s], dist);
                sort_and_check(alg, data, sizes[s]);
            }
        }
        /* 两端极值：比较时如果写成 a - b 就会溢出排错。 */
        sort_and_check(alg, extremes, sizeof extremes / sizeof extremes[0]);
    }
}

static void test_merge_extra(void) {
    /* 再用手写的直接插入排序对照一次归并排序（只有 10 种值，重复很多），
     * 并检查两种错误参数会被拒绝。 */
    int32_t a[200], b[200], temp[200];
    size_t i, j;
    uint64_t c = 0;
    int same = 1;
    for (i = 0; i < 200; ++i) a[i] = (int32_t)(next_u32() % 10);
    memcpy(b, a, sizeof a);
    merge_sort(a, temp, 200, &c);
    for (i = 1; i < 200; ++i) {
        int32_t v = b[i];
        for (j = i; j > 0 && b[j - 1] > v; --j) b[j] = b[j - 1];
        b[j] = v;
    }
    for (i = 0; i < 200; ++i) same &= a[i] == b[i];
    CHECK(same, "merge sort matches insertion sort");
    CHECK(internal_sort(SORT_MERGE, a, NULL, 200, NULL) == -1, "merge sort without temp is rejected");
    CHECK(internal_sort((SortAlgorithm)7, a, temp, 200, NULL) == -1, "unknown algorithm is rejected");
}

/* 打印比较次数表：每种算法、每种分布排 20000 个数各比较了几次。
 * 这就是报告里“实测比较次数”和理论复杂度对照的数据。 */
static void print_comparison_table(void) {
    enum { N = 20000 };
    static int32_t data[N];
    SortAlgorithm alg;
    int dist;
    printf("  comparisons for n = %d (n*log2(n) is about 285754)\n", N);
    printf("  %-6s %12s %12s %12s %12s\n", "", DIST_NAMES[0], DIST_NAMES[1], DIST_NAMES[2], DIST_NAMES[3]);
    for (alg = SORT_QUICK; alg <= SORT_MERGE; alg = (SortAlgorithm)(alg + 1)) {
        printf("  %-6s", sort_algorithm_name(alg));
        for (dist = 0; dist < 4; ++dist) {
            fill(data, N, dist);
            printf(" %12" PRIu64, sort_and_check(alg, data, N));
        }
        printf("\n");
    }
}

int main(void) {
    SortAlgorithm alg;
    printf("test_internal_sort\n");
    test_correctness();
    test_merge_extra();
    CHECK(sort_parse_algorithm("heap", &alg) == 0 && alg == SORT_HEAP, "parse \"heap\"");
    CHECK(sort_parse_algorithm("bubble", &alg) == -1, "unknown name is rejected");
    print_comparison_table();
    printf("  %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
