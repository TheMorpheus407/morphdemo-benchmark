OUTPUT_FORMAT(binary)
SECTIONS { . = 0x400000; .text : { *(.text*) } /DISCARD/ : { *(*) } }
