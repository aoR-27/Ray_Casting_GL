#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <iostream>
#include <cstddef>

// ==========================================================================
// OpenGL 类型、常量、函数指针加载器
// ==========================================================================

// --- 基础类型 ---
typedef unsigned int  GLenum;
typedef unsigned int  GLbitfield;
typedef unsigned int  GLuint;
typedef int           GLint;
typedef int           GLsizei;
typedef unsigned char GLubyte;
typedef char          GLchar;
typedef ptrdiff_t     GLsizeiptr;
typedef float         GLfloat;
typedef unsigned char GLboolean;

// --- 常量 ---
#define GL_FALSE                0
#define GL_TRUE                 1
#define GL_COLOR_BUFFER_BIT     0x4000
#define GL_TRIANGLE_STRIP       0x0005
#define GL_VERSION              0x1F02
#define GL_RGBA                 0x1908
#define GL_RGBA8                0x8058
#define GL_UNSIGNED_BYTE        0x1401
#define GL_FLOAT                0x1406

#define GL_TEXTURE_3D           0x806F
#define GL_TEXTURE_WRAP_S       0x2802
#define GL_TEXTURE_WRAP_T       0x2803
#define GL_TEXTURE_WRAP_R       0x8072
#define GL_TEXTURE_MAG_FILTER   0x2800
#define GL_TEXTURE_MIN_FILTER   0x2801
#define GL_NEAREST              0x2600
#define GL_CLAMP_TO_EDGE        0x812F
#define GL_TEXTURE0             0x84C0
#define GL_ACTIVE_TEXTURE       0x84E0

#define GL_ARRAY_BUFFER         0x8892
#define GL_STATIC_DRAW          0x88E4

#define GL_VERTEX_SHADER        0x8B31
#define GL_FRAGMENT_SHADER      0x8B30
#define GL_COMPILE_STATUS       0x8B81
#define GL_LINK_STATUS          0x8B82
#define GL_INFO_LOG_LENGTH      0x8B84
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C

// Buffer Texture 相关
#define GL_TEXTURE_BUFFER        0x8C2A
#define GL_RGBA32UI             0x8D70

// --- 函数指针声明 ---
#define GL_FUNC(ret, name, params) \
    typedef ret (APIENTRY* PFN_##name) params; \
    static PFN_##name name = nullptr

GL_FUNC(void, glViewport, (GLint, GLint, GLsizei, GLsizei));
GL_FUNC(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat));
GL_FUNC(void, glClear, (GLbitfield));
GL_FUNC(const GLubyte*, glGetString, (GLenum));
GL_FUNC(void, glEnable, (GLenum));
GL_FUNC(void, glDisable, (GLenum));
GL_FUNC(void, glDepthMask, (GLboolean));
GL_FUNC(GLenum, glGetError, (void));

GL_FUNC(void, glTexImage3D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*));
GL_FUNC(void, glActiveTexture, (GLenum));

GL_FUNC(void, glGenBuffers, (GLsizei, GLuint*));
GL_FUNC(void, glBindBuffer, (GLenum, GLuint));
GL_FUNC(void, glBufferData, (GLenum, GLsizeiptr, const void*, GLenum));
GL_FUNC(void, glDeleteBuffers, (GLsizei, const GLuint*));

GL_FUNC(GLuint, glCreateShader, (GLenum));
GL_FUNC(void,   glShaderSource, (GLuint, GLsizei, const GLchar**, const GLint*));
GL_FUNC(void,   glCompileShader, (GLuint));
GL_FUNC(void,   glGetShaderiv, (GLuint, GLenum, GLint*));
GL_FUNC(void,   glGetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*));
GL_FUNC(GLuint, glCreateProgram, (void));
GL_FUNC(void,   glAttachShader, (GLuint, GLuint));
GL_FUNC(void,   glLinkProgram, (GLuint));
GL_FUNC(void,   glGetProgramiv, (GLuint, GLenum, GLint*));
GL_FUNC(void,   glGetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*));
GL_FUNC(void,   glUseProgram, (GLuint));
GL_FUNC(void,   glDeleteShader, (GLuint));
GL_FUNC(void,   glDeleteProgram, (GLuint));
GL_FUNC(void,   glEnableVertexAttribArray, (GLuint));
GL_FUNC(void,   glDisableVertexAttribArray, (GLuint));
GL_FUNC(void,   glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*));
GL_FUNC(GLint,  glGetUniformLocation, (GLuint, const GLchar*));
GL_FUNC(void,   glUniform1i, (GLint, GLint));
GL_FUNC(void,   glUniform1f, (GLint, GLfloat));
GL_FUNC(void,   glUniform2f, (GLint, GLfloat, GLfloat));
GL_FUNC(void,   glUniform3f, (GLint, GLfloat, GLfloat, GLfloat));
GL_FUNC(void,   glUniform3i, (GLint, GLint, GLint, GLint));
GL_FUNC(void,   glUniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat*));
GL_FUNC(void,   glDrawArrays, (GLenum, GLint, GLsizei));

GL_FUNC(void, glGenVertexArrays, (GLsizei, GLuint*));
GL_FUNC(void, glBindVertexArray, (GLuint));
GL_FUNC(void, glDeleteVertexArrays, (GLsizei, const GLuint*));

GL_FUNC(void, glGenTextures, (GLsizei, GLuint*));
GL_FUNC(void, glBindTexture, (GLenum, GLuint));
GL_FUNC(void, glTexParameteri, (GLenum, GLenum, GLint));
GL_FUNC(void, glDeleteTextures, (GLsizei, const GLuint*));

// Buffer Texture
GL_FUNC(void, glTexBuffer, (GLenum, GLenum, GLuint));

// --- 加载所有 GL 函数指针 ---
static bool LoadGLFunctions() {
#define LOAD(name) \
    name = (PFN_##name)glfwGetProcAddress(#name); \
    if (!name) { std::cerr << "GL 函数加载失败: " #name << std::endl; return false; }

    LOAD(glViewport);    LOAD(glClearColor);    LOAD(glClear);
    LOAD(glGetString);   LOAD(glEnable);        LOAD(glDisable);
    LOAD(glDepthMask);   LOAD(glGetError);

    LOAD(glTexImage3D); LOAD(glActiveTexture);

    LOAD(glGenBuffers);   LOAD(glBindBuffer);   LOAD(glBufferData);
    LOAD(glDeleteBuffers);

    LOAD(glCreateShader);   LOAD(glShaderSource);   LOAD(glCompileShader);
    LOAD(glGetShaderiv);    LOAD(glGetShaderInfoLog);
    LOAD(glCreateProgram);  LOAD(glAttachShader);   LOAD(glLinkProgram);
    LOAD(glGetProgramiv);   LOAD(glGetProgramInfoLog);
    LOAD(glUseProgram);     LOAD(glDeleteShader);   LOAD(glDeleteProgram);
    LOAD(glEnableVertexAttribArray);  LOAD(glDisableVertexAttribArray);
    LOAD(glVertexAttribPointer);      LOAD(glGetUniformLocation);
    LOAD(glUniform1i); LOAD(glUniform1f); LOAD(glUniform2f);
    LOAD(glUniform3f); LOAD(glUniform3i); LOAD(glUniformMatrix4fv);
    LOAD(glDrawArrays);

    LOAD(glGenVertexArrays);  LOAD(glBindVertexArray);
    LOAD(glDeleteVertexArrays);

    LOAD(glGenTextures);   LOAD(glBindTexture);
    LOAD(glTexParameteri); LOAD(glDeleteTextures);
    LOAD(glTexBuffer);

    return true;
}
