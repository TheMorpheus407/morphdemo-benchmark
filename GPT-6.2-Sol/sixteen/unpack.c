#include <stddef.h>
#include <stdint.h>

extern const unsigned char payload[], payload_end[];

enum { SYMBOLS = 288, BITS = 15 };

typedef struct {
    const unsigned char *input, *end;
    unsigned hold, bits;
    int failed;
} Stream;
typedef struct {
    unsigned short count[BITS+1], symbol[SYMBOLS];
} Tree;

static unsigned take(Stream *s,unsigned n) {
    while(s->bits<n) {
        if(s->input==s->end) {
            s->failed=1;
            return 0;
        }
        s->hold|=(unsigned)*s->input++<<s->bits;
        s->bits+=8;
    }
    unsigned value=s->hold&((1u<<n)-1);
    s->hold>>=n;
    s->bits-=n;
    return value;
}

static void tree(Tree *out,const unsigned char *sizes,int length) {
    int offset[BITS+1];
    for(int i=0;i<=BITS;i++) out->count[i]=0;
    for(int i=0;i<length;i++) out->count[sizes[i]]++;
    offset[1]=0;
    for(int i=1;i<BITS;i++) offset[i+1]=offset[i]+out->count[i];
    for(int i=0;i<length;i++) if(sizes[i]) out->symbol[offset[sizes[i]]++]=i;
}

static int read_symbol(Stream *s,const Tree *source) {
    int code=0,first=0,index=0;
    for(int width=1;width<=BITS;width++) {
        code=code*2+(int)take(s,1);
        int count=source->count[width];
        if(code>=first && code-first<count) return source->symbol[index+code-first];
        index+=count;
        first=(first+count)*2;
    }
    s->failed=1;
    return 0;
}

static int inflate(const unsigned char *start,const unsigned char *end,unsigned char *dest,size_t size) {
    Stream s={start,end,0,0,0};
    size_t position=0;
    int final;
    do {
        final=(int)take(&s,1);
        unsigned mode=take(&s,2);
        if(mode==0) {
            take(&s,s.bits&7);
            unsigned n=take(&s,16);
            unsigned verify=take(&s,16);
            if(n!=(verify^65535) || n>size-position) return 0;
            for(unsigned i=0;i<n;i++) dest[position++]=(unsigned char)take(&s,8);
            continue;
        }
        if(mode==3) return 0;
        Tree literals,distances;
        unsigned char sizes[SYMBOLS+32];
        if(mode==1) {
            for(int i=0;i<288;i++) sizes[i]=i<144?8:i<256?9:i<280?7:8;
            for(int i=288;i<320;i++) sizes[i]=5;
            tree(&literals,sizes,288);
            tree(&distances,sizes+288,32);
        } else {
            static const unsigned char order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
            int nl=(int)take(&s,5)+257, nd=(int)take(&s,5)+1, nc=(int)take(&s,4)+4;
            unsigned char lengths[19]={0};
            Tree codes;
            for(int i=0;i<nc;i++) lengths[order[i]]=(unsigned char)take(&s,3);
            tree(&codes,lengths,19);
            for(int i=0;i<nl+nd && !s.failed;) {
                int symbol=read_symbol(&s,&codes);
                if(symbol<16) sizes[i++]=(unsigned char)symbol;
                else {
                    if(symbol==16 && i==0) return 0;
                    int n=symbol==16? (int)take(&s,2)+3
                         :symbol==17? (int)take(&s,3)+3 : (int)take(&s,7)+11;
                    if(i+n>nl+nd) return 0;
                    unsigned char copy=symbol==16? sizes[i-1]:0;
                    while(n--) sizes[i++]=copy;
                }
            }
            if(s.failed) return 0;
            tree(&literals,sizes,nl);
            tree(&distances,sizes+nl,nd);
        }
        while(!s.failed) {
            int symbol=read_symbol(&s,&literals);
            if(symbol<256) {
                if(position>=size) return 0;
                dest[position++]=(unsigned char)symbol;
            } else if(symbol==256) {
                break;
            } else {
                int length;
                if(symbol==285) length=258;
                else if(symbol<265) length=symbol-254;
                else {
                    int x=symbol-265, extra=x/4+1;
                    length=3+((4+(x&3))<<extra)+(int)take(&s,extra);
                }
                int d=read_symbol(&s,&distances);
                unsigned distance=d+1;
                if(d>3) {
                    int extra=d/2-1;
                    distance=1+((2+(d&1))<<extra)+take(&s,extra);
                }
                if(distance>position || (size_t)length>size-position) return 0;
                while(length-->0) {
                    dest[position]=dest[position-distance];
                    position++;
                }
            }
        }
    } while(!s.failed && !final);
    return !s.failed && position==size;
}

static long system_call(long n,long a,long b,long c,long d,long e,long f) {
    register long r10 __asm__("r10")=d, r8 __asm__("r8")=e, r9 __asm__("r9")=f;
    __asm__ volatile("syscall" : "+a"(n) : "D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9)
                     : "rcx","r11","memory");
    return n;
}

int launch(long *initial) {
    const char name[]="heliogram";
    const char blank[]="";
    unsigned long size=payload[0]|(payload[1]<<8)|(payload[2]<<16);
    long fd=system_call(319,(long)name,1,0,0,0,0);
    if(fd<0 || system_call(77,fd,(long)size,0,0,0,0)<0) return 126;
    long mem=system_call(9,0,(long)size,3,1,fd,0);
    if(mem<0 || !inflate(payload+3,payload_end,(unsigned char *)mem,size)) return 126;
    system_call(11,mem,(long)size,0,0,0,0);
    system_call(322,fd,(long)blank,(long)(initial+1),(long)(initial+2+initial[0]),0x1000,0);
    return 126;
}
