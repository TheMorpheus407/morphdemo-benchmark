OUTPUT_FORMAT(elf64-x86-64)
ENTRY(_start)
PHDRS
{
    load PT_LOAD FILEHDR PHDRS FLAGS(5);
    stack PT_GNU_STACK FLAGS(6);
}
SECTIONS
{
    . = 0x400000 + SIZEOF_HEADERS;
    .text : { *(.text._start) *(.text*) } :load
    .rodata : { *(.rodata*) } :load
    /DISCARD/ : { *(*) }
}
