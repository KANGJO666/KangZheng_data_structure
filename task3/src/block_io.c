#include "block_io.h"

int io_read_block(FILE *file, int32_t *dst, size_t max_items, size_t *got, IoStats *stats) {
    /* 按字节读，这样能发现文件末尾多出来的、凑不成一个整数的零碎字节。 */
    size_t bytes = fread(dst, 1, max_items * sizeof dst[0], file);
    *got = bytes / sizeof dst[0];
    if (bytes % sizeof dst[0] != 0) return IO_FORMAT;
    if (bytes < max_items * sizeof dst[0] && ferror(file)) return IO_ERROR;
    /* 读到 0 个数说明文件已经结束，没有真正读到数据，不算一次 I/O。 */
    if (bytes > 0 && stats != NULL) ++stats->reads;
    return IO_OK;
}

int io_write_block(FILE *file, const int32_t *src, size_t items, IoStats *stats) {
    if (items == 0) return IO_OK;
    if (fwrite(src, sizeof src[0], items, file) != items) return IO_ERROR;
    if (stats != NULL) ++stats->writes;
    return IO_OK;
}

int block_reader_open(BlockReader *reader, const char *path, int32_t *buffer, size_t block_items, IoStats *stats) {
    reader->file = fopen(path, "rb");
    reader->buffer = buffer;
    reader->block_items = block_items;
    reader->length = 0;
    reader->position = 0;
    reader->at_end = 0;
    reader->stats = stats;
    return reader->file != NULL ? IO_OK : IO_ERROR;
}

int block_reader_next(BlockReader *reader, int32_t *value) {
    if (reader->position == reader->length) {
        /* 缓冲区里的数取完了，去读下一块。 */
        if (reader->at_end) return 0;
        if (io_read_block(reader->file, reader->buffer, reader->block_items, &reader->length, reader->stats) != IO_OK) {
            return -1;
        }
        reader->position = 0;
        /* 读到的不满一块，说明后面没有了，下次就不用再读。 */
        if (reader->length < reader->block_items) reader->at_end = 1;
        if (reader->length == 0) return 0;
    }
    *value = reader->buffer[reader->position++];
    return 1;
}

void block_reader_close(BlockReader *reader) {
    if (reader->file != NULL) fclose(reader->file);
    reader->file = NULL;
}

int block_writer_open(BlockWriter *writer, const char *path, int32_t *buffer, size_t block_items, IoStats *stats) {
    writer->file = fopen(path, "wb");
    writer->buffer = buffer;
    writer->block_items = block_items;
    writer->length = 0;
    writer->stats = stats;
    return writer->file != NULL ? IO_OK : IO_ERROR;
}

int block_writer_put(BlockWriter *writer, int32_t value) {
    writer->buffer[writer->length++] = value;
    if (writer->length == writer->block_items) {
        writer->length = 0;
        return io_write_block(writer->file, writer->buffer, writer->block_items, writer->stats);
    }
    return IO_OK;
}

int block_writer_close(BlockWriter *writer) {
    int status = IO_OK;
    if (writer->file == NULL) return IO_ERROR;
    status = io_write_block(writer->file, writer->buffer, writer->length, writer->stats);
    writer->length = 0;
    if (fclose(writer->file) != 0) status = IO_ERROR;
    writer->file = NULL;
    return status;
}
