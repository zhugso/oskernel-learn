#pragma once

#include "stdint.h"

// bochs调试断点
#define BOCHS_BREAK __asm__ __volatile__("xchg %%bx, %%bx" : : :)

// 加载 GDT 的函数
static inline void
lgdt(void *gdt, uint16_t size){

    struct {
        uint16_t limit;
        uint64_t base;
    } __attribute__((packed)) gdtr = {
        .limit = size - 1,
        .base = (uint64_t)gdt
    };

    __asm__ __volatile__("lgdt %0" : : "m"(gdtr));
    // 通常在进入 long mode 之前使用
}

// 获取gdt
static inline void
sgdt(void **gdt, uint16_t *size){

    struct {
        uint16_t limit;
        uint64_t base;
    } __attribute__((packed)) gdtr;
    void * a;

    __asm__ __volatile__("sgdt %0" :"=m"(gdtr) : );
    // 通常在进入 long mode 之前使用
    *gdt = (void *)gdtr.base;
    *size = gdtr.limit;
}

// 加载 tss 的函数
static inline void
ltr(uint16_t sel){
    __asm__ __volatile__("ltr %0" : : "a"(sel));
}

// 加载 IDT 的函数
static inline void
lidt(void *base, uint16_t size) {
    struct {
        uint16_t limit;
        uint64_t base;
    } __attribute__((packed)) idtr;

    idtr.limit = size - 1;
    idtr.base  = (uint64_t)base;

    __asm__ __volatile__("lidt %0" : : "m"(idtr));
}

// 读取flags寄存器
static inline uint64_t
readflags(void) {
    uint64_t flags;
    __asm__ __volatile__("pushfq\n\t popq %0" : "=r" (flags));
    return flags;
}

// 写msr寄存器
static inline void 
wrmsr(uint32_t msr, uint64_t value) {
    uint32_t lo = value & 0xFFFFFFFF;
    uint32_t hi = value >> 32;
    __asm__ __volatile__ ("wrmsr" : : "c"(msr), "a"(lo), "d"(hi));
    // __asm__ __volatile__ ("wrmsr" : : "c"(msr), "A"(value));
}

// 读msr寄存器
static inline uint64_t 
rdmsr(uint32_t msr) {
    uint32_t lo;
    uint32_t hi;
    __asm__ __volatile__ ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | lo;
}

// 切换内核栈
static inline void
swapgs(void) {
    __asm__ __volatile__("swapgs");
}

// 设置gsbase
static inline void 
set_gs_base(uint32_t base, void* addr) {
    wrmsr(base, (uint64_t)addr);
}

// 读取gsbase
static inline void*
get_gs_base(void){
    uint64_t ptr;
    __asm__ __volatile__ ("mov %%gs:0, %0" : "=r"(ptr));
    return (void*)ptr;
}

// 关闭外部中断
static inline void 
cli(void){
    __asm__ __volatile__("cli");
}

// 开启外部中断
static inline void 
sti(void){
    __asm__ __volatile__("sti");
}

// 关闭cpu
static inline void 
hlt(void){
    __asm__ __volatile__("hlt");
}

// 设置cr3寄存器
// cr3寄存器用于页表的基地址
// 在x86-64架构中，cr3寄存器的值是一个物理地址，指向页目录基表（PML4）的物理地址
// 该寄存器的值通常是一个64位的物理地址，但在32位模式下，cr3寄存器的值是一个32位的物理地址
static inline void
lcr3(void* cr3) {
    __asm__ __volatile__("mov %0, %%cr3" :: "r"((uint64_t)cr3));
}

static inline void *
rcr3() {
    uint64_t cr3;
    __asm__ __volatile__("mov %%cr3, %0" :"=r"(cr3)::);
    return (void *)cr3;
}

// TLB 刷新
static inline void 
invlpg(void* addr) {
    __asm__ __volatile__("invlpg (%0)" :: "r"(addr) : "memory");
}

// 获取栈顶地址
static inline uint64_t 
get_stack_top(void) {
    uint64_t stack_top;
    __asm__ __volatile__(
        "mov %%rsp, %0\n"  // 将栈指针寄存器 RSP 的值存入 stack_top
        : "=r"(stack_top)
    );
    return stack_top;
}

// io
static inline uint8_t
inb(uint16_t port){
    uint8_t data;
    __asm__ __volatile__("in %1,%0" : "=a"(data) : "d"(port));
    return data;
}

static inline void
insl(int port, void *addr, int cnt){
    __asm__ __volatile__("cld\n\t rep insl" : "=D"(addr), "=c"(cnt) : "d"(port), "0"(addr), "1"(cnt) : "memory", "cc");
}

static inline void
outb(uint16_t port, uint8_t data){
    __asm__ __volatile__("out %0,%1" : : "a"(data), "d"(port));
}

static inline void
outw(uint16_t port, uint16_t data){
    __asm__ __volatile__("out %0,%1" : : "a"(data), "d"(port));
}

static inline void
outsl(int port, const void *addr, int cnt){
    __asm__ __volatile__("cld\n\t rep outsl" : "=S"(addr), "=c"(cnt) : "d"(port), "0"(addr), "1"(cnt) : "cc");
}


