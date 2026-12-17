# Linux x86-64 self decoder. No interpreter or dynamic libraries in outer ELF.
.intel_syntax noprefix
.text
.equ origin,0x400000
.equ outbuf,origin+65536
.equ model,origin+131072
base:
.ascii "\177ELF\2\1\1\0"
.quad 0
.short 2,62
.long 1
.quad start,64,0
.long 0
.short 64,56,1,0,0,0
.long 1,7
.quad 0,base,0,end-base,0x2020000,4096

start:
    mov esi,offset stream
    mov edi,outbuf
    inc r8d
nextchar:
    push 1
    pop rbp
bit:
    cmp r8d,0x1000000
    jae ready
    shl r8d,8
    shl r9d,8
    lodsb
    mov r9b,al
    jmp bit
ready:
    # Begin with a neutral 16-bit probability for zero. Fold in six
    # adaptive histograms keyed by the prefix and 0..5 preceding bytes.
    mov eax,32768
    mov ebx,ebp
    mov r10d,edi
    push 6
    pop r11
predict:
    and ebx,0xffffff
    lea edx,[rbx*2+model]
    push rdx
    movzx ecx,byte ptr [rdx]
    movzx edx,byte ptr [rdx+1]
    add edx,ecx
    xchg ecx,edx
    shl eax,2
    add ecx,4
    shl edx,16
    add eax,edx
    xor edx,edx
    div ecx
    dec r10d
    movzx ecx,byte ptr [r10]
    imul ebx,31337
    add ebx,ecx
    dec r11d
    jnz predict

    # r8d = coding interval size, r9d = code relative to interval base.
    mul r8d
    shrd eax,edx,16
    inc eax
    cmp r9d,eax
    cmovb r8d,eax
    jb zero
    sub r8d,eax
    sub r9d,eax
    inc r11d
zero:
    lea ebp,[r11+rbp*2]
    push 6
    pop rcx
learn:
    # Saturating increment of the observed count. The other count
    # decays by half, rounding up to keep the last witness.
    pop rax
    add eax,r11d
    add byte ptr [rax],1
    jnz ok
    dec byte ptr [rax]
ok:
    xor al,1
    add byte ptr [rax],1
    rcr byte ptr [rax],1
    loop learn
    cmp ebp,256
    jb bit
    mov eax,ebp
    stosb
    cmp edi,outbuf+COUNT
    jne nextchar

    # Start the decoded ELF from an anonymous in-memory file.
    mov eax,319
    mov edi,outbuf-1
    push 1
    pop rsi
    syscall
    xchg eax,edi
    mov esi,outbuf
    mov edx,COUNT
    push 1
    pop rax
    syscall
    dec esi
    pop rax
    mov rdx,rsp
    lea r10,[rsp+rax*8+8]
    mov r8d,4096
    mov eax,322
    syscall

stream:
.incbin ".test/blob"
end:
