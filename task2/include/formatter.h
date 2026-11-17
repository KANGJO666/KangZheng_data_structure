#ifndef FORMATTER_H
#define FORMATTER_H
#include <stdio.h>
#include <stddef.h>

typedef struct {
    size_t indent;
    size_t page_length;
    size_t page_width;
} FormatOptions;

enum { FORMAT_OK, FORMAT_ARGUMENT, FORMAT_MEMORY, FORMAT_IO, FORMAT_WORD_TOO_LONG };

/* 默认缩进4、页长30、页宽80。流由调用者打开和关闭，输入输出不得是同一个流。
 * 空行分段，空行计入页长，\f\n 分页；只处理英文单字节文本。
 * 失败时输出可能已有部分内容，不应当作为完整结果使用。 */
FormatOptions format_defaults(void);
int format_text(FILE *input, FILE *output, const FormatOptions *options);
const char *format_error(int status);
#endif
