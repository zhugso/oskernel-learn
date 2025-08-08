# oskernel-learn: x86_64 内核学习项目

## 项目简介
本项目为自制 x86_64 操作系统内核的学习与实验工程，采用 C 语言和少量汇编实现，支持多线程、内存管理、系统调用、用户态切换等基础功能。适合操作系统原理学习、内核开发入门和实验。

## 主要功能模块
- **引导加载**：基于 multiboot2，支持 GRUB 启动。
- **内存管理**：实现物理页分配、虚拟内存映射、用户/内核空间隔离。
- **线程与进程管理**：支持线程调度、进程创建、上下文切换。
- **系统调用**：实现 syscall 入口、参数传递、用户态/内核态切换。
- **中断与异常处理**：支持基本的中断处理框架。
- **终端与串口输出**：支持 VGA 文本输出和串口调试。
- **用户态支持**：可加载简单用户程序，支持用户栈、用户入口。

## 目录结构
```
├── linker.ld           # 链接脚本
├── xmake.lua           # 构建脚本，推荐使用 xmake 构建
├── build/              # 构建输出目录
│   ├── kernel.elf      # 内核ELF文件
│   └── kernel.iso      # 可启动ISO镜像
├── grub/               # GRUB 配置
│   └── grub.cfg
├── src/                # 源码目录
│   ├── boot/           # 启动相关汇编
│   ├── include/        # 头文件
│   ├── kernel/         # 内核核心模块
│   ├── lib/            # 基础库实现
│   └── user/           # 用户程序
```

## 进度总结
- [x] 多级页表与内存分配
- [x] 线程/进程结构体与调度
- [x] 系统调用框架（syscall.S, syscall.c）
- [x] 用户态切换与返回（sysretq, syscall_exit）
- [x] 简单终端与串口输出
- [x] 用户程序加载与运行
- [ ] 文件系统（预留）
- [ ] 设备驱动（预留）

## 系统调用

- test
- yield

## 构建与运行
1. 安装 [xmake](https://xmake.io/) 和 bochs/qemu
2. GCC工具链(https://newos.org/toolchains/x86_64-elf-7.5.0-Linux-x86_64.tar.xz)
2. 构建内核镜像：
	```sh
	xmake
	```
3. 运行(bochs或qemu)：
	```sh
	bochs -f bochsrc
    或
    xmake run
	```

## 参考文献
- [ChatGPT](https://chatgpt.com)
- [osdev.org](https://wiki.osdev.org/Main_Page)
- [xv6-public](https://pdos.csail.mit.edu/6.828/2020/xv6.html)
- https://github.com/missimer/x86-64-kernel-boot
- https://www.bilibili.com/video/BV1EG411b7V5
- 相关开源内核项目



