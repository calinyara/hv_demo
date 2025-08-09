OUTPUT_FORMAT(elf64-littleaarch64)
OUTPUT_ARCH(aarch64)
ENTRY(_start)

SECTIONS
{
  . = 0x40080000; /* QEMU virt loads -kernel at 0x40080000 on aarch64 virt */

  .text : ALIGN(16) {
    KEEP(*(.text.boot))
    *(.text*)
  }

  .rodata : ALIGN(16) {
    *(.rodata*)
  }

  .data : ALIGN(16) {
    *(.data*)
  }

  .bss (NOLOAD) : ALIGN(16) {
    __bss_start = .;
    *(.bss*)
    *(COMMON)
    __bss_end = .;
  }

  /DISCARD/ : { *(.comment*) *(.note*) }
}


