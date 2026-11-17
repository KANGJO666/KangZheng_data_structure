#include "formatter.h"
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    FILE *output;
    FormatOptions options;
    size_t column;
    size_t lines;
    int line_open;
    int has_words;
} Writer;

FormatOptions format_defaults(void) {
    FormatOptions options = {4, 30, 80};
    return options;
}

static int put_byte(Writer *w, int ch) {
    return fputc(ch, w->output) == EOF ? FORMAT_IO : FORMAT_OK;
}

static int start_line(Writer *w, size_t indent) {
    size_t i;
    /* 到下一行真正有内容时才换页，避免文件末尾多出空白页。 */
    if (w->lines == w->options.page_length) {
        if (put_byte(w, '\f') || put_byte(w, '\n')) return FORMAT_IO;
        w->lines = 0;
    }
    for (i = 0; i < indent; ++i) {
        if (put_byte(w, ' ')) return FORMAT_IO;
    }
    w->column = indent;
    w->line_open = 1;
    return FORMAT_OK;
}

static int end_line(Writer *w) {
    if (!w->line_open) return FORMAT_OK;
    if (put_byte(w, '\n')) return FORMAT_IO;
    ++w->lines;
    w->column = 0;
    w->line_open = 0;
    return FORMAT_OK;
}

static int write_word(Writer *w, const char *word, size_t length, int new_paragraph) {
    int first = !w->has_words || new_paragraph;
    size_t indent = first ? w->options.indent : 0;
    if (length > w->options.page_width - indent) return FORMAT_WORD_TOO_LONG;
    if (new_paragraph && w->has_words) {
        if (end_line(w) || start_line(w, 0) || end_line(w)) return FORMAT_IO;
    }
    if (!w->line_open) {
        if (start_line(w, indent)) return FORMAT_IO;
    } else {
        /* 减法判断剩余空间，避免 column + length + 1 溢出。 */
        size_t remaining = w->options.page_width - w->column;
        if (length >= remaining) {
            if (end_line(w) || start_line(w, 0)) return FORMAT_IO;
        } else {
            if (put_byte(w, ' ')) return FORMAT_IO;
            ++w->column;
        }
    }
    if (fwrite(word, 1, length, w->output) != length) return FORMAT_IO;
    w->column += length;
    w->has_words = 1;
    return FORMAT_OK;
}

/* 把 Windows CRLF、单独 CR 和 LF 都视为一个换行。 */
static int read_byte(FILE *input) {
    int ch = fgetc(input);
    if (ch == '\r') {
        int next = fgetc(input);
        if (next != '\n' && next != EOF) ungetc(next, input);
        return '\n';
    }
    return ch;
}

int format_text(FILE *input, FILE *output, const FormatOptions *options) {
    char *word = NULL;
    size_t length = 0, capacity = 0;
    int ch, status = FORMAT_OK, source_line_has_word = 0, paragraph = 0;
    Writer w;
    if (!input || !output || input == output || !options ||
        options->page_width == 0 || options->page_length == 0 ||
        options->indent >= options->page_width) return FORMAT_ARGUMENT;
    w = (Writer){output, *options, 0, 0, 0, 0};
    while (1) {
        ch = read_byte(input);
        if (ch == EOF || ch == ' ' || ch == '\t' || ch == '\n') {
            if (length != 0) {
                status = write_word(&w, word, length, paragraph);
                if (status != FORMAT_OK) break;
                length = 0;
                paragraph = 0;
            }
            if (ch == EOF) break;
            if (ch == '\n') {
                if (!source_line_has_word && w.has_words) paragraph = 1;
                source_line_has_word = 0;
            }
        } else {
            /* 非英文文本和控制字符明确拒绝，避免按字节误排宽字符。 */
            if (ch < 33 || ch > 126) { status = FORMAT_ARGUMENT; break; }
            if (length == options->page_width) { status = FORMAT_WORD_TOO_LONG; break; }
            if (length == capacity) {
                size_t next = capacity == 0 ? 16 : capacity;
                char *grown;
                if (capacity != 0) {
                    if (capacity > SIZE_MAX / 2) { status = FORMAT_MEMORY; break; }
                    next = capacity * 2;
                }
                grown = (char *)realloc(word, next);
                if (!grown) { status = FORMAT_MEMORY; break; }
                word = grown;
                capacity = next;
            }
            word[length++] = (char)ch;
            source_line_has_word = 1;
        }
    }
    if (ferror(input)) status = FORMAT_IO;
    if (status == FORMAT_OK) status = end_line(&w);
    if (status == FORMAT_OK && fflush(output) == EOF) status = FORMAT_IO;
    free(word);
    return status;
}

const char *format_error(int status) {
    switch (status) {
        case FORMAT_OK: return "success";
        case FORMAT_ARGUMENT: return "invalid options, stream or non-ASCII input";
        case FORMAT_MEMORY: return "memory allocation failed";
        case FORMAT_IO: return "file read/write failed";
        case FORMAT_WORD_TOO_LONG: return "word exceeds available line width (including first-line indent)";
        default: return "unknown error";
    }
}
