#include "world.h"

Zone zoneOf(int cx, int cz) {
    if (cx >= 60) return Z_CORE;
    if (cz <= -6) return Z_BEACH;
    if (std::abs(cx) <= 5 && std::abs(cz) <= 5) return Z_CORE;
    if (std::abs(cx) <= 5 && cz > 5) return Z_SLUM;
    if (cx < -5) return Z_IND;
    return Z_RES;
}
const char* zoneName(Zone z) { static const char* n[] = {"KOTA INTI", "PERUMAHAN", "INDUSTRI", "KUMUH", "PANTAI"}; return n[z]; }

static bool customChunk(int cx, int cz) { return (cx == -7 && cz == 1) || (cx == -2 && cz == 8) || (cx == -1 && cz == 0) || (cx == 0 && cz == 1) || (cx == 1 && cz == 9) || (cx == -8 && cz == 3); }
bool isRiver(int cx, int cz) { (void)cx; return !customChunk(cx, cz) && cz > -6 && (((cz % 5) + 5) % 5) == 2 && cx < 60; }
static uint32_t hashc(int cx, int cz) { uint32_t h = (uint32_t)(cx * 73856093) ^ (uint32_t)(cz * 19349663); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; }
bool poiOfChunk(int cx, int cz, Poi& out) {
    float ox = cx * CS, oz = cz * CS;
    if (cx == -7 && cz == 1) { out = {P_BENGKEL, ox + 24, oz + 16}; return true; }
    if (cx == -2 && cz == 8) { out = {P_GATE, ox + 24, oz + 12}; return true; }
    if (cx == -1 && cz == 0) { out = {P_HOME, ox + 26, oz + 20}; return true; }
    if (cx == 0 && cz == 1) { out = {P_HOSPITAL, ox + 24, oz + 16}; return true; }
    if (cx == 1 && cz == 9) { out = {P_ARMS, ox + 24, oz + 16}; return true; }
    if (cx == -8 && cz == 3) { out = {P_JAIL, ox + 24, oz + 8}; return true; }
    if (isRiver(cx, cz) || cz <= -6) return false;
    uint32_t h = hashc(cx, cz); Zone zn = zoneOf(cx, cz);
    if (h % 6 == 0 || (h % 6 == 1 && zn == Z_CORE) || h % 9 == 3) { int type = h % 9 == 3 ? P_SPBU : (h % 6 == 1 ? P_RESTO : P_WARUNG); out = {type, ox + 24, oz + 20}; return true; }
    return false;
}

namespace {
const uint32_t ROADC = 0x2f3136, LOTC[5] = {0x8d8f93, 0x9aa57a, 0x8d8f93, 0x77705f, 0xe8d9a0};
const uint32_t WALLS[8] = {0xd9d4c7, 0xbfc8d2, 0xe8e2d0, 0xc9b79c, 0xa9b4a0, 0xd8c0b0, 0x9fb0c8, 0xe0dcd0};
long long key(int cx, int cz) { return ((long long)(cx + 1000) << 20) | (long long)(cz + 1000); }

struct Build {
    Mesh lit, emis, glow; std::vector<Box> bx; std::vector<Poi> poi; std::vector<Label> lb; float ox, oz;
    void B(V3 c, V3 s, uint32_t col) { pBox(lit, M4::T({ox + c.x, c.y, oz + c.z}), s, hexc(col)); }
    void E(V3 c, V3 s, uint32_t col) { pBox(emis, M4::T({ox + c.x, c.y, oz + c.z}), s, hexc(col)); }
    void C(float x0, float x1, float z0, float z1) { bx.push_back({ox + x0, ox + x1, oz + z0, oz + z1}); }
    void building(float x, float z, float w, float d, float h, uint32_t col, bool roof) {
        B({x, h / 2, z}, {w, h, d}, col); C(x - w / 2, x + w / 2, z - d / 2, z + d / 2);
        if (roof) pCyl(lit, M4::T({ox + x, h + 1.2f, oz + z}) * M4::RY(PI / 4), 0, std::max(w, d) * .75f, 2.4f, 4, false, 0, 2 * PI, hexc(0x8a3b2e));
        else B({x, h + .3f, z}, {w + .4f, .6f, d + .4f}, 0x4a4d52);
        for (int k = 0; k < (int)(h / 4); k++) E({x, 2.5f + k * 4, z - d / 2 - .02f}, {w * .7f, 1.2f, .05f}, 0xf0d890);     // jendela menyala
    }
    void tree(float x, float z, float s) { pCyl(lit, M4::T({ox + x, s * .9f, oz + z}), .25f * s, .3f * s, 1.8f * s, 6, false, 0, 2 * PI, hexc(0x6b4a2b)); pSph(lit, M4::T({ox + x, s * 2.6f, oz + z}), {1.3f * s, 1.5f * s, 1.3f * s}, hexc(0x3f7d3a), 5); }
    void lamp(float x, float z) { pCyl(lit, M4::T({ox + x, 3.5f, oz + z}), .12f, .15f, 7, 6, false, 0, 2 * PI, hexc(0x3a3d42)); pSph(emis, M4::T({ox + x, 7.2f, oz + z}), {.35f, .25f, .35f}, hexc(0xffe9a8), 5); }
    void sign(float x, float y, float z, float w, float h, uint32_t col, const char* t) { B({x, y, z}, {w, h, .3f}, col); lb.push_back({V3(ox + x, y + h / 2 + .6f, oz + z), t}); }
    void ground(Zone zn, bool river = false) {
        B({CS / 2, -.1f, CS / 2}, {CS, .2f, CS}, ROADC);
        if (river) { B({CS / 2, -.25f, CS / 2}, {CS - ROADW, .06f, CS - ROADW}, 0x2a6fb0); C(5, CS - 5, 5, CS - 5); } else B({CS / 2, .03f, CS / 2}, {CS - ROADW, .06f, CS - ROADW}, LOTC[zn]);
        for (float t = 0; t < CS; t += 12) { B({0, .02f, t + 3}, {.3f, .05f, 3}, 0xf2f2f2); B({t + 3, .02f, 0}, {3, .05f, .3f}, 0xf2f2f2); }
    }
};

void genericLots(Build& b, int cx, int cz, Zone zn) {
    Rng r(hashc(cx, cz));
    const float lx[2] = {14.f, 34.f}, lz[2] = {14.f, 34.f};
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
        float x = lx[i] + r.range(-1.5f, 1.5f), z = lz[j] + r.range(-1.5f, 1.5f); uint32_t col = WALLS[r.irange(0, 7)];
        switch (zn) {
        case Z_CORE: b.building(x, z, r.range(13, 17), r.range(13, 17), r.range(14, 48), col, false); break;
        case Z_RES: if (r.next() < .8f) b.building(x, z, r.range(9, 13), r.range(9, 13), r.range(4, 7), col, true); else b.tree(x, z, 1.4f); break;
        case Z_IND: b.building(x, z, r.range(15, 18), r.range(15, 18), r.range(6, 10), 0xa9adb3, false); break;
        case Z_SLUM: b.building(x, z, r.range(10, 15), r.range(10, 15), r.range(4, 8), col, r.next() < .5f); break;
        case Z_BEACH: if (r.next() < .5f) { b.tree(x, z, 1.6f); } else { pCyl(b.lit, M4::T({b.ox + x, 1.4f, b.oz + z}), .08f, .08f, 2.8f, 5, false, 0, 2 * PI, hexc(0xeeeeee)); pCyl(b.lit, M4::T({b.ox + x, 2.9f, b.oz + z}), .2f, 2.2f, .7f, 8, false, 0, 2 * PI, hexc(r.next() < .5f ? 0xe74c3c : 0x3498db)); } break;
        }
    }
    for (int k = 0; k < 2; k++) b.tree(r.range(6, 42), r.range(6, 42), r.range(.8f, 1.3f));
    b.lamp(7, 7); b.lamp(41, 41);
}
}

void World::init(Gfx* g) {
    gfx = g; Mesh s; pBox(s, M4::T({0, .02f, ZN * CS - 1500 + 14}), {6000, .06f, 3000}, hexc(0x2a6fb0)); g->upload(sea, s);
    Mesh gr; pBox(gr, M4::T({0, -.5f, 0}), {9000, .2f, 9000}, hexc(0x4a6a40)); g->upload(ground, gr);
}
void World::reset() { for (auto& kv : ch) { gfx->release(kv.second.lit); gfx->release(kv.second.emis); gfx->release(kv.second.glow); } ch.clear(); }

static void buildCustom(Build& b, int cx, int cz, Zone zn) {
    if (cx == -7 && cz == 1) {                      // BENGKEL MAMAT RACING (industri)
        b.B({24, 3.5f, 32}, {28, 7, 20}, 0xe9e9ee); b.C(10, 38, 22, 42); b.B({24, 7.2f, 32}, {28.6f, .4f, 20.6f}, 0x3a3d42);
        b.B({24, 5.9f, 21.8f}, {28, .9f, .3f}, 0xd62828); b.E({24, 5.35f, 21.7f}, {28, .1f, .1f}, 0xff3b3b);
        b.B({24, 2.2f, 21.9f}, {11, 4.4f, .2f}, 0x2b2f36); for (float y = .6f; y < 4.2f; y += .5f) b.B({24, y, 21.78f}, {11, .08f, .1f}, 0x3a3f47);
        b.sign(24, 9.2f, 21.7f, 17, 4.6f, 0x14202b, "BENGKEL MAMAT RACING");
        for (int i = 0; i < 4; i++) { float x = i < 2 ? 8.f : 40.f, z = i < 2 ? 14.f + i * 4 : 20.f + (i - 2) * 4; for (int k = 0; k < 4; k++) pCyl(b.lit, M4::T({b.ox + x, .3f + k * .36f, b.oz + z}), .5f, .5f, .34f, 10, false, 0, 2 * PI, hexc(0x15161a)); b.C(x - .5f, x + .5f, z - .5f, z + .5f); }
        b.B({38, .25f, 11}, {9, .3f, 6}, 0x2b2f36);
        b.poi.push_back({P_BENGKEL, b.ox + 24, b.oz + 16});
    } else if (cx == -2 && cz == 8) {              // GERBANG ARENA DRAG METRO (kumuh)
        for (float x : {15.f, 33.f}) { b.B({x, 4, 14}, {2, 8, 2}, 0x2b2f36); b.C(x - 1, x + 1, 13, 15); }
        b.B({24, 8.6f, 14}, {20, 2.2f, 2.2f}, 0x14202b); b.E({24, 7.4f, 12.85f}, {20, .1f, .1f}, 0xc86bff);
        b.sign(24, 8.6f, 12.8f, 17, 2.2f, 0x14202b, "ARENA DRAG METRO");
        pBox(b.glow, M4::T({b.ox + 24, 3.6f, b.oz + 14}), {16, 7, .1f}, hexc(0x3aa0ff), .38f);
        b.B({24, 3, 31}, {34, 6, 1.2f}, 0x3a3d42); b.C(7, 41, 30.4f, 31.6f);
        b.sign(24, 4.6f, 30.3f, 14, 1.6f, 0xd62828, "JUARA 1 $1000  2 $300  3 $150");
        for (int i = 0; i < 12; i++) b.B({8.5f + i * 2.5f, 5.7f, 30.3f}, {1.25f, .6f, .1f}, i % 2 ? 0xffffff : 0x111111);
        for (float x : {9.f, 39.f}) for (float z : {12.f, 17.f}) { for (int k = 0; k < 4; k++) pCyl(b.lit, M4::T({b.ox + x, .3f + k * .36f, b.oz + z}), .55f, .55f, .34f, 10, false, 0, 2 * PI, hexc(k % 2 ? 0xe8e8e8 : 0x15161a)); b.C(x - .55f, x + .55f, z - .55f, z + .55f); }
        b.poi.push_back({P_GATE, b.ox + 24, b.oz + 12});
    } else if (cx == -1 && cz == 0) {              // RUMAH PEMAIN
        b.B({26, 2.5f, 30}, {16, 5, 12}, 0xe6d9b8); b.C(18, 34, 24, 36);
        pCyl(b.lit, M4::T({b.ox + 26, 6.2f, b.oz + 30}) * M4::RY(PI / 4), 0, 12, 2.6f, 4, false, 0, 2 * PI, hexc(0x8a3b2e));
        b.B({26, 1.1f, 23.9f}, {2, 2.2f, .2f}, 0x6b4a2b); b.sign(26, 6.2f, 23.8f, 8, 1.4f, 0x14202b, "RUMAH");
        b.poi.push_back({P_HOME, b.ox + 26, b.oz + 20});
    } else if (cx == 1 && cz == 9) {               // PENJUAL GELAP (kumuh)
        b.B({24, 3, 30}, {18, 6, 10}, 0x2a2d33); b.C(15, 33, 25, 35); b.B({24, 6.2f, 30}, {18.6f, .4f, 10.6f}, 0x111418);
        b.sign(24, 7.2f, 24.8f, 12, 1.6f, 0x8b1a1a, "PENJUAL GELAP"); b.E({24, 5, 24.9f}, {10, .1f, .1f}, 0xff3b3b);
        b.poi.push_back({P_ARMS, b.ox + 24, b.oz + 16});
    } else if (cx == -8 && cz == 3) {              // LAPAS KOTA (industri): halaman tertutup tembok
        for (int k = 0; k < 4; k++) { float x0 = k == 1 ? 39 : 8, x1 = k == 0 ? 9 : k == 1 ? 40 : 40, z0 = k == 2 ? 39 : 8, z1 = k == 3 ? 9 : k == 2 ? 40 : 40; if (k == 0) { x0 = 8; x1 = 40; z0 = 8; z1 = 9; } if (k == 3) { x0 = 8; x1 = 9; z0 = 8; z1 = 40; } if (k == 1) { x0 = 39; x1 = 40; z0 = 8; z1 = 40; } if (k == 2) { x0 = 8; x1 = 40; z0 = 39; z1 = 40; }
            b.B({(x0 + x1) / 2, 2.5f, (z0 + z1) / 2}, {x1 - x0, 5, z1 - z0}, 0x8d8f93); b.C(x0, x1, z0, z1); }
        b.B({24, 3, 32}, {14, 6, 7}, 0x6b6e75); b.C(17, 31, 28.5f, 35.5f); b.sign(24, 6.8f, 28.3f, 10, 1.4f, 0x14202b, "LAPAS KOTA");
        b.poi.push_back({P_JAIL, b.ox + 24, b.oz + 8});
    } else if (cx == 0 && cz == 1) {               // RUMAH SAKIT
        b.B({24, 6, 30}, {26, 12, 16}, 0xf2f4f6); b.C(11, 37, 22, 38); b.B({24, 12.1f, 30}, {26.6f, .4f, 16.6f}, 0xd62828);
        b.sign(24, 13.5f, 21.7f, 12, 2.6f, 0xd62828, "RUMAH SAKIT");
        b.poi.push_back({P_HOSPITAL, b.ox + 24, b.oz + 16});
    } else {
        genericLots(b, cx, cz, zn);
        uint32_t h = hashc(cx, cz); float px = 24, pz = 24;
        if (h % 6 == 0 || (h % 6 == 1 && zn == Z_CORE) || h % 9 == 3) {     // titik layanan di sudut lot
            int type = h % 9 == 3 ? P_SPBU : (h % 6 == 1 ? P_RESTO : P_WARUNG);
            uint32_t col = type == P_SPBU ? 0xe0a800 : type == P_RESTO ? 0xc0392b : 0x2e8b57;
            b.B({px, 1.6f, pz}, {7, 3.2f, 5}, col); b.C(px - 3.5f, px + 3.5f, pz - 2.5f, pz + 2.5f);
            b.sign(px, 3.6f, pz - 2.6f, 6, 1.2f, 0x14202b, type == P_SPBU ? "SPBU" : type == P_RESTO ? "RESTO" : "WARUNG");
            b.poi.push_back({type, b.ox + px, b.oz + pz - 4});
        }
    }
}

void World::update(V3 c, int maxBuild) {
    int pcx = (int)std::floor(c.x / CS), pcz = (int)std::floor(c.z / CS), built = 0;
    if (!arena::inside(c.x)) {
        for (int r = 0; r <= 2 && built < maxBuild; r++) for (int dx = -r; dx <= r && built < maxBuild; dx++) for (int dz = -r; dz <= r && built < maxBuild; dz++) {
            if (std::max(std::abs(dx), std::abs(dz)) != r) continue;
            int cx = pcx + dx, cz = pcz + dz; if (!inW(cx, cz) || ch.count(key(cx, cz))) continue;
            Build b; b.ox = cx * CS; b.oz = cz * CS; Zone zn = zoneOf(cx, cz); bool rv = isRiver(cx, cz); b.ground(zn, rv); if (!rv) buildCustom(b, cx, cz, zn); else { b.lamp(7, 7); b.lamp(41, 41); }
            { extern void buildEggs(int, int, float, float, Mesh&, Mesh&); buildEggs(cx, cz, b.ox, b.oz, b.lit, b.emis); }
            Chunk& k = ch[key(cx, cz)]; k.cx = cx; k.cz = cz; k.bx = b.bx; k.poi = b.poi; k.lb = b.lb;
            gfx->upload(k.lit, b.lit); gfx->upload(k.emis, b.emis); gfx->upload(k.glow, b.glow); built++;
        }
    }
    for (auto it = ch.begin(); it != ch.end();) {
        if (std::max(std::abs(it->second.cx - pcx), std::abs(it->second.cz - pcz)) > 3) { gfx->release(it->second.lit); gfx->release(it->second.emis); gfx->release(it->second.glow); it = ch.erase(it); } else ++it;
    }
}

void World::draw(V3 eye, float night, int lamps) {
    M4 I; gfx->draw(ground, I); gfx->draw(sea, I);
    for (auto& kv : ch) { gfx->draw(kv.second.lit, I); if (night > .25f) gfx->draw(kv.second.emis, I, 1); gfx->draw(kv.second.glow, I, 1, true); }
    if (arenaBuilt && arena::inside(eye.x)) {
        gfx->draw(aStatic, I); gfx->draw(aEmis, I, 1); gfx->draw(aGlow, I, 1, true);
        for (int i = 0; i < 4; i++) gfx->draw((lamps <= 3 ? i < lamps : i == 3) ? lampOn[i] : lampOff[i], I, 1);
    }
}

bool World::push(V3& p, float r) {
    bool hit = false;
    auto test = [&](const Box& b) {
        float nx = clampf(p.x, b.x0, b.x1), nz = clampf(p.z, b.z0, b.z1), dx = p.x - nx, dz = p.z - nz, d2 = dx * dx + dz * dz;
        if (d2 >= r * r) return;
        hit = true;
        if (d2 > 1e-8f) { float d = std::sqrt(d2), k = (r - d) / d; p.x += dx * k; p.z += dz * k; }
        else { float l = p.x - b.x0, rr = b.x1 - p.x, t = p.z - b.z0, bt = b.z1 - p.z, m = std::min(std::min(l, rr), std::min(t, bt));
               if (m == l) p.x = b.x0 - r; else if (m == rr) p.x = b.x1 + r; else if (m == t) p.z = b.z0 - r; else p.z = b.z1 + r; }
    };
    if (arena::inside(p.x)) { for (auto& b : aBx) test(b); return hit; }
    int pcx = (int)std::floor(p.x / CS), pcz = (int)std::floor(p.z / CS);
    for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) { auto it = ch.find(key(pcx + dx, pcz + dz)); if (it != ch.end()) for (auto& b : it->second.bx) test(b); }
    return hit;
}
bool World::poiNear(V3 p, float r, Poi& out) const {
    float best = r * r; bool f = false;
    for (auto& kv : ch) for (auto& q : kv.second.poi) { float dx = q.x - p.x, dz = q.z - p.z, d = dx * dx + dz * dz; if (d < best) { best = d; out = q; f = true; } }
    return f;
}
void World::labelsNear(V3 p, float r, std::vector<Label>& out) const {
    for (auto& kv : ch) for (auto& l : kv.second.lb) { float dx = l.p.x - p.x, dz = l.p.z - p.z; if (dx * dx + dz * dz < r * r) out.push_back(l); }
    if (arenaBuilt && arena::inside(p.x)) for (auto& l : aLb) { float dx = l.p.x - p.x, dz = l.p.z - p.z; if (dx * dx + dz * dz < r * r) out.push_back(l); }
}

void World::buildArena() {
    if (arenaBuilt) return;
    using namespace arena;
    arenaBuilt = true;
    Mesh st, em, gl; auto B = [&](float x, float y, float z, float a, float b, float c, uint32_t col) { pBox(st, M4::T({x, y, z}), {a, b, c}, hexc(col)); };
    auto E = [&](float x, float y, float z, float a, float b, float c, uint32_t col) { pBox(em, M4::T({x, y, z}), {a, b, c}, hexc(col)); };
    auto wall = [&](float x0, float x1, float z0, float z1, float h, uint32_t col) { B((x0 + x1) / 2, h / 2, (z0 + z1) / 2, x1 - x0, h, z1 - z0, col); aBx.push_back({x0, x1, z0, z1}); };
    float cxm = (X0 + X1) / 2, W = X1 - X0;
    B(cxm, -.12f, AZ, W + 60, .2f, 60, 0x4a6a40); B(cxm, -.1f, AZ, W, .2f, 20, 0x2f3136); B((X0 + 3996) / 2, -.1f, AZ + 18, 3996 - X0, .2f, 16, 0x2f3136);
    for (float o : {-6.f, 6.f}) B(cxm, .03f, AZ + o, W - 4, .05f, .22f, 0xf2f2f2);
    for (float o : {-3.f, 0.f, 3.f}) for (float x = X0 + 6; x < X1 - 6; x += 8) B(x + 2, .03f, AZ + o, 4, .05f, .16f, 0xf2f2f2);
    B(AX, .04f, AZ, .6f, .05f, 12.4f, 0xf2f2f2); B(AX - 2.4f, .04f, AZ, .35f, .05f, 12.4f, 0xffd24d);
    for (int c = 0; c < 2; c++) for (int r = 0; r < 12; r++) B(FIN + c * .6f, .04f, AZ - 5.75f + r, .6f, .05f, 1, (r + c) % 2 ? 0xffffff : 0x111111);
    wall(X0, X1, AZ - 10.75f, AZ - 10.25f, 1.2f, 0xb9b9b9); wall(3996, X1, AZ + 10.25f, AZ + 10.75f, 1.2f, 0xb9b9b9);
    wall(X0 - .5f, X0, AZ - 11, AZ + 26.5f, 2.4f, 0x8d8f93); wall(X0, 3996, AZ + 26, AZ + 26.5f, 2.4f, 0x8d8f93); wall(3995.5f, 3996, AZ + 10.75f, AZ + 26.5f, 2.4f, 0x8d8f93);
    wall(X1, X1 + 1, AZ - 11, AZ + 11, 3, 0xc0392b);
    for (int t = 0; t < 3; t++) B(4110, 1 + t * 1.1f, AZ - 16 - t * 2.6f, 180, 2 + t * 2.2f, 2.6f, t % 2 ? 0x6c7a89 : 0x5b6775);
    aBx.push_back({4020, 4200, AZ - 26, AZ - 14});
    Rng rr(77); static const uint32_t CL[8] = {0xe74c3c, 0x3498db, 0xf1c40f, 0x2ecc71, 0xecf0f1, 0x9b59b6, 0xe67e22, 0x1abc9c};
    for (int t = 0; t < 3; t++) for (int i = 0; i < 44; i++) { float x = 4026 + i * 3.9f + rr.next() * 1.5f, z = AZ - 16 - t * 2.6f + (rr.next() - .5f), y = 2.4f + t * 2.2f; B(x, y, z, .5f, .8f, .4f, CL[rr.irange(0, 7)]); B(x, y + .62f, z, .3f, .3f, .3f, 0xe0b080); }
    aLb.push_back({V3(4110, 11, AZ - 20), "DRAG ARENA METRO"});
    for (auto tc : {std::pair<float, uint32_t>{3948, 0xd62828}, {3962, 0x2c6fbb}, {3978, 0xe0a800}}) { float x = tc.first, z = AZ + 16 + (x - 3948) / 15 * 3; B(x, 3.15f, z, 7, .3f, 7, tc.second); for (float px : {-3.f, 3.f}) for (float pz : {-3.f, 3.f}) B(x + px, 1.5f, z + pz, .2f, 3, .2f, 0x3a3d42); aBx.push_back({x - 3.2f, x + 3.2f, z - 3.2f, z + 3.2f}); }
    for (float z : {AZ + 13, AZ + 21}) B(X0 + 3, 3, z, 1.2f, 6, 1.2f, 0x2b2f36);
    B(X0 + 3, 6.4f, AZ + 17, 1.4f, 1.6f, 9.2f, 0x14202b); pBox(gl, M4::T({X0 + 3, 2.7f, AZ + 17}), {.1f, 5.4f, 7}, hexc(0x3aa0ff), .38f);
    aLb.push_back({V3(X0 + 3, 8, AZ + 17), "KELUAR"}); aLb.push_back({V3(AX - 26, 4, AZ + 9), "PANITIA"});
    for (float x = 3990; x < X1; x += 55) { B(x, 5.5f, AZ + 12.5f, .4f, 11, .4f, 0x3a3d42); B(x, 11, AZ + 12, 3.4f, .4f, .5f, 0x3a3d42); for (float o : {-1.2f, 0.f, 1.2f}) E(x + o, 10.7f, AZ + 11.6f, .6f, .4f, .6f, 0xfff0c0); }
    for (float z : {AZ - 11.4f, AZ + 11.4f}) { B(AX + 4, 3.3f, z, .7f, 6.6f, .7f, 0x2b2f36); B(FIN, 3.3f, z, .7f, 6.6f, .7f, 0x2b2f36); }
    B(AX + 4, 6.7f, AZ, .7f, .7f, 23.2f, 0x2b2f36); B(AX + 3.7f, 5.2f, AZ, .3f, 1.5f, 6.4f, 0x0c0d10);
    B(FIN, 6.7f, AZ, .7f, .7f, 23.2f, 0x2b2f36); for (int i = 0; i < 24; i++) B(FIN, 7.4f, AZ - 11.5f + i, .5f, .7f, 1, i % 2 ? 0xffffff : 0x111111);
    aLb.push_back({V3(FIN, 9, AZ), "FINISH"});
    static const uint32_t TC[4] = {0xffb300, 0xffb300, 0xffb300, 0x2ee86a};
    for (int i = 0; i < 4; i++) {
        Mesh on, off; pSph(on, M4::T({AX + 3.45f, 5.2f, AZ - 2.25f + i * 1.5f}), {.55f, .55f, .3f}, hexc(TC[i]), 8);
        pSph(off, M4::T({AX + 3.45f, 5.2f, AZ - 2.25f + i * 1.5f}), {.55f, .55f, .3f}, hexc(TC[i]) * .14f, 8); gfx->upload(lampOn[i], on); gfx->upload(lampOff[i], off);
    }
    gfx->upload(aStatic, st); gfx->upload(aEmis, em); gfx->upload(aGlow, gl);
}

// Easter egg: air mancur (taman), kucing oren, kerbau, dan UFO malam hari di atas air mancur
void buildEggs(int cx, int cz, float ox, float oz, Mesh& lit, Mesh& emis) {
    auto in = [&](const V3& p) { return (int)std::floor(p.x / CS) == cx && (int)std::floor(p.z / CS) == cz; };
    if (in(EGG_POS[0])) {
        pCyl(lit, M4::T({EGG_POS[0].x, .35f, EGG_POS[0].z}), 3, 3.2f, .7f, 16, false, 0, 2 * PI, hexc(0xb9bec6)); pCyl(lit, M4::T({EGG_POS[0].x, .75f, EGG_POS[0].z}), 2.6f, 2.6f, .2f, 16, false, 0, 2 * PI, hexc(0x3aa0ff));
        pCyl(lit, M4::T({EGG_POS[0].x, 1.4f, EGG_POS[0].z}), .3f, .4f, 1.4f, 8, false, 0, 2 * PI, hexc(0xd8dce2)); pSph(emis, M4::T({EGG_POS[0].x, 12.f, EGG_POS[0].z}), {2.4f, .5f, 2.4f}, hexc(0x9dffb0), 8);
    }
    if (in(EGG_POS[1])) { pBox(lit, M4::T({EGG_POS[1].x, .9f, EGG_POS[1].z}), {.4f, 1.8f, .4f}, hexc(0x6b4a2b)); pBox(lit, M4::T({EGG_POS[1].x, 2.1f, EGG_POS[1].z}), {.7f, .45f, .35f}, hexc(0xff8c1a)); pSph(lit, M4::T({EGG_POS[1].x + .38f, 2.3f, EGG_POS[1].z}), {.2f, .2f, .2f}, hexc(0xff8c1a), 6); }
    if (in(EGG_POS[2])) { pBox(lit, M4::T({EGG_POS[2].x, 1.0f, EGG_POS[2].z}), {.9f, .9f, 1.8f}, hexc(0x3a3a3a)); pSph(lit, M4::T({EGG_POS[2].x, 1.2f, EGG_POS[2].z + 1.1f}), {.35f, .35f, .4f}, hexc(0x3a3a3a), 6); for (int s = -1; s <= 1; s += 2) pBox(lit, M4::T({EGG_POS[2].x + s * .3f, .3f, EGG_POS[2].z + s * .4f}), {.15f, .6f, .15f}, hexc(0x2a2a2a)); }
    (void)ox; (void)oz;
}
