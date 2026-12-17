/*
 * Ultra-compact pure x86-64 LZMA1 self-extracting stub (lp=0, pb=0, configurable lc).
 * Unpacks an embedded raw LZMA1 stream into an anonymous memfd and executes it
 * directly via execveat(AT_EMPTY_PATH). Zero external libraries or unpackers.
 */
.intel_syntax noprefix
.text
.globl _start

.equ OFF_ISMATCH,    0          /* 12 */
.equ OFF_ISREP,      12         /* 12 */
.equ OFF_ISREPG0,    24         /* 12 */
.equ OFF_ISREPG1,    36         /* 12 */
.equ OFF_ISREPG2,    48         /* 12 */
.equ OFF_ISREP0LONG, 60         /* 12 */
.equ OFF_ALIGN,      72         /* 16 */
.equ OFF_SPECPOS,    88         /* 128 */
.equ OFF_POSSLOT,    216        /* 256 */
.equ OFF_LEN,        472        /* 274 */
.equ OFF_REPLEN,     746        /* 274 */
.equ OFF_LITERAL,    1020       /* 0x300 << lc */
.equ TOTAL_PROBS,    8192

/*
 * Stack frame at [rsp] (r15 points to frame):
 *   +0..15: rep0..rep3 (4 dwords)
 *   +16: state (dword)
 *   +20: lc_shift = 8 - lc (byte)
 *   +24: out_base
 *   +32: unpacked_size
 *   +40: argv
 *   +48: envp
 *
 * Registers:
 *   r12 = src, r13 = out, r14 = out_end, r15 = frame
 *   rbp = probs, ebx = range, r8d = code
 */

_start:
    pop     rax
    mov     rsi, rsp
    lea     rdx, [rsi + rax*8 + 8]
    sub     rsp, 64
    mov     r15, rsp
    mov     [r15 + 40], rsi
    mov     [r15 + 48], rdx

    lea     r12, [rip + payload_meta]
    mov     esi, [r12]
    mov     [r15 + 32], rsi
    mov     al, 8
    sub     al, [r12 + 4]
    mov     [r15 + 20], al
    add     r12, 5

    /* mmap(0, unpacked_size + 32768, 3, 0x22, -1, 0) */
    add     rsi, 32768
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
    lea     r13, [rax + 16384]
    mov     [r15 + 24], r13
    lea     r14, [r13 + rsi - 32768]

    mov     rdi, rbp
    mov     ecx, TOTAL_PROBS
    mov     ax, 1024
    rep     stosw

    push    1
    pop     rax
    mov     rdi, r15
    push    4
    pop     rcx
    rep     stosd
    and     dword ptr [rdi], 0

    inc     r12
    mov     r8d, [r12]
    bswap   r8d
    add     r12, 4
    xor     ebx, ebx
    dec     ebx

.main:
    cmp     r13, r14
    jae     .done

    xor     eax, eax
    call    dec_st
    jnz     .match

    /* === LITERAL === */
    xor     eax, eax
    cmp     r13, [r15 + 24]
    je      .lp0
    movzx   eax, byte ptr [r13 - 1]
.lp0:
    mov     cl, [r15 + 20]
    shr     eax, cl
    imul    eax, eax, 0x300
    lea     rsi, [rbp + rax*2 + OFF_LITERAL*2]

    push    1
    pop     r10
    cmp     dword ptr [r15 + 16], 7
    jb      .lnorm

    mov     eax, [r15]
    neg     rax
    movzx   ecx, byte ptr [r13 + rax]
.lmloop:
    shl     ecx, 1
    mov     edx, ecx
    and     edx, 0x100
    lea     eax, [rdx + r10 + 0x100]
    lea     rdi, [rsi + rax*2]
    push    rcx
    push    rdx
    call    dec_bp
    pop     rdx
    pop     rcx
    lea     r10d, [r10*2 + rax]
    shr     edx, 8
    cmp     edx, eax
    jne     .lnchk
    cmp     r10d, 0x100
    jb      .lmloop
    jmp     .lstore

.lnchk:
    cmp     r10d, 0x100
    jae     .lstore
.lnorm:
    lea     rdi, [rsi + r10*2]
    call    dec_bp
    lea     r10d, [r10*2 + rax]
    cmp     r10d, 0x100
    jb      .lnorm

.lstore:
    mov     [r13], r10b
    inc     r13
    mov     eax, [r15 + 16]
    cmp     eax, 4
    jae     .ls4
    xor     eax, eax
    jmp     .lss
.ls4:
    sub     eax, 3
    cmp     eax, 7
    jb      .lss
    sub     eax, 3
.lss:
    mov     [r15 + 16], eax
    jmp     .main

.match:
    push    OFF_ISREP
    pop     rax
    call    dec_st
    jnz     .rep

    /* === NORMAL MATCH === */
    mov     al, 7
    call    set_st
    lea     rsi, [rbp + OFF_LEN*2]
    call    dec_len
    mov     r10d, eax
    cmp     eax, 3
    jbe     .l2p
    push    3
    pop     rax
.l2p:
    shl     eax, 6
    lea     rdi, [rbp + rax*2 + OFF_POSSLOT*2]
    push    6
    pop     rcx
    call    dec_bt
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
    mov     esi, edx
    sub     esi, eax
    lea     rdi, [rbp + rsi*2 + OFF_SPECPOS*2]
    push    rdx
    call    dec_rbt
    pop     rdx
    add     eax, edx
    jmp     .dok
.d14:
    sub     ecx, 4
    push    rdx
    call    dec_dir
    shl     eax, 4
    pop     rdx
    add     edx, eax
    push    rdx
    lea     rdi, [rbp + OFF_ALIGN*2]
    push    4
    pop     rcx
    call    dec_rbt
    pop     rdx
    add     eax, edx
.dok:
    inc     eax
    jz      .done
    /* Shift rep0..rep3 via xchg chain */
    xchg    [r15], eax
    xchg    [r15 + 4], eax
    xchg    [r15 + 8], eax
    mov     [r15 + 12], eax
    jmp     .copy

.rep:
    push    OFF_ISREPG0
    pop     rax
    call    dec_st
    jnz     .rg1
    push    OFF_ISREP0LONG
    pop     rax
    call    dec_st
    jnz     .rlong
    mov     al, 9
    call    set_st
    mov     eax, [r15]
    neg     rax
    mov     dl, [r13 + rax]
    mov     [r13], dl
    inc     r13
    jmp     .main

.rg1:
    push    OFF_ISREPG1
    pop     rax
    call    dec_st
    jnz     .rg2
    mov     eax, [r15 + 4]
    xchg    [r15], eax
    mov     [r15 + 4], eax
    jmp     .rlong

.rg2:
    push    OFF_ISREPG2
    pop     rax
    call    dec_st
    jnz     .rg3
    mov     eax, [r15 + 8]
    xchg    [r15], eax
    xchg    [r15 + 4], eax
    mov     [r15 + 8], eax
    jmp     .rlong

.rg3:
    mov     eax, [r15 + 12]
    xchg    [r15], eax
    xchg    [r15 + 4], eax
    xchg    [r15 + 8], eax
    mov     [r15 + 12], eax

.rlong:
    mov     al, 8
    call    set_st
    lea     rsi, [rbp + OFF_REPLEN*2]
    call    dec_len
    mov     r10d, eax

.copy:
    lea     ecx, [r10 + 2]
    mov     eax, [r15]
    neg     rax
    lea     rsi, [r13 + rax]
    mov     rdi, r13
    rep     movsb
    mov     r13, rdi
    jmp     .main

/* ================= HELPERS ================= */
set_st:
    movzx   eax, al
    cmp     dword ptr [r15 + 16], 7
    jb      .ss0
    add     eax, 3
    cmp     eax, 11
    jbe     .ss0
    dec     eax
.ss0:
    mov     [r15 + 16], eax
    ret

dec_st:
    add     eax, [r15 + 16]
    lea     rdi, [rbp + rax*2]
dec_bp:
    call    norm_rc
    mov     eax, ebx
    shr     eax, 11
    movzx   edx, word ptr [rdi]
    imul    eax, edx
    cmp     r8d, eax
    jae     .db1
    mov     ebx, eax
    mov     eax, 2048
    sub     eax, edx
    shr     eax, 5
    add     edx, eax
    mov     [rdi], dx
    xor     eax, eax
    ret
.db1:
    sub     ebx, eax
    sub     r8d, eax
    mov     eax, edx
    shr     eax, 5
    sub     edx, eax
    mov     [rdi], dx
    xor     eax, eax
    inc     eax
    ret

norm_rc:
    cmp     ebx, 0x01000000
    jae     .nr0
    shl     ebx, 8
    shl     r8d, 8
    movzx   eax, byte ptr [r12]
    inc     r12
    or      r8d, eax
.nr0:
    ret

dec_bt:
    push    r10
    push    rsi
    mov     rsi, rdi
    push    1
    pop     r10
    mov     eax, r10d
    shl     eax, cl
    push    rax
.bt0:
    lea     rdi, [rsi + r10*2]
    call    dec_bp
    lea     r10d, [r10*2 + rax]
    loop    .bt0
    pop     rax
    sub     r10d, eax
    mov     eax, r10d
    pop     rsi
    pop     r10
    ret

dec_rbt:
    push    r10
    push    rsi
    mov     rsi, rdi
    push    1
    pop     r10
    xor     r9d, r9d
    push    rcx
    xor     ecx, ecx
.rbt0:
    lea     rdi, [rsi + r10*2]
    call    dec_bp
    lea     r10d, [r10*2 + rax]
    shl     eax, cl
    or      r9d, eax
    inc     ecx
    cmp     ecx, [rsp]
    jb      .rbt0
    pop     rcx
    mov     eax, r9d
    pop     rsi
    pop     r10
    ret

dec_dir:
    xor     edx, edx
.dd0:
    call    norm_rc
    shr     ebx, 1
    add     edx, edx
    cmp     r8d, ebx
    jb      .dd1
    sub     r8d, ebx
    inc     edx
.dd1:
    loop    .dd0
    mov     eax, edx
    ret

dec_len:
    mov     rdi, rsi
    call    dec_bp
    jnz     .dl1
    lea     rdi, [rsi + 4]
    push    3
    pop     rcx
    jmp     dec_bt
.dl1:
    lea     rdi, [rsi + 2]
    call    dec_bp
    jnz     .dl2
    lea     rdi, [rsi + 20]
    push    3
    pop     rcx
    call    dec_bt
    add     eax, 8
    ret
.dl2:
    lea     rdi, [rsi + 36]
    push    8
    pop     rcx
    call    dec_bt
    add     eax, 16
    ret

.done:
    lea     rdi, [rip + zstr]
    push    1
    pop     rsi
    mov     eax, 319
    syscall
    mov     r12d, eax

    mov     r13, [r15 + 24]
    mov     r14, [r15 + 32]
.wl:
    mov     edi, r12d
    mov     rsi, r13
    mov     rdx, r14
    push    1
    pop     rax
    syscall
    add     r13, rax
    sub     r14, rax
    jnz     .wl

    mov     edi, r12d
    lea     rsi, [rip + zstr]
    mov     rdx, [r15 + 40]
    mov     r10, [r15 + 48]
    mov     r8d, 0x1000
    mov     eax, 322
    syscall

zstr:
    .byte   0

payload_meta:
