/* morph_shader.h -- shader compile / link helpers. */
#ifndef MORPH_SHADER_H
#define MORPH_SHADER_H

#include "morph_gl.h"

/* Vertex shader that draws one full-screen triangle from gl_VertexID, so no
 * vertex buffers or attributes are needed. */
extern const char *const morph_fullscreen_vs;

/* Compile + link helpers.  On failure the driver's log is printed to stderr
 * and the process exits with status 2 (a production never runs broken). */
GLuint morph_compile(GLenum type, const char *src);
GLuint morph_program(const char *vs, const char *fs);
GLuint morph_fullscreen_program(const char *fs);
GLint  morph_uniform(GLuint prog, const char *name);

#endif
