# Self-unpacking dynamic ELF64 executable with hand-made headers.
#
# ld.so loads libSDL2 (and with it libc) and stores r_debug in DT_DEBUG.
# _start unpacks the context-mixed payload (see pack.c) to PAYLOAD and calls
# it with the r_debug pointer in rdi; the payload resolves SDL itself.
# Needs AVX-512 BW/DQ/VL and FMA (the reference host's Zen 5 has them).
#
# The program headers overlap the ELF header, the dynamic table overlaps the
# program headers, and the set-up code and model masks sit in fields that the
# kernel and ld.so ignore.
#
# Parameters come from params.inc and masks.bin, both written by the packer.

.intel_syntax noprefix
.include "params.inc"

.equ BASE, 0x400000
.equ PAYLOAD, 0x500000
.equ TABLE, 0x20000000          # 2^22 context slots of two byte counters
.equ IND_BASE, 64               # indirect table (inside the counter table)
.equ MEMEND, TABLE + (2 << 22) + 0x10000

.text                           # raw binary output: flags live in phdr
ehdr:
    .byte 0x7f, 'E', 'L', 'F', 2, 1, 1, 0
frag1:                          # e_ident[8..15]
    mov esi, TABLE
    jmp frag2
    .org ehdr + 16
    .short 2, 62                # ET_EXEC, x86-64
eta_const:                      # e_version
    .long ETA_BITS              # minus the mixer learning rate
    .quad BASE + (frag1 - ehdr) # e_entry
    .quad phdr - ehdr           # e_phoff
masks:                          # e_shoff, e_flags, e_ehsize
    .incbin "masks.bin"
    .org ehdr + 54
    .short 56                   # e_phentsize
phdr:                           # PT_INTERP; p_type doubles as e_phnum = 3
    .long 3, 0
    .quad interp - ehdr
    .quad BASE + (interp - ehdr)
frag2:                          # p_paddr
    mov r14d, PAYLOAD
    jmp frag3
    .org ehdr + 88
    .quad interp_end - interp   # p_filesz
dynamic:                        # p_memsz, p_align, then the PT_LOAD header
    .quad 21                    # DT_DEBUG
debug:
    .quad 0
    .long 1, 7                  # PT_LOAD, RWX       (tag ignored by ld.so)
    .quad 0                     # p_offset
    .quad BASE                  # p_vaddr            (tag ignored)
frag3:                          # p_paddr
    mov ebp, BASE + (masks - ehdr)
    jmp frag4
    .org ehdr + 144
    .quad file_end - ehdr       # p_filesz           (tag ignored)
    .quad MEMEND - BASE         # p_memsz
    .quad 1                     # p_align          = DT_NEEDED
    .long 2, 0                  # PT_DYNAMIC, flags; as value: strtab offset 2
    .quad 6                     # p_offset         = DT_SYMTAB (must exist)
    .quad BASE + (dynamic - ehdr)   # p_vaddr
    .quad 5                     # p_paddr          = DT_STRTAB
    .quad BASE + (strtab - 2 - ehdr)    # p_filesz
    .quad 0                     # p_memsz          = DT_NULL
frag4:                          # p_align
    push 1
    pop r8                      # decoder range
    jmp frag5
    .org ehdr + 224
interp:
    .asciz "/lib64/ld-linux-x86-64.so.2"
interp_end:
strtab:
    .asciz "libSDL2-2.0.so.0"

# ---------------------------------------------------------------- unpack ----
# rbp: model masks            rsi: counter table, mixer weights at its start
# r8/r9: arithmetic decoder range/value      r15: input bit position from rbp
# r10: context history    rbx: partial byte with a leading 1    r14: output
frag5:
    xor r9d, r9d
    xor r10d, r10d
    mov r15d, (packed - masks) * 8
byte_loop:
    push 1
    pop rbx
bit_loop:
    xorps xmm0, xmm0
    push NMODELS - 1
    pop rdi
model_loop:
    kmovb k1, byte ptr [rbp + rdi]
    vpmovm2b xmm1, k1           # 0x00/0xff byte mask
    vmovq rax, xmm1
    and rax, r10
    mov edx, edi                # seed: model number and partial byte
    mov dh, bl
    crc32 rdx, rax
    shr edx, 10
    push rdx                    # slot
    movzx eax, byte ptr [rsi + rdx * 2]
    movzx ecx, byte ptr [rsi + rdx * 2 + 1]
    lea eax, [rax + rax * KSCALE + 1]
    lea ecx, [rcx + rcx * KSCALE + 1]
    cvtsi2ss xmm1, ecx
    cvtsi2ss xmm2, eax
    psubd xmm1, xmm2            # difference of float bit patterns:
    cvtdq2ps xmm1, xmm1         # ~ log2(n1/n0) scaled by 2^23
    movd eax, xmm1
    push rax                    # stretched input
    vfmadd231ss xmm0, xmm1, dword ptr [rsi + rdi * 4]
    dec edi
    jns model_loop

    cvtss2si ecx, xmm0          # squash: p(1) = 1 / (1 + 2^-x)
    mov eax, 0x3f800000
    movd xmm2, eax
    sub eax, ecx
    movd xmm1, eax
    addss xmm1, xmm2
    divss xmm2, xmm1
1:  test r8d, r8d               # renormalise the decoder
    js 2f
    add r8d, r8d
    bt [rbp], r15d
    adc r9d, r9d
    inc r15d
    jmp 1b
2:  cvtsi2ss xmm1, r8
    mulss xmm1, xmm2
    cvttss2si rax, xmm1
    dec eax                     # split point, strictly inside the range
    sub r8d, eax
    sub r9d, eax
    jae 3f                      # value >= split: the bit is zero
    add r9d, eax                # (sets carry: the bit is one)
    mov r8d, eax
3:  sbb ecx, ecx                # ecx = -bit
    adc ebx, ebx

    cvtsi2ss xmm1, ecx
    addss xmm1, xmm2
    mulss xmm1, [rbp + (eta_const - masks)]    # (bit - p) * eta
train:
    inc edi                     # edi was -1
    pop rax
    movd xmm2, eax
    vfmadd213ss xmm2, xmm1, dword ptr [rsi + rdi * 4]
    movss [rsi + rdi * 4], xmm2
    pop rdx
    lea edx, [rsi + rdx * 2]
    sub edx, ecx                # counter of the observed bit
    inc byte ptr [rdx]
    xor dl, 1
    cmp byte ptr [rdx], LIMIT
    jbe 4f
    shr byte ptr [rdx]
    inc byte ptr [rdx]
4:  cmp edi, NMODELS - 1
    jb train
    test bh, bh
    jz bit_loop

    mov [r14], bl               # emit the byte, slide the contexts
    shld rax, r10, 16           # al: word hash, ah: indirect byte
    movzx edx, r10w             # previous two bytes
    mov [rsi + rdx + IND_BASE], bl
    shl r10, 8
    mov r10b, bl
    movzx edx, r10w
    shl r10, 16
    add al, bl
    imul eax, eax, 37           # hash of the current word
    sub bl, 'a'
    cmp bl, 26
    jb 5f
    xor eax, eax
5:  mov ah, [rsi + rdx + IND_BASE]
    shrd r10, rax, 16           # bytes 0..5 history, 6 word, 7 indirect
    inc r14d
.if USIZE > 0xffff
    cmp r14d, PAYLOAD + USIZE
.else
    cmp r14w, USIZE             # PAYLOAD's low half is zero
.endif
    jne byte_loop

.if DUMP
    mov eax, 1                  # test build: write the payload and exit
    mov edi, 1
    mov esi, PAYLOAD
    mov edx, USIZE
    syscall
    mov eax, 60
    xor edi, edi
    syscall
.endif
    mov rdi, [rip + debug]
    call PAYLOAD

packed:
    .incbin "packed.bin"
file_end:
