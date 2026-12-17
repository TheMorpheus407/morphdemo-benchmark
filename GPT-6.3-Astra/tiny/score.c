/* Interleaved float stereo. One beat is 32768 samples at 120 BPM. */
static float trail[24577];
static int timecode;
static _Atomic int progress;
// Semitones above A1. The final cadence changes the minor third to a major third.
static const B chords[]={
    0,15,19,22, 8,15,19,24, 3,15,22,26, 10,17,21,24, 0,16,19,24
};
#define S __builtin_sinf
#define F __builtin_fminf

// exp2(x) from x87 fractional and integral powers of two.
static inline __attribute__((always_inline)) float E(float x){
    float r;
    __asm__("fld %%st(0); frndint; fxch; fsub %%st(1), %%st; f2xm1; fld1; faddp; fscale; fstp %%st(1)"
        :"=t"(r):"0"(x):"st(1)","st(2)");
    return r;
}

static void play(float *o,int n) {
    for(n>>=2;n--;){
        int i=timecode++, b=i>>15;

        int bar=b<120?(i>>18)&3:4;
        float age=(i&32767)/32768.f, measure=(i&262143)/32768.f;
        float env=F(measure,8-measure);
        float noise=(int)(i*(U)2654435761*i)/2147483648.f;
        float wet=noise*(b<16?.068f:.009f)*env;
        float bass=0;
        for(int j=0;j<6;j++){
            // The bass, three sustained strings, celeste and high chime share
            // an FM kernel. Double the celeste density at beats 32 and 64.
            int step=b<32||b>=120?15:b<64?14:13;
            int k=j==5?1+((b>>1)&1):j==4?"\1\3\2\3\1\2\3\2"[(i>>step)&7]:j;
            float t=j==5?age:j==4?(i&((1<<step)-1))/32768.f:j?measure:age;
            float p=172.79f*E(chords[bar*4+k]/12.f)*t;
            float a=env*.15f;
            if(j==5){
                a=b>=88&&b<120?.74f*E(-3*t):0;
                p*=4;
            }else if(j==4){
                if(b>31)p*=2;
                a=E(-t*(b<64?12:24));
                if(b>120)a=0;
            }else p*=1+(i&1)*.0004f;
            if(!j)a=E(-2*t)*F(1,12-12*t);
            float voice=S(p+S(p*2)*a)*a;
            if(j)wet+=voice;
            else bass=voice;
        }
        // The odd ring length swaps channels on each dotted-eighth echo.
        int r=i%24577;
        trail[r]=wet+=.57f*trail[r];
        // Pump, bass and transients
        float mix=wet*.19f;
        if(b>=32&&b<120){
            float a=E(-7*age);
            mix=(mix+.39f*bass)*(1-a)
                +.67f*S(150*age-9.425f*E(-32*age))*a*a
                +.12f*noise*E(-50*((i&16383)/32768.f));
            if((b&1)&&b>=48)
                mix+=(.23f*noise+.15f*S(509*age-2*E(-69*age)))*E(-12*age);
        }
        *o++=.89f*mix*F(1,F(i/262144.f,(4194304-i)/131072.f));
    }

}
