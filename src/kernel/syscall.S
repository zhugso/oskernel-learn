.code64
.globl syscall_entry
.globl syscall_exit
.type  syscall_entry, @function
.extern syscall_handler
syscall_entry:
    swapgs
    movq %gs:0, %r12
    movq %rsp, 40(%r12)  # 保存当前用户栈指针
    movq 32(%r12), %rsp  # 恢复内核栈指针

    pushq %r11           # 保存 RFLAGS
    pushq %rcx           # 保存返回地址

    pushq %rax
    pushq %rdi
    pushq %rsi
    pushq %rdx
    pushq %r10
    pushq %r8
    pushq %r9

    mov %rax, %rdi       # syscall number
    mov %rdi, %rsi       # arg1
    mov %rsi, %rdx       # arg2
    mov %rdx, %rcx       # arg3
    mov %r10, %r8        # arg4
    mov %r8,  %r9        # arg5

    call syscall_handler

syscall_exit:
    popq %r9
    popq %r8
    popq %r10
    popq %rdx
    popq %rsi
    popq %rdi
    popq %rax

    popq %rcx
    popq %r11
    
    movq %gs:0, %r12
    movq %rsp, 32(%r12)  # 保存当前内核栈指针
    movq 40(%r12), %rsp  # 恢复用户栈指针
    swapgs
    sysretq
