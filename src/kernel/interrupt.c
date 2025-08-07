#include "interrupt.h"
#include "x86.h"
#include "stdio.h"

#define IDT_SIZE 0x30 // 48个

#define PIC_M_CTRL 0x20 // 主片控制端口
#define PIC_M_DATA 0x21 // 主片数据端口
#define PIC_S_CTRL 0xa0 // 从片控制端口
#define PIC_S_DATA 0xa1 // 从片数据端口

#define EFLAGS_IF 0x200 //if标志置1

// interrupt.S
// 进入中断入口数组
// extern void *handler_entry_table[IDT_SIZE];
extern void (*handler_entry_table[IDT_SIZE])(void);


// 中断门描述符
struct gate_descriptor
{
    uint16_t offset_low : 16;
    uint16_t selector : 16;     // 代码段选择子
    uint8_t ist : 8;
    uint8_t type: 4;            //  0xE: 64-bit Interrupt Gate, 0xF: 64-bit Trap Gate
    uint8_t s : 1;
    uint8_t dpl : 2;            // 权限级别
    uint8_t p : 1;              // 存在
    uint16_t offset_mid : 16;
    uint32_t offset_high : 32;
    uint32_t zero : 32;
} __attribute__((packed));

// 中断描述符表
struct gate_descriptor idt64[IDT_SIZE];

// 中断处理函数数组
// void *handler_table[IDT_SIZE];
// __attribute__((section(".data")))
void (*handler_table[IDT_SIZE])(uint8_t);

// 中断名
uint8_t *interrupt_name[] = {
    "#DE Divide Error",
    "#DB Debug Exception",
    "--- NMI Interrupt",
    "#BP Breakpoint",
    "#OF Overflow",
    "#BR BOUND Range Exceeded",
    "#UD Invalid Opcode",
    "#NM Device Not Available",
    "#DF Double Fault",
    "--- Coprocessor Segment Overrun",
    "#TS Invalid TSS",
    "#NP Segment Not Present",
    "#SS Stack-Segment Fault",
    "#GP General Protection",
    "#PF Page Fault",
    "--- (Intel reserved. Do not use.)",
    "#MF Math Fault",
    "#AC Alignment Check",
    "#MC Machine Check",
    "#XM SIMD Floating-Point Exception",
    "#VE Virtualization Exception",
    "#CP Control Protection Exception"};

// 通用异常中断处理函数
void general_interrupt_handler(uint8_t vec_nr)
{
    if(vec_nr == 0x27)
        return;
    uint8_t *msg = "Unknown Exception";
    if (vec_nr < 22)
    {
        msg = interrupt_name[vec_nr];
    }
    printk(msg);
    // 阻塞
    while (1)
        ;
}

// 注册中断处理函数
void set_interrupt_handler(uint8_t vector_no, void (*function)(uint8_t)){
    /*handler_table数组中的函数是在进入中断后根据中断向量号调用的*/
    handler_table[vector_no] = function;
}

// 注册入口地址
static void set_idt_entry(uint8_t vec, void (*handler)(void))
{
    uint64_t addr = (uint64_t)handler;
    idt64[vec].offset_low = (uint16_t)(addr & 0xFFFF);
    idt64[vec].selector = 0x08; // 代码段选择子
    idt64[vec].ist = 0;
    idt64[vec].type = 0x0e;
    idt64[vec].s = 0;
    idt64[vec].dpl = 0;
    idt64[vec].p = 1;
    idt64[vec].offset_mid = (uint16_t)((addr >> 16) & 0xFFFF);
    idt64[vec].offset_high = (uint32_t)((addr >> 32) & 0xFFFFFFFF);
    idt64[vec].zero = 0;
}

void idt_init(void)
{
    // 设置中断描述符表，并设置中断入口函数
    for (int i = 0; i < IDT_SIZE; i++) {
        set_idt_entry(i, handler_entry_table[i]);
    }

    // 将通用中断处理函数地址设置到handler_table中
    for (int i = 0; i < IDT_SIZE; i++) {
        handler_table[i] = general_interrupt_handler;
    }

    lidt(idt64, sizeof(idt64));
}

void pic_init(void)
{
    // 初始化主从 PIC，把 IRQ0-IRQ15 映射到 0x20–0x2F
    outb(PIC_M_CTRL, 0x11); // 主 PIC init
    outb(PIC_M_DATA, 0x20); // 主 PIC vector offset = 0x20
    outb(PIC_M_DATA, 0x04); // 主 PIC告诉从在 IRQ2
    outb(PIC_M_DATA, 0x01); // 主 PIC 8086 模式
    

    outb(PIC_S_CTRL, 0x11); // 从 PIC init
    outb(PIC_S_DATA, 0x28); // 从 PIC vector offset = 0x28
    outb(PIC_S_DATA, 0x02); // 从 PIC告诉主在 IRQ2
    outb(PIC_S_DATA, 0x01); // 从 PIC 8086 模式


    outb(PIC_M_DATA, 0xfe);  // 打开时钟中断
    outb(PIC_S_DATA, 0xff);  // 关闭所有 IRQ
}

void pic_send_eoi(uint8_t vector_no) {
    if(vector_no >= 0x20 & vector_no < 0x28){
        outb(PIC_M_CTRL, 0x20);  // 主 PIC 的 EOI
    }else if(vector_no >= 0x28 & vector_no < 0x30){
        outb(PIC_M_CTRL, 0x20);  // 主 PIC 的 EOI
        outb(PIC_S_CTRL, 0x20);  // 从 PIC 的 EOI   
    }
}

// 中断初始化
void interrupt_init(void)
{
    idt_init(); // idt(中断描述符表)初始化

    pic_init(); // pic外中断初始化
}

//获取中断当前状态
bool intr_get_status(void){
    uint64_t eflags = readflags();
    return (EFLAGS_IF & eflags) ? true : false;
}

//将中断设置为 status
bool intr_set_status(bool status){
    bool status_before = intr_get_status(); // 获取当前中断状态
    if (status == true) {
        sti(); // 开启中断
    } else {
        cli(); // 关闭中断
    }
    return status_before;
}
