#include <stdbool.h>
#include "stdio.h"
#include "./__vsnprintf.h"

static void append_char(char *buf, size_t buf_size, size_t *index, char c) {
    if (*index + 1 < buf_size) {
        buf[*index] = c;
    }
    (*index)++;
}

static void append_string(char *buf, size_t buf_size, size_t *index, const char *s) {
    while (*s) {
        append_char(buf, buf_size, index, *s++);
    }
}

static void append_number(char *buf, size_t buf_size, size_t *index, uint64_t num, int base, bool is_signed) {
    char tmp[32];
    int i = 0;

    if (is_signed && (int64_t)num < 0) {
        append_char(buf, buf_size, index, '-');
        num = -(int64_t)num;
    }

    do {
        int digit = num % base;
        tmp[i++] = digit < 10 ? '0' + digit : 'a' + (digit - 10);
        num /= base;
    } while (num);

    while (i--) {
        append_char(buf, buf_size, index, tmp[i]);
    }
}

int __vsnprintf(char *buf, size_t buf_size, const char *fmt, va_list args) {
    size_t i = 0;

    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            append_char(buf, buf_size, &i, *fmt);
            continue;
        }

        fmt++;  // skip '%'

        switch (*fmt) {
            case 'c':
                append_char(buf, buf_size, &i, (char)va_arg(args, int));
                break;
            case 's':
                append_string(buf, buf_size, &i, va_arg(args, const char *));
                break;
            case 'd':
                append_number(buf, buf_size, &i, va_arg(args, int), 10, true);
                break;
            case 'x':
                append_number(buf, buf_size, &i, va_arg(args, uint64_t), 16, false);
                break;
            case '%':
                append_char(buf, buf_size, &i, '%');
                break;
            default:
                append_char(buf, buf_size, &i, '?');
                break;
        }
    }

    // Null-terminate
    if (i < buf_size) {
        buf[i] = '\0';
    } else if (buf_size > 0) {
        buf[buf_size - 1] = '\0';
    }

    return i;  // return number of characters that would have been written
}



