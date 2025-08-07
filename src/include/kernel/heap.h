#pragma once
#include "stddef.h"
#include "stdint.h"

uintptr_t align_up(uintptr_t addr, size_t alignment);
uintptr_t align_down(uintptr_t addr, size_t alignment);
void* kmalloc_aligned(size_t size, size_t alignment);
void* kmalloc(size_t size);
void kfree(void* ptr);


void kheap_init(void);

