#include "../common/mini_sdl_gl.h"
#include "shaders_4k.h"

#define AW 2048
#define AH 1360

static float g_aud[AW * AH * 2];
static const SDL_AudioSpec g_want = {48000, AUDIO_F32LSB, 2, 0, 1024, 0, 0, 0, 0};

__attribute__((used))
int demo_main(void) {
    SDL_Init(SDL_INIT_VIDEO);
    int audio_ok = (SDL_Init(SDL_INIT_AUDIO) == 0);
    void *win = SDL_CreateWindow(0, 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESK);
    SDL_GL_CreateContext(win);
    SDL_ShowCursor(0);

    const char *s = SHADER_4K;
    glUseProgram(glCreateShaderProgramv(GL_FRAGMENT_SHADER, 1, &s));

    /* Synthesize full 58s 48kHz stereo soundtrack on the GPU into RG32F FBO */
    GLuint fb = 0;
    glBindTexture(GL_TEXTURE_2D, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG32F, AW, AH, 0, GL_RG, GL_FLOAT, 0);
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 1, 0);
    glViewport(0, 0, AW, AH);
    glUniform4f(0, -1.0f, 0.0f, 0.0f, 0.0f);
    glRects(-1, -1, 1, 1);
    glReadPixels(0, 0, AW, AH, GL_RG, GL_FLOAT, g_aud);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    uint32_t dev = audio_ok ? SDL_OpenAudioDevice(0, 0, &g_want, 0, 0) : 0;
    if (dev) {
        SDL_QueueAudio(dev, g_aud, (uint32_t)sizeof(g_aud));
        SDL_PauseAudioDevice(dev, 0);
    }

    uint32_t t0 = SDL_GetTicks();
    for (;;) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT || (ev.type == SDL_KEYDOWN &&
                (ev.key.keysym.sym == SDLK_ESCAPE || ev.key.keysym.scancode == SDL_SCANCODE_ESCAPE))) {
                goto done;
            }
        }
        float t = (float)(SDL_GetTicks() - t0) * 0.001f;
        if (t >= 58.0f) break;

        int w, h;
        SDL_GL_GetDrawableSize(win, &w, &h);
        glViewport(0, 0, w, h);
        glUniform4f(0, t, (float)w, (float)h, 0.0f);
        glRects(-1, -1, 1, 1);
        SDL_GL_SwapWindow(win);
    }
done:
    SDL_Quit();
    return 0;
}

__attribute__((naked, used))
void _start(void) {
    __asm__ volatile (
        "xor %%ebp, %%ebp\n"
        "and $-16, %%rsp\n"
        "call demo_main\n"
        "mov %%eax, %%edi\n"
        "mov $231, %%eax\n"
        "syscall\n"
        ::: "memory"
    );
}
