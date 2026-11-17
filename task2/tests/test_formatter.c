#include "formatter.h"
#include <stdlib.h>
#include <string.h>

static int failures = 0;

static void check(const char *name, const char *text, FormatOptions options,
                  int expected_status, const char *expected) {
    FILE *input = tmpfile(), *output = tmpfile();
    int status, ch, matched = 1;
    size_t i = 0;
    if (!input || !output) { perror("tmpfile"); exit(2); }
    if (fwrite(text, 1, strlen(text), input) != strlen(text) || fflush(input)) exit(2);
    rewind(input);
    status = format_text(input, output, &options);
    rewind(output);
    if (expected) {
        while ((ch = fgetc(output)) != EOF) {
            if (expected[i] == '\0' || ch != (unsigned char)expected[i]) { matched = 0; break; }
            ++i;
        }
        if (expected[i] != '\0') matched = 0;
    }
    if (status != expected_status || !matched) {
        printf("FAIL %s: status=%d expected=%d output_match=%d\n", name, status, expected_status, matched);
        ++failures;
    } else printf("PASS %s\n", name);
    fclose(input);
    fclose(output);
}

int main(void) {
    FormatOptions small = {2, 3, 12};
    FormatOptions plain = {0, 2, 5};
    FormatOptions defaults = format_defaults();
    char long_word[301];
    char long_expected[302];
    memset(long_word, 'a', 300);
    long_word[300] = '\0';
    memcpy(long_expected, long_word, 300);
    long_expected[300] = '\n';
    long_expected[301] = '\0';
    if (defaults.indent != 4 || defaults.page_length != 30 || defaults.page_width != 80) return 2;
    check("01 empty", "", small, FORMAT_OK, "");
    check("02 whitespace only", " \t\r\n\n  ", small, FORMAT_OK, "");
    check("03 defaults and no final newline", "Hello world.", defaults, FORMAT_OK, "    Hello world.\n");
    check("04 collapse spaces and tabs", "  I   like\tC  ", small, FORMAT_OK, "  I like C\n");
    check("05 join source lines", "I like\r\nC", small, FORMAT_OK, "  I like C\n");
    check("06 wrapping and punctuation", "one two three, four.", small, FORMAT_OK, "  one two\nthree, four.\n");
    check("07 paragraphs and collapsed blank lines", "\nA\n \t\n\nB\n\n", small, FORMAT_OK, "  A\n\n  B\n");
    check("08 exact width and no extra page", "abcde fghij", plain, FORMAT_OK, "abcde\nfghij\n");
    check("09 page overflow", "abcde fghij k", plain, FORMAT_OK, "abcde\nfghij\n\f\nk\n");
    check("10 blank line counts towards page", "abcde\n\nx", plain, FORMAT_OK, "abcde\n\n\f\nx\n");
    check("11 long word rejected", "abcdef", plain, FORMAT_WORD_TOO_LONG, NULL);
    check("12 first word exceeds indented width", "abcdefghijk", small, FORMAT_WORD_TOO_LONG, NULL);
    check("13 zero page length", "x", (FormatOptions){0, 0, 5}, FORMAT_ARGUMENT, "");
    check("14 indent equals width", "x", (FormatOptions){5, 2, 5}, FORMAT_ARGUMENT, "");
    check("15 CR line endings", "a\rb\r\rc", small, FORMAT_OK, "  a b\n\n  c\n");
    check("16 invalid non-ASCII input", "\xFF", small, FORMAT_ARGUMENT, NULL);
    check("17 dynamic word buffer", long_word, (FormatOptions){0, 30, 400}, FORMAT_OK, long_expected);
    check("18 width zero", "x", (FormatOptions){0, 2, 0}, FORMAT_ARGUMENT, "");
    check("19 page length one", "a b c", (FormatOptions){0, 1, 1}, FORMAT_OK, "a\n\f\nb\n\f\nc\n");
    if (format_text(NULL, NULL, &small) != FORMAT_ARGUMENT) ++failures;
    printf("Formatter: %s\n", failures ? "FAILED" : "all tests passed.");
    return failures ? 1 : 0;
}
