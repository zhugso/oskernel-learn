#pragma once
#include "stdio.h"

void panic_spin(char* filename, int line, const char* func, const char* condition);

//预处理提供的标识符__VA_ARGS__，只可以在可变参数的宏使用
#define PANIC(...) panic_spin (__FILE__, __LINE__, __func__, __VA_ARGS__)

#ifdef NDEBUG // 判断是否开启dubug
    #define ASSERT(CONDITION) ((void)0)
#else
#define ASSERT(CONDITION) \
if(CONDITION){}else{PANIC(#CONDITION);}
#endif

