#pragma once
#include "stdint.h"
#include "list.h"



#define STACK_MAGIC 0x2714AC8F

// 线程状态
enum task_state {
    TAST_INIT,
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_DEAD
};

// 上下文
struct context {
    // 用于 switch 函数保存恢复的寄存器（按 switch 实现顺序）
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rbx;
    uint64_t rbp;
    void(*rip)(void(*)(void*), void*);   // return address
};

// 线程块
struct thread {
    struct thread *self;              // 指向自己的指针

    int tid;                        // 线程 ID
    enum task_state state;          // 当前线程状态
    uint8_t priority;               // 优先级

    struct process* process;        // 父进程 PCB 指针
    void* kernel_stack;             // 内核栈顶指针（用于初始化线程）
    void* user_stack;               // 用户栈顶指针
    struct trapframe* tf;           // 陷阱帧
    struct context* context;        // 保存上下文（用于 switch）

    struct list_head node;          // 线程结点
    struct list_head all_node;      // 链接在全部线程总表的结点

    int16_t tick;                   // 滴答计数
    int16_t timer;                  // 阻塞超时时间
    char name[16];                  // 名字（可选）

    uint32_t stack_magic;           // 边界魔数 检查栈溢出
};


struct trapframe {
    // 通用寄存器
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rbx, rdx, rcx, rax;

    // 中断自动压栈的部分
    uint64_t trapno;
    uint64_t err;
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
};


void thread_init(void);
void thread_handler(void);
void thread_sleep(uint32_t ms);
struct thread* thread_start(char *name, uint8_t priority, void *target, void *argc);

void thread_yield(void);