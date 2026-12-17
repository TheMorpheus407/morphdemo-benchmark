/*
   128 BPM, 4/4 in G# minor. A bar is 90,000 sample frames.
   The six notes of the glass cell (3+3+2 twice) first appear as
   scattered glints. The lead catches and doubles them in the drop.
*/
#include <math.h>

#define S 5625       /* sixteenth */
#define N (512*S)
#define RATE 48000.f

enum {KICK, CLAP, TOM, HAT, WIND, BASS, GLASS, PAD, LEAD, STEEL, ROTOR, AIR, FLIGHT};
static float dry[N][2], music[N][2], echo[N][2], room[4096][4];
static int start;
static unsigned seed;
static char kick[129];

static float saw(float p) { return p-rintf(p); }
/* Phase is in turns. A parabolic oscillator plus a second correction. */
static float sn(float p) {
    p=saw(p);
    p*=8-16*fabsf(p);
    return p*(.775f+.225f*fabsf(p));
}
static float sat(float x) { return x/sqrtf(1+x*x); }
static float unit(float x) { return fminf(1,x); }

/* Render a note at frame start, with duration in sixteenths.
   Pitched voices take a MIDI note number. "key" on WIND switches
   between a noise impact and a rising sweep. */
static void play(int type, int key, float steps, float gain, float pan)
{
    int len=steps*S;
    float hz=440*exp2f((key-69)/12.f);
    float lo=0,bp=0;
    /* Synthesize repeating notes once, then mix with per-event
       dynamics and pan. The two sides of the pad get their own tuning. */
    static float wave[4][96][16*S], scratch[64*S];
    if(type==KICK)kick[start/(S*4)]=1;
    int patch=type==PAD&&steps==16 ? pan>0 :
              type==GLASS&&(steps==4||steps==6) ? 2+(steps==6) : -1;
    float *out=patch<0?scratch:wave[patch][key];
    /* The bank starts at zero. A nonzero attack sample is a cache hit. */
    if(patch<0||!out[7])for(int j=0;j<len;j++){
        float t=j/RATE,u=(float)j/len;
        float p=t*hz;
        float a=unit(t*300);
        seed=1664525*seed+1013904223;
        float n=(int)seed*(1.f/2147483648.f);
        float y,src,cut;
        switch(type){
        case KICK:
            y=sat(3*exp2f(-16*t)*sn(49*t+2.55f-1.6f*exp2f(-65*t)
                         -.55f*exp2f(-760*t)-.4f*exp2f(-2700*t)))+.24f*n*exp2f(-430*t);
            break;
        case CLAP:
            lo+=.18f*bp;
            bp+=.18f*(n-lo-bp*.6f);
            y=.38f*sn(179*t-exp2f(-90*t))*exp2f(-24*t)
              +(bp+lo+.18f*n)*(exp2f(-18*t)+(t<.033f?exp2f(-160*fmodf(t,.011f)):0));
            break;
        case TOM:
            y=sat(2*sn(p-exp2f(-47*t))*exp2f(-10*t))+.22f*n*exp2f(-170*t);
            break;
        case HAT:
            bp+=.54f*(n-lo-bp);
            lo=n;
            y=(1.65f*bp+.64f*sn(7091*t+.26f*sn(9817*t)))*exp2f(-8*u);
            break;
        case STEEL:
            /* Inharmonic mode ratios for the loose parts at the start. */
            y=(sn(p+.19f*sn(2.42f*p)*exp2f(-9*u))
                   +.28f*sn(3.71f*p)+n*exp2f(-141*t))*exp2f(-8*u);
            break;
        case ROTOR:
            /* Twelve pulses per revolution. */
            src=saw(p)+saw(2.01f*p)+.14f*n;
            cut=.059f+.096f*(1+sn(u-.25f));
            a=unit(t*30)*(.56f+.44f*sn(12*u));
            goto resonate;
        case AIR:
            p+=.046f*sn(4.83f*t);
            src=saw(p)+saw(1.006f*p)+.34f*n;
            cut=.094f+.043f*u;
            a=sn(.5f*u);
            goto resonate;
        case FLIGHT:
            a=1/(1+100*(u-.5f)*(u-.5f));
            cut=.058f+.76f*(1-u)*(1-u);
            src=n+saw((1.44f-.44f*u)*p);
        resonate:
            lo+=cut*bp;
            bp+=cut*(src-lo-bp*.24f);
            y=a*sat(2*bp);
            break;
        case WIND:
            /* Sweep a band of noise through the chord. */
            a=key?u*u:exp2f(-6*u);
            cut=.038f+.64f*a;
            lo+=cut*bp;
            bp+=cut*(n-lo-bp*.45f);
            y=(bp+.5f*n)*a;
            break;
        case BASS:
            src=.72f*(saw(p)+saw(2.007f*p)+saw(1.995f*p))+.49f*sn(p);
            cut=.029f+.23f*exp2f(-27*t);
            goto filter;
        case GLASS:
            y=sn(p+.13f*sn(2.003f*p)*exp2f(-8*t)+.21f*sn(5.02f*p)*exp2f(-35*t))
                  *exp2f(-6*u)*a;
            break;
        default:
            p*=1+.004f*pan;
            if(type==LEAD)p+=.32f*exp2f(-44*t)+.06f*sn(5*t);
            src=saw(p)+saw(1.009f*p+.26f)+saw(.991f*p-.37f)+saw(2.006f*p+.13f);
            if(type==PAD) {
                cut=.032f+.116f*u;
                a=unit(6*t)*unit(4*(1-u));
            } else {
                cut=.22f+.4f*exp2f(-14*t);
                a*=1-.59f*u;
            }
        filter:
            lo+=cut*bp;
            bp+=cut*(src-lo-bp);
            y=a*sat(2*lo);
        }
        out[j]=y*unit((len-j)*.003f);
    }
    for(int j=0;j<len&&start+j<N;j++){
        float y=out[j]*gain;
        int i=start+j;
        for(int c=0;c<2;c++){
            float pos=type==FLIGHT ? pan*(4.f*j/len-2) : pan;
            float s=y*(1+(2*c-1)*pos);
            if(type<=HAT) dry[i][c]+=s;
            else music[i][c]+=s;
            if(type!=HAT&&type!=KICK&&type!=BASS)
                echo[i][c]+=s*((type==GLASS||type==WIND)?1:.58f);
        }
    }
}

/* root, then four upper voices */
static const char harmony[][5]={
    {32,51,56,59,70},  /* G#m9 */
    {28,51,56,59,66},  /* Emaj9 */
    {30,49,54,58,68},  /* F#add9 */
    {35,51,54,59,61},  /* Badd9 */
    {37,52,56,59,63},  /* C#m9 */
};
static const char changes[32]={
    0,0,1,1, 0,3,1,2, 0,0,1,2, 0,3,1,2,
    1,4,0,2, 0,3,1,2, 0,3,1,4, 1,2,0,0
};
/* Melody variations, including pickup and final ascending cadence */
static const char motif[][6]={
    {71,68,75,73,71,70},
    {71,66,75,73,71,78},
    {76,75,71,68,66,71},
    {70,73,68,66,63,66},
    {80,78,75,71,75,78},
    {78,75,71,70,71,73},
    {76,75,71,68,71,75},
    {73,71,68,64,63,59},
    {64,68,75,73,71,68},
    {68,71,75,73,71,68},
    {68,71,75,78,80,78},
    {78,75,73,70,66,70},
    {68,71,75,76,78,80},
    {78,73,70,66,68,70}
};
static const char phrases[]={
    0,1,2,2, 0,1,2,3, 0,1,2,3, 0,1,2,3,
    8,9,10,11, 0,1,2,3, 4,5,6,7, 12,13
};

void compose(float *dst)
{
    /* Arrange the first thirty bars. b is the bar number, k the slot
       inside the bar, and q the slot inside the beat. Leave a beat of
       air just before each cut so the echo has room to decay. */
    for(int r=0;r<480;r++){
        int b=r/16,k=r%16,q=k%4;
        const char *ch=harmony[(int)changes[b]];
        int full=(b>=8&&b<16)||b>=20, build=b==7||b==19;
        int breath=(build||b==15||b==29);
        start=r*S;
        if(!k) {
            for(int d=-1;d<=1;d+=2){
                if(b==0||b==8||b==16||b==20||b==24||b==28)
                    play(WIND,0,32,.08f,d*.86f);
                if(b==4||b==12||b==16||b==26) play(WIND,1,60,.057f,d*.86f);
                if(b==18)play(WIND,1,28,.078f,d*.86f);
                for(int j=1;j<=4;j++)
                    play(PAD,ch[j],breath?12:16,b<2?.031f:.054f,d*.88f);
            }
            if(!full) play(BASS,ch[0],13,b<2?.098f:.15f,0);
        }
        if(breath&&k>=12)continue;

        /* Resonant machinery gives way to a swelling choir, then
           alternating flybys that cross the stereo field faster and faster. */
        if(!k&&b>=8&&b<16)play(ROTOR,ch[0]+12,breath?12:16,.182f,.58f*sn(.16f*b));
        if(!k&&b>=16&&b<20)
            for(int j=1;j<=3;j++)play(AIR,ch[j]+12,breath?12:17,.077f,.51f*(j-2));
        if(!(r%32)&&b>=20)play(FLIGHT,ch[0]+36,24-(b-20)*2,.175f,(b%4)-1);
        if(b>=24&&!q)play(HAT,0,6,.1f,-.41f);
        if(full){
            if(q==0)play(KICK,0,4,.69f,0);
            if(k%8==4)play(CLAP,0,4,.59f,0);
            if(q==2)play(HAT,0,3,.23f,.22f);
        }
        if(build||(b==18&&!(q%2))){
            play(CLAP,0,2,.074f+.019f*k,0);
            if(build&&k>=8){
                start+=S/2;
                play(CLAP,0,2,.17f,sn(.17f*r)*.75f);
                start-=S/2;
            }
        }
        if(b>=4&&b<8&&q==2)play(HAT,0,2,.07f,.31f);
        if(b>=4&&b<8&&!(k%8))play(KICK,0,4,.4f,0);
        /* Tighten the scattered impacts to a grid. */
        if(b<2){
            start+=(int)(.28f*S*sn(.37f*r)*(2-b));
            play(STEEL,ch[1+k%3]+(r%3)*12,2,.066f,sn(.17f*r)*.9f);
            start=r*S;
        }
        else if((!full||b>=10)&&(b<16||b>=18)){
            int p=ch[1+((k*5+k/3)%4)];
            play(GLASS,p+(q==3?24:12),4,.061f,sn(.17f*r)*.75f);
        }
        for(int j=0;j<6;j++)if(k==(int[]){0,3,6,8,11,14}[j]){
            int p=motif[(int)phrases[b]][j];
            if((b<8||b>=12)&&(b>=2||!(j%2)))
                play(GLASS,p,b<2?12:6,b<2?.16f:.23f,sn(.12f*r)*.3f);
            if(b>=20){
                int tie=b>=24&&b%2==0;
                int length=tie&&!j ? 6 : (j%3==2 ? 2 : 3);
                for(int d=-1;d<=1;d+=2)
                    if(!tie||j!=1)play(LEAD,p-12,length,.165f,d*.75f);
            }
            if(b>=8&&b<12)play(LEAD,p-24,1.25f+(b-8)*.35f,.216f,0);
            if(b>=2&&b<16)play(STEEL,p+12,1,.083f,sn(.13f*r)*.81f);
        }
        /* Give the bass and hats a little swing. */
        start+=(q&1)*425;
        if(full) {
            if(q%2)play(HAT,0,1,k%8==7?.094f:.055f,-.41f);
            if(q&&k!=1&&k!=(b%2?5:11))
                play(BASS,ch[0]+(k==7||k==13||(b%4==3&&k==15)?12:0),
                     q==2?1.06f:.88f,q==2?.363f:.27f,0);
        }
        if((b==3||b==11||b==15||b==23||b==27)&&((k>=9&&q!=0)||k==6))
            play(TOM,ch[1+(15-k)/3]-12,3,.214f,.41f*sn(.17f*r));
    }

    /* Final G# minor chord. Resolve the ninth to an octave. */
    start=480*S;
    play(KICK,0,4,.74f,0);
    play(WIND,0,30,.19f,0);
    play(BASS,32,14,.28f,0);
    play(GLASS,68,18,.3f,0);
    play(STEEL,80,30,.09f,-.27f);
    for(int j=1;j<=4;j++)for(int d=-1;d<=1;d+=2)
        play(PAD,j==4?68:harmony[0][j],22,.067f,d*.78f);

    /* Stereo delay into a damped orthogonal feedback reverb. */
    float ring[4]={0},feed[2]={0},shelf[2]={0};
    for(int i=0;i<N;i++){
        float sum=0;
        for(int j=0;j<4;j++){
            int delay=(int[]){1879,2531,3313,3847}[j];
            if(i>=delay)ring[j]+=.38f*(room[(i-delay)&4095][j]-ring[j]);
            sum+=ring[j];
        }
        for(int j=0;j<4;j++)
            room[i&4095][j]=echo[i][j&1]+.86f*(.5f*sum-ring[j]);

        /* Look ahead 5 ms so the ducking doesn't make a click. */
        int beat=i/(4*S);
        float t=(float)(i%(4*S))/(4*S);
        float duck=kick[beat]*(1-unit(2*t))*unit((1-t)*80)
            +kick[beat+1]*(1-unit((1-t)*80));
        for(int c=0;c<2;c++){
            if(i>=3*S)feed[c]+=.28f*(.41f*echo[i-3*S][1-c]-feed[c]);
            echo[i][c]+=feed[c];
            float m=music[i][c]+feed[c]+.29f*ring[c];
            shelf[c]+=.68f*(dry[i][c]+m*(1-.82f*duck)-shelf[c]);
            *dst++=sat(shelf[c])*unit((float)i/1024)
                *unit((float)(N-i)/(S*16));
        }
    }
}
