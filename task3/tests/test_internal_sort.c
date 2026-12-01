#include "internal_sort.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 测三种内排序：结果和 C 自带的 qsort 一样就算对。最后打印比较次数表。 */

static int fails = 0;
static unsigned int seed = 12345;

static unsigned int my_rand(void) {
    seed = seed * 1103515245u + 12345u;
    return seed;
}

static int cmp_int(const void *x, const void *y) {
    int a = *(const int *)x, b = *(const int *)y;
    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}

/* 0 随机，1 升序，2 降序，3 只有 16 种值 */
static void fill(int a[], int n, int type) {
    int i;
    for (i = 0; i < n; i++) {
        if (type == 0) a[i] = (int)my_rand();
        else if (type == 1) a[i] = i - 1000;
        else if (type == 2) a[i] = n - i;
        else a[i] = (int)(my_rand() % 16) * 1000;
    }
}

/* 用第 alg 种排序排 a，和 qsort 比，返回比较次数 */
static unsigned long long test_one(int alg, const int a[], int n) {
    static int x[20000], y[20000], tmp[20000];
    unsigned long long before = compare_count;
    memcpy(x, a, n * sizeof(int));
    memcpy(y, a, n * sizeof(int));
    qsort(y, n, sizeof(int), cmp_int);
    if (alg == 0) quick_sort(x, 0, n - 1);
    else if (alg == 1) heap_sort(x, n);
    else merge_sort(x, tmp, n);
    if (memcmp(x, y, n * sizeof(int)) != 0) {
        printf("  FAIL: alg %d, n %d\n", alg, n);
        fails++;
    }
    return compare_count - before;
}

int main(void) {
    static int a[20000];
    const char *names[] = {"quick", "heap", "merge"};
    int sizes[] = {0, 1, 2, 3, 10, 100, 1001, 5000};
    int big[] = {2147483647, -1, -2147483647 - 1, 0, 2147483647, 1};  /* 两端极值 */
    int alg, type, s;

    printf("test_internal_sort\n");
    for (alg = 0; alg < 3; alg++) {
        for (type = 0; type < 4; type++) {
            for (s = 0; s < 8; s++) {
                fill(a, sizes[s], type);
                test_one(alg, a, sizes[s]);
            }
        }
        test_one(alg, big, 6);
    }

    printf("  comparisons, n = 20000:\n");
    printf("  %-6s %10s %10s %10s %10s\n", "", "random", "asc", "desc", "dup");
    for (alg = 0; alg < 3; alg++) {
        printf("  %-6s", names[alg]);
        for (type = 0; type < 4; type++) {
            fill(a, 20000, type);
            printf(" %10llu", test_one(alg, a, 20000));
        }
        printf("\n");
    }
    printf("  %d failed\n", fails);
    return fails != 0;
}
