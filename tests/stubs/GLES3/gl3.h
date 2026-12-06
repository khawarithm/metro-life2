// Header GLES3 tiruan HANYA untuk uji kompilasi di host (tanpa GPU). Perangkat asli memakai header NDK.
#pragma once
#include <cstddef>
typedef unsigned int GLuint; typedef int GLint; typedef unsigned int GLenum; typedef int GLsizei; typedef float GLfloat;
typedef unsigned char GLubyte; typedef unsigned int GLbitfield; typedef char GLchar; typedef unsigned char GLboolean; typedef long GLsizeiptr;
#define GL_VERTEX_SHADER 1
#define GL_FRAGMENT_SHADER 2
#define GL_COMPILE_STATUS 3
#define GL_TEXTURE_2D 4
#define GL_R8 5
#define GL_RED 6
#define GL_UNSIGNED_BYTE 7
#define GL_TEXTURE_MIN_FILTER 8
#define GL_TEXTURE_MAG_FILTER 9
#define GL_NEAREST 10
#define GL_TEXTURE_WRAP_S 11
#define GL_TEXTURE_WRAP_T 12
#define GL_CLAMP_TO_EDGE 13
#define GL_ARRAY_BUFFER 14
#define GL_ELEMENT_ARRAY_BUFFER 15
#define GL_FLOAT 16
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_STATIC_DRAW 17
#define GL_STREAM_DRAW 18
#define GL_TRIANGLES 19
#define GL_UNSIGNED_INT 20
#define GL_DEPTH_TEST 21
#define GL_CULL_FACE 22
#define GL_BLEND 23
#define GL_COLOR_BUFFER_BIT 1
#define GL_DEPTH_BUFFER_BIT 2
#define GL_SRC_ALPHA 24
#define GL_ONE 25
#define GL_ONE_MINUS_SRC_ALPHA 26
#define GL_TEXTURE0 27
#define GL_UNPACK_ALIGNMENT 28
inline GLuint glCreateShader(GLenum) { return 1; }
inline void glShaderSource(GLuint, GLsizei, const GLchar* const*, const GLint*) {}
inline void glCompileShader(GLuint) {}
inline void glGetShaderiv(GLuint, GLenum, GLint* p) { *p = 1; }
inline void glGetShaderInfoLog(GLuint, GLsizei, GLsizei*, GLchar*) {}
inline GLuint glCreateProgram() { return 1; }
inline void glAttachShader(GLuint, GLuint) {}
inline void glLinkProgram(GLuint) {}
inline void glUseProgram(GLuint) {}
inline GLint glGetUniformLocation(GLuint, const GLchar*) { return 0; }
inline void glUniformMatrix4fv(GLint, GLsizei, GLboolean, const GLfloat*) {}
inline void glUniform1f(GLint, GLfloat) {}
inline void glUniform1i(GLint, GLint) {}
inline void glUniform2f(GLint, GLfloat, GLfloat) {}
inline void glUniform3f(GLint, GLfloat, GLfloat, GLfloat) {}
inline void glGenVertexArrays(GLsizei, GLuint* a) { *a = 1; }
inline void glBindVertexArray(GLuint) {}
inline void glDeleteVertexArrays(GLsizei, const GLuint*) {}
inline void glGenBuffers(GLsizei, GLuint* a) { *a = 1; }
inline void glDeleteBuffers(GLsizei, const GLuint*) {}
inline void glBindBuffer(GLenum, GLuint) {}
inline void glBufferData(GLenum, GLsizeiptr, const void*, GLenum) {}
inline void glEnableVertexAttribArray(GLuint) {}
inline void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) {}
inline void glDrawElements(GLenum, GLsizei, GLenum, const void*) {}
inline void glDrawArrays(GLenum, GLint, GLsizei) {}
inline void glEnable(GLenum) {}
inline void glDisable(GLenum) {}
inline void glBlendFunc(GLenum, GLenum) {}
inline void glDepthMask(GLboolean) {}
inline void glClear(GLbitfield) {}
inline void glClearColor(GLfloat, GLfloat, GLfloat, GLfloat) {}
inline void glViewport(GLint, GLint, GLsizei, GLsizei) {}
inline void glGenTextures(GLsizei, GLuint* a) { *a = 1; }
inline void glBindTexture(GLenum, GLuint) {}
inline void glActiveTexture(GLenum) {}
inline void glPixelStorei(GLenum, GLint) {}
inline void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*) {}
inline void glTexParameteri(GLenum, GLenum, GLint) {}
