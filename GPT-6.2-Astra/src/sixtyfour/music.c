/*
 * Imago, 24 bars in 4/4, quarter = 90. The grain of the first movement
 * collects into an ostinato, then opens into a bowed melody at bar 14.
 * Oscillators, transients, and the room are synthesized at 48 kHz.
 */
#include <math.h>
#include <stdint.h>
#include <string.h>

enum { RATE = 48000, STEP = 16000, TABLE = 8192, VOICES = 48 };
enum { HARP, GLASS, VIOLA, BASS, AIR, KNOCK, VEIL };
static float wave[TABLE + 1];

typedef struct {
    int type, age, hold;
    float phase, increment, vibrato, amplitude, decay, gain, left, right;
    float colour, filter;
} Voice;
static Voice voices[VOICES];
static unsigned random_state;

static float sat(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static float random_bipolar(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return (float)(random_state >> 9) * (1.f / 4194304.f) - 1.f;
}
static float sine(float phase) {
    int i = (int)phase;
    float f = phase - (float)i;
    i &= TABLE-1;
    return wave[i] + (wave[i+1]-wave[i])*f;
}
static void note(int instrument, int pitch, float length, float velocity, float pan) {
    int id = 0;
    for (int i=0; i<VOICES; ++i) {
        if (voices[i].gain < .00002f) { id=i; break; }
        if (voices[i].gain < voices[id].gain) id=i;
    }
    Voice *v = &voices[id];
    *v = (Voice){0};
    v->type=instrument; v->hold=(int)(length*RATE);
    v->increment=440.f*exp2f((pitch-69)/12.f)*(float)TABLE/RATE;
    v->amplitude=velocity; v->gain=velocity;
    v->vibrato=(1.f+random_bipolar())*2500.f;
    v->left=sqrtf((1.f-pan)*.5f); v->right=sqrtf((1.f+pan)*.5f);
    static const float tails[]={1.28f,1.9f,.37f,.48f,.17f,.35f,1.5f};
    v->decay=expf(-4.f/(tails[instrument]*RATE));
    v->colour=1;
}

/* A four-bar harmonic cell mutates across the three movements. */
static const int chords[8][6]={
    {38,50,57,60,65,69},{34,53,57,60,65,69},
    {43,50,55,58,62,69},{33,52,57,62,64,70},
    {38,53,57,60,64,69},{41,53,57,60,64,67},
    {31,50,55,58,62,65},{33,52,57,61,64,67}
};
static const int bars[24]={0,0,1,1,2,3,0,1,2,3,4,6,7,0,1,5,2,3,4,1,6,7,0,0};
static const int tune[11][4]={
    {74,0,72,69},{70,0,69,65},{72,0,76,77},{74,0,70,67},
    {69,0,73,76},{77,0,76,72},{74,0,70,65},{67,0,70,74},
    {73,0,76,79},{78,0,76,69},{74,0,0,0}
};
static const int arp[8]={1,3,2,4,1,5,3,4};
static void conduct(int index) {
    int bar=index/8, beat=index%8;
    if (bar>=24) return;
    const int *ch=chords[bars[bar]];
    if (bar==23 && beat>=1) return;
    if (bar<6) {
        if (beat==0 || (beat==5 && bar>0) || (beat==3 && bar>2)) {
            int string=(bar*3+beat*2)%4+2;
            note(GLASS,ch[string]+12,0,.13f+.02f*(bar%3),.60f*sinf(index*2.1f));
            if (bar>1) note(HARP,ch[string],.015f,.16f,-.35f);
        }
        if (beat==0 && (bar%2==0 || bar>=4)) {
            note(VEIL,ch[1],3.3f,.105f,-.25f);
            note(VEIL,ch[2]+12,3.0f,.065f,.52f);
        }
        if (bar>=3 && beat%4==2) note(AIR,79,.018f,.045f,.7f);
        return;
    }
    if (beat==0) {
        note(BASS,ch[0],bar==23 ? 1.f:1.8f,.34f,0);
        note(VEIL,ch[2],2.0f,.12f,-.4f);
        note(VEIL,bar>=22?66:ch[4],2.1f,.10f,.43f);
    }
    if (bar==23) {
        note(VIOLA,74,1.1f,.23f,0);
        note(GLASS,86,0,.12f,.3f);
        return;
    }
    if (bar>=8 || beat%2==0 || beat==7)
        note(HARP,ch[arp[beat]]+(beat==7?12:0),.027f,
             (.18f+.05f*(beat%4==0))*(bar==12?.8f:1.f),-.5f+.13f*beat);
    if (beat==0 || (beat==4 && bar>8))
        note(KNOCK,bar>=13?43:50,.01f,bar>=13?.20f:.14f,-.1f);
    if (bar>=10 && beat%2==1)
        note(AIR,83,.012f,beat==7?.075f:.035f,.44f);
    if (bar>=13 && beat%2==0) {
        int m=tune[bar-13][beat/2];
        if (m) {
            note(VIOLA,m,beat==0?1.03f:.40f,.265f,-.16f);
            if (beat==0) note(GLASS,m+12,.005f,.087f,.56f);
        }
    } else if (bar>=7 && (beat==0 || (beat==6 && bar>9))) {
        note(VIOLA,(beat==0?ch[3]:ch[4]),beat==0?1.8f:.52f,.20f,.05f);
    }
}

static float vibrato_step, drift_step;
static float render_voice(Voice *v, float noise) {
    if (v->gain < .00002f) return 0;
    float p=v->phase, n=0, attack=1;
    switch (v->type) {
    case HARP:
        /* A struck double course, with a dying fourth partial. */
        attack=sat(v->age*.009f);
        n=.63f*sine(p)+.20f*sine(2.003f*p)+v->colour*(.22f*sine(3.f*p)+.13f*sine(5.002f*p));
        v->colour*=.99990f;
        break;
    case GLASS:
        attack=sat(v->age*.006f);
        n=.63f*sine(p)+.30f*v->colour*sine(2.746f*p)+.13f*v->colour*sine(5.39f*p);
        v->colour*=.999957f;
        break;
    case VIOLA:
        attack=sat(v->age*.00011f);
        attack=attack*attack*(3-2*attack);
        n=.56f*sine(p)+.26f*sine(2*p)+.14f*sine(3*p)+.08f*sine(4*p)+.06f*sine(6*p)+.04f*sine(7*p);
        n*=.88f+.09f*sine(v->vibrato);
        break;
    case VEIL:
        attack=sat(v->age*.000021f);
        n=.71f*sine(p)+.21f*sine(2*p)+.07f*sine(4*p);
        n*=.82f+.16f*sine(v->vibrato);
        break;
    case BASS:
        attack=sat(v->age*.00038f);
        n=.72f*sine(p)+.23f*sine(2*p)+.09f*sine(3*p);
        break;
    case AIR:
        attack=sat(v->age*.008f);
        v->filter+=.18f*(noise-v->filter);
        n=(noise-v->filter)*.48f+.08f*sine(2*p);
        break;
    default:
        attack=sat(v->age*.014f);
        n=.77f*sine(p)+.23f*v->colour*noise;
        v->colour*=.9986f;
    }
    float bend=1.f;
    if(v->type==VIOLA) bend+=.0035f*sine(v->vibrato)*attack;
    if(v->type==KNOCK) bend+=2.1f*v->colour;
    v->phase+=v->increment*bend;
    /* Non-integral bell ratios need a long phase period. */
    if(v->phase>TABLE*256.f) v->phase-=TABLE*256.f;
    v->vibrato+=v->type==VEIL?drift_step:vibrato_step;
    if(v->vibrato>TABLE) v->vibrato-=TABLE;
    if(++v->age>v->hold) v->gain*=v->decay;
    return n*v->gain*attack;
}

static float delay[4][3407], lowpass[4], bed[2];
static int heads[4];
static const int lengths[4]={2039,2503,2957,3407};
void score_init(void) {
    for(int i=0;i<=TABLE;i++) wave[i]=sinf((float)i*6.28318530718f/TABLE);
    random_state=0x676c6173u;
    vibrato_step=5.17f*TABLE/RATE;
    drift_step=.39f*TABLE/RATE;
    memset(voices,0,sizeof voices); memset(delay,0,sizeof delay);
    memset(heads,0,sizeof heads); memset(lowpass,0,sizeof lowpass); memset(bed,0,sizeof bed);
}

void score_block(float *stereo,int frames,int first_frame) {
    for (int i=0;i<frames;i++) {
        int sample=first_frame+i;
        if(sample%STEP==0) conduct(sample/STEP);
        float l=0,r=0,n=random_bipolar();
        for(int k=0;k<VOICES;k++) {
            Voice *v=&voices[k];
            float x=render_voice(v,n);
            l+=x*v->left; r+=x*v->right;
        }
        float sec=(float)sample/RATE;
        /* A very quiet silk rasp in the space surrounding the instruments. */
        bed[0]+=.025f*(n-bed[0]); bed[1]+=.001f*(bed[0]-bed[1]);
        float wind=.018f+.016f*sine(sec*1660.f);
        l+=bed[0]*wind; r+=(bed[0]-bed[1])*wind;
        /* Four mutually coupled, damped delay lines in a diagonal stereo room. */
        float a=lowpass[0], b=lowpass[1], c=lowpass[2], d=lowpass[3];
        float f[4]={l*.35f+(a+b+c+d)*.399f,
                    r*.35f+(a-b+c-d)*.399f,
                    r*.25f+(a+b-c-d)*.399f,
                    l*.25f+(a-b-c+d)*.399f};
        for(int j=0;j<4;j++){
            int h=heads[j];
            lowpass[j]+=.56f*(delay[j][h]-lowpass[j]);
            delay[j][h]=f[j]; heads[j]=(h+1==lengths[j])?0:h+1;
        }
        l+=.58f*(a+c); r+=.58f*(b+d);
        float env=sat(sec*1.5f)*sat((64.f-sec)/2.2f);
        stereo[2*i]=env*1.22f*l/(1.f+.46f*fabsf(l));
        stereo[2*i+1]=env*1.22f*r/(1.f+.46f*fabsf(r));
    }
}
