#include "debug.h"
#include "interrupt.h"

void panic_spin(char* filename, int line, const char* func, const char* condition){
    intr_set_status(false);
    printk("\n\n\n!!!!! error !!!!!\n");
    printk("filename:\t%s\n", filename);
    printk("line:\t\t%d\n", line);
    printk("function:\t%s\n", (char*)func);
    printk("condition:\t%s\n", (char*)condition);
    while(1);
}
