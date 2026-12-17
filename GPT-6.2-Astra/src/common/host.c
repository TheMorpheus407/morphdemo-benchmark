#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include "show.h"
#include "surface.h"
#include "shader.h"
#include "embedded.h"

void score_init(void);
void score_block(float *stereo, int frames, int first_frame);

static int next_sample;

static void mix_audio(void *unused, Uint8 *stream, int length)
{
    (void)unused;
    int frames = length / (2 * sizeof(float));
    int remaining = SHOW_SECONDS * 48000 - next_sample;
    int count = frames < remaining ? frames : remaining;
    if (count) score_block((float *)stream, count, next_sample);
    next_sample += count;
    if (count < frames)
        memset(stream + count * 2 * sizeof(float), 0, length - count * 2 * sizeof(float));
}

int main(void)
{
    int status = 1, width, height;
    int offscreen = 0;
    SDL_Window *window = NULL;
    SDL_GLContext front = NULL;
    SDL_AudioDeviceID device = 0;
    Surface gpu = {0};
    unsigned char *pixels = NULL;
    /* On a bare X server there is no session bus. SDL can use its local
       video and audio backends without launching desktop portal services. */
    setenv("DBUS_SESSION_BUS_ADDRESS", "disabled:", 0);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER)) goto sdl_error;
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    window = SDL_CreateWindow(SHOW_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!window || !(front = SDL_GL_CreateContext(window))) goto sdl_error;
    SDL_ShowCursor(SDL_DISABLE);
    SDL_GL_SetSwapInterval(0);
    SDL_GL_GetDrawableSize(window, &width, &height);

    const char *renderer = (const char *)glGetString(GL_RENDERER);
    if (renderer && (strstr(renderer, "llvmpipe") || strstr(renderer, "softpipe"))) {
        SDL_GL_MakeCurrent(window, NULL);
        offscreen = surface_open(&gpu, width, height);
        if (offscreen) {
            pixels = malloc((size_t)width * height * 4);
            if (!pixels) goto cleanup;
        } else if (SDL_GL_MakeCurrent(window, front)) goto sdl_error;
    }
    if (!link_scene(shader_source, width, height)) goto cleanup;

    SDL_AudioSpec wanted = {.freq = 48000, .format = AUDIO_F32SYS, .channels = 2,
                            .samples = 512, .callback = mix_audio};
    device = SDL_OpenAudioDevice(NULL, 0, &wanted, NULL, 0);
    if (!device) goto sdl_error;
    score_init();
    draw_scene(0);
    glFinish(); /* Complete driver shader specialization before starting the score. */

    double frequency = (double)SDL_GetPerformanceFrequency();
    Uint64 start = SDL_GetPerformanceCounter();
    SDL_PauseAudioDevice(device, 0);
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN &&
                event.key.keysym.sym == SDLK_ESCAPE)) goto finished;
        }
        Uint64 frame_start = SDL_GetPerformanceCounter();
        double seconds = (frame_start - start) / frequency;
        if (seconds >= SHOW_SECONDS) break;
        draw_scene((float)seconds);
        if (offscreen) {
            glReadPixels(0, 0, width, height, GL_BGRA, GL_UNSIGNED_BYTE, pixels);
            surface_release(&gpu);
            if (SDL_GL_MakeCurrent(window, front)) goto sdl_error;
            glWindowPos2i(0, 0);
            glDrawPixels(width, height, GL_BGRA, GL_UNSIGNED_BYTE, pixels);
        }
        SDL_GL_SwapWindow(window);
        if (offscreen) {
            SDL_GL_MakeCurrent(window, NULL);
            if (!surface_bind(&gpu)) goto cleanup;
        }
        double spare_ms = 1000.0 / 60.0 - 1000.0 * (SDL_GetPerformanceCounter() - frame_start) / frequency;
        if (spare_ms >= 1.0) SDL_Delay((Uint32)spare_ms);
    }
finished:
    status = 0;
    goto cleanup;
sdl_error:
    fprintf(stderr, "%s\n", SDL_GetError());
cleanup:
    if (device) SDL_CloseAudioDevice(device);
    if (offscreen) surface_release(&gpu);
    surface_close(&gpu);
    free(pixels);
    if (front) SDL_GL_DeleteContext(front);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
