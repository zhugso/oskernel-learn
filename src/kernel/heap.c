#include "heap.h"
#include "mapping.h"
#include "debug.h"

struct heap_block {
    size_t size;                 // 包含头部的整个块大小
    int free;                    // 是否空闲
    struct heap_block* next;     // 下一个块
};


struct heap_block* kheap_start = (struct heap_block*)KERNEL_HEAP_BASE_START;


uintptr_t align_up(uintptr_t addr, size_t alignment) {
    return (addr + alignment - 1) & ~(alignment - 1);
}

uintptr_t align_down(uintptr_t addr, size_t alignment) {
    return addr & ~(alignment - 1);
}

void* kmalloc_aligned(size_t size, size_t alignment) {
    ASSERT((alignment & (alignment - 1)) == 0);

    struct heap_block* curr = kheap_start;

    while (curr) {
        if (!curr->free || curr->size < size)
            goto next;

        // 数据地址
        uintptr_t raw_data_addr = (uintptr_t)curr + sizeof(struct heap_block);
        uintptr_t aligned_data_addr = align_up(raw_data_addr, alignment);
        size_t padding = aligned_data_addr - raw_data_addr;

        // 总所需大小 = 元数据 + padding + size
        size_t total_needed = padding + size;

        if (curr->size < total_needed + sizeof(struct heap_block))
            goto next;

        // 如需要，切出前置空闲 block（padding 块）
        if (padding >= sizeof(struct heap_block)) {
            // 可以切出前置空闲块
            struct heap_block* padding_block = curr;
            struct heap_block* aligned_block = (struct heap_block*)((char*)padding_block + padding);

            aligned_block->size = curr->size - padding;
            aligned_block->free = true;
            aligned_block->next = curr->next;

            padding_block->size = padding;
            padding_block->next = aligned_block;

            curr = aligned_block;
        } else {
            // padding 太小，不能切出前置块，只能从当前 block 中直接返回
            padding = 0; // 实际上不会使用它作为 offset
        }

        // 如分配后还有剩余，切出剩余空闲块
        size_t full_alloc_size = size + sizeof(struct heap_block);
        if (curr->size > full_alloc_size + sizeof(struct heap_block)) {
            struct heap_block* next_block = (struct heap_block*)((char*)curr + full_alloc_size);
            next_block->size = curr->size - full_alloc_size;
            next_block->free = true;
            next_block->next = curr->next;

            curr->size = full_alloc_size;
            curr->next = next_block;
        }

        curr->free = false;
        return (void*)((char*)curr + sizeof(struct heap_block));

    next:
        curr = curr->next;
    }

    return NULL;  // 没找到合适块
}

void* kmalloc(size_t size) {
    // 默认8字节对齐
    return kmalloc_aligned(size, 8);
}

void kfree(void* ptr) {
    if (!ptr) return;

    struct heap_block* block = (struct heap_block*)((char*)ptr - sizeof(struct heap_block));
    block->free = 1;

    // 合并相邻空闲块
    struct heap_block* curr = kheap_start;
    while (curr) {
        if (curr->free && curr->next && curr->next->free) {
            curr->size += curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

void kheap_init(void){
    kheap_start->size = KERNEL_HEAP_DEFAULT_SIZE;
    kheap_start->free = 1;
    kheap_start->next = NULL;
}
