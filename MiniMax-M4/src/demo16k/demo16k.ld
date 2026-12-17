/* demo16k.ld -- minimal ELF layout for the 16384 byte production.
 *
 * Same shape as the 4k one: everything lives in ONE page relative PT_LOAD,
 * the delay lines and the reverb simply extend p_memsz beyond p_filesz, and
 * tools/elfmin.py removes the bytes that the loader does not need.
 *
 * .rodata uses SUBALIGN(1): the 32 byte alignment that gcc gives const
 * arrays would only cost padding, and nothing in the production needs it.
 * .rodata.cst16 gets a section of its own instead, because the synthesizer
 * negates floats with an aligned xorps against it and that constant has to
 * keep its 16 byte alignment through tools/elfmin.py.  The packed shaders go
 * last so that .rodata ends exactly at their terminator.
 */
ENTRY(_start)

PHDRS
{
  seg PT_LOAD FILEHDR PHDRS FLAGS(7);
  ip  PT_INTERP FLAGS(5);
  dyn PT_DYNAMIC FLAGS(6);
}

SECTIONS
{
  . = 0x10000 + SIZEOF_HEADERS;

  .interp   : { *(.interp) } :seg :ip
  .hash     : { *(.hash) } :seg
  .dynsym   : { *(.dynsym) } :seg
  .dynstr   : { *(.dynstr) } :seg
  .rela.dyn : { *(.rela.dyn) } :seg
  .dynamic  : { *(.dynamic) } :seg :dyn
  .got      : { *(.got) } :seg
  .text     : { *(.text .text.*) } :seg
  .rodata16 : { *(.rodata.cst16) } :seg
  .rodata   : SUBALIGN(1) { *(.rodata.cst8) *(.rodata.cst4)
                            *(.rodata.str1.1) *(.rodata) *(.rodata.shader) } :seg
  .data     : { *(.data .data.*) } :seg
  .got.plt  : { *(.got.plt) } :seg
  .bss      : { *(.bss .bss.*) *(COMMON) } :seg

  /DISCARD/ : { *(.note*) *(.eh_frame*) *(.comment) *(.gnu.version*) *(.plt*)
                *(.init*) *(.fini*) *(.dynbss*) }
}
