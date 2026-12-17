#include "score.h"
#include <math.h>

#define TAU 6.28318530717958647692f

// D remains the tonal center as the cadences change shape.
static const int chords[8][4] = {
    {50,57,60,64}, {53,57,60,64}, {48,55,62,64}, {55,59,62,65},
    {50,57,62,65}, {46,53,57,62}, {53,57,60,67}, {48,55,60,67}
};
static const unsigned form[15] = {0,0,0,1,2,3,0,4,5,6,7,4,5,1,4};
static const unsigned arpeggio[16] = {0,1,2,1,3,2,1,2,0,1,3,1,2,1,3,2};
static const unsigned melody[12] = {2,1,3,3,2,1,3,0,1,2,3,2};
static const unsigned kick_mask[4] = {0x1111,0x1511,0x1115,0x5115};
static const unsigned bass_mask[4] = {0x1111,0x1141,0x1511,0x4511};
static float tuning[128];
static float delay_left[32768], delay_right[32768];
static float air_filter, hat_filter, bass_stereo;
static uint32_t random_state = 0x75db3c91u;
static unsigned frame;

static float fade(float low, float high, float x)
{
    float f = fminf(1.0f, fmaxf(0.0f, (x-low)/(high-low)));
    return f*f*(3.0f-2.0f*f);
}

static float tone(float cycles)
{
    return sinf(TAU*cycles);
}

static float hush(float value)
{
    return value / (1.0f + .58f*fabsf(value));
}

void prepare_score(void)
{
    for (int note=0; note<128; ++note)
        tuning[note] = 440.0f * exp2f((note-69) / 12.0f);
}

static float pad(unsigned chord, float time)
{
    const int *notes = chords[chord];
    float result = 0;
    for (int i=0; i<4; ++i) {
        float f = tuning[notes[i]] * time;
        float flutter = tone(time * (.27f+.041f*i) + .31f*i);
        result += (.70f+.17f*flutter)*tone(f+.083f*flutter);
        result += .17f*tone(f*2.0015f + .11f*tone(time*.139f));
    }
    return result*.25f;
}

static float pluck(int note, float age, float bite)
{
    float pitch = tuning[note]*age;
    float outer = 1.0f-expf(-260.0f*age);
    float body = tone(pitch + (.06f+bite*.21f*expf(-14.0f*age))*tone(2.004f*pitch));
    return body * outer * expf(-6.4f*age);
}

void play_score(void *data, uint8_t *stream, int bytes)
{
    (void)data;
    float *samples = (float *)stream;
    for (int i=0; i<bytes / (int)(2*sizeof(float)); ++i, ++frame) {
        if (frame >= SAMPLE_RATE * DURATION_SECONDS) {
            *samples++ = 0;
            *samples++ = 0;
            continue;
        }

        float time = frame * (1.0f / SAMPLE_RATE);
        int step = frame/6000;
        float sixteenth = (frame%6000)*(1.0f/SAMPLE_RATE);
        float beat_age = (frame%24000)*(1.0f/SAMPLE_RATE);
        float section_age = (frame%192000)*(1.0f/SAMPLE_RATE);
        unsigned chord = form[step/32];
        unsigned previous_chord = form[step >= 32 ? step/32-1 : 0];
        const int *notes = chords[chord];
        float rise = fade(5,20,time);
        float arrival = fade(25,44,time);
        float dissolve = 1.0f-fade(51.8f,56.0f,time);
        float ending = 1.0f-fade(57.4f,60.0f,time);

        random_state ^= random_state << 13;
        random_state ^= random_state >> 17;
        random_state ^= random_state << 5;
        float white = (float)(int32_t)random_state*(1.0f/2147483648.0f);
        air_filter += .037f * (white-air_filter);
        hat_filter += .28f * (white-hat_filter);

        float burst_age = (frame%96000)*(1.0f/SAMPLE_RATE);
        float metal = (tone(122.0f*burst_age + 1.2f*tone(224.0f*burst_age))*.40f +
                       tone(219.41f*burst_age + .44f*tone(822.1f*burst_age))*.19f) *
                      (1.0f-expf(-140.0f*burst_age))*expf(-3.75f*burst_age);
        float grit = air_filter * (.29f+.53f*expf(-1.95f*burst_age)) *
                     (.72f+.28f*tone(.9f*time + .18f*tone(.21f*time)));
        float bed = .13f*tone(36.7081f*time + .041f*tone(.44f*time)) +
                    .056f*tone(55.0f*time+.09f*tone(.31f*time));
        float rumble = (bed*.55f + .24f*metal + grit*.33f) * (1.0f-.62f*rise);

        float blend = fade(0,.64f,section_age);
        float strings = (pad(previous_chord,time)*(1.0f-blend) + pad(chord,time)*blend) *
                        (.068f + .23f*rise + .09f*arrival);
        strings *= 1.0f - .27f * expf(-8.0f*beat_age)*rise*dissolve;

        unsigned hit = (unsigned)step&15u;
        unsigned pattern = ((unsigned)step>>4)&3u;
        float kick_age = sixteenth;
        for (unsigned back=0; back<3 && !(kick_mask[pattern] & (1u<<((hit-back)&15u))); ++back)
            kick_age += .125f;
        float kick_pitch = 48.0f*kick_age + 2.05f*(1.0f-expf(-37.0f*kick_age));
        float kick = tone(kick_pitch)*(1.0f-expf(-330.0f*kick_age))*expf(-14.5f*kick_age)
                     + .16f*white*expf(-154.0f*kick_age);
        kick *= fade(7.75f,14.0f,time)*dissolve*(.33f+.12f*arrival);

        float clap_age = ((frame + 72000u)%48000u)*(1.0f/SAMPLE_RATE);
        float clap_body = tone(167.0f*clap_age + .17f*tone(310.0f*clap_age))*expf(-25.0f*clap_age);
        float clap = ((.74f*white+.26f*air_filter)*expf(-21.0f*clap_age)+.23f*clap_body) *
                     (.76f+.24f*tone(53.0f*clap_age)) * fade(17.0f,24.0f,time)*dissolve*.15f;
        float hat = (white-hat_filter)*expf(-(hit%4==2 ? 27.0f : 88.0f)*sixteenth);
        hat *= (hit%4==2 ? .13f : .047f) * fade(10,25,time)*dissolve;

        float bass_age = sixteenth;
        for (unsigned back=0; back<4 && !(bass_mask[pattern] & (1u<<((hit-back)&15u))); ++back)
            bass_age += .125f;
        float root = tuning[notes[0]-12];
        float bass_pitch = root*bass_age;
        float bass = tone(bass_pitch+.16f*tone(2*bass_pitch))+.21f*tone(bass_pitch*2.0f);
        bass *= (1.0f-expf(-105.0f*bass_age))*expf(-4.45f*bass_age);
        bass *= rise * dissolve * (.19f+.12f*arrival);

        float arp_l = 0, arp_r = 0;
        for (int echo=0; echo<3 && step>=echo; ++echo) {
            int target = step-echo;
            int pitch = chords[form[target/32]][arpeggio[target&15]] + 12;
            pitch += ((target&7)==7 && target>192) ? 12 : 0;
            float amplitude = (echo==0 ? .78f : .32f) * (.63f+.37f*((target&3)!=3));
            float voice = amplitude*pluck(pitch, sixteenth+.125f*echo, .46f+.54f*arrival);
            float pan = (target&1) ? .29f : .71f;
            arp_l += voice*pan;
            arp_r += voice*(1.0f-pan);
        }
        float arp_gain = fade(7.6f,16,time) * (.187f+.077f*arrival) * (1.0f-fade(51.8f,58.5f,time));

        unsigned phrase = frame/36000u;
        float lead_age = (frame%36000u)*(1.0f/SAMPLE_RATE);
        float lead_pitch = tuning[notes[melody[phrase%12]]+12]*lead_age;
        float lead_env = fade(0,.055f,lead_age)*(1.0f-fade(.31f,.75f,lead_age));
        float lead = tone(lead_pitch + .23f*tone(lead_pitch*2.0f) + .10f*tone(5.2f*time));
        lead += .21f*tone(1.501f*lead_pitch + .17f*tone(4.8f*time));
        lead *= lead_env * fade(29.9f,38,time) * (1.0f-fade(50.8f,55.0f,time)) * .16f;

        float chord_hits = (tone((time-44.0f)*110.0f)+.57f*tone((time-44.0f)*164.81f)) *
                            fade(44.0f,44.07f,time) * expf(-.84f*fmaxf(0,time-44.0f))*.13f;
        float dry = rumble + strings + kick + bass + chord_hits;
        float left = strings*.23f + lead + arp_gain*arp_l + .63f*clap + .77f*hat + .22f*metal;
        float right = strings*.23f + lead*.83f + arp_gain*arp_r + .79f*clap + .88f*hat + .11f*metal;
        unsigned index = frame & 32767u;
        float room_l = delay_right[(frame-6719u)&32767u]*.32f + delay_left[(frame-17651u)&32767u]*.25f;
        float room_r = delay_left[(frame-10457u)&32767u]*.32f + delay_right[(frame-19633u)&32767u]*.23f;
        delay_left[index] = left + room_l;
        delay_right[index] = right + room_r;
        bass_stereo += .008f*(bass-bass_stereo);
        float gain = fade(0,.63f,time)*ending;
        *samples++ = gain * hush(1.48f*(dry + left + room_l*.83f + .024f*bass_stereo));
        *samples++ = gain * hush(1.48f*(dry + right + room_r*.83f));
    }
}
