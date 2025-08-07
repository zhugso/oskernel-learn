# 宏：为中断号 NO 定义一个入口，无错误码
.macro NOERR_HANDLER NO
    .globl interrupt_handler_\NO
interrupt_handler_\NO:
    pushq $0x22223333              # 伪错误码
    pushq $\NO            # 中断号
    jmp interrupt_entry
.endm

# 宏：为中断号 NO 定义一个入口，有错误码
.macro ERR_HANDLER NO
    .globl interrupt_handler_\NO
interrupt_handler_\NO:
    pushq $\NO            # 中断号
    jmp interrupt_entry
.endm


.code64
.section .text
.extern handler_table
.set INT_NUM_OFFSET, 15 * 8
interrupt_entry:

    call is_swapgs

    # 保存中断上下文
    pushq %r15
    pushq %r14
    pushq %r13
    pushq %r12
    pushq %r11
    pushq %r10
    pushq %r9
    pushq %r8
    pushq %rbp
    pushq %rdi
    pushq %rsi
    pushq %rdx
    pushq %rcx
    pushq %rbx
    pushq %rax

    movq INT_NUM_OFFSET(%rsp), %rdi # 中断号
    // movq 8(%rsp), %rsi           # 错误码或 0
    call *handler_table(, %rdi, 8)

    # 恢复中断上下文
    popq %rax
    popq %rbx
    popq %rcx
    popq %rdx
    popq %rsi
    popq %rdi
    popq %rbp
    popq %r8
    popq %r9
    popq %r10
    popq %r11
    popq %r12
    popq %r13
    popq %r14
    popq %r15

    xchg %bx, %bx
    call is_swapgs

    addq $16, %rsp             # 清除两个入栈参数
    iretq


# 判断是否需要 swapgs
is_swapgs:
    movq 32(%rsp), %rax      
    and $3, %al
    cmp $3, %al
    jne .no_swapgs
    swapgs
.no_swapgs:
    retq


# 生成 0~255 的 handler
.irp NO, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15, \
         16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31, \
         32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47
         
    .if \NO == 8 || (\NO >= 10 && \NO <= 14) || \NO == 17
        ERR_HANDLER \NO
    .else
        NOERR_HANDLER \NO
    .endif
.endr


# 导出中断处理器地址表
.section .data
.globl handler_entry_table
.align 8
handler_entry_table:
.irp NO, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15, \
         16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31, \
         32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47
    .quad interrupt_handler_\NO
.endr



// , \
//          48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63, \
//          64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79, \
//          80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95, \
//          96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111, \
//          112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127, \
//          128,129,130,131,132,133,134,135,136,137,138,139,140,141,142,143, \
//          144,145,146,147,148,149,150,151,152,153,154,155,156,157,158,159, \
//          160,161,162,163,164,165,166,167,168,169,170,171,172,173,174,175, \
//          176,177,178,179,180,181,182,183,184,185,186,187,188,189,190,191, \
//          192,193,194,195,196,197,198,199,200,201,202,203,204,205,206,207, \
//          208,209,210,211,212,213,214,215,216,217,218,219,220,221,222,223, \
//          224,225,226,227,228,229,230,231,232,233,234,235,236,237,238,239, \
//          240,241,242,243,244,245,246,247,248,249,250,251,252,253,254,255


