/* CPU-rendered slim demo for the 16k/4k tiers. Same design as 64k. */
#include <SDL2/SDL.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#define W 480
#define H 270
static uint32_t buf[W * H];
static uint32_t t0, rng_s = 12345;
static inline uint32_t xg(void) { rng_s = rng_s * 1103515245u + 12345u; return rng_s; }
static inline float tnow(void) { float t = (SDL_GetTicks() - t0) / 1000.0f; return t < 0 ? 0 : (t > 60 ? 60 : t); }
static float order_fn(float t) {
    /* 3-phase timeline: emergence -> transformation -> resolution */
    float o = 0.05f + 0.78f * (t / 42.0f > 1.0f ? 1.0f : t / 42.0f);
    if (t >= 45.0f) o += 0.17f * (t - 45.0f < 7.0f ? (t - 45.0f) / 7.0f : 1.0f);
    return o > 1.0f ? 1.0f : o;
}
static void audio_cb(void *ud, Uint8 *stream, int len) {
    int16_t *out = (int16_t *)stream;
    int n = len >> 2;
    float t = tnow();
    float o = order_fn(t);
    float ng = 0.6f * (1.0f - (o > 0.5f ? 1.0f : o * 2.0f)) + 0.05f;
    for (int i = 0; i < n; i++) {
        float n0 = (float)(xg() >> 16) / 16384.0f - 1.0f;
        float bed = n0 * ng;
        float pad = (o > 0.75f) ? 0.22f * sinf(6.28318f * 220.0f * (t + i / 48000.0f)) : 0.0f;
        float m = tanhf((bed + pad) * 1.4f);
        int s = (int)(m * 14000.0f);
        if (s > 32767) s = 32767; if (s < -32768) s = -32768;
        out[2*i] = (int16_t)s; out[2*i+1] = (int16_t)s;
    }
}
static const uint8_t FONT[5][7][5] = {
    { {0,1,0,1,0},{1,1,1,1,1},{1,0,1,0,1},{1,0,1,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1} },
    { {0,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,0} },
    { {1,1,1,0,0},{1,0,0,1,0},{1,0,0,1,0},{1,1,1,0,0},{1,0,1,0,0},{1,0,0,1,0},{1,0,0,0,1} },
    { {1,1,1,0,0},{1,0,0,1,0},{1,0,0,1,0},{1,1,1,0,0},{1,0,0,0,0},{1,0,0,0,0},{1,0,0,0,0} },
    { {1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,1,1,1,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1} },
};
static void rect(int x, int y, int w, int h, uint32_t c) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int px = x+i, py = y+j;
        if (px >= 0 && px < W && py >= 0 && py < H) buf[py*W+px] = c;
    }
}
static void draw(float t, float o) {
    uint32_t bg = 0xFF1B1028;
    if (o < 0.5f) {
        /* Emergence: sparse amber sparks on dark bg */
        for (int i = 0; i < W*H; i++) buf[i] = bg;
        for (int y = 0; y < H; y += 3) for (int x = 0; x < W; x += 3) {
            float n = sinf(x*127.1f + y*311.7f + t*37.0f) * 43758.5453f; n = n - floorf(n);
            if (n > 0.55f) rect(x, y, 3, 3, 0xFFC65A38);
        }
    } else if (o < 0.82f) {
        /* Transformation: teal grid */
        for (int i = 0; i < W*H; i++) buf[i] = bg;
        for (int y = 0; y < H; y += 3) for (int x = 0; x < W; x += 3) {
            float gx = x*9.0f/W - t*0.3f, gy = y*5.6f/H - t*0.2f;
            float gf = fabsf(gx-floorf(gx)-0.5f) + fabsf(gy-floorf(gy)-0.5f);
            uint8_t r = 20 + (gf > 0.4f)*30;
            uint8_t g = 20 + (gf > 0.4f)*170;
            uint8_t b = 40 + (gf > 0.4f)*60;
            buf[y*W+x] = 0xFF000000 | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
        }
    } else {
        /* Resolution: warm rings + gold MORPH text */
        for (int i = 0; i < W*H; i++) buf[i] = bg;
        float cx = W*0.5f, cy = H*0.55f;
        float pulse = expf(-6.0f * fmodf(t*2.0f, 1.0f)) * 0.4f;
        for (int y = 0; y < H; y += 3) for (int x = 0; x < W; x += 3) {
            float dx = x-cx, dy = y-cy, r = sqrtf(dx*dx+dy*dy);
            float rings = 0.5f + 0.5f*sinf(r*0.025f-t*1.5f);
            uint8_t rr = 40+rings*30+pulse*30;
            uint8_t gg = 20+rings*25+pulse*20;
            uint8_t bb = 60+rings*40;
            buf[y*W+x] = 0xFF000000 | ((uint32_t)rr << 16) | ((uint32_t)gg << 8) | bb;
        }
        int scale = 6;
        int total_w = 5 * 6 * scale;
        int tx = (int)(cx - total_w/2);
        int ty = (int)(cy-9);
        const char *s = "MORPH";
        for (int c = 0; s[c]; c++) {
            int idx = -1;
            if (s[c]=='M') idx=0; else if (s[c]=='O') idx=1; else if (s[c]=='R') idx=2; else if (s[c]=='P') idx=3; else if (s[c]=='H') idx=4;
            if (idx < 0) continue;
            for (int r = 0; r < 7; r++) for (int col = 0; col < 5; col++)
                if (FONT[idx][r][col]) rect(tx + col*scale, ty + r*scale, scale, scale, 0xFFFFC75E);
            tx += 6*scale;
        }
    }
}
int main(void) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    SDL_Window *win = SDL_CreateWindow("MORPH", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_SHOWN);
    if (!win) return 1;
    SDL_AudioSpec want; SDL_zero(want);
    want.freq = 48000; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024;
    want.callback = audio_cb;
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, SDL_AUDIO_ALLOW_ANY_CHANGE);
    if (dev == 0) return 1;
    t0 = SDL_GetTicks();
    SDL_PauseAudioDevice(dev, 1); SDL_Delay(50); SDL_PauseAudioDevice(dev, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    int quit = 0;
    while (!quit) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) { if (ev.type == SDL_QUIT) quit = 1; if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) quit = 1; }
        float t = tnow();
        if (t >= 60.0f) break;
        float o = order_fn(t);
        draw(t, o);
        SDL_UpdateTexture(tex, NULL, buf, W * 4);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        SDL_Delay(20);
    }
    SDL_DestroyTexture(tex); SDL_DestroyRenderer(ren); SDL_CloseAudioDevice(dev); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
