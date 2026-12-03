.globl _start
.text
_start:
  mov (%rsp),%rax
  lea 16(%rsp,%rax,8),%rsi
  mov %rsi,envp(%rip)
  and $-16, %rsp
  call decode
  mov %eax, %edi
  mov $231, %eax
  syscall
  hlt

.globl sc
sc:
  mov %rdi,%rax
  mov %rsi,%rdi
  mov %rdx,%rsi
  mov %rcx,%rdx
  mov %r8,%r10
  mov %r9,%r8
  mov 8(%rsp),%r9
  syscall
  ret
.data
.globl envp
envp: .quad 0
.section .note.GNU-stack,"",@progbits
