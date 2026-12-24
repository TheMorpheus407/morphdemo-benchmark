/* Flat image of the payload: entry code first, then code, read-only data and
 * data.  .bss follows and is not stored (the loader maps it zeroed). */
OUTPUT_FORMAT("elf64-x86-64")
SECTIONS {
  . = PAYLOAD_ADDR;
  .payload : { KEEP(*(.text.entry)) *(.text .text.*) *(.rodata .rodata.*) *(.data .data.*) }
  .bss (NOLOAD) : { *(.bss .bss.*) *(COMMON) }
  /DISCARD/ : { *(.eh_frame) *(.note.*) *(.comment) *(.gnu.*) }
}
