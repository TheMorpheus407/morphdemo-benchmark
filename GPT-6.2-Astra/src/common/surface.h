#ifndef MORPH_SURFACE_H
#define MORPH_SURFACE_H

#include <EGL/egl.h>
#include <EGL/eglext.h>

/* Xvfb exposes a CPU GLX context even on machines with a discrete GPU.
   EGL can render directly on that GPU while the recording display stays on Xvfb. */
typedef struct {
    EGLDisplay display;
    EGLContext context;
    EGLSurface buffer;
} Surface;

static int surface_bind(Surface *s)
{
    return eglMakeCurrent(s->display, s->buffer, s->buffer, s->context);
}

static int surface_open(Surface *s, int width, int height)
{
    const EGLint config_options[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE
    };
    const EGLint size[] = { EGL_WIDTH, width, EGL_HEIGHT, height, EGL_NONE };
    EGLConfig config;
    EGLint count;
    s->display = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, NULL, NULL);
    if (!s->display || !eglInitialize(s->display, NULL, NULL)
        || !eglBindAPI(EGL_OPENGL_API)
        || !eglChooseConfig(s->display, config_options, &config, 1, &count) || !count)
        return 0;
    s->buffer = eglCreatePbufferSurface(s->display, config, size);
    s->context = eglCreateContext(s->display, config, EGL_NO_CONTEXT, NULL);
    return s->buffer && s->context && surface_bind(s);
}

static void surface_release(Surface *s)
{
    eglMakeCurrent(s->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
}

static void surface_close(Surface *s)
{
    if (s->display) {
        if (s->context) eglDestroyContext(s->display, s->context);
        if (s->buffer) eglDestroySurface(s->display, s->buffer);
        eglTerminate(s->display);
    }
}
#endif
