#include "loser_tree.h"
#include "min_heap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;
static int checks = 0;
#define CHECK(cond, what)                                   \
    do {                                                    \
        ++checks;                                           \
        if (!(cond)) {                                      \
            printf("  FAIL %s (line %d)\n", what, __LINE__); \
            ++failures;                                     \
        }                                                   \
    } while (0)

static uint64_t rng_state = 99;
static uint32_t next_u32(void) {
    rng_state = rng_state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
    return (uint32_t)(rng_state >> 32);
}

static int compare_int(const void *x, const void *y) {
    int32_t a = *(const int32_t *)x, b = *(const int32_t *)y;
    return (a > b) - (a < b);
}

/* 小顶堆：随机插入 1000 个数，再一个个删堆顶，应该从小到大出来。 */
static void test_min_heap(void) {
    HeapItem storage[1000], item;
    MinHeap heap;
    int32_t previous = INT32_MIN;
    size_t i;
    int ordered = 1;
    min_heap_init(&heap, storage, 1000, NULL);
    CHECK(min_heap_top(&heap) == NULL, "empty heap has no top");
    CHECK(min_heap_pop(&heap, &item) == -1, "pop on empty heap fails");
    for (i = 0; i < 1000; ++i) {
        item.key = (int32_t)(next_u32() % 500) - 250;
        item.source = i;
        CHECK(min_heap_push(&heap, item) == 0, "push succeeds");
    }
    CHECK(min_heap_push(&heap, item) == -1, "push on full heap fails");
    /* replace_top：把堆顶换成一个很大的数，它应该沉到最后才出来。 */
    item.key = INT32_MAX;
    item.source = 5000;
    CHECK(min_heap_replace_top(&heap, item) == 0, "replace_top succeeds");
    for (i = 0; i < 1000; ++i) {
        min_heap_pop(&heap, &item);
        if (item.key < previous) ordered = 0;
        previous = item.key;
    }
    CHECK(ordered, "heap pops in ascending order");
    CHECK(item.key == INT32_MAX && item.source == 5000, "replaced top comes out last");
    CHECK(min_heap_size(&heap) == 0, "heap is empty after popping everything");
}

/* 败者树：造 k 个有序序列（长度随机，可能为 0），用败者树合并，结果应该等于全部数据排序后的样子。 */
static void test_loser_tree_merge(size_t k) {
    enum { MAX_LEN = 40 };
    int32_t runs[20][MAX_LEN];
    size_t lengths[20], positions[20], losers[20];
    int32_t keys[20], merged[20 * MAX_LEN], expected[20 * MAX_LEN];
    unsigned char done[20];
    uint64_t comparisons = 0;
    size_t i, j, total = 0, produced = 0;
    LoserTree tree;
    char what[64];

    for (i = 0; i < k; ++i) {
        lengths[i] = next_u32() % MAX_LEN;
        for (j = 0; j < lengths[i]; ++j) {
            runs[i][j] = (int32_t)(next_u32() % 100) - 50;
            expected[total++] = runs[i][j];
        }
        qsort(runs[i], lengths[i], sizeof runs[i][0], compare_int);
        positions[i] = 0;
        done[i] = lengths[i] == 0;
        keys[i] = done[i] ? 0 : runs[i][0];
    }
    qsort(expected, total, sizeof expected[0], compare_int);

    loser_tree_init(&tree, k, keys, done, losers, &comparisons);
    loser_tree_build(&tree);
    for (;;) {
        size_t w = loser_tree_winner(&tree);
        if (done[w]) break;
        merged[produced++] = keys[w];
        if (++positions[w] < lengths[w]) keys[w] = runs[w][positions[w]];
        else done[w] = 1;
        loser_tree_adjust(&tree, w);
    }
    snprintf(what, sizeof what, "loser tree merges %u runs correctly", (unsigned)k);
    CHECK(produced == total && memcmp(merged, expected, total * sizeof merged[0]) == 0, what);
}

int main(void) {
    size_t k;
    int round;
    printf("test_merge_structures\n");
    test_min_heap();
    /* k 从 1 到 20，包括不是 2 的幂的情况，每个 k 试 20 组随机数据。 */
    for (k = 1; k <= 20; ++k) {
        for (round = 0; round < 20; ++round) test_loser_tree_merge(k);
    }
    printf("  %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
