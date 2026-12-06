// METRO LIFE (C++) - matematika dasar + generator mesh prosedural
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

constexpr float PI = 3.14159265358979f;

struct V2 { float x = 0, y = 0; V2() {} V2(float a, float b) : x(a), y(b) {} };
struct V3 {
    float x = 0, y = 0, z = 0;
    V3() {} V3(float a, float b, float c) : x(a), y(b), z(c) {}
    V3 operator+(const V3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    V3 operator-(const V3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    V3 operator*(float s) const { return {x * s, y * s, z * s}; }
    float len() const { return std::sqrt(x * x + y * y + z * z); }
    V3 norm() const { float l = len(); return l > 1e-9f ? V3(x / l, y / l, z / l) : V3(0, 1, 0); }
};
inline float dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(const V3& a, const V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline V3 hexc(uint32_t c) { return V3(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f); }

// Matriks 4x4 kolom-utama (sama dengan konvensi OpenGL / three.js)
struct M4 {
    float m[16];
    M4() { std::memset(m, 0, sizeof m); m[0] = m[5] = m[10] = m[15] = 1; }
    static M4 T(V3 t) { M4 r; r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
    static M4 RX(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r; }
    static M4 RY(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r; }
    static M4 RZ(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r; }
    static M4 persp(float fovy, float asp, float n, float f) {
        M4 r; float t = 1.f / std::tan(fovy / 2);
        std::memset(r.m, 0, sizeof r.m);
        r.m[0] = t / asp; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f); return r;
    }
    static M4 look(V3 e, V3 at, V3 up) {
        V3 z = (e - at).norm(), x = cross(up, z).norm(), y = cross(z, x); M4 r;
        r.m[0] = x.x; r.m[1] = y.x; r.m[2] = z.x; r.m[4] = x.y; r.m[5] = y.y; r.m[6] = z.y; r.m[8] = x.z; r.m[9] = y.z; r.m[10] = z.z;
        r.m[12] = -dot(x, e); r.m[13] = -dot(y, e); r.m[14] = -dot(z, e); return r;
    }
    M4 operator*(const M4& b) const {
        M4 r;
        for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) {
            float s = 0; for (int k = 0; k < 4; k++) s += m[k * 4 + rr] * b.m[c * 4 + k]; r.m[c * 4 + rr] = s;
        }
        return r;
    }
    V3 pt(V3 p) const { return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]}; }
    V3 dir(V3 p) const { return {m[0] * p.x + m[4] * p.y + m[8] * p.z, m[1] * p.x + m[5] * p.y + m[9] * p.z, m[2] * p.x + m[6] * p.y + m[10] * p.z}; }
};

// Verteks: posisi, normal, warna RGBA
struct Vtx { float p[3], n[3], c[4]; };
struct Mesh {
    std::vector<Vtx> v; std::vector<uint32_t> i;
    bool empty() const { return v.empty(); }
    void clear() { v.clear(); i.clear(); }
    void append(const Mesh& o) { uint32_t b = (uint32_t)v.size(); v.insert(v.end(), o.v.begin(), o.v.end()); for (auto k : o.i) i.push_back(b + k); }
};

// Primitif. Semua transformasi `xf` harus rigid (translasi + rotasi); ukuran diberikan langsung.
void pBox(Mesh& m, const M4& xf, V3 size, V3 col, float a = 1);
void pCyl(Mesh& m, const M4& xf, float rt, float rb, float h, int seg, bool open, float t0, float t1, V3 col);   // sumbu y, sudut ala three.js
void pSph(Mesh& m, const M4& xf, V3 radii, V3 col, int seg = 8);
void pTor(Mesh& m, const M4& xf, float R, float r, V3 col, int rs = 8, int ts = 22);                      // cincin di bidang XY (sumbu z)
void pDisc(Mesh& m, const M4& xf, float r, V3 col, float aCenter, float aEdge, int seg = 24);              // cakram datar menghadap +z
void pExtrude(Mesh& m, const M4& xf, const std::vector<V2>& prof, float w, V3 col);                       // profil (z,y) diekstrusi sepanjang sumbu x
void pTube(Mesh& m, const M4& xf, const std::vector<V3>& pts, float r, V3 col, int seg = 24, int rad = 6);   // pipa melalui titik (Catmull-Rom)
// Pembantu: batang dari (x,y1,z1) ke (x,y2,z2) pada bidang y-z
void pRod(Mesh& m, const M4& xf, float x, float y1, float z1, float y2, float z2, float r, V3 col);

// Generator acak deterministik
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 1) : s(seed ? seed : 1) {}
    float next() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; }
    float range(float a, float b) { return a + (b - a) * next(); }
    int irange(int a, int b) { return a + (int)(next() * (b - a + 1)) % (b - a + 1); }
};
