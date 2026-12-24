ENTRY(_start)
SECTIONS {
  . = 0x800000;
  .payload : { *(.start) *(.text.main) *(.text*) *(.rodata*) *(.data*) }
  .bss (NOLOAD) : { *(.bss*) *(COMMON) }
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.gnu*) }
}
