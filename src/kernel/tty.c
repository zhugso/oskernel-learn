#include <stdbool.h>
#include "stdint.h"
#include "string.h"
#include "tty.h"
#include "vga.h"
#include "x86.h"
#include "memory.h"
#include "interrupt.h"

#define CURSOR_PORT_COMMAND 0x3D4
#define CURSOR_PORT_DATA    0x3D5

static const size_t VGA_WIDTH = 80;
static const size_t VGA_HEIGHT = 25;
static uint16_t* const VGA_MEMORY = (uint16_t*) (0xB8000 + KERNEL_PAGE_OFFSET);
// static uint16_t* const VGA_MEMORY = (uint16_t*) (0xB8000);

static size_t terminal_row;
static size_t terminal_column;
static uint8_t terminal_color;
static uint16_t* terminal_buffer;

// 设置光标位置
static void set_cursor_position(uint16_t position) {
    // 设置低字节
    outb(CURSOR_PORT_COMMAND, 0x0F);
    outb(CURSOR_PORT_DATA, position & 0xFF);

    // 设置高字节
    outb(CURSOR_PORT_COMMAND, 0x0E);
    outb(CURSOR_PORT_DATA, (position >> 8) & 0xFF);
}

// 更新光标位置
static void update_cursor(int row, int col) {
    uint16_t pos = row * VGA_WIDTH + col;
    set_cursor_position(pos);
}

// 滚动屏幕
static void scroll_screen() {
    for (int row = 1; row < VGA_HEIGHT; row++) {
        for (int col = 0; col < VGA_WIDTH; col++) {
            VGA_MEMORY[(row - 1) * VGA_WIDTH + col] = VGA_MEMORY[row * VGA_WIDTH + col];
        }
    }

    // 清空最后一行
    for (int col = 0; col < VGA_WIDTH; col++) {
        VGA_MEMORY[(VGA_HEIGHT - 1) * VGA_WIDTH + col] = (uint16_t)' ' | (0x07 << 8);  // 字符+属性
    }
}


void terminal_init(void) {
	terminal_row = 0;
	terminal_column = 0;
	terminal_color = vga_entry_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
	terminal_buffer = VGA_MEMORY;
	for (size_t y = 0; y < VGA_HEIGHT; y++) {
		for (size_t x = 0; x < VGA_WIDTH; x++) {
			const size_t index = y * VGA_WIDTH + x;
			terminal_buffer[index] = vga_entry(' ', terminal_color);
		}
	}
}

static void terminal_putentryat(unsigned char c, uint8_t color, size_t x, size_t y) {
	const size_t index = y * VGA_WIDTH + x;
	terminal_buffer[index] = vga_entry(c, color);
}

// 设置终端颜色
// 颜色格式：高4位为背景色，低4位为前景色
void terminal_setcolor(uint8_t color) {
	terminal_color = color;
}

// 输出一个字符到终端
// 如果是换行符，则移动到下一行
void terminal_putchar(char c) {
    bool s = intr_set_status(false);
    
    unsigned char uc = c;
    if(uc == '\n'){
        terminal_row++;
        terminal_column = 0;
    }else{
        terminal_putentryat(uc, terminal_color, terminal_column, terminal_row);
        terminal_column++;
        if (terminal_column >= VGA_WIDTH) {
            terminal_column = 0;
            terminal_row++;
        }
    }

    if (terminal_row >= VGA_HEIGHT) {
        scroll_screen();
        terminal_row = VGA_HEIGHT - 1;
    }

    update_cursor(terminal_row, terminal_column);

    intr_set_status(s);
}

void terminal_write(const char* data, size_t size) {
	for (size_t i = 0; i < size; i++)
		terminal_putchar(data[i]);
}

void terminal_writestring(const char* data) {
	terminal_write(data, strlen(data));
}

// 清空终端屏幕
// 将所有字符设置为空格，并重置光标位置
void terminal_clear(void) {
	for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        terminal_buffer[i] = (terminal_color << 8) | ' ';
    }
	terminal_row = 0;
	terminal_column = 0;
    update_cursor(terminal_row, terminal_column);
}

