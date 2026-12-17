SECTIONS
{
    . = entry_address;
    .packed : {
        *(.start)
        *(.text*)
        *(.rodata*)
        stream = .;
    }
    /DISCARD/ : { *(.comment .note* .eh_frame* .data* .bss*) }
}
