// A binary range coder. Each context remembers how often the next bit
// has been zero or one. A bank of small logistic models combines their
// log odds, learning continuously in exactly the same order at both ends.
typedef unsigned char byte;
typedef unsigned int u32;
typedef union {float f; int i;} Word;

static const u32 masks[] = {0,1,3,7,15,31,63,255,4095,2,4,8,5,9,13,17,85,0x1111,0x8888,0x103,0x303,0x33};
#define N (int)(sizeof masks/sizeof *masks)
static byte history[1<<25][2];
static int weights[256][N];
#ifdef ENCODE
#include <stdio.h>
#include <stdlib.h>
static byte buffer[1<<24];
int main(void) {
    byte *data = buffer+32;
    int length = fread(data,1,sizeof buffer-32,stdin);
#else
extern byte stream[], target[], size[];
void unpack(void) {
    byte *input=stream, *data=target;
    int length=(long)size;
    u32 value=__builtin_bswap32(*(u32*)input);
    input+=4;
#endif
    u32 lo=0, hi=~lo;
    for(int j=0;j<length;j++,data++){
        u32 seed[N];
        for(int i=0;i<N;i++){
            u32 mask=masks[i], h=i+1;
            for(byte *p=data;mask;mask>>=1){
                --p;
                if(mask&1)h=h*353+*p+1;
            }
            seed[i]=h;
        }
        int prefix=1;
        for(int k=7;k>=0;k--){
            byte *state[N]; int x[N];
            int *local=weights[(1+k)*16-1-(data[-1]>>4)];
            int *global=weights[128+k];
            int *tree=weights[136+(prefix&63)];
            int sum=0;
            for(int i=0;i<N;i++){
                u32 h=(seed[i]*257+prefix)*2654435761u;
                byte *s=state[i]=history[h>>7];
                x[i]=(((Word){.f=16*s[1]+1}).i-((Word){.f=16*s[0]+1}).i)>>18;
                sum+=x[i]*(global[i]+local[i]+tree[i]);
            }
            // Approximate 1/(1+2^(-sum/2^19)) using the float exponent.
            sum= sum>7340032?7340032:sum< -7340032?-7340032:sum;
            int p=65535.f/(1.f+(Word){.i=(127<<23)-sum*16}.f);
            u32 middle=lo+(((unsigned long long)(hi-lo)*p)>>16);
#ifdef ENCODE
            int y=*data>>k&1;
#else
            int y=value<=middle;
#endif
            if(y)hi=middle;else lo=middle+1;
            int error=(y<<16)-p;
            for(int i=0;i<N;i++){
                byte *s=state[i];
                if(s[y]<255)s[y]++;
                int a=s[!y];
                if(a>5)s[!y]=3+(a>>1);
                int gradient=x[i]*error;
                global[i]+=(gradient+65536)>>17;
                local[i]+=(gradient+16384)>>15;
                tree[i]+=(gradient+32768)>>16;
            }
            prefix=prefix*2+y;
            while((lo^hi)<0x1000000){
#ifdef ENCODE
                putchar(lo>>24);
#else
                value=value<<8|*input++;
#endif
                lo<<=8;
                hi=hi<<8|255;
            }
        }
        *data=prefix;
    }
#ifdef ENCODE
    for(int i=3;i>=0;i--)putchar((lo>>(8*i))&255);
#endif
}
