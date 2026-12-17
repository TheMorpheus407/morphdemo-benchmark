ENTRY(demo)
SECTIONS
{
    . = 0;
    .payload : {
        *(.entry)
        *(.text*)
        *(.rodata*)
        *(.data*)
        *(.bss*)
    }
    /DISCARD/ : { *(.comment .note* .eh_frame*) }
}
