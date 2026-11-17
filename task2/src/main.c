#include "formatter.h"
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

static int number(const char *text, size_t *value) {
    char *end;
    unsigned long long result;
    const char *p;
    if (!text[0]) return 0;
    for (p = text; *p; ++p) if (*p < '0' || *p > '9') return 0;
    errno = 0;
    result = strtoull(text, &end, 10);
    if (errno || *end || result > SIZE_MAX) return 0;
    *value = (size_t)result;
    return 1;
}

int main(int argc, char **argv) {
    FormatOptions options = format_defaults();
    FILE *input;
    int status;
    if (argc != 2 && argc != 5) {
        fprintf(stderr, "Usage: %s input.txt [width page_lines indent]\n", argv[0]);
        return 1;
    }
    if (argc == 5 && (!number(argv[2], &options.page_width) ||
        !number(argv[3], &options.page_length) || !number(argv[4], &options.indent))) {
        fprintf(stderr, "Parameters must be nonnegative integers.\n");
        return 1;
    }
    input = fopen(argv[1], "rb");
    if (!input) { perror(argv[1]); return 1; }
    status = format_text(input, stdout, &options);
    if (fclose(input) != 0 && status == FORMAT_OK) status = FORMAT_IO;
    if (status != FORMAT_OK) {
        fprintf(stderr, "Formatting failed: %s. Discard partial output.\n", format_error(status));
        return 1;
    }
    return 0;
}
