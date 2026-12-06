// Renderer OpenGL ES 3.0: mesh berwarna + kabut + cahaya, dan batch 2D (UI + teks)
#pragma once
#include <string>
#include <vector>
#include "core.h"

struct Gpu { unsigned vao = 0, vbo = 0, ebo = 0; int n = 0; bool ok() const { return n > 0; } };

struct Gfx {
    int W = 1, H = 1;
    void init();
    void resize(int w, int h);
    void begin3D(const M4& view, const M4& proj, V3 eye, V3 sun, V3 amb, V3 fog, float fogN, float fogF, V3 clear);
    void upload(Gpu& g, const Mesh& m);
    void release(Gpu& g);
    // unlit: 0 = berlampu, 1 = warna murni. additive: untuk cahaya (glow)
    void draw(const Gpu& g, const M4& model, float unlit = 0, bool additive = false);
    void begin2D();
    void rect(float x, float y, float w, float h, float r, float g, float b, float a);
    void text(float x, float y, float scale, const std::string& s, float r, float g, float b, float a = 1);
    float textW(const std::string& s, float scale) const { return s.size() * 6 * scale; }
    void end2D();
private:
    unsigned prog3 = 0, prog2 = 0, tex = 0, vao2 = 0, vbo2 = 0;
    int uVP = -1, uM = -1, uEye = -1, uSun = -1, uAmb = -1, uFog = -1, uFogN = -1, uFogF = -1, uUnlit = -1;
    int u2Size = -1, u2Tex = -1;
    M4 vp;
    std::vector<float> q;      // x y u v r g b a per verteks
    void flush2D();
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, float r, float g, float b, float a);
};
