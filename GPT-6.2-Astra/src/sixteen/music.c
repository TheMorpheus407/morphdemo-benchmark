#include <math.h>
#include <stdint.h>
#include <string.h>

/* The press turns at 128 bpm. One sixteenth is exactly 5625 frames at 48 kHz. */
enum { RATE=48000, STEP=5625, TABLE=2048, TINES=8, D8=16875 };
static float wave[TABLE];
static uint32_t noise_state, kick_phase, bass_phase;
static float kick, kick_bend, hat, snare, clap, old_noise, snare_filter;
static float bass, bass_filter, hat_level, pad_gain, pad_target, final_gain;
static uint32_t bass_inc;
static uint32_t chord_ph[4][2];
static float chord_inc[4], chord_target[4];
typedef struct {
    uint32_t phase, overtone, clang, delta[3];
    float body, metal, attack, pan;
} Tine;
static Tine tine[TINES];
static int voice, tick;
static float echoes[2][D8], room[4][8192], damp[4];
static int ei, ri;
static const uint32_t comb_len[4]={1867,2401,2917,3499};
static const int roots[8]={38,34,41,36,38,31,34,36};
static const int modes[8]={0,1,1,1,0,0,1,1};

static float osc(uint32_t phase){return wave[phase>>21];}
static uint32_t hz(float frequency){return (uint32_t)(frequency*(4294967296.0/RATE));}
static uint32_t pitch(int midi){return hz(440.0f*exp2f((midi-69)/12.f));}
static float random_bipolar(void){
    noise_state=noise_state*1664525u+1013904223u;
    return (int32_t)noise_state*(1.f/2147483648.f);
}
static void strike(int note,float volume,float pan){
    Tine *v=&tine[voice++ % TINES];
    v->phase=v->overtone=v->clang=0;
    uint32_t d=pitch(note);
    v->delta[0]=d;
    v->delta[1]=(uint32_t)(2.009*d);
    v->delta[2]=(uint32_t)(3.987*d);
    v->body=volume; v->metal=volume; v->attack=0; v->pan=pan;
}
static void harmony(int root,int major,float gain){
    int third=major?4:3;
    int chord[4]={root+12,root+12+third,root+19,root+26};
    for(int i=0;i<4;i++)chord_target[i]=pitch(chord[i]);
    pad_target=gain;
}
static void sequence(int k){
    int bar=k/16, step=k%16;
    int move=(bar/2)%8, root=roots[move], major=modes[move];
    if(bar>=24){int cad[4]={34,36,38,38};root=cad[(bar-24)/2];major=bar<28;}
    if(bar>=30){root=38;major=0;}
    if(step==0)harmony(root,major,bar<4?.10f:bar<12?.22f:bar<19?.16f:bar<30?.29f:.14f);
    if(bar>=30){
        if(bar==30 && step==0){strike(74,.36f,.35f);strike(81,.20f,.68f);}
        return;
    }
    int drums=bar>=6;
    int negative=bar>=12 && bar<20;
    int closing=bar>=24;
    if(drums && ((step==0) || (bar>=10 && (step==8 || (step==11 && bar%2==1))) ||
                  (closing && step==6 && bar%2==0))){
        kick=(bar<8?.58f:.98f); kick_bend=.95f; kick_phase=0;
    }
    if(drums && (step==4 || (step==12 && bar>=8))){
        snare=bar<10?.41f:.75f;clap=negative?.48f:.28f;
    }
    if((bar==19 || bar==23) && step>=10 && step%2==bar%2){snare=.34f+.03f*(step-10);}
    static const int bass_steps[16]={0,-1,-1,7,-1,-1,12,-1,0,-1,7,-1,-1,12,-1,-1};
    int bt=bass_steps[step];
    if(bt>=0 && bar>=4 && (bar>=8 || step==0 || step==8)){
        bass_inc=pitch(root+(negative && step==6 ? 0:bt)-12);
        bass=step%8==0?.96f:.55f;
    }
    if((bar>=4 && step%2==0) || (negative && step%4==3) || (closing && step%8==7)){
        hat=.52f+(step%4==2?.34f:0);hat_level=step%8==6?.9990f:.9967f;
    }
    static const unsigned line[8]={0x1241,0x4849,0x2921,0x4489,0x5265,0x6889,0x2525,0x4091};
    unsigned rhythm=line[bar%8];
    if(bar<4)rhythm=(unsigned[]){0x1001,0x0420,0x8040,0x0942}[bar];
    if(negative)rhythm=(unsigned[]){0x0941,0x4249,0x2491,0x4A21}[bar%4];
    if((rhythm>>step)&1){
        const int tier[16]={0,4,2,1,3,0,4,2,1,3,2,4,1,0,2,3};
        int shapes[5]={0,major?4:3,7,12,14};
        int n=shapes[tier[(step+bar/2)%16]];
        int octave=(negative?24:36)+(closing && step==0?12:0);
        float vol=(step%4==0?.44f:.31f)*(bar<4?.8f:1.f);
        strike(root+n+octave,vol,.24f+.52f*((step*7+bar*3)%13)/12.f);
    }
    if(closing && (step==0 || (step==10 && bar%2)) ){
        int melody[6]={5,2,4,0,3,0};
        int top=root+36+melody[bar-24]+(step==10?7:0);
        strike(top,.34f,.40f);
    }
}
void score_init(void){
    for(int i=0;i<TABLE;i++)wave[i]=sinf(6.283185307f*i/TABLE);
    noise_state=82671;tick=0;voice=0;ei=ri=0;
    kick_phase=bass_phase=bass_inc=0;
    kick=kick_bend=hat=snare=clap=bass=bass_filter=old_noise=snare_filter=0;
    pad_gain=0; final_gain=1;
    memset(tine,0,sizeof(tine));memset(room,0,sizeof(room));memset(damp,0,sizeof(damp));
    memset(echoes,0,sizeof(echoes));memset(chord_ph,0,sizeof(chord_ph));
    harmony(38,0,.10f);
    for(int j=0;j<4;j++)chord_inc[j]=chord_target[j];
}
void score_block(float *stereo,int frames,int first_frame){
    for(int i=0;i<frames;i++){
        int current=first_frame+i;
        if(current==tick*STEP){sequence(tick);tick++;}
        float n=random_bipolar(), hp=n-old_noise;old_noise=n;
        float pl=0,pr=0;
        for(int j=0;j<TINES;j++){
            Tine *v=&tine[j];
            if(v->body<.00008f)continue;
            v->phase+=v->delta[0];v->overtone+=v->delta[1];v->clang+=v->delta[2];
            v->attack+=.014f*(1.f-v->attack);
            float bell=v->attack*(v->body*osc(v->phase)+v->metal*(.35f*osc(v->overtone)+.29f*osc(v->clang)));
            pl+=bell*(1.f-v->pan);pr+=bell*v->pan;
            v->body*=.99992f;v->metal*=.99968f;
        }
        pad_gain+=.00013f*(pad_target-pad_gain);
        float ml=0,mr=0;
        for(int j=0;j<4;j++){
            chord_inc[j]+=.00072f*(chord_target[j]-chord_inc[j]);
            chord_ph[j][0]+=(uint32_t)(chord_inc[j]*.9984f);
            chord_ph[j][1]+=(uint32_t)(chord_inc[j]*1.0016f);
            uint32_t a=chord_ph[j][0],b=chord_ph[j][1];
            ml+=osc(a)+.22f*osc(a*2u)+.07f*osc(a*3u);
            mr+=osc(b)+.22f*osc(b*2u)+.07f*osc(b*3u);
        }
        float swell=.73f+.13f*osc((uint32_t)current*hz(.267f))+.14f*(1.f-kick);
        ml*=pad_gain*.23f*swell;mr*=pad_gain*.23f*swell;
        bass_phase+=bass_inc;
        float b=(osc(bass_phase)+.35f*osc(2u*bass_phase)+.25f*osc(3u*bass_phase)+.14f*osc(5u*bass_phase));
        bass_filter+=(.033f+.13f*bass)*(b-bass_filter);
        float low=.29f*bass*bass_filter; bass*=.99983f;
        kick_phase+=hz(47.f+137.f*kick_bend);
        float drum=.71f*kick*osc(kick_phase);kick*=.99976f;kick_bend*=.99885f;
        snare_filter+=.21f*(n-snare_filter);
        float brush=snare_filter*.75f+.23f*hp;
        drum+=snare*brush+snare*snare*.19f*osc((uint32_t)current*hz(183.f));
        drum+=clap*.32f*(n-snare_filter);
        snare*=.99956f; clap*=.9988f;
        float ts=.080f*hat*hp; hat*=hat_level;
        float el=echoes[0][ei],er=echoes[1][ei];
        echoes[0][ei]=pr+.33f*er;echoes[1][ei]=pl+.33f*el;if(++ei==D8)ei=0;
        float room_in=.23f*(pl+pr)+.12f*(ml+mr)+.10f*(el+er)+.07f*snare*brush;
        for(int j=0;j<4;j++){
            float tap=room[j][((unsigned)ri-comb_len[j])&8191u];
            damp[j]+=.46f*(tap-damp[j]);
        }
        float sum=(damp[0]+damp[1]+damp[2]+damp[3])*.5f;
        for(int j=0;j<4;j++)room[j][ri]=room_in+.76f*(sum-damp[j]);
        ri=(ri+1)&8191;
        float left=drum+low+ts*.83f+pl+ml+.21f*el+.53f*(damp[0]+damp[2]);
        float right=drum+low+ts+pr+mr+.21f*er+.53f*(damp[1]+damp[3]);
        if(current<9600){left*=current/9600.f;right*=current/9600.f;}
        if(current>57*RATE)final_gain=fmaxf(0.f,(60*RATE-current)/(3.f*RATE));
        left*=1.15f;right*=1.15f;
        stereo[2*i]=final_gain*left/(1.f+.49f*fabsf(left));
        stereo[2*i+1]=final_gain*right/(1.f+.49f*fabsf(right));
    }
}
