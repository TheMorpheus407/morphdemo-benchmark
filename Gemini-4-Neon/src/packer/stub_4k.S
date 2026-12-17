/*
 * Ultra-tiny pure x86-64 LZMA1 self-extracting stub (lc=0, lp=0, pb=0).
 * Unpacks embedded raw LZMA1 stream into an anonymous memfd and executes it
 * via execveat(AT_EMPTY_PATH). Pure Linux syscalls, zero external libraries.
 */
.intel_syntax noprefix
.text
.globl _start

.equ O_MATCH,   0       /* 12 */
.equ O_REP,     12      /* 12 */
.equ O_REPG0,   24      /* 12 */
.equ O_REPG1,   36      /* 12 */
.equ O_REPG2,   48      /* 12 */
.equ O_REP0L,   60      /* 12 */
.equ O_ALIGN,   72      /* 16 */
.equ O_SPEC,    88      /* 128 */
.equ O_PSLOT,   216     /* 256 */
.equ O_LEN,     472     /* 274 */
.equ O_RLEN,    746     /* 274 */
.equ O_LIT,     1020    /* 768 (lc=0) */
.equ NPROBS,    2048

/*
 * Stack [rsp]:
 *   +0..15: rep0..rep3 (4 dwords)
 *   +16:    state (dword)
 *   +24:    out_base
 *   +32:    unpacked_size
 *   +40:    argv
 *   +48:    envp
 */

_start:
    pop     rax
    mov     rcx, rsp
    lea     rdx, [rcx + rax*8 + 8]
    sub     rsp, 56
    mov     [rsp + 40], rcx
    mov     [rsp + 48], rdx

    lea     rsi, [rip + payload_meta]
    lodsd
    mov     [rsp + 32], rax
    push    rsi

    lea     rsi, [rax + 8192]
    xor     edi, edi
    push    3
    pop     rdx
    push    0x22
    pop     r10
    push    -1
    pop     r8
    xor     r9d, r9d
    push    9
    pop     rax
    syscall

    mov     rbp, rax
    mov     rdi, rax
    mov     ecx, NPROBS
    mov     ax, 1024
    rep     stosw                   /* rdi = out_base */
    mov     [rsp + 32], rdi
    mov     r12, rdi
    add     r12, [rsp + 40]         /* out_end */

    pop     rsi
    push    rdi
    push    1
    pop     rax
    lea     rdi, [rsp + 8]
    push    4
    pop     rcx
    rep     stosd
    and     dword ptr [rdi], 0
    pop     rdi

    inc     rsi
    lodsd
    bswap   eax
    mov     r8d, eax
    xor     ebx, ebx
    dec     ebx

.main:
    cmp     rdi, r12
    jae     .done
    xor     eax, eax
    call    dec_st
    jnz     .match

    /* === LITERAL (lc=0) === */
    push    1
    pop     r10
    cmp     dword ptr [rsp + 16], 7
    jb      .lnorm
    mov     eax, [rsp]
    neg     rax
    movzx   ecx, byte ptr [rdi + rax]
.lml:
    shl     ecx, 1
    mov     edx, ecx
    and     edx, 0x100
    lea     eax, [rdx + r10 + O_LIT + 0x100]
    push    rcx
    push    rdx
    call    dec_i
    pop     rdx
    pop     rcx
    lea     r10d, [r10*2 + rax]
    shr     edx, 8
    cmp     edx, eax
    jne     .lnchk
    cmp     r10d, 0x100
    jb      .lml
    jmp     .lst
.lnchk:
    cmp     r10d, 0x100
    jae     .lst
.lnorm:
    lea     eax, [r10 + O_LIT]
    call    dec_i
    lea     r10d, [r10*2 + rax]
    cmp     r10d, 0x100
    jb      .lnorm
.lst:
    mov     al, r10b
    stosb
    mov     eax, [rsp + 16]
    lea     rdx, [rip + lit_st]
    movzx   eax, byte ptr [rdx + rax]
    mov     [rsp + 16], eax
    jmp     .main

.match:
    push    O_REP
    pop     rax
    call    dec_st
    jnz     .rep

    /* === NORMAL MATCH === */
    mov     al, 7
    call    set_st
    mov     eax, O_LEN
    call    dec_len
    mov     r10d, eax
    cmp     eax, 3
    jbe     .l2p
    push    3
    pop     rax
.l2p:
    shl     eax, 6
    add     eax, O_PSLOT
    push    6
    pop     rcx
    clc
    call    dec_tree
    cmp     eax, 4
    jb      .dok
    mov     ecx, eax
    shr     ecx, 1
    dec     ecx
    mov     edx, eax
    and     edx, 1
    or      edx, 2
    shl     edx, cl
    cmp     eax, 14
    jae     .d14
    mov     r9d, edx
    sub     r9d, eax
    lea     eax, [r9 + O_SPEC]
    push    rdx
    stc
    call    dec_tree
    pop     rdx
    add     eax, edx
    jmp     .dok
.d14:
    sub     ecx, 4
    push    rdx
    xor     edx, edx
.dd0:
    call    norm
    shr     ebx, 1
    add     edx, edx
    cmp     r8d, ebx
    jb      .dd1
    sub     r8d, ebx
    inc     edx
.dd1:
    loop    .dd0
    shl     edx, 4
    pop     rax
    add     edx, eax
    push    rdx
    push    O_ALIGN
    pop     rax
    push    4
    pop     rcx
    stc
    call    dec_tree
    pop     rdx
    add     eax, edx
.dok:
    inc     eax
    jz      .done
    push    3
    pop     rcx
    call    rot_ins
    jmp     .copy

.rep:
    /* Loop j = 0..2 testing O_REPG0, O_REPG1, O_REPG2 */
    xor     ecx, ecx
.rloop:
    imul    eax, ecx, 12
    add     eax, O_REPG0
    push    rcx
    call    dec_st_p1
    pop     rcx
    jz      .rfound
    inc     ecx
    cmp     ecx, 3
    jb      .rloop
.rfound:
    test    ecx, ecx
    jnz     .rshift
    push    O_REP0L
    pop     rax
    call    dec_st
    jnz     .rlong
    mov     al, 9
    call    set_st
    mov     eax, [rsp]
    neg     rax
    mov     al, [rdi + rax]
    stosb
    jmp     .main

.rshift:
    mov     eax, [rsp + rcx*4]
    call    rot_ins

.rlong:
    mov     al, 8
    call    set_st
    mov     eax, O_RLEN
    call    dec_len
    mov     r10d, eax

.copy:
    lea     ecx, [r10 + 2]
    mov     eax, [rsp]
    neg     rax
    push    rsi
    lea     rsi, [rdi + rax]
    rep     movsb
    pop     rsi
    jmp     .main

rot_ins:
    xor     edx, edx
.ril:
    xchg    [rsp + rdx*4 + 8], eax
    inc     edx
    cmp     edx, ecx
    jbe     .ril
    ret

/* ================= COMPACT HELPERS ================= */
set_st:
    movzx   eax, al
    cmp     dword ptr [rsp + 24], 7
    jb      .ss0
    add     eax, 3
    cmp     eax, 11
    jbe     .ss0
    dec     eax
.ss0:
    mov     [rsp + 24], eax
    ret

dec_st_p1:
    add     eax, [rsp + 32]         /* extra 8B from push rcx */
    jmp     dec_i
dec_st:
    add     eax, [rsp + 24]
dec_i:
    lea     r11, [rbp + rax*2]
    call    norm
    mov     eax, ebx
    shr     eax, 11
    movzx   edx, word ptr [r11]
    imul    eax, edx
    cmp     r8d, eax
    jae     .db1
    mov     ebx, eax
    mov     eax, 2048
    sub     eax, edx
    shr     eax, 5
    add     edx, eax
    mov     [r11], dx
    xor     eax, eax
    ret
.db1:
    sub     ebx, eax
    sub     r8d, eax
    mov     eax, edx
    shr     eax, 5
    sub     edx, eax
    mov     [r11], dx
    xor     eax, eax
    inc     eax
    ret

norm:
    cmp     ebx, 0x01000000
    jae     .n0
    shl     ebx, 8
    shl     r8d, 8
    lodsb
    or      r8b, al
.n0:
    ret

/* Unified BitTree (CF=0) / ReverseBitTree (CF=1): eax=base_idx, ecx=numBits */
dec_tree:
    push    r10
    push    r9
    setc    dl                      /* dl = is_rev */
    movzx   edx, dl
    push    rdx                     /* [rsp+8] = is_rev */
    push    rcx                     /* [rsp+0] = numBits */
    mov     r9d, eax
    push    1
    pop     r10
    xor     ecx, ecx                /* i = 0 */
    xor     edx, edx                /* rev_acc = 0 */
.dt0:
    push    rdx
    lea     eax, [r9 + r10]
    call    dec_i
    pop     rdx
    lea     r10d, [r10*2 + rax]
    shl     eax, cl
    or      edx, eax
    inc     ecx
    cmp     ecx, [rsp]
    jb      .dt0
    pop     rcx                     /* numBits */
    pop     rax                     /* is_rev */
    test    eax, eax
    jnz     .dt_rev
    mov     eax, 1
    shl     eax, cl
    sub     r10d, eax
    mov     edx, r10d
.dt_rev:
    mov     eax, edx
    pop     r9
    pop     r10
    ret

dec_len:
    push    rax
    call    dec_i
    pop     rdx
    lea     eax, [rdx + 2]
    push    3
    pop     rcx
    jz      .dl_go
    push    rdx
    lea     eax, [rdx + 1]
    call    dec_i
    pop     rdx
    jnz     .dl2
    lea     eax, [rdx + 10]
    push    3
    pop     rcx
    push    8
    jmp     .dl_add
.dl2:
    lea     eax, [rdx + 18]
    push    8
    pop     rcx
    push    16
.dl_add:
    clc
    call    dec_tree
    pop     rdx
    add     eax, edx
    ret
.dl_go:
    clc
    jmp     dec_tree

.done:
    lea     r12, [rip + zstr]
    mov     rdi, r12
    push    1
    pop     rsi
    mov     eax, 319
    syscall
    mov     ebx, eax
    mov     rsi, [rsp + 24]
    mov     rdx, [rsp + 32]
.wl:
    mov     edi, ebx
    push    1
    pop     rax
    syscall
    add     rsi, rax
    sub     rdx, rax
    jnz     .wl
    mov     edi, ebx
    mov     rsi, r12
    mov     rdx, [rsp + 40]
    mov     r10, [rsp + 48]
    mov     r8d, 0x1000
    mov     eax, 322
    syscall

lit_st:
    .byte   0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 4, 5
zstr:
    .byte   0
payload_meta:
