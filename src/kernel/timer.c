#include "timer.h"
#include "stdint.h"
#include "interrupt.h"
#include "stdio.h"
#include "x86.h"
#include "thread.h"
#include "debug.h"

#define IRQ0_FREQUENCY 100 // 频率
#define INPUT_FREQUENCY 1193182 //计数器脉冲频率
#define COUNTER0_VALUE (INPUT_FREQUENCY / IRQ0_FREQUENCY) // 初值
#define COUNTER0_PORT 0x40 // 计数器0端口号
#define PIT_CONTROL_PORT 0x43 // 控制寄存器端口

uint32_t jiffy = 1000 / IRQ0_FREQUENCY;

void timer_interrupt_handler(uint8_t vec_nr){
    ASSERT(vec_nr == 0x20);
    pic_send_eoi(vec_nr);
    
    thread_handler();
}

void pit_init(void){
    outb(PIT_CONTROL_PORT, 0x36); //向控制寄存器写入控制字
    outb(COUNTER0_PORT, COUNTER0_VALUE & 0xff); //写入低8位
    outb(COUNTER0_PORT, (COUNTER0_VALUE >> 8) & 0xff); //写入高8位
}


void timer_init(void){

    pit_init();

    set_interrupt_handler(0x20, timer_interrupt_handler);
}