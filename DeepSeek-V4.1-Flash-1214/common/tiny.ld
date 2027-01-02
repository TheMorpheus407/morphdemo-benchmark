/* Single RWX PT_LOAD tiny-ELF linker script (see SPEC self-contained rules). */
PHDRS {
  interp PT_INTERP FLAGS(4);
  load PT_LOAD FILEHDR PHDRS FLAGS(7);
  dynamic PT_DYNAMIC FLAGS(6);
  stack PT_GNU_STACK FLAGS(6);
}
SECTIONS {
  . = 0x400000 + SIZEOF_HEADERS;
  .interp : { *(.interp) } :load :interp
  .hash : { *(.hash) } :load
  .gnu.hash : { *(.gnu.hash) } :load
  .dynsym : { *(.dynsym) } :load
  .dynstr : { *(.dynstr) } :load
  .rela.plt : { *(.rela.plt) } :load
  .rela.dyn : { *(.rela.dyn) } :load
  .plt : { *(.plt) *(.plt.*) } :load
  .text : { *(.text*) } :load
  .rodata : { *(.rodata*) } :load
  .data : { *(.data*) } :load
  .got : { *(.got*) } :load
  .dynamic : { *(.dynamic) } :load :dynamic
  .bss : { *(.bss*) *(COMMON) } :load
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.gcc_except_table*) }
}
