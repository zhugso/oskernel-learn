#include "stdint.h"
#include "x86.h"
#include "serial.h"

#define COM1_PORT 0x3F8

static uint8_t column;

void serial_init(void) {
    column = 0; // 初始化列位置
    outb(COM1_PORT + 1, 0x00);    // Disable interrupts
    outb(COM1_PORT + 3, 0x80);    // Enable DLAB
    outb(COM1_PORT + 0, 0x03);    // Baud rate divisor low byte
    outb(COM1_PORT + 1, 0x00);    // Baud rate divisor high byte
    outb(COM1_PORT + 3, 0x03);    // 8 bits, no parity, one stop bit
    outb(COM1_PORT + 2, 0xC7);    // Enable FIFO, clear them, with 14-byte threshold
    outb(COM1_PORT + 4, 0x0B);    // IRQs enabled, RTS/DSR set

    serial_clear_screen();        // 清空屏幕
}

void serial_put_char(char c) {
    //判断串口是否准备好
    while ((inb(COM1_PORT + 5) & 0x20) == 0);

    if(column >= 80 && c != '\n') {
        outb(COM1_PORT, '\n');
        column = 0; // 重置列位置
    } else if (c == '\n'){
        column = 0;
    } else {
        column++;
    }

    outb(COM1_PORT, c);
}

void serial_puts(const char *str) {
    while (*str) {
        serial_put_char(*str++);
    }
}

void serial_clear_screen(void) {
    serial_put_char('\033'); // ESC
    serial_put_char('[');
    serial_put_char('2');
    serial_put_char('J');
    serial_put_char('\033'); // ESC
    serial_put_char('[');
    serial_put_char('H');    // 光标回到左上角
}
