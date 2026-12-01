#include "loser_tree.h"
#include "min_heap.h"
#include <stdio.h>
#include <stdlib.h>

/* 测小顶堆和败者树。 */

static int fails = 0;
static unsigned int seed = 99;

static unsigned int my_rand(void) {
    seed = seed * 1103515245u + 12345u;
    return seed >> 8;
}

static int cmp_int(const void *x, const void *y) {
    int a = *(const int *)x, b = *(const int *)y;
    return (a > b) - (a < b);
}

/* 随机放 1000 个数进堆，再一个个取出来，应该从小到大。 */
static void test_heap(void) {
    static HeapNode space[1000];
    MinHeap h;
    int i, prev = -1000000, ok = 1;
    h.data = space;
    h.size = 0;
    for (i = 0; i < 1000; i++) {
        HeapNode x;
        x.key = (int)(my_rand() % 500) - 250;
        x.from = i;
        heap_push(&h, x);
    }
    for (i = 0; i < 1000; i++) {
        HeapNode x = heap_pop(&h);
        if (x.key < prev) ok = 0;
        prev = x.key;
    }
    if (!ok || h.size != 0) {
        printf("  FAIL: heap order\n");
        fails++;
    }
}

/* 造 k 个有序的小数组，用败者树合并，结果应该等于全部数排序后的样子。 */
static void test_loser(int k) {
    int run[20][40], len[20], pos[20];
    int key[20], done[20], ls[20];
    int out[800], all[800];
    int i, j, total = 0, m = 0;

    for (i = 0; i < k; i++) {
        len[i] = my_rand() % 40;
        for (j = 0; j < len[i]; j++) {
            run[i][j] = (int)(my_rand() % 100) - 50;
            all[total++] = run[i][j];
        }
        qsort(run[i], len[i], sizeof(int), cmp_int);
        pos[i] = 0;
        done[i] = len[i] == 0;
        key[i] = done[i] ? 0 : run[i][0];
    }
    qsort(all, total, sizeof(int), cmp_int);

    loser_build(ls, k, key, done);
    while (!done[ls[0]]) {
        int s = ls[0];
        out[m++] = key[s];
        pos[s]++;
        if (pos[s] < len[s]) key[s] = run[s][pos[s]];
        else done[s] = 1;
        loser_adjust(ls, k, key, done, s);
    }
    for (i = 0; i < total && m == total; i++) {
        if (out[i] != all[i]) break;
    }
    if (m != total || i != total) {
        printf("  FAIL: loser tree, k = %d\n", k);
        fails++;
    }
}

int main(void) {
    int k, round;
    printf("test_merge_structures\n");
    test_heap();
    for (k = 1; k <= 20; k++)
        for (round = 0; round < 20; round++) test_loser(k);
    printf("  %d failed\n", fails);
    return fails != 0;
}
