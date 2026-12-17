/*
 * The wind remembers
 *
 * 32 bars of 4/4 at 128 bpm. The first theme is a handful of notes in ink.
 * The voice that takes it up over the mountains climbs an octave in flight.
 * All numbers in the arrangement are in quarter notes unless marked otherwise.
 */
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

enum { SR = 48000, BEAT = 22500, LEN = 60 * SR, PARTS = 14 };
#define PI 3.14159265359f
#define TAU (2*PI)
#define SEC (1.f/SR)
#define Q (.46875f)

typedef struct { float l, r; } Pair;
typedef struct { Pair *a; uint32_t rng; } Part;

static float noise(Part *p)
{
    p->rng = 1664525u * p->rng + 1013904223u;
    return (int32_t)p->rng * (1.f/2147483648.f);
}

static float unit(float x) { return fminf(1, fmaxf(0,x)); }
static float ramp(float x) { x = unit(x); return x*x*(3-2*x); }
static float smooth(float *z, float x, float f) { return *z += f*(x - *z); }
static float hz(float n) { return 440.f * exp2f((n-69)*(1.f/12)); }
static float bellcurve(float x) { return 1/(1+x*x); }
static Pair pos(float pan, float v)
{
    return (Pair){v*sqrtf(1-pan), v*sqrtf(1+pan)};
}
static void put(Pair *p, Pair g, float x)
{
    p->l += g.l*x;
    p->r += g.r*x;
}
static int frame(float beat) { return (int)(beat*BEAT+.5f); }
static int samples(int start, float seconds)
{
    int n = (int)(seconds*SR);
    return n+start < LEN ? n : LEN-start;
}

/* Stereo desks. The harmonic motion is written out to let each player
   move through a connected line, especially in the inner parts. */
static const unsigned char choir[32][5] = {
 /* bass  vc  va  vn2 vn1     */
    {35, 47, 54, 62, 69}, // B minor
    {35, 47, 54, 62, 73},
    {31, 50, 59, 66, 74}, // G
    {31, 50, 57, 66, 71},
    {35, 47, 54, 62, 69},
    {35, 47, 57, 62, 66},
    {31, 50, 59, 66, 69},
    {33, 52, 57, 62, 69}, // A suspended
    {26, 45, 54, 64, 69}, // sunlight in D
    {37, 45, 52, 64, 69},
    {35, 47, 54, 62, 69},
    {30, 49, 57, 64, 69},
    {31, 50, 59, 66, 74},
    {30, 50, 57, 62, 69},
    {28, 47, 55, 62, 71},
    {33, 52, 57, 62, 69},
    {35, 47, 54, 62, 73}, // starlings
    {33, 45, 52, 61, 69},
    {31, 50, 59, 66, 71},
    {30, 49, 57, 64, 69},
    {31, 50, 55, 59, 66},
    {33, 52, 57, 61, 69},
    {35, 54, 57, 62, 71},
    {37, 52, 57, 64, 73},
    {26, 50, 57, 66, 76}, // wings
    {37, 45, 57, 64, 73},
    {35, 47, 54, 62, 71},
    {31, 50, 55, 59, 66},
    {33, 47, 55, 62, 71},
    {33, 52, 57, 62, 69},
    {26, 45, 54, 64, 69}, // D add 9
    {26, 50, 57, 66, 76},
};

enum { TABLE = 2048 };
/* A bowed string, with a different contact point and body per player.
   The player changes pressure (brightness), tuning and speed continuously. */
static void bow(Part *p, float when, float key, float beats, float level, float pan, int shortbow)
{
    float f = hz(key + .048f*noise(p));
    float high = unit((key-33)/39);
    float duration = beats*Q;
    float attack = (shortbow ? .024f : .26f) * (1.35f-.62f*high+.25f*noise(p));
    float tail = (shortbow ? .13f : .37f) * (1.26f-.48f*high);
    float vibrate = (4.38f + .82f*high + .57f*noise(p))*TAU;
    float phase = noise(p)*PI;
    float pressure = 5.f + 1.6f*noise(p);
    float bridge = (.11f + .05f*noise(p))*PI;
    float body = .74f + .21f*high + .12f*noise(p);
    float wave[TABLE+1] = {0};
    float energy = 0;
    for (int h=1; h<=64 && h*f < 15400; h++) {
        float x = h*f/body;
        float g = .38f + .59f*bellcurve((x-470)/145)
                        + .67f*bellcurve((x-840)/230)
                        + 1.21f*bellcurve((x-2570)/910);
        float a = g*(.27f+.73f*fabsf(cosf(h*bridge)))*bellcurve(x/8500)/powf(h,.78f);
        if (h==1) a+=.19f-.17f*high;
        energy += a*a;
        /* Build this partial by rotating a phasor. */
        float w = h*TAU/TABLE, sn = sinf(w), cs = cosf(w);
        float phi = .67f*noise(p), u = a*sinf(phi), v = a*cosf(phi);
        for (int i=0; i<TABLE; i++) {
            wave[i] += u;
            float next = u*cs + v*sn;
            v = v*cs - u*sn;
            u = next;
        }
    }
    wave[TABLE] = wave[0];
    int start = frame(fmaxf(0, when + .026f*noise(p) - (shortbow ? 0 : .18f)));
    int n = samples(start, duration+tail);
    Pair g = pos(pan,level/sqrtf(energy));
    int offset=(int)(pan*39*high);
    int left=start+(offset>0 ? offset : 0), right=start+(offset<0 ? -offset : 0);
    if (left+n>LEN) n=LEN-left;
    if (right+n>LEN) n=LEN-right;
    uint32_t s = p->rng;
    float last = 0, tone = 0, pitch = 0;
    for (int i=0; i<n; ) {
        float t = i*SEC;
        float vib = sinf(vibrate*t+phase+.3f*sinf(t*3));
        float bend = .0032f*sinf(4*t+phase)+(.0025f+.0053f*high)*vib*ramp(t*3.1f)
                   - (.008f+.007f*high)*expf(-19*t) + .0021f*smooth(&pitch,noise(p),.19f);
        uint32_t step = (uint32_t)(f*(4294967296.f*SEC)*(1+bend));
        float swell = (1+.075f*sinf(pressure*t+phase)+.045f*vib);
        if (shortbow) swell *= (.77f*expf(-t*9)+.34f);
        else swell *= (.78f+.37f*ramp(t/duration));
        float next = swell*ramp(t/attack)*ramp((duration+tail-t)/tail);
        float inc = (next-last)*(1.f/128);
        float cut = .26f+.36f*high+.12f*swell+.19f*shortbow;
        int end = i+128;
        if (end>n) end=n;
        for (; i<end; i++) {
            unsigned k = s>>21;
            float frac = (s&2097151) * (1.f/2097152);
            float x = wave[k] + frac*(wave[k+1]-wave[k]);
            s += step;
            float y=(last+=inc)*smooth(&tone,x,cut);
            p->a[left+i].l+=g.l*y;
            p->a[right+i].r+=g.r*y;
        }
    }
}

/* Dynamic markings. There is a rest on the last beat before takeoff. */
static const unsigned char dynamics[] = {
    6, 9,13,16,19,21,29,39, 61,48,53,49,66,59,68,71,
    46,40,47,51,60,67,77,85, 100,90,88,84,86,80,40,0
};
static void strings(Part *p, int desk)
{
    static const float pans[] = {.067f, .34f, .21f,-.22f,-.47f};
    static const float weight[] = {.119f,.079f,.062f,.054f,.062f};
    for (int b=0;b<=30;b++) {
        if (desk>2 && b<desk-1) continue;
        int sus = (b==7 || b==15 || b==29) && desk==3;
        float beats = b==23 ? 2.69f : b==30 ? 6.35f : sus ? 2.45f : 4;
        float k = choir[b][desk];
        float v = weight[desk]*dynamics[b]*.01f;
        for (int player=0; player<5; player++) {
            float pan = pans[desk] + .143f*(player-2);
            if (player==4 && desk==0) k+=12;
            bow(p,4*b,k,beats,v*.451f,pan,0);
            if (sus) bow(p,4*b+beats,k-1,4-beats,v*.43f,pan,0);
        }
    }
    /* Octave answer, across the two violin desks */
    if (desk>=3) {
        static const unsigned char line[][3] = {
            {78, 4,94},{81, 2,93},{83, 2,92},{81, 4,99},{76, 4,88},
            {78, 6,91},{74, 2,92},{71, 3,96},{74, 3,94},{78, 2,90},
            {76, 5,93},{79, 3,93},{78, 4,85},{76, 4,75},
        };
        float at=96;
        for (unsigned j=0;j<sizeof line/sizeof line[0];j++) {
            float n = line[j][1]*.5f;
            for (int i=0;i<3;i++)
                bow(p,at,line[j][0],n,.00023f*line[j][2],pans[desk]+.18f*(i-1),0);
            at+=n;
        }
    }
}

static void pulse(Part *p)
{
    /* Cellos divide each bar three, three, two. A second section answers
       them a half beat later. In flight, the accents swing to half time. */
    for (int b=12; b<30; b++) {
        for (int j=0; j<8; j++) {
            if (b==23 && j>=6) break;
            int accent = b<24 ? j==0 || j==3 || j==6 : !(j%4);
            if (!accent && b<16) continue;
            int desk = accent ? 1 : (j%3==1 ? 2 : 3);
            float k = choir[b][desk];
            float v = (.98f+.07f*noise(p))*(accent ? .046f : .022f);
            float t = b*4 + j*.5f;
            if (b<16) v*=.65f;
            if (b>=24) v*=.78f;
            for (int i=0;i<3;i++) {
                bow(p,t,k,.22f,v,.27f*i-.1f,1);
                if (accent) bow(p,t,k+12,.16f,v*.55f,-.27f*i,1);
            }
        }
    }
}

/* Eight damped resonances in parallel. Rotation and loss are constant for
   2.67 ms at a time. This permits tight bends without resampling the sound. */
typedef float V8 __attribute__((vector_size(32)));
typedef struct { V8 u,v,f,loss,cs,sn; } Modes;
static void tune(Modes *m,float ratio)
{
    for (int j=0;j<8;j++) {
        float w = m->f[j]*(TAU*SEC)*ratio;
        m->cs[j] = cosf(w)*m->loss[j];
        m->sn[j] = sinf(w)*m->loss[j];
    }
}
static float resonate(Modes *m)
{
    V8 u=m->u, v=m->v;
    m->u=u*m->cs-v*m->sn;
    m->v=v*m->cs+u*m->sn;
    V8 t=m->u;
    return (t[0]+t[4])+(t[1]+t[5])+(t[2]+t[6])+(t[3]+t[7]);
}

static void pluck(Part *p,float beat,float key,float vol,float pan,float bend,int metal)
{
    Modes m[3] = {0};
    float f = hz(key + .027f*noise(p));
    float position = (.155f+.049f*noise(p))*PI;
    float energy=0;
    for (int i=0;i<24;i++) {
        int h=i%12+1;
        float freq=f*h*(1+.000052f*h*h + (i<12 ? 0 : .00185f));
        float a=sinf(h*position)/powf(h+.34f,.78f);
        float rate=1.19f+.00175f*f+.41f*h+.086f*h*h;
        if (i>=12) {a*=.55f; rate*=.65f;}
        if (metal) {
            /* Bowl and suspended metal plates */
            static const float ratios[8]={1,1.005f,2.12f,2.133f,2.87f,4.78f,5.08f,6.43f};
            freq = f*(ratios[i&7]+.0007f*noise(p));
            a=1/ratios[i&7];
            rate=.39f+.038f*(i&7)*(i&7)+.001f*freq;
            if (i>=8) a=0;
        }
        a*=bellcurve(freq/7200)*(.92f+.13f*noise(p));
        if (freq>16000) a=0;
        energy+=a*a;
        Modes *s=&m[i/8];
        float phase=(metal ? PI : .51f)*noise(p);
        s->u[i&7]=a*sinf(phase);
        s->v[i&7]=a*cosf(phase);
        s->f[i&7]=freq;
        s->loss[i&7]=expf(-rate*SEC);
    }
    int start = frame(beat);
    float dur = metal ? 4.7f : 2.34f;
    int n = samples(start,dur);
    Pair g = pos(pan,vol/sqrtf(energy));
    float pick=0, hi=0, body=0;
    for (int i=0;i<n;) {
        float t = i*SEC;
        float ratio = 1+.012f*expf(-t*47);
        ratio += bend*.05946f*ramp((t-.155f)*6)*ramp((.69f-t)*4);
        ratio += .0022f*sinf(t*33)*ramp((t-.2f)*5);
        if (!metal || i==0)
            for (int j=0;j<(metal?1:3);j++) tune(&m[j],metal ? 1:ratio);
        float hit=.71f*expf(-t*(metal ? 98 : 97));
        int end=i+128;
        if (end>n) end=n;
        for (;i<end;i++) {
            float x=resonate(&m[0]);
            if (!metal) x+=resonate(&m[1])+resonate(&m[2]);
            float r=smooth(&pick,noise(p),.67f);
            x+=hit*(r-smooth(&hi,r,.1f));
            float y=smooth(&body,x,metal ? .36f : .68f);
            put(p->a+start+i,g,y*unit(i*(1.f/87))*unit((n-i)*(1.f/9600)));
        }
    }
}

/* The broken opening phrase is gathered up and regularized in the middle. */
static void zither(Part *p)
{
    static const signed char dots[][4] = { // eighths, key, marking, bend
        {0, 59,86,0},{6, 66,76,0},{10, 69,61,2},{12, 74,75,0},
        {16, 67,81,0},{22, 66,69,1},{24,62,70,0},{29,59,61,0},
        {32, 54,85,0},{38,59,70,0},{42,62,64,2},{44,66,79,0},
        {48, 71,77,0},{54,74,63,0},{56,76,73,0},{59,69,65,0},
    };
    for (int i=0;i<16;i++) {
        const signed char *n=dots[i];
        pluck(p,.5f*n[0],n[1],.00177f*n[2],.02f*(n[1]-64)-.2f,n[3],0);
        if (i%4==0) pluck(p,.5f*n[0]+.052f,n[1]-12,.122f,.28f,0,0);
    }
    for (int b=8;b<30;b++) {
        static const int desk[2][8] = {
            {1,2,3,4,3,2,4,3},
            {1,3,2,4,3,2,1,3},
        };
        for (int j=0;j<8;j++) {
            if (b==23 && j>=6) break;
            if (b<12 && (j==1 || j==4 || j==7)) continue;
            if (b>=24 && j%2==1 && j!=5) continue;
            int k=desk[b&1][j];
            float note=choir[b][k];
            if (k==1 || (j==6 && b>=16)) note+=12;
            if ((b==15 || b==29) && j>=5 && k==3) note=61;
            float a = b<16 ? .083f : b>=24 ? .067f : .093f;
            float v = (j%3 ? .68f : 1)*a;
            pluck(p,b*4+j*.5f+.009f*noise(p),note,v,-.41f+.084f*k,0,0);
        }
    }
    /* Just the tips of the original motif in the last chord */
    pluck(p,120,50,.137f,.16f,0,0);
    pluck(p,120.087f,57,.102f,-.41f,0,0);
    pluck(p,120.16f,64,.126f,-.1f,0,0);
    pluck(p,120.26f,66,.083f,.28f,0,0);
    pluck(p,122.04f,74,.069f,.36f,0,0);
}

static void chimes(Part *p)
{
    /* A cascade on the other side of the stage. */
    static const int notes[]={ 59,62,64,66,69,71,74,76,78,81,83,86,88 };
    static const int targets[]={16,32,48,64,80,96,120};
    for (int j=0; j<7; j++) {
        int n=(j==0 ? 3 : j==1 || j==5 ? 13 : 7);
        float v=(j==0 ? .032f : j==5 ? .058f : .046f);
        for (int i=0;i<n;i++) {
            int k=notes[13-n+i];
            if (j==0 || j==3 || j==4) k-=12;
            float u=(float)i/n;
            pluck(p,targets[j]-.84f+.84f*(1-(1-u)*(1-u)),k,v*(.52f+.47f*u),.69f-u,.0f,0);
        }
        pluck(p,targets[j],(j==0 || j==3 ? 71 : 74),.067f,.32f,0,1);
    }
    pluck(p,8.07f,83,.038f,.62f,0,1);
    pluck(p,24.07f,83,.034f,-.56f,0,1);
    pluck(p,120.19f,81,.033f,-.61f,0,1);
}

/* Bamboo. A noisy jet drives a strongly pitched air column. Finger motion
   bends the pitch through each attack. The same pressure fluctuations drive
   the air, vibrato and overblowing into upper harmonics. */
static void pipe_note(Part *p,float beat,float key,float beats,float v,float bend)
{
    float f=hz(key), tlen=Q*beats;
    float high=unit((key-62)*.05f);
    float vibRate=TAU*(5.28f+.47f*noise(p)), phi=PI*noise(p);
    int start=frame(beat-.035f), n=samples(start,tlen+.115f);
    float jet=0, breath=0, air=0, hiss=0, drift=0;
    float phase=0, c1=0,c2=0,lpf=0;
    Pair g=pos(.077f+.047f*noise(p),v);
    for (int i=0;i<n;) {
        float t=i*SEC;
        float vibrato=sinf(phi+vibRate*t+.28f*sinf(t*5));
        float expression=ramp((t-.12f)*4.3f);
        float pressure=(.86f+.12f*sinf(PI*t/tlen)+.08f*vibrato*expression);
        float attack=(tlen<.2f ? .029f:.076f);
        float dynamic=ramp(t/attack)*ramp((tlen+.115f-t)*7.4f);
        float over=pressure*(.85f-.32f*high)*(.54f+.5f*dynamic);
        float finger=bend*.059f*ramp(1-t/(attack*1.52f));
        float release = tlen>.45f ? .016f*ramp((t-tlen+.081f)*5) : 0;
        float step=f*TAU*SEC*(1+finger-release+.0073f*vibrato*expression+.0037f*smooth(&drift,noise(p),.21f));
        float wind=(.22f+.69f*expf(-t*18)+.1f*release)*pressure*ramp((tlen+.085f-t)*9);
        int end=i+64;
        if (end>n) end=n;
        for (;i<end;i++) {
            float x=noise(p);
            float turbulence=smooth(&air,x,.43f);
            float spit=turbulence-smooth(&hiss,turbulence,.128f);
            float rough=smooth(&breath,x,.033f);
            /* Narrow tube resonance in the breath noise. */
            float bright=spit+.54f*c1;
            c1+=f*(TAU*2.7f*SEC)*(spit-.37f*c1-c2);
            c2+=f*(TAU*2.7f*SEC)*c1;
            phase+=step*(1+.013f*rough+.018f*spit);
            if (phase>TAU) phase-=TAU;
            float a = sinf(phase+.047f*spit);
            float col = a + over*( .37f*(1-2*a*a)+.28f*(3-4*a*a)*a
                                  +.091f*(1-8*a*a*(1-a*a)) );
            jet=smooth(&lpf,col*(1+.12f*turbulence+.13f*rough),.49f);
            put(p->a+start+i,g,unit(i*.002f)*(wind*bright+dynamic*pressure*jet));
        }
    }
}

/* Time, gate in sixteenths, pitch, strength and grace interval. */
typedef struct { unsigned char step,len,key,level; signed char grace; } Note;
static void play(Part *p,float at,const Note *line,int count,float level,int octave)
{
    for (int i=0;i<count;i++) {
        const Note *n=line+i;
        pipe_note(p,at+n->step*.25f,n->key+12*octave,n->len*.25f,n->level*level,n->grace);
    }
}
#define PLAY(at,phrase,level,octave) play(p,at,phrase,sizeof phrase/sizeof(*phrase),level,octave)

static void flute(Part *p)
{
    static const Note afar[]={
        {36, 7,71,64,-2}, {43, 2,73,53,-1},{45,10,71,61,1},
        {66, 3,66,51,-1}, {69,10,69,67,-2},
        {90, 6,71,77,-2}, {96, 7,74,78,-1},{103,3,76,58,-1},
        {106,7,69,66, 1},
    };
    static const Note theme[]={
        {0, 7,66,95,-2},{7, 1,64,69, 0},{8, 4,69,93,-1},{12, 4,71,87,-2},
        {16,9,69,91, 1},{25,3,66,75, 1},{28,4,64,71, 0},
        {32,11,66,91,-2},{43,1,64,58,0},{44,4,62,81,1},
        {48,7,61,79, 1},{55,5,64,72,-1},
        {63,1,66,52, 0},{64,8,67,92,-1},{72,4,71,95,-2},{76,4,74,99,-2},
        {80,6,69,92, 1},{86,2,71,74,-1},{88,6,66,88,1},
        {96,5,64,91,-2},{101,3,67,78,-1},{104,4,66,87,1},{108,4,62,82,1},
        {112,10,64,86,-2},
    };
    static const Note flight[]={
        {0, 9,71,89,-2},{9,2,73,68,-1},{11,5,74,90,-1},{16,7,69,77,2},
        {26,4,66,65,-1},{30,2,69,70,-1},
        {32,10,71,93,-1},{42,3,74,85,-2},{45,3,78,83,-1},{48,9,76,91,1},
        {64,7,74,84,-1},{71,1,76,56,0},{72,4,78,87,-1},{76,4,79,83,-1},
        {80,6,76,88,1},{86,2,73,79,1},{88,8,69,91,1},
        {96,6,71,93,-2},{102,6,74,95,-2},{108,4,78,96,-1},{112,7,76,97,1},
    };
    static const Note cadence[]={
        {0,6,76,91,-2},{6,2,79,78,-1},{8,4,78,85,1},{12,4,74,81,1},
        {16,11,76,93,-2},{27,1,78,65,0},{28,2,76,77,1},{30,2,73,67,1},
        {32,14,74,86,-1},
    };
    PLAY(0,afar,.00106f,0);
    PLAY(32,theme,.00149f,0);
    PLAY(64,flight,.00136f,0);
    play(p,96,theme,10,.00147f,1);
    pipe_note(p,108,71,1.41f,.116f,-1);
    pipe_note(p,109.5f,74,1.1f,.113f,-2);
    PLAY(112,cadence,.00149f,0);
}

/* Coupled skin and shell modes. Each stroke starts with a short resonant
   stick impact. The membrane pitch slides down as its tension relaxes. */
static void drum(Part *p,float beat,float pitch,float v,float pan,int size)
{
    static const float ratio[] = {1,1.51f,1.94f,2.38f,2.61f,3.54f,5.18f,9.33f};
    static const float strength[] = {1,.42f,.29f,.22f,-.21f,.18f,.12f,.09f};
    static const float decay[] = {4,6,9,13,16,24,44,58};
    Modes m={0};
    for (int j=0;j<8;j++) {
        m.f[j]=pitch*(ratio[j]+.015f*noise(p));
        m.v[j]=strength[j]*(1+.21f*noise(p));
        m.loss[j]=expf(-decay[j]*size*SEC);
    }
    int start=frame(beat);
    int n=samples(start,1.75f/size);
    Pair g=pos(pan,v);
    float stick=0, lp=0, hp=0;
    for (int i=0;i<n;) {
        float t=i*SEC;
        tune(&m,1+.11f*expf(-t*14)+.82f*expf(-t*86));
        float attack=(1.61f+.17f*size)*expf(-t*(31+9*size));
        int end=i+128;
        if (end>n) end=n;
        for (;i<end;i++) {
            float x=resonate(&m);
            float grit=smooth(&lp,noise(p),.48f);
            float brash=grit-smooth(&hp,grit,.081f);
            stick+=.63f*(x+attack*brash-stick);
            float y=stick/sqrtf(1+.65f*stick*stick);
            put(p->a+start+i,g,y*unit(i*.021f));
        }
    }
}

static void low_drums(Part *p)
{
    drum(p,.01f,51,.23f,.04f,1);
    drum(p,8,47,.184f,-.1f,1);
    drum(p,16,47,.218f,.08f,1);
    drum(p,24,52,.28f,.05f,1);
    drum(p,27,51,.15f,-.19f,1);
    drum(p,28,48,.235f,.12f,1);
    drum(p,30,51,.2f,-.15f,1);
    for (int b=8;b<30;b++) {
        float t=b*4;
        float v = b==8 || b==16 || b==24 ? .545f : b<16 ? .36f : b<24 ? .43f : .52f;
        drum(p,t,50,v,.01f,1);
        drum(p,t+.027f,78,v*.55f,.39f,2);
        if (b>=16 && b<24) {
            drum(p,t+1.5f,56,v*.74f,-.19f,1);
            if (b!=23) drum(p,t+3,62,v*.66f,-.03f,2);
        } else {
            drum(p,t+2,57,v*.83f,-.12f,1);
            if (b%2 && b!=29) drum(p,t+3.5f,64,v*.48f,.23f,2);
        }
    }
    drum(p,120,51,.34f,.08f,1);
}

/* Claves are small, high, heavily damped drums. The grace notes sit
   just ahead of the beat. A rimshot and a hand answer each other. */
static void hands(Part *p)
{
    static const unsigned char figures[4][16]={
        {8,0,0,2, 0,0,5,0, 7,0,0,0, 0,0,4,0},
        {0,0,2,0, 0,3,6,0, 7,0,3,0, 2,0,4,3},
        {8,0,2,0, 3,2,8,0, 3,0,5,2, 8,0,3,0},
        {8,0,0,0, 4,0,3,1, 7,0,0,2, 4,3,2,3},
    };
    for (int b=6;b<30;b++) {
        for (int i=0;i<16;i++) {
            if ((b==23 && i>=12) || (b==29 && i>=14)) break;
            int row=b<12 ? 0 : b<16 ? 1 : b<24 ? 2 : 3;
            int mark=figures[row][i];
            if (b==7 || b==15 || b==22 || b==29) {
                if (i>=8) mark=(i%2 ? 3 : 6)+(i-8)/3;
            }
            if (!mark) continue;
            float t=4*b+i*.25f+.008f*noise(p), side=i%2 ? .47f : -.44f;
            float v=mark*(b<8 ? .011f : b<16 ? .019f : b<24 ? .026f : .031f);
            if (mark>=7) {
                drum(p,t-.052f,142,v*.42f,-side,3);
                drum(p,t,104,v,side,2);
                drum(p,t+.009f,179,v*.67f,-side,3);
            } else {
                drum(p,t,158+23*noise(p),v,side,4);
                drum(p,t+.018f,536,v*.34f,side,9);
            }
            if (b>=16 && i%4==2)
                drum(p,t,724,.052f,-side,8);
        }
    }
}

/* Wind across reeds, rising and falling metal, and a few isolated bird
   calls in the pauses. Both channels are synthesized independently. */
static void breeze(Part *p)
{
    static const unsigned char peaks[]={8,16,24,32,48,64,80,96,112,120};
    for (int ch=0;ch<2;ch++) {
        float lo=0,mid=0,hi=0,s=0,drift=0,slow=0;
        float air=0,flap=0,hiss=0;
        for (int i=0;i<LEN;i++) {
            if ((i&63)==0) {
                float t=i*(1.f/BEAT);
                float ripple=.7f+.31f*sinf(t*1.03f+ch)+.17f*sinf(2.84f*t+ch);
                air=.062f*ripple;
                hiss=0;
                for (int j=0;j<10;j++) {
                    float d=t-peaks[j], major=(j==3 || j==5 || j==7);
                    float swell=major ? .187f:.069f;
                    air+=swell*bellcurve((d+.4f)*(major ? .56f:1.55f));
                    if (d>=0) hiss+=(major ? .094f : .034f)*expf(-d*(major ? .84f : 1.1f));
                }
                /* Accelerating feather strokes in the last ascent. */
                float motion=bellcurve((t-95)*.16f);
                flap=.153f*motion*ramp(.5f+.5f*sinf(t*12-.54f*ch));
                if (t>95 && t<96) air*=.45f;
            }
            float x=noise(p);
            float bass=smooth(&lo,x,.033f);
            float gust=bass-smooth(&slow,bass,.0075f);
            float whisper=smooth(&mid,x,.18f)-bass;
            float sheen=smooth(&hi,x,.76f)-mid;
            float fuzz=1+3.6f*smooth(&drift,x,.0037f);
            float mist=smooth(&s,x,.55f)-mid;
            float y=(air+flap)*(gust*1.29f+whisper*.4f+mist*.12f)+hiss*(sheen+.11f*mist)*fuzz;
            if (ch) p->a[i].r+=y;
            else p->a[i].l+=y;
        }
    }
    for (int i=0; i<17;i++) {
        float at= i<7 ? 17+.52f*i : 60.5f+.41f*(i-7);
        float pitch=1780+410*noise(p);
        int start=frame(at+.16f*noise(p));
        float dur=.117f+.064f*noise(p), phase=0;
        float end=noise(p);
        Pair g=pos(noise(p)*.83f,.007f+.0035f*noise(p));
        int n=samples(start,dur);
        for (int j=0;j<n;j++) {
            float u=(float)j/n, a=sinf(PI*u);
            phase+=TAU*SEC*pitch*(.9f+.27f*a+.31f*u*end);
            put(p->a+start+j,g,sinf(phase)*a*a);
        }
    }
}

/* A distant chorus opens from 'oo' to 'ah' as the flock gathers. The
   moving formants pick out harmonics of each voice's glottal waveform. */
static void singer(Part *p,float beat,float key,float beats,float v,float pan,float vowel)
{
    float f=hz(key+.086f*noise(p));
    float size=1+.088f*noise(p)+(key-57)*.005f;
    float phase=PI*noise(p), rate=(5.18f+.53f*noise(p))*TAU;
    float wait=.093f*noise(p);
    int start=frame(beat-.35f+wait);
    float sustain=beats*Q, duration=sustain+.61f;
    int n=samples(start,duration);
    Pair g=pos(pan,v);
    Modes m={0};
    for (int j=0;j<8;j++) {
        m.f[j]=f*(j+1);
        m.loss[j]=1;
        float ph=(j+1)*phase+.18f*noise(p);
        m.u[j]=sinf(ph);
        m.v[j]=cosf(ph);
    }
    V8 gain={0};
    float jitter=0;
    for (int i=0;i<n;) {
        float t=i*SEC;
        float vib=sinf(t*rate+phase+.38f*sinf(t*4));
        float bend=.0073f*vib*ramp(t*2.7f)+.005f*smooth(&jitter,noise(p),.16f)-.025f*expf(-t*7);
        float shape=ramp(t*2.43f)*ramp((duration-t)*1.74f);
        float open=vowel*(.19f+.74f*ramp(t*1.35f)+.07f*sinf(t*4+phase));
        float energy=0;
        V8 a;
        for (int h=0;h<8;h++) {
            float x=m.f[h]/size;
            float f1=bellcurve((x-367-415*open)/129);
            float f2=bellcurve((x-827-392*open)/139);
            float f3=bellcurve((x-2749)/312);
            a[h]=(.09f+1.23f*f1+.57f*f2+.18f*f3)/(1+.00048f*x);
            energy+=a[h]*a[h];
        }
        a*=shape*(1+.051f*vib)/sqrtf(energy);
        V8 inc=(a-gain)*(1.f/256);
        tune(&m,1+bend);
        int end=i+256;
        if (end>n) end=n;
        for (;i<end;i++) {
            resonate(&m);
            V8 y=m.u*(gain+=inc);
            float x=y[0]+y[1]+y[2]+y[3]+y[4]+y[5]+y[6]+y[7];
            put(p->a+start+i,g,x);
        }
    }
}

static void voices(Part *p)
{
    static const unsigned char form[] = {
        0,0,0,0,0,0,14,28, 54,38,24,17,42,29,25,24,
        0,0,0,0,27,42,58,77, 100,82,89,80,74,68,42,0
    };
    for (int b=6;b<=30;b++) if (form[b]) {
        for (int line=1;line<=3;line++) {
            float key=choir[b][line];
            float duration=b==23 ? 2.45f : b==30 ? 6.7f : 4;
            if (line==3 && (b==7 || b==15 || b==29)) key=64;
            for (int i=0;i<5;i++)
                singer(p,b*4,key,duration,form[b]*.000155f,(i-2)*.34f,.23f+form[b]*.0073f);
        }
    }
}

/* Ink impacts. One falling drop and smaller satellites ring at radii
   that contract quickly, so the frequency lifts out of the noise. */
static void drops(Part *p)
{
    static const float times[]={0,3,5,6,8,11,12,14.5f,16,19,21,22,24,27,28,29.5f,120,122};
    for (unsigned j=0;j<sizeof times/sizeof *times;j++) {
        float pan=.61f*noise(p);
        float v=(j<4 ? .154f : j<12 ? .112f : .087f)*(1+.18f*noise(p));
        for (int k=0;k<6;k++) {
            float u=(k+.5f)/6;
            float pitch=(440+1160*u)*(1+.26f*noise(p));
            int start=frame(times[j]+k*(.055f+.049f*noise(p)));
            int n=samples(start,.29f);
            float q=0,r=0,h=0;
            Pair g=pos(pan+.27f*noise(p),v/(1+k));
            for (int i=0;i<n;i++) {
                float t=i*SEC;
                float air=smooth(&h,noise(p),.58f);
                float hz0=pitch*(.85f+.61f*ramp(t*(9+14*u)));
                q+=TAU*SEC*hz0;
                float rise=unit(t*2400);
                float x=.54f*sinf(q)+.29f*sinf(q*1.062f);
                float spit=air-smooth(&r,air,.16f);
                put(p->a+start+i,g,rise*(x+.96f*spit)*expf(-t*(23+33*u)));
            }
        }
    }

    /* Tiny suspended bronze plates answer the low skins. */
    for (int b=12;b<30;b++) {
        for (int j=0;j<8;j++) {
            if ((b<16 && j%2==0) || (b==23 && j>5)) continue;
            float t=4*b+j*.5f+.01f*noise(p);
            int open=(j==3 || j==6);
            int start=frame(t);
            int n=samples(start,open ? .57f : .193f);
            Modes m={0};
            float v=(b<16 ? .006f : b>=24 ? .011f : .014f);
            Pair g=pos(j%2 ? -.53f:.39f,v*(open ? 1.49f:.69f));
            for (int k=0;k<8;k++) {
                m.f[k]=2517+794*k+411*noise(p);
                m.v[k]=.62f*noise(p);
                m.loss[k]=expf(-SEC*(1+.13f*k)*(open ? 13:37));
            }
            tune(&m,1);
            float r=0;
            for (int i=0;i<n;i++) {
                float x=noise(p);
                float rasp=(x-smooth(&r,x,.53f))*expf(-i*(SEC*74));
                put(p->a+start+i,g,(resonate(&m)+rasp)*unit(i*.023f));
            }
        }
    }
}

/* A distant mountain wall and an eight-line diffusing hall. The feedback
   matrix is orthogonal. Damping in each loop makes the top octave die away
   first, leaving the long, darker part of each chord hanging in the air. */
static Pair hall(Pair in)
{
    static const int lag[]={1297,1901,2099,2467,2789,3121,3617,4013};
    static float delay[8][4096], damp[8], dc[8];
    static int cursor;
    float x[8];
    for (int j=0;j<8;j++) {
        float a=delay[j][(cursor-lag[j])&4095];
        float f=smooth(damp+j,a,.57f);
        x[j]=f-smooth(dc+j,f,.0047f);
    }
    Pair ret={ (x[0]+x[2]-x[4]-x[6])*.43f, (x[1]-x[3]+x[5]-x[7])*.43f };
    for (int s=1;s<=4;s*=2) {
        for (int j=0;j<8;j+=s*2) {
            for (int k=j; k<j+s; k++) {
                float a=x[k], b=x[k+s];
                x[k]=a+b;
                x[k+s]=a-b;
            }
        }
    }
    for (int j=0;j<8;j++) {
        float send=(j&1) ? in.r : in.l;
        delay[j][cursor]=x[j]*.317f+send*((j==2 || j==5 || j==6) ? -.5f:.5f);
    }
    cursor=(cursor+1)&4095;
    return ret;
}

/* Each part owns its sample buffer and random sequence. Reducing the
   parts in a fixed order makes the mix independent of thread scheduling. */
static Part part[PARTS];
static void *perform(void *arg)
{
    Part *p=arg;
    int j=p-part;
    p->a=calloc(LEN,sizeof(Pair));
    p->rng=(j+5)*0x1ac0321u;
    switch (j) {
        case 5: pulse(p); break;
        case 6: zither(p); break;
        case 7: chimes(p); break;
        case 8: flute(p); break;
        case 9: low_drums(p); break;
        case 10: hands(p); break;
        case 11: breeze(p); break;
        case 12: voices(p); break;
        case 13: drops(p); break;
        default: strings(p,j);
    }
    return 0;
}

void compose(float *dst)
{
    pthread_t threads[PARTS];
    for (int j=0;j<PARTS;j++) {
        if (pthread_create(threads+j,0,perform,part+j)) {
            perform(part+j);
            threads[j]=0;
        }
    }
    for (int j=0;j<PARTS;j++) if (threads[j]) pthread_join(threads[j],0);
    /* Dotted eighth ping-pong on koto, chimes and flute. */
    enum { ECHO = 3*BEAT/4 };
    static Pair echo[ECHO];
    int e=0;
    Pair hp={0}, echoTone={0}, high={0};
    float env=.021f;
    static const float gains[PARTS]={1,1.38f,1.19f,1.25f,1.17f, 1.74f,1.07f,.99f,.79f,.76f,.89f,.91f,1,1};
    static const float room[PARTS]={.21f,.4f,.48f,.52f,.56f, .38f,.44f,.56f,.49f,.26f,.39f,.31f,.8f,.49f};
    for (int i=0;i<LEN;i++) {
        Pair mix={0}, send={0}, lead={0};
        for (int j=0;j<PARTS;j++) {
            Pair a=part[j].a[i];
            put(&mix,a,gains[j]);
            put(&send,a,gains[j]*room[j]);
            if (j>=6 && j<=8) put(&lead,a,gains[j]);
        }
        smooth(&echoTone.l,echo[e].r,.34f);
        smooth(&echoTone.r,echo[e].l,.34f);
        echo[e]=(Pair){lead.l+.39f*echoTone.l,lead.r+.39f*echoTone.r};
        if (++e>=ECHO) e=0;
        put(&send,echoTone,.22f);
        put(&mix,echoTone,.18f);
        Pair roomTone=hall(send);
        put(&mix,roomTone,.94f);
        /* Soften the top end, open the stereo image and trim rumble.
           Slow stereo-linked compression keeps the drum transients. */
        smooth(&high.l,mix.l,.73f);
        smooth(&high.r,mix.r,.73f);
        mix=high;
        float width=.093f*(mix.l-mix.r);
        mix.l+=width;
        mix.r-=width;
        float a=mix.l-smooth(&hp.l,mix.l,.0028f);
        float b=mix.r-smooth(&hp.r,mix.r,.0028f);
        float sq=.5f*(a*a+b*b);
        smooth(&env,sq,.000098f);
        float volume=.94f/sqrtf(.57f+3.1f*env);
        a*=volume;
        b*=volume;
        float gate=.955f*ramp((LEN-i)*(1.f/83000))*unit(i*(1.f/450));
        *dst++=a*gate/sqrtf(1+a*a);
        *dst++=b*gate/sqrtf(1+b*b);
    }
    for (int j=0;j<PARTS;j++) free(part[j].a);
}
