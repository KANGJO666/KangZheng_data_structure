#include "internal_sort.h"

unsigned long long compare_count = 0;

/* 比较都走这两个函数，方便数次数。不要写成 x - y，两个 int 相减会溢出。 */
static int less(int x, int y) {
    compare_count++;
    return x < y;
}

static int less_equal(int x, int y) {
    compare_count++;
    return x <= y;
}

static void swap(int a[], int i, int j) {
    int t = a[i];
    a[i] = a[j];
    a[j] = t;
}

/* ---------- 快速排序 ---------- */

/* 对 a[low..high] 排序（课本写法，第一个数当枢轴）。
 * 一趟划分：枢轴拿出来留个坑，j 从右往左找比枢轴小的填左边的坑，
 * i 从左往右找比枢轴大的填右边的坑，i 和 j 碰头的地方就是枢轴的位置。 */
void quick_sort(int a[], int low, int high) {
    while (low < high) {
        int i = low, j = high;
        int pivot = a[low];
        while (i < j) {
            while (i < j && less_equal(pivot, a[j])) j--;
            a[i] = a[j];
            while (i < j && less_equal(a[i], pivot)) i++;
            a[j] = a[i];
        }
        a[i] = pivot;
        /* 课本是左右两边各递归一次。这里改成：短的一边递归，长的一边回到 while 接着排，
         * 因为数据有序时每次只切掉一个数，递归会有 n 层，几万层就把栈撑爆了。 */
        if (i - low < high - i) {
            quick_sort(a, low, i - 1);
            low = i + 1;
        } else {
            quick_sort(a, i + 1, high);
            high = i - 1;
        }
    }
}

/* ---------- 堆排序 ---------- */

/* 下沉：把一开始在 a[i] 的那个数（存在 top 里，像手里拿着一块石头）往下沉。
 * 只要石头比大的那个孩子小，就把大孩子提上来，石头往下走一层；
 * 直到石头不比孩子小，或者没有孩子了，就把石头放在当前位置。
 * i 的孩子是 2i+1 和 2i+2，n 是堆的大小。 */
static void sift_down(int a[], int i, int n) {
    int top = a[i];
    int child = 2 * i + 1;
    while (child < n) {
        if (child + 1 < n && less(a[child], a[child + 1])) child++;  /* 挑大的孩子 */
        if (!less(top, a[child])) break;
        a[i] = a[child];
        i = child;
        child = 2 * i + 1;
    }
    a[i] = top;
}

void heap_sort(int a[], int n) {
    int i;
    for (i = n / 2 - 1; i >= 0; i--) sift_down(a, i, n);  /* 建大顶堆 */
    for (i = n - 1; i > 0; i--) {
        swap(a, 0, i);  /* 最大的换到最后 */
        sift_down(a, 0, i);
    }
}

/* ---------- 归并排序 ---------- */

/* 对 a[low..high-1] 排序：左右两半各自排好，再合并。 */
static void merge(int a[], int tmp[], int low, int high) {
    int mid, i, j, k;
    if (high - low < 2) return;
    mid = low + (high - low) / 2;
    merge(a, tmp, low, mid);
    merge(a, tmp, mid, high);
    i = low;
    j = mid;
    k = low;
    while (i < mid && j < high) {
        if (less_equal(a[i], a[j])) tmp[k++] = a[i++];  /* 相等先拿左边，所以是稳定的 */
        else tmp[k++] = a[j++];
    }
    while (i < mid) tmp[k++] = a[i++];
    while (j < high) tmp[k++] = a[j++];
    for (k = low; k < high; k++) a[k] = tmp[k];
}

void merge_sort(int a[], int tmp[], int n) {
    merge(a, tmp, 0, n);
}
