OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

KERNEL_STACK_SIZE = 0x4000;

SECTIONS
{
  /* GRUB 加载地址 */
  /* 引导部分放在低地址 */
  . = 1M;
  .boot ALIGN(4K) : AT(0x100000) {
    KEEP(*(.multiboot2_header))
    *(.text.boot)
    *(.data.boot)
    *(.rodata.boot)
    *(.bss.boot)
    PROVIDE(kernel_stack_top_phys = stack + KERNEL_STACK_SIZE);
  }
  _boot_phys_end = (LOADADDR(.boot) + SIZEOF(.boot) + 0xFFF) & ~0xFFF;
  

  . = 0xFFFFFFFF80000000 + SIZEOF(.boot);
  /* 内核64位启动代码 */
  .text ALIGN(4K) : AT(_boot_phys_end){
      *(.text)
  }
  _text_phys_end = (LOADADDR(.text) + SIZEOF(.text) + 0xFFF) & ~0xFFF;

  /* . = 0xFFFF880000000000 + _text_phys_end; */
  /* 常量数据 */
  .rodata ALIGN(4K) : AT(_text_phys_end) {
    *(.rodata)
  }
    _rodata_phys_end = (LOADADDR(.rodata) + SIZEOF(.rodata) + 0xFFF) & ~0xFFF;

  /* . = 0xFFFF880000000000 + _rodata_phys_end; */
  /* 只读字符串（比如 halt message） */
  .data ALIGN(4K) : AT(_rodata_phys_end){
    *(.data)
  }
  _data_phys_end = (LOADADDR(.data) + SIZEOF(.data) + 0xFFF) & ~0xFFF;

  /* . = 0xFFFF880000000000 + _data_phys_end; */
  .bss ALIGN(4K) (NOLOAD) : AT(_data_phys_end) {
    *(.bss)
    *(COMMON)
  }
  _bss_phys_end = (LOADADDR(.bss) + SIZEOF(.bss) + 0xFFF) & ~0xFFF;

  /* 这个符号表示内核结束地址 */
  PROVIDE(_kernel_phys_end = _bss_phys_end);
  
  /* 丢弃无用段 */
  /DISCARD/ : {
    *(.eh_frame)
    *(.eh_frame_hdr)
    *(.comment)
    *(.note*)
    *(.gnu.*)
    *(.interp)
    *(.eh_frame*)
    /* *(.debug*) */
    *(.GCC.command.line)
    *(.gcc_except_table)
    *(.CTF)
  }
}
