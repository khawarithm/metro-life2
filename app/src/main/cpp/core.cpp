#include "core.h"

static void pushV(Mesh& m, const M4& xf, V3 p, V3 n, V3 c, float a) {
    Vtx v; V3 q = xf.pt(p), nn = xf.dir(n).norm();
    v.p[0] = q.x; v.p[1] = q.y; v.p[2] = q.z; v.n[0] = nn.x; v.n[1] = nn.y; v.n[2] = nn.z;
    v.c[0] = c.x; v.c[1] = c.y; v.c[2] = c.z; v.c[3] = a; m.v.push_back(v);
}
static void quad(Mesh& m, const M4& xf, V3 a, V3 b, V3 c, V3 d, V3 n, V3 col, float al) {
    uint32_t base = (uint32_t)m.v.size();
    pushV(m, xf, a, n, col, al); pushV(m, xf, b, n, col, al); pushV(m, xf, c, n, col, al); pushV(m, xf, d, n, col, al);
    m.i.insert(m.i.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
}

void pBox(Mesh& m, const M4& xf, V3 s, V3 col, float al) {
    float x = s.x / 2, y = s.y / 2, z = s.z / 2;
    quad(m, xf, {x, -y, -z}, {x, y, -z}, {x, y, z}, {x, -y, z}, {1, 0, 0}, col, al);
    quad(m, xf, {-x, -y, z}, {-x, y, z}, {-x, y, -z}, {-x, -y, -z}, {-1, 0, 0}, col, al);
    quad(m, xf, {-x, y, -z}, {-x, y, z}, {x, y, z}, {x, y, -z}, {0, 1, 0}, col, al);
    quad(m, xf, {-x, -y, z}, {-x, -y, -z}, {x, -y, -z}, {x, -y, z}, {0, -1, 0}, col, al);
    quad(m, xf, {-x, -y, z}, {x, -y, z}, {x, y, z}, {-x, y, z}, {0, 0, 1}, col, al);
    quad(m, xf, {x, -y, -z}, {-x, -y, -z}, {-x, y, -z}, {x, y, -z}, {0, 0, -1}, col, al);
}

void pCyl(Mesh& m, const M4& xf, float rt, float rb, float h, int seg, bool open, float t0, float t1, V3 col) {
    uint32_t base = (uint32_t)m.v.size();
    for (int i = 0; i <= seg; i++) {
        float t = t0 + (t1 - t0) * i / seg, sx = std::sin(t), cz = std::cos(t);
        pushV(m, xf, {rt * sx, h / 2, rt * cz}, {sx, 0, cz}, col, 1);
        pushV(m, xf, {rb * sx, -h / 2, rb * cz}, {sx, 0, cz}, col, 1);
    }
    for (int i = 0; i < seg; i++) {
        uint32_t a = base + i * 2;
        m.i.insert(m.i.end(), {a, a + 1, a + 2, a + 1, a + 3, a + 2});
    }
    if (!open) for (int top = 0; top < 2; top++) {
        float y = top ? h / 2 : -h / 2, r = top ? rt : rb; if (r <= 0) continue;
        uint32_t c0 = (uint32_t)m.v.size(); pushV(m, xf, {0, y, 0}, {0, top ? 1.f : -1.f, 0}, col, 1);
        for (int i = 0; i <= seg; i++) { float t = t0 + (t1 - t0) * i / seg; pushV(m, xf, {r * std::sin(t), y, r * std::cos(t)}, {0, top ? 1.f : -1.f, 0}, col, 1); }
        for (int i = 0; i < seg; i++) m.i.insert(m.i.end(), {c0, c0 + 1 + i, c0 + 2 + i});
    }
}

void pSph(Mesh& m, const M4& xf, V3 r, V3 col, int seg) {
    uint32_t base = (uint32_t)m.v.size(); int la = seg, lo = seg * 2;
    for (int i = 0; i <= la; i++) for (int j = 0; j <= lo; j++) {
        float th = PI * i / la, ph = 2 * PI * j / lo; V3 n(std::sin(th) * std::cos(ph), std::cos(th), std::sin(th) * std::sin(ph));
        pushV(m, xf, {n.x * r.x, n.y * r.y, n.z * r.z}, n, col, 1);
    }
    for (int i = 0; i < la; i++) for (int j = 0; j < lo; j++) {
        uint32_t a = base + i * (lo + 1) + j, b = a + lo + 1;
        m.i.insert(m.i.end(), {a, b, a + 1, a + 1, b, b + 1});
    }
}

void pTor(Mesh& m, const M4& xf, float R, float r, V3 col, int rs, int ts) {
    uint32_t base = (uint32_t)m.v.size();
    for (int i = 0; i <= ts; i++) for (int j = 0; j <= rs; j++) {
        float u = 2 * PI * i / ts, v = 2 * PI * j / rs;
        V3 n(std::cos(v) * std::cos(u), std::cos(v) * std::sin(u), std::sin(v));
        pushV(m, xf, {(R + r * std::cos(v)) * std::cos(u), (R + r * std::cos(v)) * std::sin(u), r * std::sin(v)}, n, col, 1);
    }
    for (int i = 0; i < ts; i++) for (int j = 0; j < rs; j++) {
        uint32_t a = base + i * (rs + 1) + j, b = a + rs + 1;
        m.i.insert(m.i.end(), {a, b, a + 1, a + 1, b, b + 1});
    }
}

void pDisc(Mesh& m, const M4& xf, float r, V3 col, float aC, float aE, int seg) {
    uint32_t c0 = (uint32_t)m.v.size(); pushV(m, xf, {0, 0, 0}, {0, 0, 1}, col, aC);
    for (int i = 0; i <= seg; i++) { float t = 2 * PI * i / seg; pushV(m, xf, {r * std::cos(t), r * std::sin(t), 0}, {0, 0, 1}, col, aE); }
    for (int i = 0; i < seg; i++) m.i.insert(m.i.end(), {c0, c0 + 1 + i, c0 + 2 + i});
}

// ---- ekstrusi profil: triangulasi tutup dengan ear clipping ----
static float area2(const std::vector<V2>& p) { float a = 0; for (size_t i = 0; i < p.size(); i++) { const V2& u = p[i]; const V2& v = p[(i + 1) % p.size()]; a += u.x * v.y - v.x * u.y; } return a; }
static bool inTri(V2 p, V2 a, V2 b, V2 c) {
    auto s = [](V2 p1, V2 p2, V2 p3) { return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y); };
    float d1 = s(p, a, b), d2 = s(p, b, c), d3 = s(p, c, a);
    bool neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0; return !(neg && pos);
}
static std::vector<int> earclip(const std::vector<V2>& p) {     // p berlawanan arah jarum jam
    std::vector<int> idx(p.size()), out; for (size_t i = 0; i < p.size(); i++) idx[i] = (int)i;
    int guard = 0;
    while (idx.size() > 3 && guard++ < 4000) {
        bool cut = false;
        for (size_t i = 0; i < idx.size(); i++) {
            int a = idx[(i + idx.size() - 1) % idx.size()], b = idx[i], c = idx[(i + 1) % idx.size()];
            V2 A = p[a], B = p[b], C = p[c];
            if ((B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x) <= 1e-9f) continue;
            bool ok = true; for (int k : idx) { if (k == a || k == b || k == c) continue; if (inTri(p[k], A, B, C)) { ok = false; break; } }
            if (!ok) continue;
            out.insert(out.end(), {a, b, c}); idx.erase(idx.begin() + i); cut = true; break;
        }
        if (!cut) break;
    }
    if (idx.size() == 3) out.insert(out.end(), {idx[0], idx[1], idx[2]});
    return out;
}

void pExtrude(Mesh& m, const M4& xf, const std::vector<V2>& prof, float w, V3 col) {
    std::vector<V2> p = prof; if (p.size() < 3) return;
    if (area2(p) < 0) std::reverse(p.begin(), p.end());                       // pastikan CCW di bidang (z,y)
    float hx = w / 2; int n = (int)p.size();
    // sisi: tiap sisi profil menjadi quad dengan normal keluar
    for (int i = 0; i < n; i++) {
        V2 a = p[i], b = p[(i + 1) % n]; float dz = b.x - a.x, dy = b.y - a.y, l = std::sqrt(dz * dz + dy * dy); if (l < 1e-6f) continue;
        V3 nn(0, -dz / l, dy / l);                                              // normal keluar untuk CCW pada (z,y)
        quad(m, xf, {-hx, a.y, a.x}, {hx, a.y, a.x}, {hx, b.y, b.x}, {-hx, b.y, b.x}, nn, col, 1);
    }
    std::vector<int> tr = earclip(p);
    for (int side = 0; side < 2; side++) {
        float x = side ? hx : -hx; V3 nn(side ? 1.f : -1.f, 0, 0); uint32_t base = (uint32_t)m.v.size();
        for (auto& q : p) pushV(m, xf, {x, q.y, q.x}, nn, col, 1);
        for (size_t k = 0; k + 2 < tr.size(); k += 3) {
            if (side) m.i.insert(m.i.end(), {base + tr[k], base + tr[k + 1], base + tr[k + 2]});
            else m.i.insert(m.i.end(), {base + tr[k], base + tr[k + 2], base + tr[k + 1]});
        }
    }
}

static V3 catmull(const std::vector<V3>& P, float t) {
    int n = (int)P.size() - 1; float f = clampf(t, 0, 1) * n; int i = std::min(n - 1, (int)f); float u = f - i;
    V3 p0 = P[std::max(0, i - 1)], p1 = P[i], p2 = P[i + 1], p3 = P[std::min(n, i + 2)];
    auto c = [&](float a, float b, float c2, float d) { return .5f * ((2 * b) + (-a + c2) * u + (2 * a - 5 * b + 4 * c2 - d) * u * u + (-a + 3 * b - 3 * c2 + d) * u * u * u); };
    return {c(p0.x, p1.x, p2.x, p3.x), c(p0.y, p1.y, p2.y, p3.y), c(p0.z, p1.z, p2.z, p3.z)};
}

void pTube(Mesh& m, const M4& xf, const std::vector<V3>& pts, float r, V3 col, int seg, int rad) {
    if (pts.size() < 2) return;
    uint32_t base = (uint32_t)m.v.size(); V3 nrm(0, 0, 0);
    for (int i = 0; i <= seg; i++) {
        float t = (float)i / seg; V3 c = catmull(pts, t), tg = (catmull(pts, std::min(1.f, t + .01f)) - catmull(pts, std::max(0.f, t - .01f))).norm();
        if (i == 0) { V3 up = std::fabs(tg.y) < .9f ? V3(0, 1, 0) : V3(1, 0, 0); nrm = cross(tg, up).norm(); }
        else { nrm = (nrm - tg * dot(nrm, tg)).norm(); }
        V3 bn = cross(tg, nrm);
        for (int j = 0; j <= rad; j++) {
            float a = 2 * PI * j / rad; V3 n = nrm * std::cos(a) + bn * std::sin(a);
            pushV(m, xf, c + n * r, n, col, 1);
        }
    }
    for (int i = 0; i < seg; i++) for (int j = 0; j < rad; j++) {
        uint32_t a = base + i * (rad + 1) + j, b = a + rad + 1;
        m.i.insert(m.i.end(), {a, b, a + 1, a + 1, b, b + 1});
    }
}

void pRod(Mesh& m, const M4& xf, float x, float y1, float z1, float y2, float z2, float r, V3 col) {
    float dy = y2 - y1, dz = z2 - z1, L = std::sqrt(dy * dy + dz * dz);
    pCyl(m, xf * M4::T({x, (y1 + y2) / 2, (z1 + z2) / 2}) * M4::RX(std::atan2(dz, dy)), r, r, L, 8, false, 0, 2 * PI, col);
}
