#include "verify.h"
#include "block_io.h"

int file_info(const char *path, FileInfo *info) {
    int buf[4096];
    int n, i, prev = 0;
    FILE *fp = fopen(path, "rb");
    info->count = 0;
    info->sum = 0;
    info->sorted = 1;
    if (fp == NULL) return 0;
    while ((n = read_block(fp, buf, 4096, NULL)) > 0) {
        for (i = 0; i < n; i++) {
            if (info->count > 0 && buf[i] < prev) info->sorted = 0;
            info->sum += buf[i];
            prev = buf[i];
            info->count++;
        }
    }
    fclose(fp);
    return 1;
}
