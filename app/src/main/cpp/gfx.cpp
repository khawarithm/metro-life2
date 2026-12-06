#include "gfx.h"
#include <GLES3/gl3.h>
#include "font.h"
#include <cstdio>

static const char* VS3 = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC;
uniform mat4 uVP; uniform mat4 uM; uniform vec3 uEye;
out vec4 vC; out vec3 vN; out float vD;
void main(){ vec4 w = uM * vec4(aP,1.0); vN = mat3(uM) * aN; vC = aC; vD = length(w.xyz - uEye); gl_Position = uVP * w; })";
static const char* FS3 = R"(#version 300 es
precision mediump float;
in vec4 vC; in vec3 vN; in float vD; out vec4 o;
uniform vec3 uSun; uniform vec3 uAmb; uniform vec3 uFog; uniform float uFogN; uniform float uFogF; uniform float uUnlit;
void main(){
  float d = max(dot(normalize(vN), uSun), 0.0);
  vec3 lit = vC.rgb * (uAmb + d * vec3(0.75));
  vec3 col = mix(lit, vC.rgb, uUnlit);
  float f = clamp((vD - uFogN) / (uFogF - uFogN), 0.0, 1.0);
  o = vec4(mix(col, uFog, f * (1.0 - uUnlit * 0.0)), vC.a);
})";
static const char* VS2 = R"(#version 300 es
layout(location=0) in vec2 aP; layout(location=1) in vec2 aT; layout(location=2) in vec4 aC;
uniform vec2 uSize; out vec2 vT; out vec4 vC;
void main(){ vT = aT; vC = aC; gl_Position = vec4(aP.x / uSize.x * 2.0 - 1.0, 1.0 - aP.y / uSize.y * 2.0, 0.0, 1.0); })";
static const char* FS2 = R"(#version 300 es
precision mediump float;
in vec2 vT; in vec4 vC; out vec4 o; uniform sampler2D uTex;
void main(){ o = vec4(vC.rgb, vC.a * texture(uTex, vT).r); })";

static unsigned compile(unsigned type, const char* src) {
    unsigned s = glCreateShader(type); glShaderSource(s, 1, &src, nullptr); glCompileShader(s);
    int ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[512]; glGetShaderInfoLog(s, 512, nullptr, log); std::fprintf(stderr, "shader: %s\n", log); }
    return s;
}
static unsigned link(const char* vs, const char* fs) {
    unsigned p = glCreateProgram(); glAttachShader(p, compile(GL_VERTEX_SHADER, vs)); glAttachShader(p, compile(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(p); return p;
}

void Gfx::init() {
    prog3 = link(VS3, FS3); prog2 = link(VS2, FS2);
    uVP = glGetUniformLocation(prog3, "uVP"); uM = glGetUniformLocation(prog3, "uM"); uEye = glGetUniformLocation(prog3, "uEye");
    uSun = glGetUniformLocation(prog3, "uSun"); uAmb = glGetUniformLocation(prog3, "uAmb"); uFog = glGetUniformLocation(prog3, "uFog");
    uFogN = glGetUniformLocation(prog3, "uFogN"); uFogF = glGetUniformLocation(prog3, "uFogF"); uUnlit = glGetUniformLocation(prog3, "uUnlit");
    u2Size = glGetUniformLocation(prog2, "uSize"); u2Tex = glGetUniformLocation(prog2, "uTex");
    // atlas font 16x8 sel (8x8 px): sel 0 = blok putih untuk kotak polos
    unsigned char px[128 * 64]; std::memset(px, 0, sizeof px);
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) px[y * 128 + x] = 255;
    for (int c = 33; c < 128; c++) {
        const char* const* gl = fontGlyph((char)c); if (!gl) continue;
        int cx = (c % 16) * 8, cy = (c / 16) * 8;
        for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (gl[r][k] == '#') px[(cy + r) * 128 + cx + k] = 255;
    }
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 128, 64, 0, GL_RED, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenVertexArrays(1, &vao2); glGenBuffers(1, &vbo2);
    glBindVertexArray(vao2); glBindBuffer(GL_ARRAY_BUFFER, vbo2);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(2 * 4));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(4 * 4));
    glBindVertexArray(0);
}

void Gfx::resize(int w, int h) { W = w; H = h; glViewport(0, 0, w, h); }

void Gfx::begin3D(const M4& view, const M4& proj, V3 eye, V3 sun, V3 amb, V3 fog, float fogN, float fogF, V3 clear) {
    glClearColor(clear.x, clear.y, clear.z, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDepthMask(GL_TRUE);
    glUseProgram(prog3); vp = proj * view;
    glUniformMatrix4fv(uVP, 1, GL_FALSE, vp.m);
    glUniform3f(uEye, eye.x, eye.y, eye.z); glUniform3f(uSun, sun.x, sun.y, sun.z); glUniform3f(uAmb, amb.x, amb.y, amb.z);
    glUniform3f(uFog, fog.x, fog.y, fog.z); glUniform1f(uFogN, fogN); glUniform1f(uFogF, fogF);
}

void Gfx::upload(Gpu& g, const Mesh& m) {
    if (m.empty()) { release(g); return; }
    if (!g.vao) { glGenVertexArrays(1, &g.vao); glGenBuffers(1, &g.vbo); glGenBuffers(1, &g.ebo); }
    glBindVertexArray(g.vao); glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
    glBufferData(GL_ARRAY_BUFFER, (long)(m.v.size() * sizeof(Vtx)), m.v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (long)(m.i.size() * 4), m.i.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)24);
    glBindVertexArray(0); g.n = (int)m.i.size();
}
void Gfx::release(Gpu& g) {
    if (g.vao) { glDeleteVertexArrays(1, &g.vao); glDeleteBuffers(1, &g.vbo); glDeleteBuffers(1, &g.ebo); }
    g = Gpu();
}
void Gfx::draw(const Gpu& g, const M4& model, float unlit, bool additive) {
    if (!g.ok()) return;
    glUniformMatrix4fv(uM, 1, GL_FALSE, model.m); glUniform1f(uUnlit, unlit);
    if (additive) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE); }
    glBindVertexArray(g.vao); glDrawElements(GL_TRIANGLES, g.n, GL_UNSIGNED_INT, nullptr); glBindVertexArray(0);
    if (additive) { glDisable(GL_BLEND); glDepthMask(GL_TRUE); }
}

void Gfx::begin2D() {
    glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(prog2); glUniform2f(u2Size, (float)W, (float)H); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex); glUniform1i(u2Tex, 0);
    q.clear();
}
void Gfx::quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, float r, float g, float b, float a) {
    float v[6][8] = {{x, y, u0, v0, r, g, b, a}, {x + w, y, u1, v0, r, g, b, a}, {x + w, y + h, u1, v1, r, g, b, a},
                     {x, y, u0, v0, r, g, b, a}, {x + w, y + h, u1, v1, r, g, b, a}, {x, y + h, u0, v1, r, g, b, a}};
    for (auto& k : v) q.insert(q.end(), k, k + 8);
    if (q.size() > 8 * 6 * 1500) flush2D();
}
void Gfx::rect(float x, float y, float w, float h, float r, float g, float b, float a) { quad(x, y, w, h, 3.f / 128, 3.f / 64, 5.f / 128, 5.f / 64, r, g, b, a); }
void Gfx::text(float x, float y, float s, const std::string& str, float r, float g, float b, float a) {
    float cx = x;
    for (char ch : str) {
        if (ch == '\n') { cx = x; y += 9 * s; continue; }
        unsigned c = (unsigned char)ch; if (c >= 128) c = '?';
        if (c > 32 && fontGlyph((char)c)) {
            float u0 = (c % 16) * 8 / 128.f, v0 = (c / 16) * 8 / 64.f;
            quad(cx, y, 8 * s, 8 * s, u0, v0, u0 + 8 / 128.f, v0 + 8 / 64.f, r, g, b, a);
        }
        cx += 6 * s;
    }
}
void Gfx::flush2D() {
    if (q.empty()) return;
    glBindVertexArray(vao2); glBindBuffer(GL_ARRAY_BUFFER, vbo2);
    glBufferData(GL_ARRAY_BUFFER, (long)(q.size() * 4), q.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)(q.size() / 8)); glBindVertexArray(0); q.clear();
}
void Gfx::end2D() { flush2D(); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); }
