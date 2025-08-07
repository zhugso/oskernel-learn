#pragma once

void serial_init(void);

void serial_put_char(char c);

void serial_puts(const char *str);

void serial_clear_screen(void);
