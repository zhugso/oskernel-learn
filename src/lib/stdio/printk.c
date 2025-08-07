#include <stdarg.h>
#include <stdbool.h>
#include "stdio.h"
#include "tty.h"
#include "./__vsnprintf.h"


static bool print(const char* data, size_t length) {
	const unsigned char* bytes = (const unsigned char*) data;
	for (size_t i = 0; i < length; i++)
		if (putchar(bytes[i]) == EOF)
			return false;
	return true;
}

int printk(const char* format, ...) {
	va_list args;
    va_start(args, format);
    char buf[128];
    int written = __vsnprintf(buf, sizeof(buf), format, args);
    if (!print(buf, written))
		return -1;
    va_end(args);
    return written;
}