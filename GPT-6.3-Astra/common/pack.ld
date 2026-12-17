OUTPUT_FORMAT(binary)
SECTIONS {
 . = 0x400078;
 .start 0x400078 : { *(.start) *(.text*) *(.rodata*) *(.data*) }
 stream = .;
 . = ALIGN(0x100000);
 target = .;
 . += size;
 .bss (NOLOAD) : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(*) }
}
