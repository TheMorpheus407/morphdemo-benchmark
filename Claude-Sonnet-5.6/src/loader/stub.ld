SECTIONS {
  . = 0x400000;
  .text : { *(.text) }
  /DISCARD/ : { *(.note.*) *(.eh_frame) }
}
