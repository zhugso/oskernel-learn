#include "syscall.h"
#include "stdint.h"
#include "debug.h"
#include "x86.h"
#include "systhread.h"
#include "boot/boot.h"

#define IA32_STAR   0xC0000081
#define IA32_LSTAR  0xC0000082
#define IA32_FMASK  0xC0000084

// syscall.S
extern void syscall_entry(void);

int sys_test(void){
    PANIC("syscall test !!!!");
}

static int (*syscall_table[])(void) = {
    [SYS_TEST] sys_test,
    [SYS_YIELD] sys_yield
};

void syscall_handler(uint64_t num, uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5){
    ASSERT(num >= 0 && num <= sizeof(syscall_table));
    switch (num) {
    case SYS_TEST:
        syscall_table[num]();
        break;
    case SYS_YIELD:
        syscall_table[num]();
        break;
    }
}

void syscall_init(void) {
    // 设置 syscall 入口地址
    wrmsr(IA32_LSTAR, (uint64_t)syscall_entry);

    // 设置 RFLAGS 屏蔽（禁止中断）
    wrmsr(IA32_FMASK, 0x200);  // 屏蔽 IF 位

    // 设置代码段和栈段（内核CS<<32 | 用户CS<<48）
    // 0x20+0x10 = 0x30代码段选择子 0x20+0x08=0x28数据段选择子
    uint64_t star = ((uint64_t)(0x20) << 48) | ((uint64_t)(KERNEL_SELECTOR_CODE) << 32);
    wrmsr(IA32_STAR, star);
}


