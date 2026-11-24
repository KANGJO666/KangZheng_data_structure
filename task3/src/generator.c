#include "generator.h"
#include <stdio.h>
#include <string.h>

#define GEN_BUFFER_COUNT 4096  /* 攒满 4096 个数（16 KB）再写一次文件 */
#define GEN_DUP_KINDS 16       /* GEN_DUPLICATES 最多使用的不同取值个数 */

static const char *const DISTRIBUTION_NAMES[] = {"random", "asc", "desc", "dup"};
#define DISTRIBUTION_COUNT (sizeof DISTRIBUTION_NAMES / sizeof DISTRIBUTION_NAMES[0])

GenOptions gen_defaults(void) {
    GenOptions options;
    options.count = 1000000;
    options.distribution = GEN_RANDOM;
    options.seed = 1;
    options.min_value = INT32_MIN;
    options.max_value = INT32_MAX;
    return options;
}

/* splitmix64 伪随机数生成器，每次返回一个 64 位随机数，state 记录当前进度。
 * 不用标准库的 rand()：Windows 上 RAND_MAX 只有 32767，生成不了大范围的数；
 * 而且各系统的 rand() 实现不同，同一个种子在两台电脑上会得到不同的数据。 */
static uint64_t next_random(uint64_t *state) {
    uint64_t z = (*state += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

/* 第 index 个数相对 min_value 的偏移，范围 [0, span - 1]。
 * span 是取值范围内整数的个数，最大 2^32，所以全部用 uint64_t 计算，不会溢出：
 * index < 2^32 且 span - 1 < 2^32，乘积小于 2^64。 */
static uint64_t offset_at(const GenOptions *options, uint64_t span, uint64_t index, uint64_t *state) {
    uint64_t kinds;
    switch (options->distribution) {
    case GEN_RANDOM:
        /* 取余会让小的值概率稍大一点，但 span 不超过 2^32，偏差不到 2^-32，可以忽略。 */
        return next_random(state) % span;
    case GEN_ASCENDING:
    case GEN_DESCENDING:
        /* 把 [0, count - 1] 按比例映射到 [0, span - 1]，第一个数是 0，最后一个数是 span - 1。 */
        if (options->count == 1) return 0;
        return index * (span - 1) / (options->count - 1);
    case GEN_DUPLICATES:
        /* 在取值范围内均匀挑 kinds 个值，每次随机用其中一个。 */
        kinds = span < GEN_DUP_KINDS ? span : GEN_DUP_KINDS;
        if (kinds == 1) return 0;
        return next_random(state) % kinds * (span - 1) / (kinds - 1);
    }
    return 0;
}

static int32_t value_at(const GenOptions *options, uint64_t span, uint64_t index, uint64_t *state) {
    int64_t offset = (int64_t)offset_at(options, span, index, state);
    /* 降序从上界往下减，其余从下界往上加。用 int64_t 计算，结果一定落在 [min, max] 内。 */
    if (options->distribution == GEN_DESCENDING) return (int32_t)((int64_t)options->max_value - offset);
    return (int32_t)((int64_t)options->min_value + offset);
}

static int write_buffer(FILE *file, const int32_t *buffer, size_t used) {
    return fwrite(buffer, sizeof buffer[0], used, file) == used ? GEN_OK : GEN_IO;
}

int gen_write_file(const char *path, const GenOptions *options) {
    int32_t buffer[GEN_BUFFER_COUNT];
    size_t used = 0;
    uint64_t span, index, state;
    FILE *file;
    int status = GEN_OK;

    if (path == NULL || options == NULL) return GEN_ARGUMENT;
    if (options->min_value > options->max_value) return GEN_ARGUMENT;
    if (options->count > GEN_MAX_COUNT) return GEN_ARGUMENT;
    if ((unsigned)options->distribution >= DISTRIBUTION_COUNT) return GEN_ARGUMENT;

    /* 必须用 "wb"：Windows 的文本模式会把字节 0x0A 改写成 0x0D 0x0A，二进制数据就坏了。 */
    file = fopen(path, "wb");
    if (file == NULL) return GEN_IO;

    span = (uint64_t)((int64_t)options->max_value - (int64_t)options->min_value) + 1;
    state = options->seed;
    for (index = 0; index < options->count; ++index) {
        buffer[used++] = value_at(options, span, index, &state);
        if (used == GEN_BUFFER_COUNT) {
            status = write_buffer(file, buffer, used);
            if (status != GEN_OK) break;
            used = 0;
        }
    }
    if (status == GEN_OK && used > 0) status = write_buffer(file, buffer, used);
    if (fclose(file) != 0) status = GEN_IO;
    if (status != GEN_OK) remove(path);
    return status;
}

int gen_parse_distribution(const char *name, GenDistribution *out) {
    size_t i;
    if (name == NULL || out == NULL) return GEN_ARGUMENT;
    for (i = 0; i < DISTRIBUTION_COUNT; ++i) {
        if (strcmp(name, DISTRIBUTION_NAMES[i]) == 0) {
            *out = (GenDistribution)i;
            return GEN_OK;
        }
    }
    return GEN_ARGUMENT;
}

const char *gen_distribution_name(GenDistribution distribution) {
    if ((unsigned)distribution >= DISTRIBUTION_COUNT) return "unknown";
    return DISTRIBUTION_NAMES[distribution];
}

const char *gen_error(int status) {
    switch (status) {
    case GEN_OK: return "success";
    case GEN_ARGUMENT: return "invalid argument";
    case GEN_IO: return "file I/O error";
    default: return "unknown error";
    }
}
