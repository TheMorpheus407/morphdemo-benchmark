.text
.global _start
.type _start,@function
_start:
    mov %rsp,%rdi
    and $-16,%rsp
    call stub_main
    mov %eax,%edi
    mov $231,%eax
    syscall

.global syscall3
.type syscall3,@function
syscall3:               /* rdi=nr, rsi=a, rdx=b, rcx=c */
    mov %rdi,%rax
    mov %rsi,%rdi
    mov %rdx,%rsi
    mov %rcx,%rdx
    syscall
    ret

.global syscall5
.type syscall5,@function
syscall5:               /* rdi=nr, rsi=a1, rdx=a2, rcx=a3, r8=a4, r9=a5 */
    mov %rdi,%rax
    mov %rsi,%rdi
    mov %rdx,%rsi
    mov %rcx,%rdx
    mov %r8,%r10
    mov %r9,%r8
    syscall
    ret
.section .note.GNU-stack,"",@progbits
