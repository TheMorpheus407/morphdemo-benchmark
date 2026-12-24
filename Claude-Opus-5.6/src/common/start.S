# payload entry: resolve all imports by CRC-32C of their names (walking ld.so's link_map), then run the demo
.intel_syntax noprefix
.section .start,"ax"
.globl _start
_start:
 mov rbx, [DT_DEBUG_VALUE]    # struct r_debug, filled in by ld.so
 mov rbx, [rbx+8]             # link_map of the executable
 mov rbx, [rbx+24]            # -> vdso (unrelocated dynamic section, skipped)
 mov esi, offset import_hashes
 mov edi, offset I
1: lodsd
 test eax, eax
 jz 9f
 xchg r9d, eax
 mov rbp, rbx
2: mov rbp, [rbp+24]          # next library
 mov rcx, [rbp+112]           # l_info[DT_SYMTAB]
 mov rcx, [rcx+8]
 mov r8, [rbp+104]            # l_info[DT_STRTAB]
 mov r8, [r8+8]
3: mov edx, [rcx]             # st_name
 add rdx, r8
 xor eax, eax
4: crc32 eax, byte ptr [rdx]
 inc rdx
 cmp byte ptr [rdx], 0
 jne 4b
 cmp eax, r9d
 jne 5f
 mov rax, [rcx+8]             # st_value, 0 for undefined references
 test rax, rax
 jnz 6f
5: add rcx, 24
 cmp rcx, r8                  # .dynstr directly follows .dynsym
 jb 3b
 jmp 2b
6: add rax, [rbp]
 stosq
 jmp 1b
9: call demo_main
 xor edi, edi
 mov eax, 231                 # exit_group(0)
 syscall
