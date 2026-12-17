ENTRY(_start)
PHDRS {
    headers PT_PHDR PHDRS;
    interp PT_INTERP;
    code PT_LOAD FILEHDR PHDRS FLAGS(5);
    data PT_LOAD FLAGS(6);
    dynamic PT_DYNAMIC FLAGS(6);
    stack PT_GNU_STACK FLAGS(6);
}
SECTIONS {
    . = 0x400000 + SIZEOF_HEADERS;
    .interp : { *(.interp) } :code :interp
    .gnu.hash : { *(.gnu.hash) } :code
    .dynsym : { *(.dynsym) } :code
    .dynstr : { *(.dynstr) } :code
    .gnu.version : { *(.gnu.version) } :code
    .gnu.version_r : { *(.gnu.version_r) } :code
    .rela.dyn : { *(.rela*) } :code
    .text : { *(.text*) *(.rodata*) } :code
    . = ALIGN(0x1000);
    .dynamic : { *(.dynamic) } :data :dynamic
    .got : { *(.got*) } :data
    .data : { *(.data*) } :data
    .bss (NOLOAD) : { *(.bss*) } :data
    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) }
}
