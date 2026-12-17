OUTPUT_FORMAT(binary)
SECTIONS {
 . = 0x400000;
 .text : { *(.head) *(.text*) *(.rodata*) *(.data*) }
 filesize = . - 0x400000;
 .bss : { *(.bss*) *(COMMON) }
 memsize = . - 0x400000;
 /DISCARD/ : { *(*) }
}
