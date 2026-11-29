#include "internal_sort.h"
#include <string.h>

static const char *const ALGORITHM_NAMES[] = {"quick", "heap", "merge"};
#define ALGORITHM_COUNT (sizeof ALGORITHM_NAMES / sizeof ALGORITHM_NAMES[0])

/* 所有比较都经过这两个函数，方便统一计数。
 * 直接用 < 和 <= 比较，不写成 x - y：两个 int 相减可能溢出，比如 INT32_MAX - (-1)。 */
static int less(int32_t x, int32_t y, uint64_t *comparisons) {
    ++*comparisons;
    return x < y;
}

static int less_equal(int32_t x, int32_t y, uint64_t *comparisons) {
    ++*comparisons;
    return x <= y;
}

static void swap(int32_t *a, size_t i, size_t j) {
    int32_t t = a[i];
    a[i] = a[j];
    a[j] = t;
}

/* ===================== 快速排序 ===================== */

/* 三数取中：比较第一个、中间、最后一个，把三个里大小居中的那个换到 a[low] 当枢轴。
 * 如果总拿第一个数当枢轴，遇到已经有序的数据，每次只能切掉一个数，退化成 O(n²)。 */
static void median_of_three(int32_t *a, size_t low, size_t high, uint64_t *comparisons) {
    size_t mid = low + (high - low) / 2;
    if (less(a[mid], a[low], comparisons)) swap(a, mid, low);
    if (less(a[high], a[low], comparisons)) swap(a, high, low);
    if (less(a[high], a[mid], comparisons)) swap(a, high, mid);
    /* 现在 a[low] <= a[mid] <= a[high]，中间那个就是三数的中值。 */
    swap(a, low, mid);
}

/* 一趟划分（教材写法）：枢轴先拿出来，留出一个“坑”。
 * high 从右往左找比枢轴小的数，填进左边的坑；low 从左往右找比枢轴大的数，填进右边的坑。
 * 两边碰头的位置就是枢轴最终的位置：左边都 <= 它，右边都 >= 它。 */
static size_t partition(int32_t *a, size_t low, size_t high, uint64_t *comparisons) {
    int32_t pivot;
    median_of_three(a, low, high, comparisons);
    pivot = a[low];
    while (low < high) {
        while (low < high && less_equal(pivot, a[high], comparisons)) --high;
        a[low] = a[high];
        while (low < high && less_equal(a[low], pivot, comparisons)) ++low;
        a[high] = a[low];
    }
    a[low] = pivot;
    return low;
}

/* 对 a[low..high] 排序（两端都包含）。
 * 只对较短的一边递归，较长的一边用循环接着处理，这样递归最多 log n 层，
 * 数据再多也不会把栈用完（Windows 默认栈只有 1 MB）。 */
static void quick_sort_range(int32_t *a, size_t low, size_t high, uint64_t *comparisons) {
    while (low < high) {
        size_t p = partition(a, low, high, comparisons);
        if (p - low < high - p) {
            if (p > low) quick_sort_range(a, low, p - 1, comparisons);
            low = p + 1;
        } else {
            if (p < high) quick_sort_range(a, p + 1, high, comparisons);
            high = p - 1;  /* 走到这里时 p 一定大于 low，不会减成负数 */
        }
    }
}

void quick_sort(int32_t *a, size_t n, uint64_t *comparisons) {
    uint64_t unused = 0;
    if (comparisons == NULL) comparisons = &unused;
    if (n > 1) quick_sort_range(a, 0, n - 1, comparisons);
}

/* ===================== 堆排序 ===================== */

/* 下沉：a[start] 可能比孩子小，把它一路往下换，直到比两个孩子都大。
 * 数组当成完全二叉树：下标 i 的左孩子是 2i+1，右孩子是 2i+2。n 是堆里有几个数。 */
static void sift_down(int32_t *a, size_t start, size_t n, uint64_t *comparisons) {
    int32_t top = a[start];
    size_t parent = start;
    size_t child;
    while ((child = 2 * parent + 1) < n) {
        /* 两个孩子里挑大的那个。 */
        if (child + 1 < n && less(a[child], a[child + 1], comparisons)) ++child;
        /* 比大孩子还大（或相等），就停在这里。 */
        if (!less(top, a[child], comparisons)) break;
        a[parent] = a[child];  /* 孩子往上挪，空位往下走 */
        parent = child;
    }
    a[parent] = top;
}

void heap_sort(int32_t *a, size_t n, uint64_t *comparisons) {
    uint64_t unused = 0;
    size_t i;
    if (comparisons == NULL) comparisons = &unused;
    if (n < 2) return;
    /* 第一步，建大顶堆：从最后一个有孩子的结点 n/2-1 开始，倒着往前逐个下沉。 */
    for (i = n / 2; i-- > 0;) sift_down(a, i, n, comparisons);
    /* 第二步，反复把堆顶（当前最大的数）换到末尾，堆缩小 1，再让新堆顶下沉。 */
    for (i = n - 1; i > 0; --i) {
        swap(a, 0, i);
        sift_down(a, 0, i, comparisons);
    }
}

/* ===================== 归并排序 ===================== */

/* 对 a[low, high) 排序（左闭右开）：先把左右两半分别排好，再把两个有序段合成一个。 */
static void merge_sort_range(int32_t *a, int32_t *temp, size_t low, size_t high, uint64_t *comparisons) {
    size_t mid, i, j, k;
    if (high - low < 2) return;
    mid = low + (high - low) / 2;
    merge_sort_range(a, temp, low, mid, comparisons);
    merge_sort_range(a, temp, mid, high, comparisons);
    /* 两路归并：每次从两段的开头挑一个小的放进 temp。
     * 相等时先拿左边的，所以归并排序是稳定的。后面的 k 路归并就是这个的推广。 */
    i = low;
    j = mid;
    k = low;
    while (i < mid && j < high) {
        if (less_equal(a[i], a[j], comparisons)) temp[k++] = a[i++];
        else temp[k++] = a[j++];
    }
    while (i < mid) temp[k++] = a[i++];
    while (j < high) temp[k++] = a[j++];
    memcpy(a + low, temp + low, (high - low) * sizeof a[0]);
}

void merge_sort(int32_t *a, int32_t *temp, size_t n, uint64_t *comparisons) {
    uint64_t unused = 0;
    if (comparisons == NULL) comparisons = &unused;
    merge_sort_range(a, temp, 0, n, comparisons);
}

/* ===================== 统一入口 ===================== */

int internal_sort(SortAlgorithm algorithm, int32_t *a, int32_t *temp, size_t n, uint64_t *comparisons) {
    switch (algorithm) {
    case SORT_QUICK:
        quick_sort(a, n, comparisons);
        return 0;
    case SORT_HEAP:
        heap_sort(a, n, comparisons);
        return 0;
    case SORT_MERGE:
        if (temp == NULL && n > 1) return -1;
        merge_sort(a, temp, n, comparisons);
        return 0;
    }
    return -1;
}

int sort_parse_algorithm(const char *name, SortAlgorithm *out) {
    size_t i;
    if (name == NULL || out == NULL) return -1;
    for (i = 0; i < ALGORITHM_COUNT; ++i) {
        if (strcmp(name, ALGORITHM_NAMES[i]) == 0) {
            *out = (SortAlgorithm)i;
            return 0;
        }
    }
    return -1;
}

const char *sort_algorithm_name(SortAlgorithm algorithm) {
    if ((unsigned)algorithm >= ALGORITHM_COUNT) return "unknown";
    return ALGORITHM_NAMES[algorithm];
}
