#include "min_heap.h"
#include "internal_sort.h"

/* key 小的在前；key 一样就比 from，这样结果每次都一样。 */
static int node_less(HeapNode a, HeapNode b) {
    compare_count++;
    if (a.key != b.key) return a.key < b.key;
    return a.from < b.from;
}

static void sift_up(MinHeap *h, int i) {
    HeapNode x = h->data[i];
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!node_less(x, h->data[parent])) break;
        h->data[i] = h->data[parent];
        i = parent;
    }
    h->data[i] = x;
}

static void sift_down(MinHeap *h, int i) {
    HeapNode x = h->data[i];
    int child = 2 * i + 1;
    while (child < h->size) {
        if (child + 1 < h->size && node_less(h->data[child + 1], h->data[child])) child++;
        if (!node_less(h->data[child], x)) break;
        h->data[i] = h->data[child];
        i = child;
        child = 2 * i + 1;
    }
    h->data[i] = x;
}

void heap_push(MinHeap *h, HeapNode x) {
    h->data[h->size] = x;
    sift_up(h, h->size);
    h->size++;
}

HeapNode heap_pop(MinHeap *h) {
    HeapNode top = h->data[0];
    h->size--;
    if (h->size > 0) {
        h->data[0] = h->data[h->size];
        sift_down(h, 0);
    }
    return top;
}

void heap_replace_top(MinHeap *h, HeapNode x) {
    h->data[0] = x;
    sift_down(h, 0);
}
