/* Minimal ELF entry point: align stack, call demo(), exit(0) via syscall. */
.text
.global _start
.type _start,@function
_start:
    xor %ebp,%ebp
    and $-16,%rsp
    call demo
    mov %eax,%edi
    mov $231,%eax        /* exit_group */
    syscall
.section .note.GNU-stack,"",@progbits
