/* demo4k.ld -- minimal ELF layout for the 4096 byte production.
 *
 * Everything lives in ONE page-relative PT_LOAD: the ELF header and the
 * program headers themselves, the dynamic linking information, the code, the
 * constants and the writable state.  The .bss of the delay line simply
 * extends p_memsz beyond p_filesz, so it costs no file space.
 *
 * No relro, no note sections, no unwind tables, no PLT and no GNU hash table
 * (--hash-style=sysv in the Makefile): a SysV hash table for a dozen imported
 * symbols is a quarter of the size.  tools/elfmin.py removes the remaining
 * bytes that the loader does not need.
 *
 * .rodata uses SUBALIGN(1): nothing in the production loads a constant with
 * an aligned vector instruction, so the 32 byte alignment that gcc gives
 * const arrays would only cost padding.  .rodata.cst16 gets a section of its
 * own so that a future one keeps its 16 byte alignment through
 * tools/elfmin.py.  The packed shader goes last so that .rodata ends exactly
 * at its terminator.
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
