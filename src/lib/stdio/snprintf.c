#include <stdarg.h>
#include "stdio.h"
#include "stdint.h"
#include "./__vsnprintf.h"

int snprintf(char *buf, size_t buf_size, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int written = __vsnprintf(buf, buf_size, fmt, args);
    va_end(args);
    return written;
}

