#ifndef BLOCK_IO_H
#define BLOCK_IO_H

#include <stdio.h>

/* 模拟外存：文件只能一块一块地读写，一块是 block 个整数。
 * 每读一块 reads 加 1，每写一块 writes 加 1。 */
typedef struct {
    unsigned long long reads;
    unsigned long long writes;
} IoCount;

/* 读一块，最多 max 个数，返回实际读到几个（读到文件末尾返回 0）。 */
int read_block(FILE *fp, int *dst, int max, IoCount *io);
/* 写一块，n 个数。 */
void write_block(FILE *fp, const int *src, int n, IoCount *io);

/* 输入缓冲区：一个一个取数，缓冲区空了再去读下一块。 */
typedef struct {
    FILE *fp;
    int *buf;
    int block;  /* 一块几个数 */
    int len;    /* 缓冲区里现在有几个数 */
    int pos;    /* 下一个要取的位置 */
    IoCount *io;
} Reader;

int reader_open(Reader *r, const char *path, int *buf, int block, IoCount *io);
int reader_next(Reader *r, int *x);  /* 取到返回 1，文件读完返回 0 */
void reader_close(Reader *r);

/* 输出缓冲区：一个一个放，攒满一块再写。 */
typedef struct {
    FILE *fp;
    int *buf;
    int block;
    int len;
    IoCount *io;
} Writer;

int writer_open(Writer *w, const char *path, int *buf, int block, IoCount *io);
void writer_put(Writer *w, int x);
void writer_close(Writer *w);  /* 把最后不满一块的也写出去 */

#endif
