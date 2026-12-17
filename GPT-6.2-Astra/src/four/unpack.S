/* Binary rANS decoding with adaptive 12-bit models, followed by LZ77
   expansion. All data stays in process memory or an anonymous memfd. */
.intel_syntax noprefix
.section .text
.globl _start
_start:
    mov r15d, OFFSET packed
    mov ebx,[r15]
    add r15,4
    mov r13d, OFFSET models
    mov edi,r13d
    mov eax,0x08000800
    mov ecx,512
    rep stosd
    mov r14d, OFFSET output
symbol:
    xor edi,edi
    call bit
    test eax,eax
    jz literal
    mov edi,32
    call number
    push rax
    mov edi,64
    call number
    mov esi,r14d
    sub esi,eax
    mov edi,r14d
    pop rcx
    add ecx,2
    rep movsb
    mov r14d,edi
    jmp next
literal:
    movzx eax,byte ptr [r14-1]
    shr eax,7
    inc eax
    shl eax,8
    mov edx,eax
    mov esi,1
digit:
    lea edi,[rdx+rsi]
    call bit
    lea esi,[rax+rsi*2]
    cmp esi,256
    jb digit
    mov [r14],sil
    inc r14
next:
    cmp r14d,OFFSET output+OUTPUT_LEN
    jb symbol

    mov eax,319          /* memfd_create("", MFD_CLOEXEC) */
    mov edi,OFFSET empty
    mov esi,1
    syscall
    mov edi,eax
    mov eax,1            /* write the decoded production */
    mov esi,OFFSET output
    mov edx,OUTPUT_LEN
    syscall
    mov eax,322          /* execveat(fd, "", argv, envp, AT_EMPTY_PATH) */
    mov esi,OFFSET empty
    lea rdx,[rsp+8]
    mov rcx,[rsp]
    lea r10,[rsp+8*rcx+16]
    mov r8d,0x1000
    syscall
    mov eax,60
    mov edi,3
    syscall

/* Positive integer as interlaced Elias gamma bits, most significant first. */
number:
    mov ebp,1
    lea edx,[rdi+28]
more:
    call bit
    test eax,eax
    jz done
    inc edi
    call bit
    lea ebp,[rax+rbp*2]
    inc edi
    cmp edi,edx
    cmova edi,edx
    jmp more
done:
    mov eax,ebp
    ret

/* EDI gives the model index. EBX holds the running ANS state, R15 the input
   stream. Return one decoded bit in EAX. */
bit:
    movzx eax,word ptr [r13+rdi*2]
    mov r9d,4096
    sub r9d,eax
    mov ecx,ebx
    and ecx,4095
    shr ebx,12
    cmp ecx,r9d
    jb zero
    imul ebx,eax
    sub ecx,r9d
    add ebx,ecx
    shr r9d,4
    add [r13+rdi*2],r9w
    mov eax,1
    jmp refill
zero:
    imul ebx,r9d
    add ebx,ecx
    mov ecx,15
    sub ecx,eax
    sar ecx,4
    add [r13+rdi*2],cx
    xor eax,eax
refill:
    cmp ebx,0x800000
    jae endbit
    shl ebx,8
    mov bl,[r15]
    inc r15
    jmp refill
endbit:
    ret
.section .bss
models: .skip 2048
empty: .skip 1
output: .skip OUTPUT_LEN
.section .note.GNU-stack,"",@progbits
