#ifndef LOSER_TREE_H
#define LOSER_TREE_H

/* 败者树（课本写法），k 路归并挑最小的数。
 * key[i] 是第 i 路当前的数，done[i] 为 1 表示第 i 路取完了（当成无穷大）。
 * ls[1..k-1] 存每场比赛的输家是第几路，ls[0] 存冠军，就是最小的那一路。 */

void loser_build(int ls[], int k, const int key[], const int done[]);
/* 第 s 路换了新数以后，从它往上重新比一遍。 */
void loser_adjust(int ls[], int k, const int key[], const int done[], int s);

#endif
