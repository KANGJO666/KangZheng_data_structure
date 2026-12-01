#ifndef MIN_HEAP_H
#define MIN_HEAP_H

/* 小顶堆，k 路归并时挑最小的数。每个结点记住数值 key 和它来自第几路 from。 */
typedef struct {
    int key;
    int from;
} HeapNode;

typedef struct {
    HeapNode *data;  /* 数组存完全二叉树 */
    int size;
} MinHeap;

void heap_push(MinHeap *h, HeapNode x);       /* 放到最后，再上浮 */
HeapNode heap_pop(MinHeap *h);                /* 取走堆顶，最后一个挪上来再下沉 */
void heap_replace_top(MinHeap *h, HeapNode x); /* 换掉堆顶再下沉 */

#endif
