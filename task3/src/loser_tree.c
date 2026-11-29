#include "loser_tree.h"

/* 第 a 路是否比第 b 路小。
 * 下标 k 是建树时用的虚拟选手（教材里的 MINKEY），比谁都小；
 * 已经取完的顺串当作无穷大，比谁都大。只有两边都是真实的数时才算一次比较。 */
static int leaf_less(const LoserTree *tree, size_t a, size_t b) {
    if (a == tree->k) return 1;
    if (b == tree->k) return 0;
    if (tree->done[a]) return 0;
    if (tree->done[b]) return 1;
    if (tree->comparisons != NULL) ++*tree->comparisons;
    return tree->keys[a] < tree->keys[b];
}

void loser_tree_init(LoserTree *tree, size_t k, const int32_t *keys, const unsigned char *done,
                     size_t *losers, uint64_t *comparisons) {
    tree->k = k;
    tree->keys = keys;
    tree->done = done;
    tree->losers = losers;
    tree->comparisons = comparisons;
}

void loser_tree_adjust(LoserTree *tree, size_t leaf) {
    size_t winner = leaf;
    /* 叶子 leaf 的父结点是 (leaf + k) / 2，再往上每次除以 2，到 1 为止（根）。 */
    size_t node = (leaf + tree->k) / 2;
    while (node > 0) {
        /* 结点里存的败者比当前胜者还小：它赢了，继续往上走；原来的胜者输了，留在这个结点。 */
        if (leaf_less(tree, tree->losers[node], winner)) {
            size_t t = tree->losers[node];
            tree->losers[node] = winner;
            winner = t;
        }
        node /= 2;
    }
    tree->losers[0] = winner;
}

void loser_tree_build(LoserTree *tree) {
    size_t i;
    for (i = 0; i < tree->k; ++i) tree->losers[i] = tree->k;
    for (i = tree->k; i-- > 0;) loser_tree_adjust(tree, i);
}

size_t loser_tree_winner(const LoserTree *tree) {
    return tree->losers[0];
}
