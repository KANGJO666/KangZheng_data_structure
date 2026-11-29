#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include <stddef.h>
#include <stdint.h>

/* 小顶堆，k 路归并时用来挑 k 个顺串当前开头里最小的那个。
 * 每个元素记住两件事：数值 key，以及它来自第几个顺串 source。 */

typedef struct {
    int32_t key;
    size_t source;
} HeapItem;

typedef struct {
    HeapItem *items;        /* 数组存完全二叉树，由调用者提供 */
    size_t size;            /* 堆里现在有几个元素 */
    size_t capacity;        /* items 最多能放几个 */
    uint64_t *comparisons;  /* 比较次数计数器，可以为 NULL */
} MinHeap;

void min_heap_init(MinHeap *heap, HeapItem *storage, size_t capacity, uint64_t *comparisons);
size_t min_heap_size(const MinHeap *heap);
/* 插入：放到最后，再上浮。堆满返回 -1。 */
int min_heap_push(MinHeap *heap, HeapItem item);
/* 看一眼堆顶（最小的元素），堆空返回 NULL。 */
const HeapItem *min_heap_top(const MinHeap *heap);
/* 删除堆顶：最后一个元素挪到堆顶，再下沉。out 可以为 NULL。堆空返回 -1。 */
int min_heap_pop(MinHeap *heap, HeapItem *out);
/* 用 item 替换堆顶再下沉，相当于先删堆顶再插入，但只调整一次。堆空返回 -1。 */
int min_heap_replace_top(MinHeap *heap, HeapItem item);

#endif
