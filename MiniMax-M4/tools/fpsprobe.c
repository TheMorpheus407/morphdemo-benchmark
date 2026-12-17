/* tools/fpsprobe.c -- measure the real-time frame cost of a production through
 * a genuine SDL2 window + GLX context on the current display.
 *
 *   fpsprobe <w> <h> <seconds> [compat]
 */
#include "../src/common/morph_gl.h"
#include "../src/common/morph_demo.h"
#include <stdio.h>
#include <stdlib.h>

const unsigned char *glGetString(unsigned int name);

int main(int argc, char **argv)
{
    int w = argc > 1 ? atoi(argv[1]) : 1920;
    int h = argc > 2 ? atoi(argv[2]) : 1080;
    double secs = argc > 3 ? atof(argv[3]) : 4.0;
    int compat = argc > 4;
    SDL_Window *win;
    u64 t0, t1, freq;
    int frames = 0;
    double acc = 0.0, worst = 0.0;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) { printf("init failed: %s\n", SDL_GetError()); return 1; }
    if (!compat) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    }
    win = SDL_CreateWindow("fps", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
                         SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS);
    if (!win) { printf("window failed: %s\n", SDL_GetError()); return 1; }
    if (!SDL_GL_CreateContext(win)) { printf("context failed: %s\n", SDL_GetError()); return 1; }
    printf("GL_VERSION=%s\nGL_RENDERER=%s\n", (const char *)glGetString(0x1F02),
           (const char *)glGetString(0x1F01));
    demo_init(w, h);
    freq = SDL_GetPerformanceFrequency();
    t0 = SDL_GetPerformanceCounter();
    for (;;) {
        double t = (double)(SDL_GetPerformanceCounter() - t0) / (double)freq;
        u64 a, b;
        if (t >= secs) break;
        a = SDL_GetPerformanceCounter();
        demo_frame((float)t, w, h);
        SDL_GL_SwapWindow(win);
        b = SDL_GetPerformanceCounter();
        {
            double ms = 1000.0 * (double)(b - a) / (double)freq;
            acc += ms;
            if (ms > worst) worst = ms;
        }
        frames++;
    }
    t1 = SDL_GetPerformanceCounter();
    printf("frames=%d avg_ms=%.2f worst_ms=%.2f fps=%.1f\n", frames,
           acc / (frames ? frames : 1), worst,
           (double)frames / ((double)(t1 - t0) / (double)freq));
    SDL_Quit();
    return 0;
}
