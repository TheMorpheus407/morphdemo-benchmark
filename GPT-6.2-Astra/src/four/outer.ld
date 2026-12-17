ENTRY(_start)
PHDRS {
    code PT_LOAD FILEHDR PHDRS FLAGS(5);
    scratch PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 0x400000 + SIZEOF_HEADERS;
    .text : { *(.text*) *(.rodata*) } :code
    . = ALIGN(0x1000);
    .bss (NOLOAD) : { *(.bss*) } :scratch
    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) }
}
