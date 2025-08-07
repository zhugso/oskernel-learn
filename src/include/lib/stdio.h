#pragma once
#include "stdint.h"
#include "stddef.h"

#define EOF (-1)

int printf(const char* __restrict, ...);
int putchar(int);
int puts(const char*);
int snprintf(char *buf, size_t buf_size, const char *fmt, ...);
int printk(const char* format, ...);