.code64
.globl switch_to
switch_to:
  // xchg %bx, %bx
  pushq %rbp
  movq %rsp, %rbp

  pushq %rbx
  pushq %rsi
  pushq %rdi

  movq %rsp, (%rdi)   # 保存当前栈指针到 *old_rsp_ptr
  movq (%rsi), %rsp     # 切换到新栈

  popq %rdi
  popq %rsi
  popq %rbx
  popq %rbp
  ret
