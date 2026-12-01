#ifndef INTERNAL_SORT_H
#define INTERNAL_SORT_H

/* 三种内排序，都从小到大排。 */

/* 比较次数计数器：每比较两个数就加 1，外部排序和堆、败者树也用它。 */
extern unsigned long long compare_count;

void quick_sort(int a[], int low, int high);  /* 排 a[low..high]，两端都包含 */
void heap_sort(int a[], int n);
void merge_sort(int a[], int tmp[], int n);  /* tmp 是辅助数组，至少 n 个 */

#endif
