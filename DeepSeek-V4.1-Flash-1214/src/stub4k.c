/* Tiny self-decompression launcher for morphdemo-4k.
 * Decompresses the embedded inner ELF with liblzma into an anonymous memfd
 * and executes it via execveat(AT_EMPTY_PATH). No external helper is used.
 */
typedef unsigned char u8;
typedef unsigned long u64;
typedef unsigned int u32;
extern long syscall3(long, long, long, long);
extern long syscall5(long, long, long, long, long, long);
extern int lzma_stream_buffer_decode(u64 *, u32, const void *, const u8 *,
                                     u64 *, u64, u8 *, u64 *, u64);
#include "payload.h"
static u8 outbuf[65536];
int stub_main(long *sp) {
  char **argv = (char **)&sp[1];
  char **envp = &argv[sp[0] + 1];
  u64 lim = ~0UL, ip = 0, op = 0;
  if (lzma_stream_buffer_decode(&lim, 0, 0, PAY, &ip, PAYLEN, outbuf, &op, sizeof(outbuf)))
    return 1;
  long fd = syscall3(319, (long)"x", 0, 0);
  if (fd < 0) return 2;
  syscall3(1, fd, (long)outbuf, op);
  syscall5(322, fd, (long)"", (long)argv, (long)envp, 0x1000);
  return 3;
}
