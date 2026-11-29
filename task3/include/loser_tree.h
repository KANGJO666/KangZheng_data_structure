#ifndef LOSER_TREE_H
#define LOSER_TREE_H

#include <stddef.h>
#include <stdint.h>

/* 败者树，k 路归并时挑最小值用（教材写法）。
 * 叶子是 k 个顺串当前的开头 keys[0..k-1]，done[i] 非 0 表示第 i 个顺串已经取完（当作无穷大）。
 * losers[1..k-1] 是内部结点，每个结点记住这场“比赛”的败者（较大的那个）是第几路；
 * losers[0] 记住总冠军，也就是当前最小值来自第几路。
 * 换掉冠军那一路的数之后，只要沿着它到根的路径重新比一遍，约 log2(k) 次比较。 */

typedef struct {
    size_t k;
    const int32_t *keys;
    const unsigned char *done;
    size_t *losers;         /* 调用者提供，至少 k 个 */
    uint64_t *comparisons;  /* 比较次数计数器，可以为 NULL */
} LoserTree;

void loser_tree_init(LoserTree *tree, size_t k, const int32_t *keys, const unsigned char *done,
                     size_t *losers, uint64_t *comparisons);
/* 建树：先把所有结点填成一个“比谁都小”的虚拟选手，再让 k 个叶子依次往上比。 */
void loser_tree_build(LoserTree *tree);
/* 当前冠军是第几路。如果 done[冠军] 非 0，说明所有顺串都取完了。 */
size_t loser_tree_winner(const LoserTree *tree);
/* 第 leaf 路的 keys 或 done 变了之后调用，从这片叶子往上重新比赛。 */
void loser_tree_adjust(LoserTree *tree, size_t leaf);

#endif
