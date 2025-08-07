#pragma once
#include "stdint.h"
#include "stddef.h"
#include "boot/boot.h"
#include "mapping.h"

#define PAGE_SIZE       4096


#define KERNEL_TO_VIRT(p) ((void *)((uint64_t)(p) + KERNEL_PAGE_OFFSET))
#define KERNEL_TO_VIRT_ENTRY(p) ((void *)((uint64_t)(p) + KERNEL_VIRT_ENTRY_BASE - KERNEL_PHYS_ENTRY_BASE))

#define KERNEL_TO_PHYS(v) ((void *)((uint64_t)(v) - KERNEL_PAGE_OFFSET))
#define KERNEL_TO_PHYS_ENTRY(v) ((void *)((uint64_t)(v) - KERNEL_VIRT_ENTRY_BASE + KERNEL_PHYS_ENTRY_BASE))

#define ALIGN_4K __attribute__((aligned(PAGE_SIZE)))

#define PAGE_PRESENT    0x1
#define PAGE_RW         0x2
#define PAGE_USER       0x4
#define PAGE_FLAGS    (PAGE_PRESENT | PAGE_RW)  // 页表项


void memory_init(uint32_t magic, uint32_t addr);


void* alloc_page(size_t size);
void free_page(void* addr, size_t size);

void map_page(uint64_t* pml4, uint64_t virt_addr, uint64_t phys_addr, uint64_t flags);