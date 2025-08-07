#include "process.h"
#include "stdint.h"
#include "interrupt.h"
#include "memory.h"
#include "string.h"
#include "debug.h"
#include "heap.h"
#include "x86.h"
#include "global.h"

extern uint64_t kernel_pml4[512];

extern void syscall_exit(void);

// 进入用户态
static void process_start(void* filename_){
    struct thread* t = get_gs_base();
    void *rip = filename_;
    BOCHS_BREAK;
    __asm__ __volatile__ (
        "movq $0x30, %%rax       \n\t"      // 用户数据段选择子 (DS/ES = 0x30)
        "movw %%ax, %%ds         \n\t"
        "movw %%ax, %%es         \n\t"
        "pushq %[rflags]         \n\t"      // R11 = RFLAGS
        "pushq %[rip]            \n\t"      // RCX = 用户入口地址
        "pushq $0; pushq $0; pushq $0; pushq $0; pushq $0; pushq $0; pushq $0;\n\t"
        "jmp *%[syscall_exit]    \n\t"      // 跳转到 syscall_exit 进入用户态
        :
        : [rip]"r"(rip), [rflags]"i"(0x202), [syscall_exit]"r"(syscall_exit)
        : "memory", "rax", "rcx", "r11"
    );
}

// 创建页表
static void* process_create_pml4(size_t p){
    uint64_t* t = KERNEL_TO_VIRT(alloc_page(1));
    ASSERT(t != NULL);

    // 映射用户程序空间
    uint64_t user_prom_base = USER_VIRT_ENTRY_BASE;
    p = ((p + 0xfff) & ~0xfff) >> 12;
    void *user_p_addr = alloc_page(p);
    for(int i = 0; i < p; i++){
        uint64_t addr_v = i * PAGE_SIZE + (uint64_t)user_prom_base;
        uint64_t addr_p = PAGE_SIZE * i + (uint64_t)user_p_addr;
        map_page(t, addr_v, addr_p, PAGE_PRESENT | PAGE_RW | PAGE_USER);
    }

    // 映射用户栈空间
    uint64_t user_stack_base = USER_STACK_TOP_ADDR - (1 * PAGE_SIZE);
    user_p_addr = alloc_page(1);
    for(int i = 0; i < 1; i++){
        map_page(t, user_stack_base, (uint64_t)user_p_addr, PAGE_PRESENT | PAGE_RW | PAGE_USER);
    }
    // 复制页表
    memcpy(&t[256], &kernel_pml4[256], 256*8);
    return t;
}

// 激活页表
static void process_pml4_activate(struct process* proc){
    uint64_t* pml4_t = kernel_pml4;
    if(proc->mm != NULL){
        pml4_t = proc->mm;
    }
    lcr3(KERNEL_TO_PHYS(pml4_t));
}

// 激活进程
void process_activate(struct process* proc){
    ASSERT(proc != NULL);
    process_pml4_activate(proc);
    // 复制主线程程序
    memcpy((void*)USER_VIRT_ENTRY_BASE, proc->filename, 19);
}

// 创建进程
void process_execute(void* filename, char* name){
    bool old_s = intr_set_status(false);
    // 分配进程空间
    struct process *proc = kmalloc(sizeof(struct process));
    memset(proc, 0, sizeof(*proc));
    memcpy(proc->name, name, strlen(name));

    // 创建页表
    proc->mm = process_create_pml4(19);

    // 创建进程的主线程
    proc->main_thread = thread_start("main", 5, process_start, (void*)USER_VIRT_ENTRY_BASE);
    proc->main_thread->process = proc;

    // 设置用户栈地址
    proc->main_thread->user_stack = (void*)USER_STACK_TOP_ADDR;

    proc->filename = filename;
    
    intr_set_status(old_s);
}