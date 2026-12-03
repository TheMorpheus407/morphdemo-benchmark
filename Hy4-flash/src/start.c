extern int main(void);
__attribute__((naked)) void _start(void){
  __asm__ volatile("xor %%ebp,%%ebp\n\tand $-16,%%rsp\n\tcall main\n\tmov %%eax,%%edi\n\tmov $60,%%eax\n\tsyscall\n" ::: "memory");
}
