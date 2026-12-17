# The only payload is our own native, dynamically linked ELF. Write its
# image into an anonymous in-memory file and transfer control to it.
.section .start,"ax"
.global _start
_start:
    call unpack
    mov $319,%eax
    mov $title,%edi
    mov $1,%esi
    syscall                     # memfd_create, CLOEXEC
    mov %eax,%edi
    mov $target,%esi
    mov $size,%edx
    mov $1,%eax
    syscall                     # write
    mov $322,%eax
    mov $empty,%esi
    pop %rcx
    mov %rsp,%rdx
    lea 8(%rdx,%rcx,8),%r10
    mov $4096,%r8d
    syscall                     # execveat, AT_EMPTY_PATH
    mov $60,%eax
    mov $1,%edi
    syscall
title: .ascii "MORPH"
empty: .byte 0
.section .note.GNU-stack,"",@progbits
