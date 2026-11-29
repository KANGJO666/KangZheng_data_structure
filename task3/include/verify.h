#ifndef VERIFY_H
#define VERIFY_H

#include <stdint.h>

/* 校验：读一遍数据文件，看它是不是从小到大有序，并算出一个“指纹”。
 * 指纹和数的顺序无关：同样一批数，不管怎么排，指纹都一样。
 * 排序前后的个数和指纹都相同，就说明数没有丢、没有多、也没有被改。 */

typedef struct {
    uint64_t count;       /* 一共几个数 */
    uint64_t sum;         /* 所有数的和（超出 64 位就自然绕回） */
    uint64_t mix;         /* 每个数先打乱成一个“哈希值”再相加，比单看和更难碰巧相等 */
    int sorted;           /* 1 表示从小到大有序 */
    uint64_t first_bad;   /* 不有序时，第一个比前一个数小的位置 */
} FileSummary;

enum { VERIFY_OK, VERIFY_IO, VERIFY_FORMAT };

int verify_summarize(const char *path, FileSummary *summary);
/* 两个文件的个数和指纹是否都相同。 */
int verify_same_content(const FileSummary *a, const FileSummary *b);

#endif
