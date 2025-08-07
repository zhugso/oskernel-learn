#pragma once
#include <stdarg.h>
#include "stdint.h"

int __vsnprintf(char *buf, size_t buf_size, const char *fmt, va_list args);
