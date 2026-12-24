# MorphDemo 4k: size-optimised ELF64 header + depacker (see src/common/stub.S for the readable version).
# Same model family (context mixing with online-trained weights), but without a counter limit and with every
# constant taken from the x87 constant ROM or from bytes that already exist in the ELF header.
#  - the first program header overlaps the end of the ELF header, and two header fields double as constants
#  - the dynamic section sits at the very end of the 4096-byte file: its DT_DEBUG value and DT_NULL
#    terminator are the zero bytes the kernel maps behind the file
.intel_syntax noprefix
.include "params.inc"        # NMODELS, OUTLEN, HK
BASE = 0x400000
OUT  = 0x810000-OUTLEN       # the program ends on a 64K boundary : end test is 'inc di / jnz'
WTS  = 0x08000000            # weights; counters live at 2*WTS + 29 bit hash
MEMTOP = 0x30010000
.text
.globl _start
hdr:
 .byte 0x7f; .ascii "ELF"; .byte 2,1,1,0
 .quad 0                                   # EI_ABIVERSION/padding
 .short 2,62; .long 1; .quad _start; .quad ph-hdr
 .quad 0                                   # no section headers
 .long 0
 .short 64,56
ph: .short 3,0                             # e_phnum = 3 doubles as p_type = PT_INTERP(3)
 .long 0
 .quad interp-hdr, interp, interp
lrdiv: .quad interpend-interp              # = 28 : learning rate divisor
 .quad interpend-interp, 1
 .long 1,7; .quad 0, BASE
 .quad 0
 .quad 4096, MEMTOP-BASE, 0x1000
 .long 2
six: .long 6                               # p_flags = 6 : initial weight 1/6
 .quad dyn-hdr, dyn, dyn, 65, 80, 8
masks: .include "masks.inc"
s2: .asciz "libGL.so.1"
s1: .asciz "libSDL2-2.0.so.0"
interp: .asciz "/lib64/ld-linux-x86-64.so.2"
interpend:
_start:
 mov edi, OUT
 mov edx, WTS
 mov ebx, edx
 push 1
 pop rbp                     # range
 xor r8d, r8d                # code
 xor r9d, r9d                # bit position
byteloop:
 mov byte ptr [rdi], 1
bitloop:
 mov bh, [rdi]               # weight set 1 : partial byte
 push NMODELS
 pop rcx
 fldz
model:
 mov dh, [rcx+masks-1]
 mov eax, edx
 mov esi, edi
1: xor al, [rsi]
 imul eax, eax, HK
2: dec esi
 add dh, dh
 jc 1b
 jnz 2b
 shr eax, 3
 and al, -16
 lea eax, [rax+rdx*2]
 push rax                    # counter {q, n, s}
 mov dh, [rdi-1]             # weight set 2 : previous byte
 fld1
 fld1
 fadd dword ptr [rax]
 fld1
 fsub dword ptr [rax]
 fdivp
 fyl2x                       # log-odds
 fst dword ptr [rax+8]
 fld1
 fadd dword ptr [rbx+rcx*4]
 fadd dword ptr [rdx+rcx*4+64]
 fmulp
 faddp
 loop model
 fidiv word ptr [rip+six]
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
 fdivrp                      # p = 1/(1+2^x)
 jmp renorm
hop: jmp bitloop
shiftin:
 bt dword ptr [rip+stream], r9d
 adc r8d, r8d
 inc r9d
 add ebp, ebp
renorm:
 test ebp, ebp
 jns shiftin
 push rbp
 fild qword ptr [rsp]
 fmul st(0), st(1)
 fistp qword ptr [rsp]
 pop rax
 cmp r8d, eax
 jb 3f
 sub r8d, eax
 sub ebp, eax
 xchg eax, ebp
3: xchg eax, ebp
 sbb esi, esi                # -1 when the bit is 1
 push rsi
 fiadd dword ptr [rsp]
 fidiv word ptr [rip+lrdiv]
 or esi, 1
 pop rax
 push rsi
 fild dword ptr [rsp]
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
 fadd dword ptr [rdx+rcx*4+64]
 fstp dword ptr [rdx+rcx*4+64]
 fld1
 fadd dword ptr [rax+4]
 fst dword ptr [rax+4]
 fldlg2
 faddp
 fld st(2)
 fsub dword ptr [rax]
 fdivrp
 fadd dword ptr [rax]
 fstp dword ptr [rax]
 cmp cl, NMODELS
 jne update
 fcompp
 add esi, esi
 rcl byte ptr [rdi], 1
 jnc hop
 inc di
 mov byte ptr [rdi], 1
 jnz hop
 jmp OUT
stream: .incbin "packed.bin"
streamend:
 .org hdr+4096-65
dyn: .quad 1, s1-hdr, 1, s2-hdr, 5, BASE, 6, 0
 .byte 21                    # DT_DEBUG; its value is at dyn+72 = BASE+4096+7
