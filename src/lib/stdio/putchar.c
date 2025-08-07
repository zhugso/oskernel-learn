#include "stdio.h"
#include "serial.h"
#include "tty.h"

int putchar(int ic) {
	char c = (char) ic;
	serial_put_char(c);
	terminal_putchar(c);
	return ic;
}
