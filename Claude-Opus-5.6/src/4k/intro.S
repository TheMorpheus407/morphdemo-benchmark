# MorphDemo 4k "wave" - host program.  Unpacked by stub4.S to 0x810000-size and entered at its first byte.
#  1. resolve all functions by CRC-32C of their names, walking ld.so's link_map
#  2. window + GL context, sound synthesis in a compute shader, picture in a fragment shader
.intel_syntax noprefix
.section .start,"ax"
.globl _start
FN   = 0x900000              # function table, 8 bytes each (bss)
PCM  = 0x1000000             # rendered sound (bss)
SAMPLES = 2883584
.macro fn name
 call [rbx+8*(\name-hashes)/4]
.endm
_start:
 mov rbp, [0x401007]         # DT_DEBUG value : struct r_debug
 mov rbp, [rbp+8]            # link_map of this program
 mov rbp, [rbp+24]           # -> vdso, skipped
 mov esi, offset hashes
 mov edi, FN
 mov ebx, edi
1: lodsd
 xchg eax, r9d
 mov rdx, rbp
2: mov rdx, [rdx+24]         # next library
 mov rcx, [rdx+112]          # l_info[DT_SYMTAB]
 mov rcx, [rcx+8]
 mov r8, [rdx+104]           # l_info[DT_STRTAB], directly behind the symbols
 mov r8, [r8+8]
3: push rsi
 mov esi, [rcx]
 add rsi, r8
 xor eax, eax
4: crc32 eax, byte ptr [rsi]
 inc rsi
 cmp byte ptr [rsi], 0
 jne 4b
 pop rsi
 cmp eax, r9d
 je 5f
 add rcx, 24
 cmp rcx, r8
 jb 3b
 jmp 2b
5: mov rax, [rcx+8]
 add rax, [rdx]
 stosq
 cmp esi, offset hashes_end
 jne 1b

 mov edi, offset dbus        # without a session bus libdbus would start dbus-launch : an invalid address
 lea esi, [rdi+23]           # ("S", the tail of the name) prevents that; an existing one is kept
 xor edx, edx
 fn SDL_setenv
 mov edi, 0x30               # audio + video
 fn SDL_Init
 mov edi, esi                # title : whatever, a string
 xor esi, esi
 xor edx, edx
 mov ecx, 1920
 mov r8d, 1080
 mov r9d, 0x1003             # desktop fullscreen + opengl
 fn SDL_CreateWindow
 xchg rbp, rax
 mov rdi, rbp
 fn SDL_GL_CreateContext
 xor edi, edi
 fn SDL_ShowCursor
 mov edi, 0x90D2             # GL_SHADER_STORAGE_BUFFER
 xor esi, esi
 push 1
 pop rdx
 fn glBindBufferBase
 mov edi, 0x90D2
 mov esi, SAMPLES*24         # dry+master, send, diffusion; later the frame history
 xor edx, edx
 mov ecx, 0x88E8
 fn glBufferData
 mov edi, 0x91B9             # GL_COMPUTE_SHADER
 mov eax, offset synth
 call program
 fn glUseProgram
 xor r12d, r12d
6: xor edi, edi              # three passes
 mov esi, r12d
 fn glUniform1i
 mov edi, SAMPLES/64
 push 1
 pop rsi
 mov edx, esi
 fn glDispatchCompute
 or edi, -1
 fn glMemoryBarrier
 inc r12d
 cmp r12b, 3
 jne 6b
 mov edi, 0x90D2
 xor esi, esi
 mov edx, SAMPLES*8
 mov ecx, PCM
 fn glGetBufferSubData
 mov edi, offset spec
 xor esi, esi
 fn SDL_OpenAudio
 push 1
 pop rdi
 mov esi, PCM
 mov edx, SAMPLES*8
 fn SDL_QueueAudio
 mov edi, 0x91B9
 mov eax, offset visual
 call program
 xchg r13d, edi
 mov edi, 0x8B30             # GL_FRAGMENT_SHADER
 mov eax, offset show
 call program
 xchg r14d, edi
 xor edi, edi
 fn SDL_PauseAudio
 fn SDL_GetTicks
 xchg r12d, eax
 xor r15d, r15d              # time of the last frame + 65536 * block size
7: fn SDL_GetTicks
 sub eax, r12d
 cmp eax, 60000
 jae 9f
 mov ecx, eax
 sub ecx, r15d
 shr r15d, 16
 cmp cx, 110                 # more than 110 ms : coarser blocks
 jb 10f
 inc r15d
10: cmp cx, 45               # less than 45 ms : finer
 ja 11f
 dec r15d
 jg 11f
 push 1
 pop r15
11: shl r15d, 16
 add r15d, eax
 mov edi, r13d
 fn glUseProgram
 xor edi, edi
 mov esi, r15d
 fn glUniform1i
 xor edx, edx                # 240 x 135 groups of 8 x 8, divided by the block size
 mov ecx, r15d
 shr ecx, 16
 mov eax, 134
 div ecx
 lea esi, [rax+1]
 xor edx, edx
 mov eax, 239
 div ecx
 lea edi, [rax+1]
 push 1
 pop rdx
 fn glDispatchCompute
 mov rdi, rbp
 mov esi, PCM
 mov edx, PCM+4
 fn SDL_GL_GetDrawableSize
 xor edi, edi
 xor esi, esi
 mov edx, [PCM]
 mov ecx, [PCM+4]
 fn glViewport
 or edi, -1
 fn glMemoryBarrier
 mov edi, r14d
 fn glUseProgram
 xor edi, edi
 mov esi, [PCM]
 fn glUniform1i
 push -1
 pop rdi
 mov esi, edi
 push 1
 pop rdx
 mov ecx, edx
 fn glRects
 mov rdi, rbp
 fn SDL_GL_SwapWindow
8: mov edi, PCM              # the sound has been queued, its memory now receives events
 fn SDL_PollEvent
 test eax, eax
 je 7b
 mov eax, [PCM]
 cmp eax, 0x100              # SDL_QUIT : the window was closed
 je 9f
 cmp eax, 0x300              # SDL_KEYDOWN
 jne 8b
 cmp byte ptr [PCM+16], 41   # scancode of Escape
 jne 8b
9:
 fn SDL_Quit
 xor edi, edi
 mov eax, 231                # exit_group(0)
 syscall
program:                     # edi = stage, rax = source : compile, returns the program in edi
 push rax
 mov rdx, rsp
 push 1
 pop rsi
 fn glCreateShaderProgramv
 xchg edi, eax
 pop rax
 ret
spec: .long 48000
 .short 0x8120               # float, stereo, 1024 samples
 .byte 2, 0
 .short 1024
 .fill 22, 1, 0
dbus: .asciz "DBUS_SESSION_BUS_ADDRESS"
.include "hashes.inc"
.include "shaders.inc"
