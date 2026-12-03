ENTRY(_start)
PHDRS {
  all PT_LOAD FILEHDR PHDRS FLAGS(7);
  dyn PT_DYNAMIC;
  interp PT_INTERP;
}
SECTIONS {
  . = 0x400000 + SIZEOF_HEADERS;
  .interp : { *(.interp) } :interp :all
  .gnu.hash : { *(.gnu.hash) } :all
  .dynsym : { *(.dynsym) } :all
  .dynstr : { *(.dynstr) } :all
  .gnu.version : { *(.gnu.version) } :all
  .gnu.version_r : { *(.gnu.version_r) } :all
  .rela.dyn : { *(.rela.dyn) } :all
  .rela.plt : { *(.rela.plt) } :all
  .plt : { *(.plt) } :all
  .text : { *(.text*) } :all
  .rodata : { *(.rodata*) *(.pay) } :all
  .data : { *(.data*) } :all
  .dynamic : { *(.dynamic) } :all :dyn
  .got : { *(.got) *(.got.plt) } :all
  .bss : { *(.bss*) } :all
  /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) *(.init*) *(.fini*) }
}
