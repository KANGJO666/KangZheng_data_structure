#include "verify.h"
#include "block_io.h"
#include <stdio.h>

#define VERIFY_BUFFER 4096

/* 把一个数打乱成 64 位的哈希值，不同的数几乎不会得到相同结果。 */
static uint64_t scramble(int32_t value) {
    uint64_t z = (uint64_t)(uint32_t)value + UINT64_C(0x9E3779B97F4A7C15);
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

int verify_summarize(const char *path, FileSummary *summary) {
    int32_t buffer[VERIFY_BUFFER];
    int32_t previous = 0;
    size_t got, i;
    int status = VERIFY_OK;
    FILE *file = fopen(path, "rb");

    summary->count = 0;
    summary->sum = 0;
    summary->mix = 0;
    summary->sorted = 1;
    summary->first_bad = 0;
    if (file == NULL) return VERIFY_IO;
    for (;;) {
        int r = io_read_block(file, buffer, VERIFY_BUFFER, &got, NULL);
        if (r != IO_OK) {
            status = r == IO_FORMAT ? VERIFY_FORMAT : VERIFY_IO;
            break;
        }
        if (got == 0) break;
        for (i = 0; i < got; ++i) {
            if (summary->count > 0 && buffer[i] < previous && summary->sorted) {
                summary->sorted = 0;
                summary->first_bad = summary->count;
            }
            summary->sum += (uint64_t)(int64_t)buffer[i];
            summary->mix += scramble(buffer[i]);
            previous = buffer[i];
            ++summary->count;
        }
    }
    fclose(file);
    return status;
}

int verify_same_content(const FileSummary *a, const FileSummary *b) {
    return a->count == b->count && a->sum == b->sum && a->mix == b->mix;
}
