#include "block_io.h"

int read_block(FILE *fp, int *dst, int max, IoCount *io) {
    int got = (int)fread(dst, sizeof(int), max, fp);
    if (got > 0 && io != NULL) io->reads++;  /* 什么都没读到就不算一次 */
    return got;
}

void write_block(FILE *fp, const int *src, int n, IoCount *io) {
    if (n == 0) return;
    fwrite(src, sizeof(int), n, fp);
    if (io != NULL) io->writes++;
}

int reader_open(Reader *r, const char *path, int *buf, int block, IoCount *io) {
    r->fp = fopen(path, "rb");  /* 二进制文件一定要用 "rb" */
    r->buf = buf;
    r->block = block;
    r->len = 0;
    r->pos = 0;
    r->io = io;
    return r->fp != NULL;
}

int reader_next(Reader *r, int *x) {
    if (r->pos == r->len) {  /* 缓冲区取完了，读下一块 */
        r->len = read_block(r->fp, r->buf, r->block, r->io);
        r->pos = 0;
        if (r->len == 0) return 0;
    }
    *x = r->buf[r->pos];
    r->pos++;
    return 1;
}

void reader_close(Reader *r) {
    if (r->fp != NULL) fclose(r->fp);
    r->fp = NULL;
}

int writer_open(Writer *w, const char *path, int *buf, int block, IoCount *io) {
    w->fp = fopen(path, "wb");
    w->buf = buf;
    w->block = block;
    w->len = 0;
    w->io = io;
    return w->fp != NULL;
}

void writer_put(Writer *w, int x) {
    w->buf[w->len] = x;
    w->len++;
    if (w->len == w->block) {  /* 满了就写 */
        write_block(w->fp, w->buf, w->len, w->io);
        w->len = 0;
    }
}

void writer_close(Writer *w) {
    write_block(w->fp, w->buf, w->len, w->io);
    w->len = 0;
    fclose(w->fp);
    w->fp = NULL;
}
