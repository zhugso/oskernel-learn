#pragma once

#include "list.h"
#include "thread.h"

// 进程块
struct process {
    int pid;                            //进程id
    char name[32];                      // 名字（可选）

    void* filename;
    void* mm;                           // 虚拟地址空间（页表）
    // struct file_table* file_table;      // 打开文件描述符表

    struct thread* main_thread;           // 主线程指针
    struct list_head thread_list;       // 所有线程链表
    struct list_head list;              // 所有进程链表挂载用

    struct process* parent;             // 父进程
    struct list_head child_list;        // 子进程链表
};

void process_activate(struct process* proc);

void process_execute(void* filename, char* name);


