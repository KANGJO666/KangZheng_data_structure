#ifndef BLOCK_IO_H
#define BLOCK_IO_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* 模拟外存：文件只能一块一块地读写，一块 = block_items 个 int32_t。
 * 每真正读到或写出一块，对应的计数加 1，这就是报告里的“块 I/O 次数”。 */

typedef struct {
    uint64_t reads;   /* 读了几块 */
    uint64_t writes;  /* 写了几块 */
} IoStats;

enum { IO_OK, IO_ERROR, IO_FORMAT };

/* 读一块：最多读 max_items 个数到 dst，实际个数放进 *got（读到文件末尾时为 0）。
 * 文件字节数不是 4 的倍数时返回 IO_FORMAT。stats 可以为 NULL（不计数）。 */
int io_read_block(FILE *file, int32_t *dst, size_t max_items, size_t *got, IoStats *stats);

/* 写一块：把 src 里的 items 个数一次写出。items 为 0 时什么都不做。 */
int io_write_block(FILE *file, const int32_t *src, size_t items, IoStats *stats);

/* 输入缓冲区：从文件里一个一个取数，缓冲区空了才去读下一块。
 * buffer 由调用者提供（从内存预算 M 里划出来），大小至少 block_items。 */
typedef struct {
    FILE *file;
    int32_t *buffer;
    size_t block_items;  /* 一块几个数 */
    size_t length;       /* 缓冲区里现在有几个数 */
    size_t position;     /* 下一个要取的数的下标 */
    int at_end;          /* 是否已经读到文件末尾 */
    IoStats *stats;
} BlockReader;

int block_reader_open(BlockReader *reader, const char *path, int32_t *buffer, size_t block_items, IoStats *stats);
/* 取下一个数放进 *value。返回 1 表示取到，0 表示文件已经读完，-1 表示出错。 */
int block_reader_next(BlockReader *reader, int32_t *value);
void block_reader_close(BlockReader *reader);

/* 输出缓冲区：一个一个放数，攒满一块才写一次文件。 */
typedef struct {
    FILE *file;
    int32_t *buffer;
    size_t block_items;
    size_t length;
    IoStats *stats;
} BlockWriter;

int block_writer_open(BlockWriter *writer, const char *path, int32_t *buffer, size_t block_items, IoStats *stats);
int block_writer_put(BlockWriter *writer, int32_t value);
/* 把缓冲区里剩下不满一块的数写出去，再关闭文件。 */
int block_writer_close(BlockWriter *writer);

#endif
