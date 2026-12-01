#ifndef VERIFY_H
#define VERIFY_H

/* 校验：读一遍文件，数一共几个、是不是从小到大、所有数加起来是多少。
 * 排序前后个数和总和都一样，并且结果有序，就说明排对了。 */
typedef struct {
    long long count;
    long long sum;
    int sorted;  /* 1 表示有序 */
} FileInfo;

int file_info(const char *path, FileInfo *info);  /* 打不开返回 0 */

#endif
