.text
.global _start
_start:
    call show
    xor %edi,%edi
    call exit@PLT
.section .note.GNU-stack,"",@progbits
