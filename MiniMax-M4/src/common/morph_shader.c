/* morph_shader.c -- shader compile / link helpers. */
#include "morph_shader.h"
#include "morph_util.h"

const char *const morph_fullscreen_vs =
    "#version 330 core\n"
    "void main(){\n"
    "  vec2 p = vec2(float((gl_VertexID<<1)&2), float(gl_VertexID&2));\n"
    "  gl_Position = vec4(p*2.0-1.0, 0.0, 1.0);\n"
    "}\n";

static void shader_fail(const char *what, const char *log)
{
    morph_write("morphdemo: ");
    morph_write(what);
    morph_write("\n");
    morph_write(log);
    morph_write("\n");
    morph_die("shader build failed");
}

GLuint morph_compile(GLenum type, const char *src)
{
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, 0);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(s, sizeof log, 0, log);
        shader_fail("shader compile failed:", log);
    }
    return s;
}

GLuint morph_program(const char *vs, const char *fs)
{
    GLuint p = glCreateProgram();
    glAttachShader(p, morph_compile(GL_VERTEX_SHADER, vs));
    glAttachShader(p, morph_compile(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(p, sizeof log, 0, log);
        shader_fail("program link failed:", log);
    }
    return p;
}

GLuint morph_fullscreen_program(const char *fs)
{
    return morph_program(morph_fullscreen_vs, fs);
}

GLint morph_uniform(GLuint prog, const char *name)
{
    GLint l = glGetUniformLocation(prog, name);
    if (l < 0) morph_die("shader uniform not found");
    return l;
}
