#include "memory.h"
#include "boot/multiboot2.h"
#include "stdint.h"
#include "stdio.h"
#include "debug.h"
#include "bitmap.h"
#include "stddef.h"
#include "x86.h"
#include "string.h"

#define MAX_PHYS_MEM (1ULL << 30)  // 支持最大 1GiB 物理内存
#define MAX_PAGES   (MAX_PHYS_MEM / PAGE_SIZE)  // 共 262144 页

#define PML4_IDX(addr) ((addr >> 39) & 0x1FF) // PML4 索引
#define PDPT_IDX(addr) ((addr >> 30) & 0x1FF) // PDPT 索引
#define PD_IDX(addr)   ((addr >> 21) & 0x1FF) // PD 索引
#define PT_IDX(addr)   ((addr >> 12) & 0x1FF) // PT 索引
#define IDX(addr)      ((addr) >> 12)         // 页索引


#define ADDR_MASK     0x000FFFFFFFFFF000  // 地址掩码，清除低12位

// 内核结束地址，链接脚本定义(linker.ld)
extern char volatile _kernel_phys_end[];
uint64_t kernel_phys_end = (uint64_t) (_kernel_phys_end);

static uint64_t memory_base;
static uint64_t memory_size;
static uint64_t total_pages;
static uint64_t free_pages;

// 4KB 对齐
ALIGN_4K uint64_t kernel_pml4[512];

static struct bitmap_t phys_pool;
ALIGN_4K static uint8_t phys_pool_buf[MAX_PAGES/8]; // MAX_PAGES/8=262144/8=32768 32KB 缓冲区（1GB 内存）

// 从grub2中获取内存信息
static void parse_multiboot_info(uint64_t addr) {
    struct multiboot_tag *tag;
    addr += 8; // skip total_size and reserved

    for (tag = (struct multiboot_tag *)addr;
         tag->type != 0;
         tag = (struct multiboot_tag *)((uint8_t *)tag + ((tag->size + 7) & ~7))) {
        
        if (tag->type == MULTIBOOT_TAG_TYPE_MMAP) {
            struct multiboot_tag_mmap *mmap_tag = (struct multiboot_tag_mmap *)tag;

            for (uint8_t *entry_ptr = (uint8_t *)mmap_tag->entries;
                 entry_ptr < (uint8_t *)mmap_tag + mmap_tag->size;
                 entry_ptr += mmap_tag->entry_size) {
                
                struct multiboot_mmap_entry *entry = (struct multiboot_mmap_entry *)entry_ptr;

                // type = 1 means usable RAM
                if (entry->type == 1) {
                    // printk("memory at: 0x%x - 0x%x , size: 0x%x , type: %d\n", 
                    //     entry->addr, entry->addr + entry->len, entry->len, entry->type);
                    if(entry->len > memory_size){
                        memory_base = entry->addr;
                        memory_size = entry->len;
                    }
                }
            }
        }
    }
    ASSERT(memory_base == KERNEL_PHYS_ENTRY_BASE);
    ASSERT((memory_size & 0xfff) == 0);

    total_pages = IDX(memory_size) + IDX(KERNEL_PHYS_ENTRY_BASE);
    free_pages = IDX(memory_size);

    // printk("total pages: %d\n", total_pages);
    // printk("free pages: %d\n", free_pages);
}


// 分配 size 个内存页 物理地址
void* alloc_page(size_t size) {
    size_t idx = bitmap_scan(&phys_pool, size);
    if (idx == -1) {
        return NULL;  // 没有空闲页
    }
    for(int i = idx; i < idx + size; i++) {
        bitmap_set(&phys_pool, i, 1);  // 标记为已分配
    }
    return (void*)(idx * PAGE_SIZE);  // 返回分配的物理地址
}

// 释放 size 个内存页, 页物理地址addr起始
void free_page(void* addr, size_t size) {
    ASSERT(((uint64_t)addr & 0xFFF) == 0);  // 确保地址是页对齐的
    uint64_t phys = (uint64_t)KERNEL_TO_PHYS(addr);
    size_t i = phys / PAGE_SIZE;
    bitmap_clear(&phys_pool, i, size);
}

// 内存映射
void map_page(uint64_t* pml4, uint64_t virt_addr, uint64_t phys_addr, uint64_t flags) {
    size_t pml4_i = PML4_IDX(virt_addr);
    size_t pdpt_i = PDPT_IDX(virt_addr);
    size_t pd_i   = PD_IDX(virt_addr);
    size_t pt_i   = PT_IDX(virt_addr);

    // 第一级：PML4
    uint64_t* pdpt;
    if (!(pml4[pml4_i] & PAGE_PRESENT)) {
        pdpt = KERNEL_TO_VIRT(alloc_page(1));
        memset(pdpt, 0, 4096);
        pml4[pml4_i] = (uint64_t)KERNEL_TO_PHYS(pdpt) | flags;
    } else {
        pdpt = KERNEL_TO_VIRT(pml4[pml4_i] & ADDR_MASK);
    }

    // 第二级：PDPT
    uint64_t* pd;
    if (!(pdpt[pdpt_i] & PAGE_PRESENT)) {
        pd = KERNEL_TO_VIRT(alloc_page(1));
        memset(pd, 0, 4096);
        pdpt[pdpt_i] = (uint64_t)KERNEL_TO_PHYS(pd) | flags;
    } else {
        pd = KERNEL_TO_VIRT(pdpt[pdpt_i] & ADDR_MASK);
    }

    // 第三级：PD
    uint64_t* pt;
    if (!(pd[pd_i] & PAGE_PRESENT)) {
        pt = KERNEL_TO_VIRT(alloc_page(1));
        memset(pt, 0, 4096);
        pd[pd_i] = (uint64_t)KERNEL_TO_PHYS(pt) | flags;
    } else {
        pt = KERNEL_TO_VIRT(pd[pd_i] & ADDR_MASK);
    }

    // 第四级：PT（最终映射）
    pt[pt_i] = (phys_addr & ADDR_MASK) | flags;
}


// 初始化页表
void page_init(void) {
    memset(kernel_pml4, 0, sizeof(kernel_pml4));

    // 将物理内存直接映射到KERNEL_PAGE_OFFSET
    for (int i = 0; i < total_pages; i++) {
        uint64_t addr = i * PAGE_SIZE;
        map_page(kernel_pml4, KERNEL_PAGE_OFFSET + addr, addr, PAGE_FLAGS); // 映射内核物理地址到虚拟地址
    }

    // 映射内核入口地址到高半区虚拟地址内核入口地址
    for (int i = 0; i <= IDX(kernel_phys_end - KERNEL_PHYS_ENTRY_BASE); i++) {
        uint64_t addr = i * PAGE_SIZE;
        map_page(kernel_pml4, KERNEL_VIRT_ENTRY_BASE + addr, KERNEL_PHYS_ENTRY_BASE + addr, PAGE_FLAGS);
    }

    lcr3(KERNEL_TO_PHYS_ENTRY(kernel_pml4)); // 切换到新的页表

    

    // 将内核栈地址映射到虚拟地址
    // for (int i = 0; i < IDX(KERNEL_STACK_SIZE); i++) {
    //     uint64_t addr_step = i * PAGE_SIZE;
    //     uint64_t addr = addr_step + ((uint64_t)kernel_stack_top - KERNEL_STACK_SIZE);
    //     map_page(pml4, KERNEL_STACK_ADDR - KERNEL_STACK_SIZE + addr_step, addr, PAGE_FLAGS);
    // }

    // 分配物理内存，用于堆内存管理
    size_t heap_page_total = KERNEL_HEAP_DEFAULT_SIZE / PAGE_SIZE;
    void *heap_p_addr = alloc_page(heap_page_total);
    ASSERT(heap_p_addr);
    for(int i = 0; i < heap_page_total; i++){
        uint64_t addr_step = i * PAGE_SIZE;
        map_page(kernel_pml4, KERNEL_HEAP_BASE_START + addr_step, (uint64_t)heap_p_addr + addr_step, PAGE_FLAGS);
    }
 
    lcr3(KERNEL_TO_PHYS_ENTRY(kernel_pml4)); // 重新加载一下
}


void memory_init(uint32_t magic, uint32_t addr){
    ASSERT(magic == 0x36d76289);
    // 匹配multiboot内存信息
    parse_multiboot_info(addr);
    // bitmap初始化
    bitmap_init(&phys_pool, phys_pool_buf, total_pages);

    // 将已经使用的区域标记为已分配 IDX(KERNEL_PHYS_ENTRY_BASE)
    for(int i = 0; i <= IDX(kernel_phys_end); i++){
        bitmap_set(&phys_pool, i, 1);
    }

    // 初始化页表
    page_init();
}
