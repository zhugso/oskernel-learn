#define ASM_FILE        1
#include "boot/multiboot2.h"
#include "boot/boot.h"
#include "mapping.h"

/*  The flags for the Multiboot header. */

.section .multiboot2_header
multiboot_header:
        .align MULTIBOOT_HEADER_ALIGN
        /*  magic */
        .long MULTIBOOT2_HEADER_MAGIC
        /*  ISA: i386 */
        .long MULTIBOOT_ARCHITECTURE_I386
        /*  Header length. */
        .long multiboot_header_end - multiboot_header
        /*  checksum */
        .long -(MULTIBOOT2_HEADER_MAGIC + MULTIBOOT_ARCHITECTURE_I386 + (multiboot_header_end - multiboot_header))

end_tag_start:
        .align MULTIBOOT_TAG_ALIGN
        .short MULTIBOOT_HEADER_TAG_END
        .short 0
        .long end_tag_end - end_tag_start
end_tag_end:
multiboot_header_end:

.section .text.boot
.code32
.globl _start
.extern entry_long_mode
_start:
        # 关中段
        cli
        xchg    %bx, %bx #bochs 中断

        # 设置栈指针，保证进入高地址后使用的是同一个栈
        mov     $(0x90000), %esp

        # 清除 EFLAGS
        pushl   $0
        popfl

        # 保存 multiboot 信息 
        # pushl $0 保证进入64位模式popq可用
        pushl   $0
        pushl   %ebx
        pushl   $0
        pushl   %eax

        # 加载64位GDT
        lgdt    gdt64_ptr

        call    setup_paging

        call    enable_long_mode

        movw    $KERNEL_SELECTOR_DATA, %ax
        movw    %ax, %ds
        movw    %ax, %es
        movw    %ax, %ss
        movw    %ax, %gs
        movw    %ax, %fs

        # 使用机器码实现 ljmp（far jump）进入Long Mode
        // movabs $_start64, %rax
        ljmp    $KERNEL_SELECTOR_CODE, $_start64


# ===== 设置页表结构 =====
setup_paging:

        # 低地址映射 0x100000
        # PML4[0] -> PDPT
        movl    $pdpt_table_low, %eax
        orl     $(0x03), %eax                # Present | RW
        movl    %eax, pml4_table

        # PDPT[0] -> PD
        movl    $pd_table_low, %eax
        orl     $(0x03), %eax                # Present | RW
        movl    %eax, pdpt_table_low

        # PD[0] -> 2MB 页（PS=1）
        movl    $(0x83), %eax                # Present | RW | PS | 0x0
        movl    %eax, pd_table_low           # 映射低 2MB 物理地址


        # 高地址映射
        # 1.物理内存直接映射区映射 0xFFFF888000000000
        # PML4[272] -> PDPT
        movl    $pdpt_table_mid, %eax
        orl     $(0x03), %eax              # Present | RW
        movl    %eax, pml4_table + 8*273

        # PDPT[0] -> PD
        movl    $pd_table_mid, %eax
        orl     $(0x03), %eax              # Present | RW
        movl    %eax, pdpt_table_mid

        # PD[0] -> 2MB 页（PS=1）
        movl    $(0x83), %eax              # Present | RW | PS | 0x0
        movl    %eax, pd_table_mid         # 映射低 2MB 物理地址

        # 2.入口地址映射 0xFFFFFFFF80000000
        # PML4[511] -> PDPT
        movl    $pdpt_table_high, %eax
        orl     $(0x03), %eax                 # Present | RW
        movl    %eax, pml4_table + 8*511

        # PDPT[510] -> PD
        movl    $pd_table_high, %eax
        orl     $(0x03), %eax
        movl    %eax, pdpt_table_high + 8*510

        # 由于2M页要求2M对齐无法映射1M的地址，所有我们使用4K页来映射
        # PD[0] -> PT
        movl    $pt_table_high, %eax
        orl     $(0x03), %eax
        movl    %eax, pd_table_high + 8*0

        movl    $(0), %ecx                      # 页编号
.loop:
        movl    $(0x1000), %eax                 # 4k页
        mul     %ecx                            # eax乘页编号
        addl    $(0x100000), %eax               # 起始物理地址
        addl    %ecx, %eax                      # 加上偏移
        orl     $(0x03), %eax                   # Present | RW
        movl    %eax, pt_table_high(, %ecx, 8)
        incl    %ecx
        cmpl    $(256), %ecx                    # 映射 256 个页（1M）
        jl      .loop

        # 设置 CR3（页表根地址 = PML4 表地址）
        movl    $(pml4_table), %eax
        movl    %eax, %cr3

        ret

# ===== 启用 Long Mode (PAE + LME) =====
enable_long_mode:

        # 关闭分页
        movl    %cr0, %eax
        orl     $(0 << 31), %eax   # PG复位
        movl    %eax, %cr0

        # 启用 PAE
        movl    %cr4, %eax
        orl     $(1 << 5), %eax     # PAE
        movl    %eax, %cr4

        # 设置 EFER.LME
        movl    $0xC0000080, %ecx   # IA32_EFER
        rdmsr
        orl     $(1 << 8), %eax     # LME
        orl     $(1 << 0), %eax     # Set SCE (SYSCALL指令开启和进入longmode无关) 
        wrmsr

        # 启用分页
        movl    %cr0, %eax
        orl     $(1 << 31), %eax    # PG置位
        movl    %eax, %cr0

        ret

# ===== 数据段 =====
.section .data.boot
.align 8
gdt64:
        .quad 0x0000000000000000         # Null descriptor

        .quad 0x00209A0000000000         # 64-bit Code segment
        .quad 0x0020920000000000         # 64-bit Data segment
        
        .quad 0x0000000000000000         # tss(128位) 到内核中在初始化，先占位
        .quad 0x0000000000000000

        # 数据段为何在上，和进入用户态有关
        .quad 0x0020F20000000000         # 64-bit Data segment
        .quad 0x0020FA0000000000         # 64-bit Code segment

gdt64_end:

gdt64_ptr:
        .word gdt64_end - gdt64 - 1
        .quad gdt64


# 页表结构 (必须对齐4K, 每项为8字节)
.section .bss.boot
.align 4096
pml4_table:
        .zero 4096
pdpt_table_low:
        .zero 4096
pd_table_low:
        .zero 4096
pdpt_table_mid:
        .zero 4096
pd_table_mid:
        .zero 4096
pdpt_table_high:
        .zero 4096
pd_table_high:
        .zero 4096
pt_table_high:
        .zero 4096

# long mode 入口=================================================
.section .text.boot
.code64
.extern main
_start64:
        popq    %rdi
        popq    %rsi
        movq    $(stack + KERNEL_STACK_SIZE + KERNEL_VIRT_ENTRY_BASE - KERNEL_PHYS_ENTRY_BASE), %rsp
        pushq   %rsi
        pushq   %rdi
        
        movabs  $main, %rax
        jmp     *%rax

.section .bss.boot
.align 16
.globl stack
stack:
    .skip KERNEL_STACK_SIZE

