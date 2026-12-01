#ifndef EXTERNAL_SORT_H
#define EXTERNAL_SORT_H

#include "block_io.h"

/* 外部排序：
 * 1. 生成顺串：每次读入一内存的数据，排好序，写成一个临时文件（顺串）。
 * 2. 多趟 k 路归并：每趟把每 k 个顺串合成一个，直到只剩一个。
 * 内存 M 怎么用：生成顺串时全部拿来装数据（归并排序要一半当辅助数组）；
 * 归并时分成 k 个输入缓冲区 + 1 个输出缓冲区，每个一块，所以 (k+1)*B <= M。 */

enum { QUICK, HEAP, MERGE };          /* 内排序用哪种 */
enum { SCAN, MIN_HEAP, LOSER_TREE };  /* 归并时怎么挑最小 */

typedef struct {
    long long n;         /* 一共几个数 */
    int run_size;        /* 一个顺串最多几个数 */
    int runs;            /* 初始顺串个数 */
    int k;               /* 实际用了几路 */
    int passes;          /* 归并了几趟 */
    IoCount run_io;      /* 生成顺串阶段的读写块数 */
    IoCount merge_io;    /* 归并阶段的读写块数 */
    unsigned long long sort_compares;   /* 内排序比较次数 */
    unsigned long long merge_compares;  /* 归并比较次数 */
} SortReport;

/* M 内存能放几个数，B 一块几个数，k 几路（填 0 就用最大的 M/B-1）。
 * 临时文件放在输出文件旁边，名字是 输出文件名.p趟_r编号.tmp，用完就删。
 * 成功返回 1，失败返回 0。 */
int external_sort(const char *in, const char *out, int M, int B, int k, int sort_type, int merge_type,
                  SortReport *rep);

#endif
