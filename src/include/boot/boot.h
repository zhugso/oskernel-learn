#pragma once
#include "mapping.h"

#ifdef HAVE_ASM_USCORE
    #define EXT_C(sym)                     _ ## sym
#else
    #define EXT_C(sym)                     sym
#endif

/*  The size of our stack (16KB). */
#define KERNEL_STACK_SIZE 0x4000

#define KERNEL_SELECTOR_CODE 0x08
#define KERNEL_SELECTOR_DATA 0x10
#define USER_SELECTOR_CODE 0x28
#define USER_SELECTOR_DATA 0x30

#ifndef ASM_FILE
extern char kernel_stack_top_phys[];
#endif