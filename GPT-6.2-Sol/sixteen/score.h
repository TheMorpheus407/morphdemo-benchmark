enum { RATE = 48000, DELAY = 65536 };

static float waves[8193], pitches[128], echo[DELAY][2];
static float murmur, breath, previous_noise;
static unsigned frame, seed = 70281;
static const unsigned char harmony[][5] = {
    {38,53,57,60,64}, {34,53,57,60,62}, {33,53,57,60,67}, {36,52,55,62,64},
    {43,53,58,62,69}, {34,50,57,64,65}, {38,53,57,60,69}, {33,52,55,61,69}
};
static const unsigned char progression[] = {0,0,1,4,0,1,2,7,4,5,6,7,0,1,0};
static const signed char arpeggio[] = {1,-1,3,2,4,-1,3,2, 1,2,-1,4,3,2,4,-1};
static const unsigned char accents[] = {0,0,1,0, 0,1,0,0, 0,0,1,0, 0,0,1,0};

static float clamp(float value) {
    return fminf(fmaxf(value, 0), 1);
}

static float swell(float start, float end, float t) {
    float x = clamp((t - start) / (end - start));
    return x*x*(3-2*x);
}

static float percussion(float t) {
    return (swell(9, 18, t) * (1 - .93f*swell(29, 31, t))
            + .96f*swell(32, 35, t)) * (1 - swell(46.5f, 51, t));
}

static float render_pulse(float t, float rate, float decay) {
    return expf(-decay*(t*rate - floorf(t*rate)));
}

static float sine(float cycle) {
    float i = (cycle-floorf(cycle))*8192;
    int j = (int)i;
    return waves[j] + (waves[j+1]-waves[j])*(i-j);
}

static float random_signed(void) {
    seed = seed*1664525u+1013904223u;
    return (int32_t)seed * (1.0f/2147483648.0f);
}

static void initialize_score(void) {
    for(int i=0;i<=8192;i++) waves[i]=sinf(i*(6.28318530718f/8192));
    for(int i=0;i<128;i++) pitches[i]=440*exp2f((i-69)/12.f);
}

static void chord_tone(unsigned chord, float t, float gain, float *left, float *right) {
    for(int voice=1;voice<5;voice++) {
        float f=pitches[harmony[chord][voice]];
        float ph=t*f;
        float flutter=.17f*sine(t*(.23f+.09f*voice)+voice*.14f);
        float foundation=sine(ph+.06f*sine(ph*.503f+flutter));
        float shimmer=.34f*sine(ph*2+flutter)+.16f*sine(ph*3+.1f*sine(t*.19f));
        float drift=.25f*sine(ph*(1.0011f+.00034f*voice)+voice*.2f);
        float pan=(voice&1)? .68f : .32f;
        *left += gain*((foundation+shimmer)*pan+drift);
        *right += gain*((foundation+shimmer)*(1-pan)-drift*.6f);
    }
}

static void score(void *context, unsigned char *bytes, int count) {
    (void)context;
    float *out=(float *)bytes;
    count /= (int)(2*sizeof(float));
    while(count--) {
        unsigned i=frame++;
        float t=i*(1.f/RATE);
        float beat=(i%24000)*(1.f/RATE);
        float half=(i%12000)*(1.f/RATE);
        float step=(i%6000)*(1.f/RATE);
        unsigned bar=i/96000;
        unsigned subdivision=(i/6000)&15;
        unsigned measure=(i/24000)&3;
        unsigned chordIndex=(i/192000)%sizeof(progression);
        unsigned chord=progression[chordIndex];
        unsigned last=progression[(chordIndex+sizeof(progression)-1)%sizeof(progression)];
        float change=(i%192000)*(1.f/RATE);

        float noise=random_signed();
        murmur += .0036f*(noise-murmur);
        breath += .075f*(noise-breath);
        float high=noise-previous_noise;
        previous_noise=noise;
        float air=(.125f*murmur+.011f*breath) * (1.15f+.8f*sine(t*.18f));
        float left=air*(.9f+.3f*sine(t*.083f)), right=air*(.9f-.3f*sine(t*.083f));

        float rhythm=percussion(t);
        float impact=clamp(beat*750)*expf(-beat*(9.2f+.8f*(measure&1)));
        float kick=.74f*impact*sine(45*beat+2.1f*(1-expf(-42*beat)));
        kick += .065f*high*expf(-beat*190);
        float clap=0;
        if(measure&1) {
            float env=expf(-beat*23)+.65f*expf(-fabsf(beat-.017f)*95);
            clap=env*(.13f*(noise-.65f*breath)+.12f*sine(170*beat)*expf(-beat*31));
        }
        float hat=(.052f*high+.022f*sine(t*5921)*sine(t*12071))
            * expf(-half*((subdivision&2)? 37 : 79));
        float brush=.026f*high*expf(-step*92.f)*accents[subdivision];
        float bassTime=half;
        if(subdivision&2) bassTime += .25f;
        float bassPhase=pitches[harmony[chord][0]] * bassTime;
        float bassTone=sine(bassPhase)+.32f*sine(2*bassPhase)
                      +.22f*sine(3*bassPhase)*expf(-bassTime*5)
                      +.13f*sine(5*bassPhase)*expf(-bassTime*11);
        float bass=.26f * bassTone * clamp(bassTime*130) * expf(-5.9f*bassTime)
            * clamp((.5f-bassTime)*120) * (1-.54f*expf(-beat*15)) * ((subdivision&4)? .84f : 1.f);
        left += rhythm*(kick+clap+bass+hat*.64f+brush);
        right += rhythm*(kick+clap*.93f+bass+hat+brush*.55f);

        float padL=0, padR=0;
        float padGain=.076f*swell(2.5f, 11, t)*(1-.16f*rhythm*expf(-beat*9));
        float blend=swell(0, 1.28f, change);
        chord_tone(chord, change, padGain*blend, &padL, &padR);
        if(i>192000 && blend<1) chord_tone(last, 4+change, padGain*(1-blend), &padL, &padR);
        float subEnv=swell(4,13,t)*(1-swell(52,59,t));
        float hum=sine(pitches[harmony[chord][0]]*.5f*change);
        float fundamental=.095f*subEnv*blend*hum;
        left += fundamental;
        right += fundamental;

        int note=arpeggio[(subdivision+((bar&2)? 4:0))&15];
        float arpL=0, arpR=0;
        if(note>0) {
            float melodyGain=.195f*swell(9,18,t)*(1-.83f*swell(29,31,t))
                +.17f*swell(34,39,t)*(1-swell(46,50,t));
            float phase=step*pitches[harmony[chord][note]+(note==4? 12:24)];
            float pluck=clamp(step*400)*clamp((.125f-step)*225)*expf(-step*14);
            float key=sine(phase+.31f*sine(phase*2.002f)*expf(-step*25))
                + .30f*sine(phase*2.005f)*expf(-step*8)
                + .17f*sine(phase*4.013f)*expf(-step*31);
            float pan=(subdivision&4)?.68f:.27f;
            arpL=melodyGain*(1-pan)*pluck*key;
            arpR=melodyGain*pan*pluck*key;
        }
        unsigned bellStep=i/24000;
        if((bellStep&3)==0 || (bellStep&7)==5) {
            float solar=swell(1,6,t)*(1-.60f*swell(9,15,t))+.68f*swell(45,53,t);
            float bellPhase=beat*pitches[harmony[chord][bellStep&1?3:2]+24];
            float bell=(sine(bellPhase)+.54f*sine(bellPhase*1.997f)*expf(-beat*5)
                        +.23f*sine(bellPhase*3.509f)*expf(-beat*12));
            bell *= .18f*solar*clamp(beat*330)*expf(-beat*7)*clamp((.50f-beat)*28);
            arpL += bell*.76f;
            arpR += bell;
        }
        
        float latch=t-42.f;
        if(latch>=0 && latch<2) {
            float phase=407*latch+2.9f*(1-expf(-8*latch));
            float brass=sine(phase)+.46f*sine(phase*1.501f)+.23f*sine(phase*2.505f);
            float shock=clamp(latch*85)*expf(-3.5f*latch)*(.15f*brass+.19f*breath);
            arpL+=shock;
            arpR+=shock*.88f;
        }
        float delaysL=.48f*echo[(i-18000)&(DELAY-1)][1]+.16f*echo[(i-29071)&(DELAY-1)][0];
        float delaysR=.46f*echo[(i-24000)&(DELAY-1)][0]+.18f*echo[(i-31799)&(DELAY-1)][1];
        echo[i&(DELAY-1)][0]=arpL+.39f*padL+.72f*delaysL;
        echo[i&(DELAY-1)][1]=arpR+.39f*padR+.72f*delaysR;

        left += padL+arpL+delaysL;
        right += padR+arpR+delaysR;
        float master=.96f*swell(0,.6f,t)*(1-swell(56.4f,60,t));
        *out++=master*left/(1+.42f*fabsf(left));
        *out++=master*right/(1+.42f*fabsf(right));
    }
}
