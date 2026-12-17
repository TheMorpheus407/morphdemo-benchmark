/* Bitwise binary arithmetic coder with variable-order prediction by
 * partial matching. Prefix nodes store adaptive, fading bit counts. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

typedef unsigned U;
typedef uint8_t B;
static B histogram[1<<24][2];
static B src[90000], dst[90000];
static U size;

static void put(uint64_t *base){
    if(*base>>32){
        int i=size;
        while(!++dst[--i]) {}
    }
    dst[size++]=*base>>24;
    *base=(U)(*base<<8);
}
int main(void){
    const int order=5;
    const int weight=4;
    const int fade=1;
    int len=fread(src+32,1,80000,stdin);
    U span=1<<24;
    uint64_t base=0;
    for(int i=0;i<len;i++){
        B *s=src+i+32;
        U prefix=1;
        for(int j=7;j>=0;j--){
            U bit=(*s>>j)&1;
            U hash=prefix,p=32768;
            B *list[32];
            for(int k=0;k<=order;k++){
                B *c=list[k]=histogram[hash&0xffffff];
                p=(p*weight+(c[0]<<16))/(c[0]+c[1]+weight);
                hash=hash*31337+s[-k-1];
            }
            for(int k=order;k>=0;k--){
                B *c=list[k];
                if(c[bit]<255)c[bit]++;
                c[1-bit]-=c[1-bit]>>fade;
            }
            U split=((uint64_t)p*span>>16)+1;
            assert(split<span);
            if(bit){base+=split;span-=split;}
            else span=split;
            while(span<1<<24){put(&base);span<<=8;}
            prefix+=prefix+bit;
        }
    }
    for(int i=0;i<4;i++)put(&base);
    fwrite(dst+1,1,size-1,stdout);
}
