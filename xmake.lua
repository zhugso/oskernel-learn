set_project("kernel-learn")
set_version("0.1")

-- 添加构建模式规则
add_rules("mode.debug", "mode.release")

toolchain("x86_64-elf")
    set_kind("standalone")
    set_sdkdir("/home/zhugs/oskernel_learn/toolchain/x86_64-elf-7.5.0-Linux-x86_64")
    set_toolset("cc", "x86_64-elf-gcc")
    set_toolset("ld", "x86_64-elf-ld")
toolchain_end()

target("kernel")
    set_kind("binary")
    set_targetdir("build")
    set_filename("kernel.elf")
    set_toolchains("x86_64-elf")
    set_languages("c99")

    add_includedirs("src/include/lib/")
    add_includedirs("src/include/kernel/")
    add_includedirs("src/include/user/")
    add_includedirs("src/include/")

    -- 启动文件
    add_files("src/boot/boot.S")

    -- 内核文件

    add_files("src/kernel/*.c")
    add_files("src/user/*.c")

    -- add_files("src/kernel/main.c")
    -- add_files("src/kernel/serial.c")
    -- add_files("src/kernel/interrupt.c")
    -- add_files("src/kernel/thread.c")
    -- add_files("src/kernel/timer.c")


    add_files("src/kernel/switch.S")
    add_files("src/kernel/interrupt.S")
    add_files("src/kernel/syscall.S")

    add_files("src/lib/**.c")


    -- gcc编译器参数
    -- -c 仅编译为目标文件（不链接）
    -- -g 包含了调试信息，方便GDB调试
    -- -O0 优化等级0
    -- -m32 or -m64	目标是 32 位或 64 位架构
    -- -ffreestanding 不使用标准环境
    -- -nostartfiles 不要自动使用标准启动文件
    -- -fno-builtin 不要把标准库函数当成内建函数来优化或者替换。
    -- -fno-stack-protector 关闭栈保护（Stack Protector）机制
    -- -fno-pic 不要生成位置无关代码，生成普通的绝对地址代码。
    -- -Wl,-Map,system.map  生成内存map文件
    -- -fomit-frame-pointer  省略帧指针
    -- -mcmodel=kernel 可以链接高地址比如0xffffffff80000000

    -- 链接参数
    -- -Ttext 0x100000 入口地址0x100000
    -- -melf_i386 32位，-melf_x86_64 64位
    -- -nostdlib 不链接标准库（libc、crt0 等）
    -- -zmax-page-size=0x1000 4k对齐
    -- -Map system.map 生成map文件


    add_cflags( 
        "-O0",
        "-g",
        "-m64",
        "-ffreestanding",
        "-nostartfiles",
        "-fno-builtin",
        "-fno-stack-protector",
        "-fno-pic",
        "-mcmodel=kernel",
        {force = true})

    add_asflags(
        "-m64",
        "-ffreestanding",
        "-nostartfiles",
        "-fno-builtin",
        "-fno-stack-protector",
        "-fno-pic",
        {force = true})

    add_ldflags(
        "-T linker.ld",
        "-Map system.map",
        "-melf_x86_64",
        "-nostdlib",
        "-zmax-page-size=0x1000",
        {force = true})


    -- 构建后动作：创建 ISO 镜像
    after_build(function (target)
        os.exec("grub-file --is-x86-multiboot2 " .. target:targetfile())
        os.mkdir("build/iso/boot/grub")
        os.cp(target:targetfile(), "build/iso/boot/kernel.elf")
        os.cp("grub/grub.cfg", "build/iso/boot/grub/grub.cfg")
        os.exec("grub-mkrescue -o build/kernel.iso build/iso")
        print("ISO 镜像生成完成: kernel.iso")
    end)

    -- xmake run
    on_run(function (target)
        local kernel_path = "build/kernel.iso"

        local args = {
            "-m", "32M",
            "-cdrom", kernel_path,
            "-serial", "mon:stdio", 
            -- "-nographic",
            "-no-reboot",
            "-no-shutdown"
        }

        if is_mode("debug") then
            table.insert(args, "-s")
            table.insert(args, "-S")
            -- table.insert(args, "-gdb")
            -- table.insert(args, "tcp::1234")
        end

        print("qemu-system-x86_64 " .. table.concat(args, " "))
        os.execv("qemu-system-x86_64", args)
    end)

target_end()



