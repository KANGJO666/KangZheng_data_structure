#include "min_heap.h"

/* a 是否应该排在 b 前面：key 小的在前；key 相同时 source 小的在前，让结果每次都一样。 */
static int item_less(const MinHeap *heap, HeapItem a, HeapItem b) {
    if (heap->comparisons != NULL) ++*heap->comparisons;
    if (a.key != b.key) return a.key < b.key;
    return a.source < b.source;
}

/* 上浮：新元素比父结点小，就和父结点交换，一直往上。父结点下标是 (i-1)/2。 */
static void sift_up(MinHeap *heap, size_t i) {
    HeapItem item = heap->items[i];
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        if (!item_less(heap, item, heap->items[parent])) break;
        heap->items[i] = heap->items[parent];
        i = parent;
    }
    heap->items[i] = item;
}

/* 下沉：和两个孩子里小的那个比，比它大就往下换。 */
static void sift_down(MinHeap *heap, size_t i) {
    HeapItem item = heap->items[i];
    size_t child;
    while ((child = 2 * i + 1) < heap->size) {
        if (child + 1 < heap->size && item_less(heap, heap->items[child + 1], heap->items[child])) ++child;
        if (!item_less(heap, heap->items[child], item)) break;
        heap->items[i] = heap->items[child];
        i = child;
    }
    heap->items[i] = item;
}

void min_heap_init(MinHeap *heap, HeapItem *storage, size_t capacity, uint64_t *comparisons) {
    heap->items = storage;
    heap->size = 0;
    heap->capacity = capacity;
    heap->comparisons = comparisons;
}

size_t min_heap_size(const MinHeap *heap) {
    return heap->size;
}

int min_heap_push(MinHeap *heap, HeapItem item) {
    if (heap->size == heap->capacity) return -1;
    heap->items[heap->size] = item;
    sift_up(heap, heap->size);
    ++heap->size;
    return 0;
}

const HeapItem *min_heap_top(const MinHeap *heap) {
    return heap->size > 0 ? &heap->items[0] : NULL;
}

int min_heap_pop(MinHeap *heap, HeapItem *out) {
    if (heap->size == 0) return -1;
    if (out != NULL) *out = heap->items[0];
    --heap->size;
    if (heap->size > 0) {
        heap->items[0] = heap->items[heap->size];
        sift_down(heap, 0);
    }
    return 0;
}

int min_heap_replace_top(MinHeap *heap, HeapItem item) {
    if (heap->size == 0) return -1;
    heap->items[0] = item;
    sift_down(heap, 0);
    return 0;
}
