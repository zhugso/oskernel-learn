#include "x86.h"
#include "serial.h"
#include "interrupt.h"
#include "timer.h"
#include "thread.h"
#include "memory.h"
#include "stdio.h"
#include "debug.h"
#include "tty.h"
#include "global.h"
#include "syscall.h"
#include "heap.h"
#include "process.h"

// test ==============
void thread_a(void* arg){
    __asm__ __volatile__(
        "movq $(1), %rax \n"
        "syscall         \n"
    );
    while (1){

    }
}

void thread_b(void* arg){
    __asm__ __volatile__(
        "movq $(0), %rax \n"
        "syscall         \n"
    );

    while (1){
    }
}

// test =======================

void main(uint32_t magic, uint32_t addr){
    BOCHS_BREAK;                // bochs 中断

    memory_init(magic, addr);   // 内存初始化

    terminal_init();            // 终端初始化

    serial_init();              // 串口初始化
    printk("Init OS!\n");

    interrupt_init();           // 中断初始化

    gdt_init();                 // gdt 初始化

    kheap_init();               // 内核堆内存初始化

    timer_init();               // 时钟初始化

    syscall_init();             // 系统调用初始化

    thread_init();              // 线程初始化

    process_execute(thread_a, "proc_a");
    process_execute(thread_b, "proc_b");

    intr_set_status(true);      // 设置中断开启
    while(1) {
        // 暂停cpu ，停止执行
        hlt();
    }
}
