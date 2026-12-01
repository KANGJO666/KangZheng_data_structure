#include "loser_tree.h"
#include "internal_sort.h"

/* 第 a 路是否比第 b 路小。下标 k 是建树时用的“最小值”选手（课本里的 MINKEY），
 * 取完的那一路当成无穷大。只有两个真的数比较时才计数。 */
static int leaf_less(int a, int b, int k, const int key[], const int done[]) {
    if (a == k) return 1;
    if (b == k) return 0;
    if (done[a]) return 0;
    if (done[b]) return 1;
    compare_count++;
    return key[a] < key[b];
}

void loser_adjust(int ls[], int k, const int key[], const int done[], int s) {
    int winner = s;
    int t = (s + k) / 2;  /* s 的父结点 */
    while (t > 0) {
        if (leaf_less(ls[t], winner, k, key, done)) {  /* 结点里的比我小：它赢了往上走，我留下 */
            int tmp = ls[t];
            ls[t] = winner;
            winner = tmp;
        }
        t = t / 2;
    }
    ls[0] = winner;
}

void loser_build(int ls[], int k, const int key[], const int done[]) {
    int i;
    for (i = 0; i < k; i++) ls[i] = k;  /* 先全部填成“最小值”选手 */
    for (i = k - 1; i >= 0; i--) loser_adjust(ls, k, key, done, i);
}
