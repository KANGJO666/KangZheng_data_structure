#ifndef INTERNAL_SORT_H
#define INTERNAL_SORT_H

#include <stddef.h>
#include <stdint.h>

/* 内存内排序：快速排序、堆排序、归并排序，都按从小到大排。
 * comparisons 用来统计“比较了几次”，每比较一次两个数就加 1；传 NULL 表示不统计。 */

typedef enum {
    SORT_QUICK,  /* 快速排序：三数取中选枢轴，平均 O(n log n)，不稳定 */
    SORT_HEAP,   /* 堆排序：O(n log n)，不需要额外数组，不稳定 */
    SORT_MERGE   /* 归并排序：O(n log n)，需要一个同样大的辅助数组，稳定 */
} SortAlgorithm;

void quick_sort(int32_t *a, size_t n, uint64_t *comparisons);
void heap_sort(int32_t *a, size_t n, uint64_t *comparisons);
/* temp 是辅助数组，至少能放 n 个数。 */
void merge_sort(int32_t *a, int32_t *temp, size_t n, uint64_t *comparisons);

/* 按 algorithm 选一种排序。只有归并排序会用到 temp，其余可以传 NULL。
 * 成功返回 0；algorithm 不认识，或归并排序没给 temp，返回 -1。 */
int internal_sort(SortAlgorithm algorithm, int32_t *a, int32_t *temp, size_t n, uint64_t *comparisons);

/* 名字和枚举互相转换："quick" "heap" "merge"。不认识的名字返回 -1。 */
int sort_parse_algorithm(const char *name, SortAlgorithm *out);
const char *sort_algorithm_name(SortAlgorithm algorithm);

#endif
