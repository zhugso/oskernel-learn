#include "global.h"
#include "string.h"
#include "x86.h"
#include "boot/boot.h"
#include "memory.h"

// 标准 GDT 段描述符结构（64位）
struct descriptor {
    uint16_t limit_low : 16;    // 段界限 0..15
    uint16_t base_low : 16;     // 段基址 0..15
    uint8_t  base_mid : 8;      // 段基址 16..23
    uint8_t  access : 8;        // 访问权限
    uint8_t  limit_high : 4;     // 段界限 16..19
    uint8_t  flags : 4;         // 标志位
    uint8_t  base_high : 8;     // 段基址 24..31
} __attribute__((packed));

// tss段描述符
struct tss_descriptor {
    uint16_t limit_low : 16;    // 段界限 0..15
    uint16_t base_low : 16;     // 段基址 0..15
    uint8_t  base_mid : 8;      // 段基址 16..23
    uint8_t  access : 8;        // 访问权限
    uint8_t  limit_high : 4;     // 段界限 16..19
    uint8_t  flags : 4;         // 标志位
    uint8_t  base_high : 8;     // 段基址 24..31
    uint32_t base_upper;
    uint32_t reserved;
} __attribute__((packed));

// tss
struct tss64 {
    uint32_t reserved0;
    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved1;
    uint64_t ist1;
    uint64_t ist2;
    uint64_t ist3;
    uint64_t ist4;
    uint64_t ist5;
    uint64_t ist6;
    uint64_t ist7;
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t io_map_base;
} __attribute__((packed));

static struct tss64 tss;

// 设置单个 GDT 段描述符
void gdt_set_entry(struct descriptor *gdt, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags)
{
    gdt->limit_low = limit & 0xFFFF;
    gdt->base_low = base & 0xFFFF;
    gdt->base_mid = (base >> 16) & 0xFF;
    gdt->access = access;
    gdt->limit_high = (limit >> 16) & 0x0F;
    gdt->flags = flags & 0x0F;
    gdt->base_high = (base >> 24) & 0xFF;
}

void tss_set_entry(struct tss_descriptor *tdt, uint64_t base, uint32_t limit, uint8_t access)
{
    tdt->limit_low = limit & 0xFFFF;
    tdt->base_low = base & 0xFFFF;
    tdt->base_mid = (base >> 16) & 0xFF;
    tdt->access = access;
    tdt->limit_high = (limit >> 16) & 0x0F;
    tdt->flags = 0;
    tdt->base_high = (base >> 24) & 0xFF;
    tdt->base_upper = (base >> 32) & 0xFFFFFFFF;
    tdt->reserved = 0;
}

void tss_rsp0(uint64_t rsp0){
    tss.rsp0 = rsp0;
}

// boot.S
void tss_init(void){
    // 清零
    memset(&tss, 0, sizeof(struct tss64));

    // 设置用户态中断时切换到的内核栈顶
    tss.rsp0 = (uint64_t)KERNEL_TO_PHYS_ENTRY(kernel_stack_top_phys);

    // 设置 IST[1]（比如用于双重错误、NMI）
    // tss.ist1 = (uint64_t)ist1_stack_top;

    // 通常设置 IO Map Base 到结构体结尾
    tss.io_map_base = sizeof(struct tss64);
}

void gdt_init(void){
    tss_init();
    struct descriptor *gdtr;
    uint16_t size;
    // 获取gdt
    sgdt((void **)&gdtr, &size);
    gdtr = (struct descriptor *)KERNEL_TO_VIRT_ENTRY(gdtr);
    // 设置tss
    tss_set_entry((struct tss_descriptor *)&gdtr[3], (uint64_t)&tss, sizeof(struct tss64), 0x89);
    // 加载gdt
    lgdt(gdtr, size + 1);
    // 加载tss
    ltr(3 << 3);
}
