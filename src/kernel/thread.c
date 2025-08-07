#include "thread.h"
#include "stdint.h"
#include "stdio.h"
#include "x86.h"
#include "memory.h"
#include "string.h"
#include "debug.h"
#include "interrupt.h"
#include "global.h"
#include "stddef.h"
#include "process.h"

#define _ofp __attribute__((optimize("omit-frame-pointer")))

#define FSBASE 0xC0000100
#define GSBASE 0xC0000101
#define KERNEL_GSBASE 0xC0000102 

#define offsetof(type, member) ((size_t)&(((type *)0)->member))
#define container_of(ptr, type, member) ({              \
    (type *)((char *)ptr - offsetof(type, member));  \
})
// const typeof(((type *)0)->member) *__mptr = (ptr);  \

// switch.S
extern void switch_to(void* cur, void* next);

// timer.c
extern uint32_t jiffy;
static uint64_t jiffies = 0;

// 线程队列
struct list_head all_thread;
struct list_head ready_thread;
struct list_head block_thread;

// 空闲进程
struct thread* idle;


void schedule(void);

// 返回下一个ready的线程
struct thread* pick_ready_task(){
    if(list_empty(&ready_thread))
        return NULL;

    struct list_head *ln = ready_thread.next;
    
    // 在ready_thread的队列中删除
    list_del(ln);

    struct thread* next = container_of(ln, struct thread, node);
    return next;
}

// 根据当前栈指针获取当前线程栈地址（暂停使用）
static void* running_thread(void){
    uint64_t rsp;
    __asm__ ("movq %%rsp, %0" : "=r" (rsp));
    return (void*)(rsp & ~(PAGE_SIZE - 1));
}

static void thread_kernel(void (*fun)(void *), void *fun_arg){
    intr_set_status(true);
    fun(fun_arg);
}

// 创建线程
static void thread_create(struct thread* task, char *name, uint8_t priority, void *target, void* func_arg){
    // 获取栈顶地址
    uint64_t stack_top = (uint64_t)task + PAGE_SIZE;

    // 设置内核栈顶地址
    task->kernel_stack = (void*)stack_top;
    // 在创建进程时设置用户栈和进程，先设为null
    task->user_stack = NULL;
    task->process = NULL;

    // 为 trapframe 预留空间
    stack_top -= sizeof(struct trapframe);
    task->tf = (struct trapframe*)stack_top;

    // 设置上下文
    stack_top -= sizeof(struct context);
    struct context* ctx = (struct context*)stack_top;
    ctx->rbp = 0x11111111;
    ctx->rbx = 0x22222222;
    ctx->rdi = (uint64_t)target;    // 第一个参数
    ctx->rsi = (uint64_t)func_arg;  // 第二个参数
    ctx->rip = thread_kernel;
    task->context = ctx;
    
    // 设置自己地址
    task->self = task;
    memcpy(task->name, name, strlen(name));
    task->priority = priority;
    task->tick = task->priority;
    task->timer = 0;
    task->state = TASK_READY;

    // 设置魔数，用于防止栈溢出的校验
    task->stack_magic = STACK_MAGIC;
}

//  启动线程
struct thread* thread_start(char *name, uint8_t priority, void *target, void *argc){
    // 分配一页内存，作为线程内核栈
    struct thread* task = KERNEL_TO_VIRT(alloc_page(1));
    memset(task, 0, PAGE_SIZE);
    thread_create(task, name, priority, target, argc);

    // 添加到线程队列中
    list_add_tail(&task->all_node, &all_thread);
    list_add_tail(&task->node, &ready_thread);
    
    return task;
}

// 将当前正在运行的线程阻塞
void thread_block(void){
    bool old_s = intr_set_status(false);

    struct thread * cur = get_gs_base();

    cur->state = TASK_BLOCKED;

    // 从ready线程队列删除
    list_del(&cur->node);

    // 添加到block阻塞线程表中
    list_add_tail(&cur->node, &block_thread);

    schedule();

    intr_set_status(old_s);
}

// 将task线程解除阻塞
void thread_unblock(struct thread* task){
    bool old_s = intr_set_status(false);

    // 先从阻塞线程表中删除
    list_del(&task->node);

    task->state = TASK_READY;
    // 添加到ready线程表中
    list_add_tail(&task->node, &ready_thread);

    intr_set_status(old_s);
}

// 唤醒睡眠线程
void thread_wakeup(void){
    ASSERT(!intr_get_status())
    if(list_empty(&block_thread))
        return;
    
    for (struct list_head *next = block_thread.next;
        next != &block_thread;
        next = next->next) {
        struct thread *t = container_of(next, struct thread, node);
        // 非sleep
        if(t->timer == 0)
            continue;
        if(t->timer < jiffies){
            t->timer = 0;
            next = next->next;
            // 超时解除阻塞
            thread_unblock(t);
        }
    }
}

// 线程调度
void schedule(void){
    ASSERT(!intr_get_status());
    struct thread* cur = get_gs_base();
    ASSERT(cur->stack_magic == STACK_MAGIC);

    struct thread* next = pick_ready_task();
    if(next == NULL){
        thread_unblock(idle);
        next = idle;
    }
    ASSERT(next->stack_magic == STACK_MAGIC);

    if(cur->state == TASK_RUNNING){
        cur->state = TASK_READY;
        // 添加到ready线程队列
        list_add_tail(&cur->node, &ready_thread);
    }
    next->state = TASK_RUNNING;


    if(!cur->tick)
        cur->tick = cur->priority;


    // 不同进程下，切换进程
    if(cur->process != next->process){
        process_activate(next->process);
    }

    // 切换tss
    tss_rsp0((uint64_t)next->kernel_stack);
    // 调度前设置下个线程的gsbase
    set_gs_base(GSBASE, next);
    switch_to(&cur->context, &next->context);
}

// 时钟中断中，线程处理函数
void thread_handler(void){
    // 内核全局节拍
    jiffies++;
    thread_wakeup();
    struct thread* cur = get_gs_base();
    ASSERT(cur->stack_magic == STACK_MAGIC);
    cur->tick--;
    BOCHS_BREAK;
    if (cur->tick <= 0)
        schedule();
}

// setup线程，只执行一次
static void thread_setup(void){
    struct thread* setup = KERNEL_TO_VIRT(alloc_page(1));

    setup->self = setup;
    setup->tick = 1;
    char *name = "thread_setup";
    memcpy(setup->name, name, strlen(name));
    setup->stack_magic = STACK_MAGIC;
    // 设置setup
    set_gs_base(GSBASE, setup);
}

// 内核空闲线程
void thread_idle(void *arg){
    while(1){
        printk("idle....\n");
        // 阻塞空闲线程
        thread_block();
        hlt();
    }
}

// 主动让出cpu控制权
void thread_yield(void){
    bool old_s = intr_set_status(false);
    schedule();

    intr_set_status(old_s);
}

// 将线程睡眠
void thread_sleep(uint32_t ms){
    // ASSERT(!intr_get_status())

    uint32_t j = ms / jiffy;
    j = j > 0 ? j : 1;
    struct thread* cur = get_gs_base();
    cur->state = TASK_BLOCKED;
    cur->timer = j + jiffies; // 设置超时时间
    // 阻塞当前线程
    thread_block();
}


void thread_init(void){
    list_init(&all_thread);                             // 初始化线程总表
    list_init(&ready_thread);                           // 初始化线程ready表
    list_init(&block_thread);                           // 初始化线程blocked表
    thread_setup();                                     // 初始化setup线程
    idle = thread_start("idle", 1, thread_idle, NULL);  // 创建idle线程
    set_gs_base(KERNEL_GSBASE, NULL);                   // 设置KERNEL_GSBASE为null
}


