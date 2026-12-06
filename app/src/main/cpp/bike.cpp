// Pembangun model 3D motor (port dari bike-model.js): skuter Vario / motor drag, rangka & knalpot melengkung.
// Sumbu: +z = depan, +y = atas. Roda depan di z=fz, belakang di z=rz.
#include "bike.h"
#include "font.h"

namespace {
typedef std::vector<V2> Prof;   // titik (z,y)
const Prof COWL_V = {{.40f, .42f}, {.46f, 1.0f}, {.56f, 1.25f}, {.78f, 1.34f}, {.98f, 1.32f}, {1.03f, 1.12f}, {.9f, .92f}, {.74f, .8f}, {.66f, .6f}, {.64f, .42f}};
const Prof COWL_S = {{.40f, .42f}, {.46f, 1.0f}, {.56f, 1.24f}, {.8f, 1.32f}, {1.0f, 1.26f}, {1.14f, 1.04f}, {.98f, .84f}, {.76f, .78f}, {.66f, .6f}, {.64f, .42f}};
const Prof COWL_L = {{.40f, .42f}, {.46f, .98f}, {.58f, 1.2f}, {.78f, 1.27f}, {.96f, 1.22f}, {1.0f, 1.04f}, {.9f, .88f}, {.74f, .8f}, {.66f, .6f}, {.64f, .42f}};
Prof midBody(float rz, float top) { return {{.30f, .40f}, {.28f, .62f}, {.12f, top - .08f}, {-.1f, top}, {rz + .1f, top}, {rz - .2f, top - .04f}, {rz - .32f, top - .14f}, {rz - .12f, .8f}, {rz + .35f, .8f}, {rz + .45f, .5f}, {-.3f, .38f}}; }
Prof seatPts(float rz, float y0, float tail) { return {{.22f, y0}, {.18f, y0 + .1f}, {-.1f, y0 + .16f}, {rz + .15f, y0 + .15f + tail}, {rz - .1f, y0 + .08f + tail}, {rz - .08f, y0}}; }
}

namespace {
std::vector<std::string> textRows(const char* a, const char* b = nullptr) {
    std::vector<std::string> out;
    for (const char* t : {a, b}) {
        if (!t) continue; if (!out.empty()) out.push_back("");
        for (int r = 0; r < 7; r++) {
            std::string row; for (const char* c = t; *c; c++) { const char* const* g = fontGlyph(*c); row += (g ? std::string(g[r]) : std::string("     ")) + "."; }
            out.push_back(row);
        }
    }
    size_t w = 0; for (auto& r : out) w = std::max(w, r.size()); for (auto& r : out) r.resize(w, '.');
    return out;
}
// face: 0 = +x (sisi kanan), 1 = -x (sisi kiri), 2 = +z (depan), 3 = -z (belakang)
void decal(Mesh& m, const std::vector<std::string>& rows, V3 c, int face, float maxw, float maxh, V3 col) {
    if (rows.empty()) return; int W = (int)rows[0].size(), H = (int)rows.size();
    float px = std::min(std::min(maxw / W, maxh / H), .035f); V3 U, N;
    switch (face) { case 0: U = V3(0, 0, -1); N = V3(1, 0, 0); break; case 1: U = V3(0, 0, 1); N = V3(-1, 0, 0); break; case 2: U = V3(1, 0, 0); N = V3(0, 0, 1); break; default: U = V3(-1, 0, 0); N = V3(0, 0, -1); }
    bool sideX = face < 2;
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) if (rows[j][i] == '#') {
        V3 p = c + U * ((i - (W - 1) / 2.f) * px) + V3(0, ((H - 1) / 2.f - j) * px, 0) + N * .004f;
        pBox(m, M4::T(p), sideX ? V3(.008f, px * .95f, px * .95f) : V3(px * .95f, px * .95f, .008f), col);
    }
}
const char* const BM_STAR[9] = {"....#....", "...###...", "...###...", "#########", ".#######.", "..#####..", "..#####..", ".###.###.", ".##...##."};
const char* const BM_BOLT[9] = {"....####.", "...####..", "..####...", ".#######.", "...#####.", "....###..", "...###...", "..##.....", ".#......."};
const char* const BM_FLAME[9] = {"....#....", "...##....", "...###...", "..####.#.", ".#######.", "#########", "#########", ".#######.", "..#####.."};
}
std::vector<std::string> stickerRows(int d) {
    auto bm = [](const char* const* b) { std::vector<std::string> r; for (int i = 0; i < 9; i++) r.push_back(b[i]); return r; };
    switch (d) {
    case S_KURIR: return textRows("METRO", "KURIR");
    case S_MR: return textRows("MR", "MAMAT");
    case S_NO1: return textRows("NO.1");
    case S_API: return bm(BM_FLAME);
    case S_PETIR: return bm(BM_BOLT);
    case S_BINTANG: return bm(BM_STAR);
    case S_THAI: return textRows("THAILOOK");
    case S_VIET: return textRows("VIET", "STYLE");
    case S_TURBO: return textRows("TURBO");
    default: return textRows("DRAG", "KING");
    }
}

CarModel buildCar(uint32_t color, bool cop) {
    CarModel R; Mesh& m = R.body; V3 bc = hexc(color), dk = hexc(0x16181c), gl = hexc(0x2b3a52);
    pBox(m, M4::T({0, .6f, 0}), {1.8f, .6f, 4.2f}, bc); pBox(m, M4::T({0, 1.15f, -.2f}), {1.55f, .55f, 2.3f}, bc);
    pBox(m, M4::T({0, 1.17f, -.2f}), {1.58f, .38f, 2.1f}, gl);                                                    // kaca
    pBox(m, M4::T({0, .95f, 2.12f}), {1.7f, .2f, .06f}, dk);                                                       // bumper depan
    for (int s = -1; s <= 1; s += 2) { pBox(m, M4::T({s * .65f, .72f, 2.12f}), {.4f, .2f, .06f}, hexc(0xfff6d0)); pBox(m, M4::T({s * .7f, .72f, -2.12f}), {.4f, .18f, .06f}, hexc(0xff2020)); }
    for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) pCyl(m, M4::T({s * .95f, .36f, e * 1.35f}) * M4::RZ(PI / 2), .36f, .36f, .26f, 12, false, 0, 2 * PI, hexc(0x16171b));
    if (cop) { pBox(m, M4::T({0, .62f, 0}), {1.82f, .2f, 4.22f}, hexc(0x1f4fbf)); pBox(m, M4::T({0, 1.5f, -.2f}), {1.3f, .12f, .3f}, dk);
               pBox(R.lightR, M4::T({-.35f, 1.6f, -.2f}), {.5f, .16f, .26f}, hexc(0xff2020)); pBox(R.lightB, M4::T({.35f, 1.6f, -.2f}), {.5f, .16f, .26f}, hexc(0x2060ff)); }
    return R;
}

BikeModel buildBike(const BikeCfg& cfg, int base, bool sport, bool rider, uint32_t shirt, uint32_t helm) {
    (void)base;
    BikeModel R; Mesh& m = R.body; const M4 I;
    V3 bc = hexc(cfg.col[C_BODY]), fc = hexc(cfg.col[C_FRAME]), ec = hexc(cfg.col[C_EXH]), rc = hexc(cfg.col[C_RIM]), sc = hexc(cfg.col[C_SEAT]), kc = hexc(cfg.col[C_FORK]);
    auto dk = [](uint32_t c) { return hexc(c); };
    auto bx = [&](float x, float y, float z, float a, float b, float c, V3 col) { pBox(m, M4::T({x, y, z}), {a, b, c}, col); };
    auto bxr = [&](float x, float y, float z, float a, float b, float c, V3 col, float rx, float rz2 = 0) { pBox(m, M4::T({x, y, z}) * M4::RX(rx) * M4::RZ(rz2), {a, b, c}, col); };
    auto sp = [&](float x, float y, float z, float r, V3 col) { pSph(m, M4::T({x, y, z}), {r, r, r}, col, 6); };
    auto cx = [&](float x, float y, float z, float r, float l, V3 col) { pCyl(m, M4::T({x, y, z}) * M4::RZ(PI / 2), r, r, l, 12, false, 0, 2 * PI, col); };
    auto rod = [&](float x, float y1, float z1, float y2, float z2, float r, V3 col) { pRod(m, I, x, y1, z1, y2, z2, r, col); };
    auto ext = [&](const Prof& p, float w, V3 col) { pExtrude(m, I, p, w, col); };
    auto half = [&](float r, float w, float a0, float a1, float y, float z, V3 col) { pCyl(m, M4::T({0, y, z}) * M4::RZ(PI / 2), r, r, w, 18, true, a0, a1, col); };

    const int B = cfg.body; const bool ori = B == B_ORI, tel = B == B_TEL, thai = B == B_THAI, viet = B == B_VIET, drag = B == B_DRAG, carb = B == B_KARBON;
    const bool open = tel || viet || drag;
    float rz = -1.0f; if (cfg.frame == 2) rz -= .2f;
    rz += drag ? -.55f : thai ? -.15f : tel ? -.1f : 0;
    const float fz = drag ? 1.08f : 1.0f, rr = drag ? .4f : .36f, rw = drag ? .3f : thai ? .22f : (viet || carb) ? .2f : .17f;
    const float ez = rz * .55f - .05f, mx = .26f;
    R.wz[0] = rz; R.wz[1] = fz; R.wr[0] = rr; R.wr[1] = .36f;

    // ===== roda (mesh lokal; sumbu di titik asal) =====
    for (int w = 0; w < 2; w++) {
        Mesh& wm = R.wheel[w]; float rad = w ? .36f : rr, wid = w ? .15f : rw, tr = std::min(.1f, std::min(wid * .55f, rad * .3f)), Rr = rad - tr, rim = Rr - tr * .4f;
        pCyl(wm, M4::RZ(PI / 2), rad * .985f, rad * .985f, wid, 20, false, 0, 2 * PI, dk(0x16171b));                      // tapak ban
        for (int s = -1; s <= 1; s += 2) pTor(wm, M4::T({s * wid / 2, 0, 0}) * M4::RY(PI / 2), Rr, tr * .8f, dk(0x16171b), 6, 20);   // bahu ban membulat
        pCyl(wm, M4::RZ(PI / 2), rim, rim, wid * .78f, 20, true, 0, 2 * PI, rc);                                           // dinding pelek
        pCyl(wm, M4::RZ(PI / 2), .06f, .06f, wid * .98f, 10, false, 0, 2 * PI, dk(0xcfd3d8));                              // hub
        if (cfg.wheel == W_JARI) {
            for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 18; i++) {
                float a0 = i * 2 * PI / 18 + (s > 0 ? 0 : PI / 18), a1 = a0 + s * .5f;
                pRod(wm, I, s * wid * .2f, .055f * std::cos(a0), .055f * std::sin(a0), rim * std::cos(a1), rim * std::sin(a1), .006f, rc);
            }
        } else {
            int n = cfg.wheel == W_RACING ? 7 : 5; float th = cfg.wheel == W_RACING ? .05f : .08f;
            for (int i = 0; i < n; i++) { float a = i * 2 * PI / n + PI / 10; pBox(wm, M4::T({0, std::cos(a) * rim * .47f, std::sin(a) * rim * .47f}) * M4::RX(a), {wid * .5f, rim * .94f, th}, rc); }
        }
        pCyl(wm, M4::T({wid * .5f + .015f, 0, 0}) * M4::RZ(PI / 2), rim * .66f, rim * .66f, .012f, 20, false, 0, 2 * PI, dk(0xb9bec6));   // cakram rem
    }

    // ===== kaki depan, setang, lampu =====
    for (int s = -1; s <= 1; s += 2) { rod(s * .11f, 1.22f, .78f, .4f, fz, .034f, kc); rod(s * .11f, .66f, fz - .04f, .38f, fz, .045f, dk(0x2a2c31)); }
    bx(0, 1.47f, .8f, .74f, .05f, .05f, dk(0x1b1c20));
    for (int s = -1; s <= 1; s += 2) { rod(s * .34f, 1.47f, .78f, 1.62f, .72f, .012f, dk(0x777c84)); bx(s * .38f, 1.65f, .7f, .09f, .06f, .02f, dk(0x222428)); }
    bx(0, 1.4f, .8f, .1f, .1f, .2f, dk(0x222226));
    const int front = (viet || carb || sport) ? 1 : thai ? 2 : 0;
    ext(front == 1 ? COWL_S : front == 2 ? COWL_L : COWL_V, thai ? .34f : .40f, bc);
    bxr(0, front == 1 ? 1.12f : 1.2f, front == 1 ? 1.07f : 1.03f, .26f, .13f, .05f, dk(0xfff6d0), -.35f);
    for (int s = -1; s <= 1; s += 2) { bxr(s * .13f, 1.27f, 1.0f, .015f, .1f, .03f, dk(0xdff4ff), 0, s * .5f); bx(s * .19f, .98f, 1.0f, .06f, .035f, .04f, dk(0xff9a1a)); }
    half(.45f, .2f, PI / 2 - 1.5f, PI / 2 + .9f, .36f, fz, bc);                                                             // spakbor depan

    // ===== mesin, rangka, knalpot =====
    float hs = 1 + cfg.bore * .06f + (drag ? .12f : 0);
    bx(0, .5f, ez, .34f, .3f, .55f, dk(0x2a2d33));
    cx(-.23f, .52f, ez - .03f, .22f, .1f, dk(0xaeb3bb)); cx(-.285f, .52f, ez - .03f, .12f, .03f, dk(0x3b3f46));
    bx(0, .64f, ez + .42f, .26f * hs, .24f * hs, .28f * hs, dk(0x3a3e45));
    for (int i = 0; i < 4; i++) pCyl(m, M4::T({0, .64f, ez + .3f + i * .075f}) * M4::RX(PI / 2), .15f * hs, .15f * hs, .014f, 12, false, 0, 2 * PI, dk(0x4a4f57));
    bx(0, .66f + (hs - 1) * .3f, ez + .62f, .2f * hs, .2f * hs, .1f, dk(0x8a8f96));
    cx(.15f, .78f, ez + .66f, .07f, .12f, dk(cfg.bore >= 3 ? 0x2f6fe0 : 0xb33a3a));
    if (cfg.bore >= 2) { sp(.17f, .56f, ez + .66f, .035f, dk(0x9b30ff)); sp(-.17f, .6f, ez + .68f, .035f, dk(0x9b30ff)); sp(.1f, .46f, ez - .25f, .035f, dk(0x9b30ff)); }
    for (int s = -1; s <= 1; s += 2) { rod(s * .2f, .42f, rz + .1f, 1.0f, rz + .55f, .03f, kc); rod(s * .2f, .52f, rz + .15f, .92f, rz + .5f, .045f, open ? dk(0xff3b3b) : dk(0x9a9ca2)); }
    for (int s = -1; s <= 1; s += 2) bx(s * .15f, .45f, (rz + ez) / 2, .05f, .07f, std::fabs(rz - ez), fc);
    if (open) {
        for (int s = -1; s <= 1; s += 2) {
            pTube(m, I, {{s * .17f, .95f, .5f}, {s * .2f, .62f, .42f}, {s * .22f, .44f, .2f}, {s * .22f, .4f, -.2f}, {s * .22f, .42f, rz + .55f}, {s * .2f, .55f, rz + .3f}}, .024f, fc);
            pTube(m, I, {{s * .15f, 1.0f, .38f}, {s * .15f, 1.03f, -.1f}, {s * .15f, 1.06f, rz + .5f}, {s * .15f, 1.0f, rz + .12f}}, .022f, fc);
            rod(s * .19f, .46f, rz + .52f, 1.03f, rz + .46f, .022f, fc);
            if (cfg.neon) pTube(m, I, {{s * .22f, .45f, .45f}, {s * .245f, .38f, .2f}, {s * .245f, .35f, -.2f}, {s * .245f, .37f, rz + .55f}}, .016f, hexc(cfg.neon));
        }
        bx(0, .44f, -.15f, .4f, .028f, .028f, fc); bx(0, 1.02f, rz * .45f, .3f, .028f, .028f, fc);
    }
    const float z0 = ez - .05f;
    pTube(m, I, {{mx * .85f, .64f, ez + .5f}, {mx, .42f, ez + .45f}, {mx, .33f, ez + .1f}, {mx, .42f, ez - .02f}, {mx, .6f, z0}}, .034f, dk(0xc9ced4), 26);
    {
        static const float SP[6][3] = {{.55f, .06f, .085f}, {.5f, .12f, .07f}, {.58f, .14f, .075f}, {.62f, .55f, .08f}, {.78f, .42f, .075f}, {.95f, .72f, .11f}};
        const float L = SP[cfg.exh][0], up = SP[cfg.exh][1], r = SP[cfg.exh][2], y0 = .6f, y1 = y0 + L * std::sin(up), z1 = z0 - L * std::cos(up);
        if (cfg.exh == E_TI || cfg.exh == E_DRAG) {          // titanium bakar: gradasi biru-ungu-emas
            static const uint32_t TI[4] = {0x2b3a8f, 0x7a35c8, 0xc9902e, 0x2f78e0};
            for (int i = 0; i < 4; i++) rod(mx, lerpf(y0, y1, i / 4.f), lerpf(z0, z1, i / 4.f), lerpf(y0, y1, (i + 1) / 4.f), lerpf(z0, z1, (i + 1) / 4.f), r, dk(TI[i]));
        } else rod(mx, y0, z0, y1, z1, r, cfg.exh == E_ORI ? dk(0x2a2b2f) : ec);
        rod(mx, y1, z1, y1 + .06f * std::sin(up), z1 - .06f * std::cos(up), r * .8f, dk(0x232427));
        if (cfg.exh == E_FF || cfg.exh == E_DRAG) rod(mx, y1, z1, y1 + .16f * std::sin(up), z1 - .16f * std::cos(up), r * 1.35f, ec);
    }

    // ===== bodi =====
    auto tail = [&](float zEnd, float y) { bx(0, y, zEnd, .2f, .07f, .06f, dk(0xff2020)); };
    if (ori || thai || carb) {
        const float wdt = thai ? .30f : carb ? .38f : .34f, top = thai ? .96f : 1.0f;
        bx(0, .4f, .12f, .46f, .07f, .78f, dk(0x1d1e22));
        for (int s = -1; s <= 1; s += 2) bx(s * .25f, .46f, .12f, .04f, .16f, .78f, bc);
        ext(midBody(rz, top), wdt, bc);
        ext(seatPts(rz, top + (thai ? .02f : 0), carb ? .04f : 0), .32f, sc);
        half(rr + .07f, .2f, PI / 2 - .8f, PI / 2 + 1.4f, rr, rz, bc);
        tail(rz - .33f, top - .02f);
        if (ori) {
            bx(0, 1.17f, rz + .02f, .44f, .03f, .56f, fc);
            if (cfg.box) {                                   // box kurir hijau + dudukan HP: ciri khas Vario Kurir
                bx(0, 1.43f, rz - .02f, .48f, .46f, .5f, dk(0x1faa59)); bx(0, 1.68f, rz - .02f, .51f, .05f, .53f, dk(0x178a47));
                bx(0, 1.43f, rz - .02f, .495f, .07f, .515f, dk(0xf4f4f4)); bx(0, 1.43f, rz - .275f, .28f, .18f, .02f, dk(0x0e5f30));
            }
            bxr(0, 1.58f, .62f, .17f, .27f, .03f, dk(0x15161a), -.5f); bxr(0, 1.585f, .615f, .14f, .22f, .01f, dk(0x66ccff), -.5f);
        }
        if (thai) bxr(0, 1.52f, .78f, .3f, .16f, .03f, dk(0x7ab8d8), -.6f);
        if (carb || sport) {
            for (int s = -1; s <= 1; s += 2) { bx(s * .23f, .78f, .55f, .04f, .4f, .5f, bc); bx(s * .235f, .62f, .72f, .03f, .22f, .24f, dk(0x9ea3a8)); }
            bx(0, top + .16f, rz - .12f, .34f, .04f, .36f, bc);
        }
    } else if (viet) {
        ext({{.45f, .9f}, {.42f, 1.12f}, {.1f, 1.2f}, {-.15f, 1.12f}, {-.12f, .86f}, {.3f, .78f}}, .3f, bc);
        ext({{-.15f, 1.04f}, {-.2f, 1.12f}, {-.55f, 1.15f}, {-.7f, 1.23f}, {rz + .1f, 1.27f}, {rz - .05f, 1.17f}, {rz - .1f, 1.04f}}, .3f, sc);
        for (int s = -1; s <= 1; s += 2) bx(s * .22f, .86f, .66f, .04f, .4f, .46f, bc);
        ext({{.5f, .44f}, {.46f, .3f}, {-.5f, .3f}, {-.58f, .5f}, {-.2f, .42f}}, .3f, bc);
        half(rr + .07f, .2f, PI / 2 - .8f, PI / 2 + 1.4f, rr, rz, bc);
        bx(0, 1.33f, rz - .02f, .3f, .04f, .5f, bc); tail(rz - .12f, 1.12f);
    } else if (tel) {
        ext({{-.05f, 1.02f}, {-.08f, 1.1f}, {-.5f, 1.14f}, {rz + .3f, 1.14f}, {rz + .2f, 1.04f}}, .3f, sc);
        half(rr + .07f, .18f, PI / 2 - .8f, PI / 2 + 1.4f, rr, rz, bc); tail(rz + .02f, 1.06f);
    } else {                                                  // drag stretch
        ext({{.3f, 1.04f}, {.26f, 1.13f}, {-.4f, 1.16f}, {rz + .5f, 1.17f}, {rz + .05f, 1.26f}, {rz - .12f, 1.24f}, {rz - .14f, 1.1f}, {rz + .3f, 1.04f}}, .3f, sc);
        bx(0, 1.2f, rz - .15f, .24f, .05f, .04f, dk(0xff2020));
        half(rr + .05f, .26f, PI / 2 - .6f, PI / 2 + .5f, rr, rz, bc);
        bx(0, .22f, rz - .55f, .04f, .04f, .9f, dk(0xcfd3d8)); cx(0, .12f, rz - 1.0f, .12f, .06f, dk(0x16171b));
    }

    // ===== stiker dan tekstur (dekal piksel) =====
    {
        struct A { float x = 0, y = 0, z = 0, w = .4f, h = .3f; } sisi, depan, belak;
        const float top = thai ? .96f : 1.0f, wdt = thai ? .30f : carb ? .38f : .34f;
        if (ori || thai || carb) { sisi = {wdt / 2 + .035f, .8f, (rz + .1f) * .5f - .15f, std::min(.9f, std::fabs(rz) * .8f), .3f}; depan = {0, 1.1f, 1.045f, .32f, .3f};
            belak = ori && cfg.box ? A{0, 1.43f, rz - .295f, .28f, .18f} : A{0, top - .02f, rz - .36f, .3f, .24f}; }
        else if (viet) { sisi = {.22f, .86f, .66f, .45f, .34f}; depan = {0, 1.1f, 1.14f, .3f, .24f}; belak = {0, 1.14f, rz - .15f, .26f, .16f}; }
        else { sisi = {.235f, .95f, .7f, .5f, .3f}; depan = {0, 1.1f, 1.045f, .32f, .3f}; belak = tel ? A{0, 1.06f, rz, .2f, .1f} : A{0, 1.2f, rz - .17f, .24f, .1f}; }
        V3 tc = hexc(cfg.texCol);
        if (cfg.tex == 1) for (int s = -1; s <= 1; s += 2) for (float dy : {-.05f, .05f}) pBox(m, M4::T({s * (sisi.x + .004f), sisi.y + dy, sisi.z}), {.008f, .035f, sisi.w}, tc);        // garis balap
        if (cfg.tex == 2) for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 10; k++) pBox(m, M4::T({s * (sisi.x + .004f), sisi.y + (k % 2 ? .04f : 0.f) - .02f, sisi.z - sisi.w / 2 + k * sisi.w / 10 + sisi.w / 20}), {.008f, .04f, sisi.w / 10 * .95f}, tc);   // kotak catur
        if (cfg.tex == 3) { auto fl = stickerRows(S_API); decal(m, fl, {sisi.x, sisi.y, sisi.z}, 0, sisi.w, sisi.h, tc); decal(m, fl, {-sisi.x, sisi.y, sisi.z}, 1, sisi.w, sisi.h, tc); }
        int cnt[3] = {0, 0, 0}, seen[3] = {0, 0, 0}; for (int i = 0; i < cfg.nstk; i++) cnt[cfg.stk[i].slot % 3]++;
        for (int i = 0; i < cfg.nstk; i++) {
            const Stk& st = cfg.stk[i]; int sl = st.slot % 3, n = cnt[sl], j = seen[sl]++; auto rows = stickerRows(st.d); V3 col = hexc(st.c);
            const A& a = sl == 0 ? sisi : sl == 1 ? depan : belak; float k = n > 1 ? .62f : 1.f, off = (j - (n - 1) / 2.f) * (sl == 0 ? a.w : a.h) * .62f;
            float mw = a.w * k, mh = a.h * k;
            if (sl == 0) { decal(m, rows, {a.x, a.y, a.z + off}, 0, mw, mh, col); decal(m, rows, {-a.x, a.y, a.z + off}, 1, mw, mh, col); }
            else if (sl == 1) decal(m, rows, {0, a.y + off * .5f, a.z}, 2, mw, mh, col); else decal(m, rows, {0, a.y + off * .5f, a.z}, 3, mw, mh, col);
        }
    }
    // ===== underglow =====
    if (cfg.neon) {
        V3 nc = hexc(cfg.neon); float zc = (fz + rz) / 2, len = std::fabs(fz - rz) + .6f;
        for (int i = -1; i <= 1; i++) pDisc(R.glow, M4::T({0, .05f, zc + i * len * .3f}) * M4::RX(-PI / 2), .85f, nc, .55f, 0, 20);
        if (!open) for (int s = -1; s <= 1; s += 2) pBox(m, M4::T({s * .27f, .36f, .12f}), {.02f, .02f, .8f}, nc);
    }
    // ===== pembalap (bot) =====
    if (rider) {
        V3 sh = hexc(shirt), hl = hexc(helm);
        bx(0, 1.68f, -.34f, .5f, .72f, .3f, sh); sp(0, 2.26f, -.14f, .16f, hl); bx(0, 2.26f, .0f, .24f, .1f, .06f, dk(0x1a1a22));
        for (int s = -1; s <= 1; s += 2) { bx(s * .3f, 1.55f, .26f, .12f, .12f, .9f, sh); bx(s * .2f, 1.05f, -.12f, .18f, .78f, .32f, dk(0x222233)); }
    }
    return R;
}
