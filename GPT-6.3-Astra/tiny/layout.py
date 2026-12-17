"""Generate the interior ELF. Static addresses, eagerly bound imports."""
import re

# The only relocation needed in .rela.dyn is dlsym. Static addresses, an
# import vector biased by 128 and one-byte displacements keep calls short.
source=open(".test/show.s").read()
functions=[]
for name in re.findall(r'([a-zA-Z0-9_]+)@GOTPCREL',source):
    if name not in functions:
        functions.append(name)
    source=source.replace(name+'@GOTPCREL(%rip)',str(8*functions.index(name)-128)+'(%r15)')
assert len(functions) <= 32
assert '@GOTPCREL' not in source
print(r"""
.section .head, "ax"
base:
.ascii "\177ELF\2\1\1\0"
.quad 0
.short 2,62
.long 1
.quad start,64,0
.long 0
.short 64,56,3,0,0,0
.long 3,4
.quad interp-base,interp,0,iend-interp,iend-interp,1
.long 1,7
.quad 0,base,0,filesize,memsize,4096
.long 2,6
.quad dyn-base,dyn,0,dend-dyn,dend-dyn,8
interp:
.asciz "/lib64/ld-linux-x86-64.so.2"
iend:
dyn:
.quad 1,sdl-strtab,1,gl-strtab,1,egl-strtab,1,crt-strtab,1,pulse-strtab
.quad 5,strtab,6,symtab,7,rela,8,rend-rela,9,24,10,symtab-strtab,11,24,0,0
dend:
strtab:
.byte 0
sdl:.asciz "libSDL2-2.0.so.0"
gl:.asciz "libGL.so.1"
egl:.asciz "libEGL.so.1"
crt:.asciz "libc.so.6"
pulse:.asciz "libpulse-simple.so.0"
""")
print('dlsym:.asciz "dlsym"')
print('.align 8\nsymtab:\n.zero 24')

print("""
.long dlsym-strtab,18
.quad 0,0
rela:
.quad sym
.long 6,1
.quad 0
rend:
.bss
.align 8
sym:.quad 0
got:.zero 256
.text
audioThread:
push %r15
mov $got+128,%r15d
call sound
pop %r15
ret
start:
mov $got,%r15d
mov $names,%ebx
1: xor %edi,%edi
mov %ebx,%esi
call *sym(%rip)
mov %rax,(%r15)
add $8,%r15
2: cmpb $0,(%rbx)
lea 1(%rbx),%rbx
jne 2b
cmpb $0,(%rbx)
jne 1b
mov $got+128,%r15d
call show
names:""")
for name in functions: print(f'.asciz "{name}"')
print('.byte 0')
print(source)
