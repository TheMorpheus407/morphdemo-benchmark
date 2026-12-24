# MORPH/4k "MYCELIA" host, hand-written.  Entry: rdi = r_debug (from the stub).
#
# rbx = function table     r15 = window           r14d = start ticks
# r13d = simulation step   r12d = compute program  ebp = display program
# The simulation runs at 62.5 steps per second (ticks >> 4).

.intel_syntax noprefix
.include "imports.inc"

.equ NPIX, 1920 * 1080
.equ ASAMP, 2907 * 1024         # 62.02 s of stereo float at 48 kHz
.equ ABYTES, ASAMP * 8
.equ BUFSIZE, 34 * 1048576      # every storage buffer gets this much
.equ GROUPS, 2907               # every compute pass uses the same count

.section .text.entry, "ax"
.globl entry
entry:
    push rax                    # align
    mov rax, [rdi + 8]          # link map of the executable
    mov rax, [rax + 24]         # vDSO
    mov rbp, [rax + 24]         # first library
    mov ebx, offset fns
    mov r13d, ebx
    mov r14d, offset hashes
    call load                   # SDL functions

    mov edi, offset hint_name
    mov esi, offset hint_value
    call [rbx + F_SDL_SetHint]
    push 0x30                   # audio | video
    pop rdi
    call [rbx + F_SDL_Init]
    xor edi, edi
    xor esi, esi
    xor edx, edx
    mov ecx, 1920
    mov r8d, 1080
    mov r9d, 0x1003             # OpenGL, fullscreen desktop
    call [rbx + F_SDL_CreateWindow]
    mov r15, rax
    mov rdi, rax
    call [rbx + F_SDL_GL_CreateContext]
    call load                   # GL functions
    xor edi, edi
    call [rbx + F_SDL_ShowCursor]

    # programs: {common, sim} and {common, view}
    push offset sim
    push offset common
    mov edi, 0x91B9             # GL_COMPUTE_SHADER
    push 2
    pop rsi
    mov rdx, rsp
    call [rbx + F_glCreateShaderProgramv]
    mov r12d, eax
    mov qword ptr [rsp + 8], offset view
    mov edi, 0x8B30             # GL_FRAGMENT_SHADER
    push 2
    pop rsi
    mov rdx, rsp
    call [rbx + F_glCreateShaderProgramv]
    mov ebp, eax

    xor r14d, r14d              # four storage buffers, bindings 0..3
1:  mov edi, 0x90D2             # GL_SHADER_STORAGE_BUFFER
    mov esi, r14d
    lea edx, [r14 + 1]
    call [rbx + F_glBindBufferBase]
    mov edi, 0x90D2
    mov esi, BUFSIZE
    xor edx, edx
    mov ecx, 0x88EA             # GL_DYNAMIC_COPY
    call [rbx + F_glBufferData]
    inc r14d
    cmp r14d, 4
    jb 1b

    mov edi, r12d
    call [rbx + F_glUseProgram]
    xor r13d, r13d
    xor eax, eax                # mode 0: synthesise the soundtrack
    call dispatch
    mov edi, 0x90D2
    xor esi, esi
    mov edx, ABYTES
    mov ecx, offset audio
    call [rbx + F_glGetBufferSubData]
    push 1                      # mode 1: scatter the agents
    pop rax
    call dispatch

    xor edi, edi
    xor esi, esi
    mov edx, offset spec
    xor ecx, ecx
    xor r8d, r8d
    call [rbx + F_SDL_OpenAudioDevice]
    mov r14d, eax
    mov edi, eax
    mov esi, offset audio
    mov edx, ABYTES
    call [rbx + F_SDL_QueueAudio]
    mov edi, r14d
    xor esi, esi
    call [rbx + F_SDL_PauseAudioDevice]
    call [rbx + F_SDL_GetTicks]
    mov r14d, eax               # t0
    sub rsp, 64                 # SDL_Event

frame:
    mov rdi, rsp
    call [rbx + F_SDL_PollEvent]
    test eax, eax
    jz 2f
    cmp word ptr [rsp], 0x100   # SDL_QUIT
    je quit
    cmp word ptr [rsp], 0x300   # SDL_KEYDOWN
    jne frame
    cmp dword ptr [rsp + 20], 27    # Escape
    je quit
    jmp frame
2:  mov edi, r12d
    call [rbx + F_glUseProgram]
3:  call [rbx + F_SDL_GetTicks]
    sub eax, r14d
    cmp eax, 62000
    ja quit
    shr eax, 4
    cmp r13d, eax
    jae render
    inc r13d
    push 2                      # modes 2, 3, 4: agents, diffuse, copy
    pop rax
4:  call dispatch
    inc eax
    cmp al, 5
    jne 4b
    jmp 3b

render:
    mov edi, ebp
    call [rbx + F_glUseProgram]
    mov rdi, r15
    lea rsi, [rsp + 48]
    lea rdx, [rsp + 52]
    call [rbx + F_SDL_GL_GetDrawableSize]
    xor edi, edi
    xor esi, esi
    mov edx, [rsp + 48]
    mov ecx, [rsp + 52]
    call [rbx + F_glViewport]
    cvtsi2ss xmm2, dword ptr [rsp + 48]
    cvtsi2ss xmm3, dword ptr [rsp + 52]
    call uniform
    or edi, -1
    mov esi, edi
    push 1
    pop rdx
    mov ecx, edx
    call [rbx + F_glRecti]
    mov rdi, r15
    call [rbx + F_SDL_GL_SwapWindow]
    jmp frame

quit:
    call [rbx + F_SDL_Quit]
    mov eax, 231                # exit_group
    xor edi, edi
    syscall

# run compute pass `eax` (preserved) at the current simulation time
dispatch:
    push rax
    call uniform
    mov edi, GROUPS
    push 1
    pop rsi
    push 1
    pop rdx
    call [rbx + F_glDispatchCompute]
    push -1
    pop rdi
    call [rbx + F_glMemoryBarrier]
    pop rax
    ret

# U = (time, mode, width, height) with mode in eax, size in xmm2/xmm3
uniform:
    cvtsi2ss xmm0, r13d
    divss xmm0, [rip + rate]
    cvtsi2ss xmm1, eax
    xor edi, edi
    jmp [rbx + F_glUniform4f]

# resolve the zero-terminated hash list at r14 into the table at r13, using the
# DT_GNU_HASH table of every library from link map rbp on (as ld.so would)
load:
    push rax                    # align
name:
    mov r8, rbp
map:
    mov rsi, [r8 + 16]          # .dynamic
    xor r9d, r9d                # GNU hash table, stays 0 if there is none
5:  lodsq
    xchg eax, edx
    lodsq
    cmp edx, 6
    cmove r10, rax              # symbol table
    cmp edx, 0x6ffffef5
    cmove r9, rax
    test edx, edx
    jnz 5b
    test r9, r9
    jz 8f
    mov eax, [r14]
    xor edx, edx
    div dword ptr [r9]          # edx = hash % nbuckets
    mov eax, [r9 + 8]           # bloom filter words
    lea rsi, [r9 + rax * 8 + 16]    # buckets
    mov ecx, [rsi + rdx * 4]    # first symbol of the chain
    jrcxz 8f
    mov eax, [r9]
    sub eax, [r9 + 4]
    cdqe
    lea rsi, [rsi + rax * 4]    # chain entry of symbol i is at rsi + 4 i
6:  mov eax, [rsi + rcx * 4]
    mov edx, eax
    xor edx, [r14]
    shr edx, 1                  # bit 0 marks the end of the chain
    jz 7f
    inc ecx
    test al, 1
    jz 6b
8:  mov r8, [r8 + 24]           # next library
    jmp map
7:  lea ecx, [rcx + rcx * 2]
    mov rax, [r10 + rcx * 8 + 8]    # st_value
    add rax, [r8]
    mov [r13], rax
    add r13, 8
    add r14, 4
    cmp dword ptr [r14], 0
    jne name
    add r14, 4
    pop rax
    ret

.section .rodata
rate:       .float 62.5
spec:       .long 48000
            .short 0x8120
            .byte 2, 0
            .short 1024, 0
            .long 0
            .quad 0, 0
hashes:     HASHES
hint_name:  .asciz "SDL_VIDEODRIVER"
hint_value: .asciz "x11,wayland"
common:     .incbin "common.min"
            .byte 0
sim:        .incbin "sim.min"
            .byte 0
view:       .incbin "view.min"
            .byte 0

.section .bss
.balign 16
fns:        .skip 256
audio:      .skip ABYTES
