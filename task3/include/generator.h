#ifndef GENERATOR_H
#define GENERATOR_H

#include <stdint.h>

/* 数据文件格式：一个接一个存放的 int32_t，没有文件头，按本机字节序存放
 * （Windows 和 macOS 都是小端）。元素个数 = 文件字节数 / 4。 */

typedef enum {
    GEN_RANDOM,      /* 在 [min_value, max_value] 内均匀随机 */
    GEN_ASCENDING,   /* 从 min_value 均匀递增到 max_value（非递减） */
    GEN_DESCENDING,  /* 从 max_value 均匀递减到 min_value（非递增） */
    GEN_DUPLICATES   /* 只取至多 16 个不同的值，制造大量重复 */
} GenDistribution;

typedef struct {
    uint64_t count;                /* 生成多少个整数，可以为 0 */
    GenDistribution distribution;  /* 数据分布 */
    uint64_t seed;                 /* 随机种子：参数完全相同，生成的文件也完全相同 */
    int32_t min_value;             /* 取值下界（包含） */
    int32_t max_value;             /* 取值上界（包含），不能小于 min_value */
} GenOptions;

enum { GEN_OK, GEN_ARGUMENT, GEN_IO };

/* 默认：100 万个、均匀随机、种子 1、取值覆盖整个 int32 范围（含负数和两端极值）。 */
GenOptions gen_defaults(void);

/* 按 options 生成数据写入 path，文件已存在则覆盖。
 * 失败时删除写了一半的文件，返回 GEN_ARGUMENT 或 GEN_IO。 */
int gen_write_file(const char *path, const GenOptions *options);

#endif
