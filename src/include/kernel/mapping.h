#pragma once


#define KERNEL_PHYS_ENTRY_BASE      0x100000


#define KERNEL_VIRT_BASE            0xFFFF800000000000  // 高半区虚拟地址起始
#define KERNEL_PAGE_OFFSET          0xFFFF888000000000  // 物理内存之间映射区
#define KERNEL_STACK_ADDR           0xffffff0000000000  // 固定栈地址
#define KERNEL_VIRT_ENTRY_BASE      0xFFFFFFFF80000000  // 高半区虚拟地址内核入口地址
#define KERNEL_HEAP_BASE_START      0xFFFFFFFFA0000000  // 高半区虚拟地址堆内存开始地址
#define KERNEL_HEAP_BASE_END        0xFFFFFFFFE0000000  // 高半区虚拟地址堆内存结束地址
#define KERNEL_HEAP_DEFAULT_SIZE    0x100000            // 堆内存默认大小


#define USER_MAX_ADDR               0x00007FFFFFFFFFFF  // 用户空间最大地址
#define USER_STACK_TOP_ADDR         0X00007FFFFFFFF000  // 用户栈顶地址
#define USER_VIRT_ENTRY_BASE        0x00400000          // 用户程序进入地址
