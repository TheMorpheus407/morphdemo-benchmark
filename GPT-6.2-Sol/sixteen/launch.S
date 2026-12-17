.section .text._start,"ax",@progbits
.globl _start
_start:
    xor %ebp,%ebp
    mov %rsp,%rdi
    call launch
    mov %eax,%edi
    mov $60,%eax
    syscall
.section .rodata.payload,"a",@progbits
.globl payload, payload_end
payload:
    .incbin PAYLOAD
payload_end:
.section .note.GNU-stack,"",@progbits
