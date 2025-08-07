#include "systhread.h"
#include "thread.h"

int sys_yield(void){
    thread_yield();
    return 0;
}

int sys_sleep(unsigned int ms){
    thread_sleep(ms);
    return 0;
}
