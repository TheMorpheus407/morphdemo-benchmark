#ifndef MORPH_SHADER_H
#define MORPH_SHADER_H

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdio.h>

static GLint time_uniform;

static int link_scene(const char *source, int width, int height)
{
    GLuint stage = glCreateShader(GL_FRAGMENT_SHADER);
    const GLchar *sources[] = {source};
    GLint ok;
    char log[2048];
    glShaderSource(stage, 1, sources, NULL);
    glCompileShader(stage);
    glGetShaderiv(stage, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(stage, sizeof log, NULL, log);
        fprintf(stderr, "Fragment shader: %s\n", log);
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, stage);
    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(program, sizeof log, NULL, log);
        fprintf(stderr, "GL program: %s\n", log);
        return 0;
    }
    glUseProgram(program);
    glViewport(0, 0, width, height);
    time_uniform = glGetUniformLocation(program, "t");
    glUniform2f(glGetUniformLocation(program, "res"), width, height);
    return 1;
}

static void draw_scene(float seconds)
{
    glUniform1f(time_uniform, seconds);
    glRectf(-1, -1, 1, 1);
}
#endif
