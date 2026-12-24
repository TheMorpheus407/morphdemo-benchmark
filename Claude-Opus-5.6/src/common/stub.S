# MorphDemo self-extracting ELF: hand-made ELF64 header + context-mixing depacker.
# The file is one RWX segment.  The kernel/ld.so see a normal dynamically linked executable
# (PT_INTERP, PT_LOAD, PT_DYNAMIC with two DT_NEEDED); _start unpacks the program into memory and jumps to it.
#
# Model: up to 16 contexts (bit mask over the 8 previous bytes, plus the partial byte), each owning an
# adaptive probability  q in (-1,1)  with a hit counter; log-odds are mixed by weights chosen as the sum of two
# sets (selected by the partial byte and by the previous byte) and trained online.  tools/pack.c mirrors this
# code operation by operation in 80-bit x87 arithmetic, so every rounding matches.
.intel_syntax noprefix
.include "params.inc"         # NMODELS, HMUL, OUTLEN, TBITS and the constants cW0/cLR/cLIM (written by tools/pack)
BASE = 0x400000
OUT  = 0x800000               # unpacked program (link address of the payload)
WTS  = 0x0F000000             # mixing weights, zero initialised
TBL  = 0x10000000             # counters {q, n, s, -}
MEMTOP = TBL + (16 << TBITS) + 0x1000
.text
.globl _start
hdr:
 .byte 0x7f; .ascii "ELF"; .byte 2,1,1,0; .quad 0
 .short 2,62; .long 1; .quad _start; .quad ph-hdr; .quad 0; .long 0; .short 64,56,3,64,0,0
ph:
 .long 3,4; .quad interp-hdr, interp, 0; .quad interpend-interp, interpend-interp, 1
 .long 1,7; .quad 0, BASE, 0; .quad FILESIZE, MEMTOP-BASE, 0x1000
 .long 2,6; .quad dyn-hdr, dyn, 0; .quad dynend-dyn, dynend-dyn, 8
interp: .asciz "/lib64/ld-linux-x86-64.so.2"
interpend:
s1: .asciz "libSDL2-2.0.so.0"
s2: .asciz "libGL.so.1"
dyn: .quad 1, s1-hdr, 1, s2-hdr, 5, BASE, 6, 0, 21
dbg: .quad 0                  # ld.so stores &_r_debug here; the payload reads it at a fixed address
 .quad 0,0
dynend:
masks: .include "masks.inc"
cW0: .cW0
cLR: .cLR
cQ:  .float 0.25
.if USELIM
cLIM: .cLIM
cTSC: .float 0.998
.endif
_start:
 mov edi, OUT
 xor ebp, ebp                 # bit position
 xor r10d, r10d               # code
 lea r9d, [rbp+1]             # range
byteloop:
 mov byte ptr [rdi], 1
bitloop:
 movzx ebx, byte ptr [rdi]
 movzx r8d, byte ptr [rdi-1]
 shl ebx, 6
 shl r8d, 6
 add ebx, WTS
 add r8d, WTS+0x4000
 fldz
 xor edx, edx
 push NMODELS
 pop rcx
model:
 mov dh, [rcx+masks-1]        # the context mask seeds the hash (bits 8-15), dl stays 0
 mov eax, edx
 mov esi, edi
hashin:
 xor al, [rsi]
 imul eax, eax, HMUL
hashskip:
 dec esi
 add dh, dh
 jc hashin
 jnz hashskip
 shr eax, 32-TBITS
 shl eax, 4
 add eax, TBL
 push rax
 fld1
 fld1
 fadd dword ptr [rax]
 fld1
 fsub dword ptr [rax]
 fdivp                        # (1+q)/(1-q)
 fyl2x
 fst dword ptr [rax+8]
 fld dword ptr [rbx+rcx*4]
 fadd dword ptr [r8+rcx*4]
 fadd dword ptr [cW0]
 fmulp
 faddp
 loop model
 # p(B) = 1/(1+2^x)
 fld st(0)
 frndint
 fsub st(1), st(0)
 fxch
 f2xm1
 fld1
 faddp
 fscale
 fstp st(1)
 fld1
 fadd st(1), st(0)
 fdivrp
 jmp renorm
shiftin:
 bt dword ptr [stream], ebp
 adc r10d, r10d
 inc ebp
 add r9d, r9d
renorm:
 test r9d, r9d
 jns shiftin
 shr r9d, 1                   # keep the range positive for fimul
 push r9
 fld st(0)
 fimul dword ptr [rsp]
 fistp dword ptr [rsp]
 pop rax
 add r9d, r9d
 add eax, eax
 cmp r10d, eax
 jb below
 sub r10d, eax
 sub r9d, eax
 xchg eax, r9d
below:
 xchg eax, r9d
 sbb edx, edx                 # -1 : B
 push rdx
 fiadd dword ptr [rsp]
 fmul dword ptr [cLR]
 or edx, 1
 mov [rsp], edx
 fild dword ptr [rsp]         # target for q
.if USELIM
 fmul dword ptr [cTSC]
.endif
 pop rax
 fxch
update:
 inc ecx
 pop rax
 fld dword ptr [rax+8]
 fmul st(0), st(1)
 fld st(0)
 fadd dword ptr [rbx+rcx*4]
 fstp dword ptr [rbx+rcx*4]
 fadd dword ptr [r8+rcx*4]
 fstp dword ptr [r8+rcx*4]
 fld dword ptr [rax+4]
 fld1
 faddp
.if USELIM
 fld dword ptr [cLIM]
 fcomi st(0), st(1)
 fcmovnb st(0), st(1)
 fstp st(1)
.endif
 fst dword ptr [rax+4]
 fadd dword ptr [cQ]
 fld st(2)
 fsub dword ptr [rax]
 fdivrp
 fadd dword ptr [rax]
 fstp dword ptr [rax]
 cmp ecx, NMODELS
 jne update
 fstp st(0)
 fstp st(0)
 add edx, edx
 rcl byte ptr [rdi], 1
 jnc bitloop
 inc edi
 cmp edi, OUT+OUTLEN
 jne byteloop
 mov eax, OUT
 jmp rax
stream: .incbin "packed.bin"
