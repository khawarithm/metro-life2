// UI sentuh: HUD, joystick, tombol, panel HP / rumah / warung / bengkel / hasil balapan
#include <cstdarg>
#include <cstdio>
#include "game.h"

static std::string fmt(const char* f, ...) { char b[160]; va_list a; va_start(a, f); std::vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
static const uint32_t PAL[12] = {0xff7a1a, 0x9b30ff, 0x39ff14, 0x3d7bff, 0xff2a2a, 0xf4f4f6, 0x111418, 0xe0a800, 0x1faa59, 0xff3df0, 0xc9ced4, 0xd62828};

bool Game::btn(int id, float x, float y, float w, float h, const std::string& label, bool on, float r, float g, float b) {
    btnsNext.push_back({id, x, y, w, h}); bool down = false;
    for (auto& p : ptr) if (p.on && p.role == 1 && p.btn == id) down = true;
    float k = down ? 1.6f : 1;
    gfx.rect(x, y, w, h, on ? .95f : std::min(1.f, r * k), on ? .72f : std::min(1.f, g * k), on ? .1f : std::min(1.f, b * k), .82f);
    gfx.rect(x, y, w, 1.5f, 1, .75f, .2f, .8f); gfx.rect(x, y + h - 1.5f, w, 1.5f, 1, .75f, .2f, .8f); gfx.rect(x, y, 1.5f, h, 1, .75f, .2f, .8f); gfx.rect(x + w - 1.5f, y, 1.5f, h, 1, .75f, .2f, .8f);
    float ts = std::min(2.f * u, (w - 6 * u) / std::max(1.f, 6.f * label.size())); ts = std::max(ts, 1.2f * u);
    gfx.text(x + (w - gfx.textW(label, ts)) / 2, y + (h - 8 * ts) / 2, ts, label, on ? .1f : 1, on ? .1f : 1, on ? .1f : 1);
    if (clicked == id) { clicked = -1; return true; }
    return false;
}
void Game::bar(float x, float y, float w, float h, float f, float r, float g, float b) {
    gfx.rect(x, y, w, h, 0, 0, 0, .55f); gfx.rect(x + 1, y + 1, (w - 2) * clampf(f, 0, 1), h - 2, r, g, b, .95f);
}

void Game::ctxAction(std::string& label, int& kind) {
    label.clear(); kind = 0; V3 p = riding ? own.pos : pos;
    if (inArena) {
        if (std::hypot(p.x - (arena::X0 + 4), p.z - (arena::AZ + 17)) < 6) { label = "KELUAR ARENA"; kind = 20; }
        else if ((rs == R_IDLE || rs == R_DONE) && std::hypot(p.x - (arena::AX - 26), p.z - (arena::AZ + 9)) < 8) { label = rs == R_DONE ? "BALAPAN LAGI" : "DAFTAR BALAPAN"; kind = 21; }
        return;
    }
    ctxNpc = -1; float bd = 3.6f;
    for (size_t i = 0; i < npcs.size(); i++) { const Npc& n = npcs[i]; if (n.kind == 2 || !n.alive || n.ko > 0) continue; float d = (n.pos - p).len(); if (d < bd) { bd = d; ctxNpc = (int)i; } }
    if (ctxNpc >= 0) { label = npcs[ctxNpc].quest ? "BICARA (QUEST)" : "BICARA"; kind = 7; return; }
    Poi q; if (!world.poiNear(p, 9, q)) return;
    switch (q.type) {
    case P_WARUNG: label = "MAKAN / MINUM"; kind = 1; break;
    case P_SPBU: label = "ISI BENSIN $30"; kind = 2; break;
    case P_HOME: label = "RUMAH / TIDUR"; kind = 3; break;
    case P_BENGKEL: label = "BENGKEL MAMAT"; kind = 4; break;
    case P_GATE: label = "MASUK ARENA DRAG"; kind = 5; break;
    case P_ARMS: label = "PENJUAL GELAP"; kind = 6; break;
    default: break;
    }
}

bool Game::buyPart(uint32_t& owned, int idx, int price, const char* name) {
    if (price == 0 || (owned >> idx & 1)) { say(std::string(name) + " DIPASANG"); return true; }
    if (money < price) { say(fmt("Uang kurang untuk %s ($%d)", name, price)); return false; }
    money -= price; owned |= 1u << idx; say(fmt("%s TERPASANG (-$%d)", name, price)); return true;
}
void Game::shopRow(int id, float x, float y, float w, const std::string& a, const std::string& tag, bool on) {
    float h = 28 * u; if (y < 0 || y + h > H) return;
    gfx.rect(x, y, w, h, on ? 1 : .1f, on ? .72f : .16f, on ? .1f : .22f, on ? .35f : .8f);
    gfx.text(x + 6 * u, y + 5 * u, 1.9f * u, a, 1, 1, 1);
    std::string t = tag; gfx.text(x + w - gfx.textW(t, 1.7f * u) - 6 * u, y + 7 * u, 1.7f * u, t, tag[0] == '$' ? 1.f : .5f, tag[0] == '$' ? .8f : 1.f, tag[0] == '$' ? .2f : .6f);
    btnsNext.push_back({id, x, y, w, h});
}

// ---------------------------------------------------------------- panel-panel kecil
static void box(Gfx& g, float x, float y, float w, float h) { g.rect(x, y, w, h, .05f, .09f, .14f, .93f); g.rect(x, y, w, 2, 1, .2f, .2f, 1); g.rect(x, y + h - 2, w, 2, 1, .2f, .2f, 1); }
void Game::panelPhone() {
    float w = 220 * u, h = 226 * u, x = (W - w) / 2, y = (H - h) / 2; box(gfx, x, y, w, h);
    gfx.text(x + 10 * u, y + 8 * u, 2.2f * u, "HP KURIR", 1, .8f, .2f);
    gfx.text(x + 10 * u, y + 24 * u, 1.6f * u, fmt("APLIKASI LV %d  (+%d%% BAYARAN)", appLevel + 1, appLevel * 25), .8f, .9f, 1);
    float by = y + 40 * u, bw = w - 20 * u, bh = 22 * u;
    if (btn(101, x + 10 * u, by, bw, bh, "ORDER MAKANAN")) { if (!job.on) { newJob(0); panel = PN_NONE; } else say("Selesaikan order saat ini dulu"); }
    if (btn(102, x + 10 * u, by + 26 * u, bw, bh, "ORDER PENUMPANG")) { if (!job.on) { newJob(1); panel = PN_NONE; } else say("Selesaikan order saat ini dulu"); }
    if (btn(103, x + 10 * u, by + 52 * u, bw, bh, "BATALKAN ORDER")) { job.on = false; combo = 0; panel = PN_NONE; }
    int cost = (appLevel + 1) * 250; std::string up = appLevel >= 4 ? "APLIKASI MAKSIMAL" : fmt("UPGRADE APLIKASI $%d", cost);
    if (btn(104, x + 10 * u, by + 78 * u, bw, bh, up)) { if (appLevel < 4 && money >= cost) { money -= cost; appLevel++; say("Aplikasi di-upgrade"); } else say("Uang kurang"); }
    if (btn(106, x + 10 * u, by + 104 * u, bw, bh, "DEALER MOTOR")) panel = PN_DEALER;
    if (btn(107, x + 10 * u, by + 130 * u, bw, bh, "PETA DAN GPS")) { panel = PN_MAP; }
    if (btn(108, x + 10 * u, by + 156 * u, bw, bh, soundOn ? "SUARA: NYALA" : "SUARA: MATI")) soundOn = !soundOn;
    if (btn(105, x + 10 * u, by + 182 * u, bw, 18 * u, "TUTUP")) panel = PN_NONE;
}
void Game::panelHome() {
    float w = 220 * u, h = 118 * u, x = (W - w) / 2, y = (H - h) / 2; box(gfx, x, y, w, h);
    gfx.text(x + 10 * u, y + 8 * u, 2.2f * u, "RUMAH", 1, .8f, .2f); float by = y + 28 * u, bw = w - 20 * u, bh = 22 * u;
    if (btn(111, x + 10 * u, by, bw, bh, "TIDUR SIANG 3 JAM")) { sleepv = std::min(100.f, sleepv + 45); gh = std::fmod(gh + 3, 24.f); food = std::max(15.f, food - 8); drink = std::max(15.f, drink - 8); panel = PN_NONE; say("Segar kembali"); }
    if (btn(112, x + 10 * u, by + 26 * u, bw, bh, "TIDUR 8 JAM")) { sleepv = 100; gh = std::fmod(gh + 8, 24.f); food = std::max(15.f, food - 25); drink = std::max(15.f, drink - 25); panel = PN_NONE; say("Tidur nyenyak. Ngantuk hilang"); }
    if (btn(113, x + 10 * u, by + 52 * u, bw, bh, "TUTUP")) panel = PN_NONE;
}
void Game::panelFood() {
    float w = 230 * u, h = 118 * u, x = (W - w) / 2, y = (H - h) / 2; box(gfx, x, y, w, h);
    gfx.text(x + 10 * u, y + 8 * u, 2.2f * u, "WARUNG", 1, .8f, .2f); float by = y + 28 * u, bw = w - 20 * u, bh = 22 * u;
    if (btn(121, x + 10 * u, by, bw, bh, "MAKAN $15  (+35 LAPAR)")) { if (money >= 15) { money -= 15; food = std::min(100.f, food + 35); say("Kenyang"); } else say("Uang kurang"); }
    if (btn(122, x + 10 * u, by + 26 * u, bw, bh, "MINUM $8  (+45 HAUS)")) { if (money >= 8) { money -= 8; drink = std::min(100.f, drink + 45); say("Segar"); } else say("Uang kurang"); }
    if (btn(123, x + 10 * u, by + 52 * u, bw, bh, "TUTUP")) panel = PN_NONE;
}
void Game::panelResult() {
    float w = 300 * u, h = 190 * u, x = (W - w) / 2, y = (H - h) / 2; box(gfx, x, y, w, h);
    gfx.text(x + 10 * u, y + 8 * u, 3 * u, lastRank == 5 ? "TIDAK FINIS" : lastRank == 1 ? "JUARA 1!" : fmt("JUARA %d", lastRank), 1, .75f, .1f);
    float ty = y + 36 * u; gfx.text(x + 10 * u, ty, 1.5f * u, "  PEMBALAP            RT     ET    KM/J", .6f, .7f, .8f);
    int i = 0; for (auto& r : racers) {
        ty += 14 * u; bool ok = r.fin >= 0 && r.fin < 90; float cr = r.me ? 1.f : .9f, cg = r.me ? .8f : .9f, cb = r.me ? .2f : .9f;
        std::string line = fmt("%d %-17s %5.2f %6.2f %5d", ++i, r.nm.c_str(), ok ? r.rt : 0.f, ok ? r.fin - r.rt : 0.f, ok ? (int)r.spd : 0); if (!ok) line = fmt("%d %-17s    -    DNF     -", i, r.nm.c_str());
        gfx.text(x + 10 * u, ty, 1.7f * u, line, cr, cg, cb);
    }
    gfx.text(x + 10 * u, y + 108 * u, 2.4f * u, lastPrize ? fmt("HADIAH $%d", lastPrize) : "TIDAK ADA HADIAH", .5f, 1, .6f);
    gfx.text(x + 10 * u, y + 128 * u, 1.5f * u, fmt("REKOR %.2f DTK  MENANG %d DARI %d", rcs.best, rcs.w, rcs.n), .7f, .8f, .9f);
    if (btn(80, x + 10 * u, y + h - 32 * u, 138 * u, 24 * u, "BALAPAN LAGI")) { panel = PN_NONE; registerRace(); }
    if (btn(81, x + 152 * u, y + h - 32 * u, 138 * u, 24 * u, "SELESAI")) { panel = PN_NONE; cleanupRace(); autoBrake = false; hold = false; rs = R_IDLE; }
}

// ---------------------------------------------------------------- bengkel
void Game::panelShop() {
    float px = W * .40f, py = 8 * u, pw = W * .59f - 8 * u, ph = H - 16 * u; box(gfx, px, py, pw, ph); BikeCfg& c = own.cfg; bool changed = false;
    gfx.text(px + 8 * u, py + 6 * u, 2.2f * u, "BENGKEL MAMAT RACING", 1, .75f, .15f);
    gfx.text(px + 8 * u, py + 22 * u, 1.6f * u, fmt("%s  %dCC  UANG $%d", BASE[own.base].nm, own.st.cc, (int)money), .8f, .9f, 1);
    Stats s = own.st; float et = estET(c, own.base), bx0 = px + 8 * u, bw = pw * .5f, by = py + 36 * u;
    const char* nm[3] = {"KECEPATAN", "AKSELERASI", "TARIKAN GAS"}; float val[3] = {s.mv, s.ma, s.mt};
    for (int i = 0; i < 3; i++) { gfx.text(bx0, by + i * 10 * u, 1.4f * u, nm[i], .8f, .8f, .8f); bar(bx0 + 70 * u, by + i * 10 * u + u, bw - 70 * u, 6 * u, (val[i] - 1) / .6f, 1, .6f, .15f); gfx.text(bx0 + bw + 4 * u, by + i * 10 * u, 1.4f * u, fmt("%d", (int)(val[i] * 100)), 1, 1, 1); }
    gfx.text(px + pw - 130 * u, by, 1.6f * u, fmt("201M = %.2f DTK", et), 1, .85f, .3f);
    static const char* tabs[8] = {"BODY", "RANGKA", "PELEK", "KNALPOT", "MESIN", "CAT", "STIKER", "LAMPU"}; float tw = (pw - 8 * u) / 8, ty = py + 70 * u;
    for (int i = 0; i < 8; i++) if (btn(60 + i, px + 4 * u + i * tw, ty, tw - 2 * u, 18 * u, tabs[i], tab == i)) { tab = i; scroll = 0; }
    float top = ty + 22 * u, bottom = py + ph - 30 * u, rowH = 30 * u, y0 = top - scroll, x0 = px + 6 * u, w0 = pw - 12 * u; float contentH = 0;
    auto sel = [&](int id, int idx, const Part& p, uint32_t& own_, int& cur, bool& ch, float y) {
        bool owned = p.p == 0 || (own_ >> idx & 1); bool on = cur == idx;
        std::string tag = on ? "TERPASANG" : owned ? "PASANG" : fmt("$%d", p.p);
        if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(id, x0, y, w0, p.n, tag, on);
        if (clicked == id) { clicked = -1; if (buyPart(own_, idx, p.p, p.n)) { cur = idx; ch = true; } }
        (void)owned;
    };
    float y = y0;
    switch (tab) {
    case 0: for (int i = 0; i < 6; i++, y += rowH) sel(1000 + i, i, BODY[i], c.oBody, c.body, changed, y);
        if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(1100, x0, y, w0, c.box ? "BOX KURIR TERPASANG" : "BOX KURIR DICOPOT", c.box ? "COPOT" : "PASANG", c.box);
        if (clicked == 1100) { clicked = -1; c.box = !c.box; changed = true; } y += rowH; break;
    case 1: for (int i = 0; i < 3; i++, y += rowH) sel(1200 + i, i, FRAME[i], c.oFrame, c.frame, changed, y); break;
    case 2: for (int i = 0; i < 3; i++, y += rowH) sel(1300 + i, i, WHEEL[i], c.oWheel, c.wheel, changed, y);
        gfx.text(x0, std::min(y + 4 * u, bottom), 1.5f * u, "WARNA PELEK DI TAB CAT", .7f, .8f, .9f); y += rowH; break;
    case 3: for (int i = 0; i < 6; i++, y += rowH) sel(1400 + i, i, EXH[i], c.oExh, c.exh, changed, y); break;
    case 4: for (int i = 0; i < 6; i++, y += rowH) { Part p = BORE[i]; std::string nm2 = fmt("%s %dCC", p.n, BASE[own.base].cc + BORE_CC[i]); p.n = nm2.c_str(); sel(1500 + i, i, p, c.oBore, c.bore, changed, y); }
        for (int i = 0; i < 4; i++, y += rowH) sel(1600 + i, i, TUNE[i], c.oTune, c.tune, changed, y); break;
    case 5: {
        static const char* sl[6] = {"BODY", "RANGKA", "KNALPOT", "PELEK", "JOK", "KAKI-KAKI"};
        for (int k = 0; k < 6; k++, y += 36 * u) {
            if (y < top - 2 || y + 34 * u > bottom + 2) continue; gfx.text(x0, y + 2 * u, 1.6f * u, sl[k], 1, 1, 1);
            for (int j = 0; j < 12; j++) {
                float sx = x0 + 70 * u + j * 24 * u; V3 col = hexc(PAL[j]); bool on = c.col[k] == PAL[j]; gfx.rect(sx - 2, y - 2, 22 * u, 22 * u, on ? 1.f : .2f, on ? 1.f : .2f, on ? 1.f : .25f, 1); gfx.rect(sx, y, 22 * u - 4, 22 * u - 4, col.x, col.y, col.z, 1);
                btnsNext.push_back({2000 + k * 20 + j, sx, y, 22 * u, 22 * u});
                if (clicked == 2000 + k * 20 + j) { clicked = -1; c.col[k] = PAL[j]; changed = true; }
            }
        }
        gfx.text(x0, y + 2 * u, 1.6f * u, "TEKSTUR BODI", .9f, .9f, .5f); y += 14 * u;
        for (int i = 0; i < 4; i++, y += rowH) {
            bool owned = TEX_PRICE[i] == 0 || (c.oTex >> i & 1), on = c.tex == i; std::string tag = on ? "TERPASANG" : owned ? "PASANG" : fmt("$%d", TEX_PRICE[i]);
            if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(1800 + i, x0, y, w0, TEX_NAME[i], tag, on);
            if (clicked == 1800 + i) { clicked = -1; if (buyPart(c.oTex, i, TEX_PRICE[i], TEX_NAME[i])) { c.tex = i; changed = true; } }
        }
        if (c.tex > 0 && y >= top - 2 && y + 24 * u <= bottom + 2) for (int j = 0; j < 12; j++) {
            float sx = x0 + j * 24 * u; V3 col = hexc(PAL[j]); gfx.rect(sx, y, 22 * u, 22 * u, col.x, col.y, col.z, 1); btnsNext.push_back({2600 + j, sx, y, 22 * u, 22 * u});
            if (clicked == 2600 + j) { clicked = -1; c.texCol = PAL[j]; changed = true; }
        }
        y += 30 * u; break; }
    case 6: {
        static const char* SL[3] = {"SISI", "DEPAN", "BELAKANG"}; float bw3 = (w0 - 8 * u) / 3;
        if (y >= top - 2 && y + 24 * u <= bottom + 2) for (int k = 0; k < 3; k++) if (btn(1900 + k, x0 + k * (bw3 + 4 * u), y, bw3, 22 * u, SL[k], stkSlot == k)) stkSlot = k;
        y += 28 * u;
        if (y >= top - 2 && y + 24 * u <= bottom + 2) for (int j = 0; j < 12; j++) {
            float sx = x0 + j * 24 * u; V3 col = hexc(PAL[j]); gfx.rect(sx - 1, y - 1, 24 * u - 2, 24 * u - 2, stkCol == PAL[j] ? 1.f : .2f, stkCol == PAL[j] ? 1.f : .2f, stkCol == PAL[j] ? 1.f : .25f, 1); gfx.rect(sx, y, 22 * u - 2, 22 * u - 2, col.x, col.y, col.z, 1);
            btnsNext.push_back({2700 + j, sx, y, 22 * u, 22 * u}); if (clicked == 2700 + j) { clicked = -1; stkCol = PAL[j]; }
        }
        y += 30 * u;
        gfx.text(x0, std::min(y, bottom), 1.5f * u, fmt("TEMPEL STIKER $%d  (%d/%d)", STK_PRICE, c.nstk, STK_MAX), .9f, .9f, .5f); y += 14 * u;
        for (int d = 0; d < S_N; d++, y += rowH) {
            if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(1950 + d, x0, y, w0, STK_NAME[d], fmt("$%d", STK_PRICE), false);
            if (clicked == 1950 + d) { clicked = -1; if (c.nstk >= STK_MAX) say("Stiker penuh. Lepas dulu"); else if (money < STK_PRICE) say("Uang kurang"); else { money -= STK_PRICE; c.stk[c.nstk].d = d; c.stk[c.nstk].slot = stkSlot; c.stk[c.nstk].c = stkCol; c.nstk++; changed = true; say("Stiker ditempel"); } }
        }
        for (int i = 0; i < c.nstk; i++, y += rowH) {
            if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(2800 + i, x0, y, w0, fmt("%s - %s", STK_NAME[c.stk[i].d], STK_SLOT[c.stk[i].slot % 3]), "LEPAS", true);
            if (clicked == 2800 + i) { clicked = -1; for (int k = i; k + 1 < c.nstk; k++) c.stk[k] = c.stk[k + 1]; c.nstk--; changed = true; break; }
        }
        break; }
    case 7: {
        bool have = c.oNeon; std::string tag = c.neon ? "MATIKAN" : have ? "NYALAKAN" : fmt("$%d", NEON_PRICE);
        if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(1700, x0, y, w0, c.neon ? "UNDERGLOW MENYALA" : "UNDERGLOW MATI", tag, c.neon != 0);
        if (clicked == 1700) { clicked = -1; if (c.neon) { c.neon = 0; changed = true; } else if (have || money >= NEON_PRICE) { if (!have) { money -= NEON_PRICE; c.oNeon = true; } c.neon = 0x3d7bff; changed = true; } else say("Uang kurang"); }
        y += rowH + 4 * u;
        if (c.neon) for (int j = 0; j < 12; j++) {
            float sx = x0 + j * 24 * u; V3 col = hexc(PAL[j]); gfx.rect(sx, y, 22 * u, 22 * u, col.x, col.y, col.z, 1); btnsNext.push_back({2400 + j, sx, y, 22 * u, 22 * u});
            if (clicked == 2400 + j) { clicked = -1; c.neon = PAL[j]; changed = true; }
        }
        y += 30 * u; break; }
    }
    contentH = y - y0; scrollMax = std::max(0.f, contentH - (bottom - top));
    if (btn(90, px + pw - 110 * u, py + ph - 26 * u, 104 * u, 22 * u, "SELESAI")) { panel = PN_NONE; saveGame(); }
    gfx.text(px + 8 * u, py + ph - 22 * u, 1.5f * u, "GESER UNTUK MENGGULIR", .6f, .7f, .8f);
    if (changed) rebuild(own, false);
}

// ---------------------------------------------------------------- HUD + kendali
void Game::drawUI(float dt) {
    (void)dt; btnsNext.clear(); gfx.begin2D();
    // joystick
    for (auto& p : ptr) if (p.on && p.role == 2) {
        float r = 80 * u; gfx.rect(p.sx - r, p.sy - 2, 2 * r, 4, 1, 1, 1, .15f); gfx.rect(p.sx - 2, p.sy - r, 4, 2 * r, 1, 1, 1, .15f);
        gfx.rect(p.sx - 26 * u / 2 + clampf(p.x - p.sx, -r, r), p.sy - 13 * u + clampf(p.y - p.sy, -r, r), 26 * u, 26 * u, 1, 1, 1, .45f);
    }
    // HUD atas
    gfx.rect(0, 0, 150 * u, 54 * u, 0, 0, 0, .45f);
    gfx.text(6 * u, 4 * u, 2.4f * u, fmt("$%d", (int)money), 1, .85f, .2f);
    gfx.text(80 * u, 5 * u, 2.2f * u, fmt("%02d:%02d", (int)gh, (int)((gh - (int)gh) * 60)), 1, 1, 1);
    const char* bn[4] = {"LAPAR", "HAUS", "NGANTUK", "BENSIN"}; float bv[4] = {food, drink, sleepv, D().type == 0 ? own.fuel : 100.f}; if (riding && D().type == 0) bv[3] = D().fuel;
    for (int i = 0; i < 4; i++) { float y = 20 * u + i * 8 * u; gfx.text(6 * u, y, 1.2f * u, bn[i], .85f, .85f, .85f); bar(52 * u, y, 90 * u, 6 * u, bv[i] / 100, bv[i] < 20 ? 1.f : .3f, bv[i] < 20 ? .25f : .85f, bv[i] < 20 ? .2f : .4f); }
    std::string sp = riding ? fmt("%d KM/J", (int)(std::fabs(D().v) * 3.6f)) : "JALAN KAKI";
    gfx.text(W - gfx.textW(sp, 2.4f * u) - 8 * u, 4 * u, 2.4f * u, sp, 1, 1, 1);
    std::string zn = inArena ? "ARENA DRAG METRO" : zoneName(zoneOf((int)std::floor(pos.x / CS), (int)std::floor(pos.z / CS)));
    gfx.text(W - gfx.textW(zn, 1.6f * u) - 8 * u, 22 * u, 1.6f * u, zn, .8f, .9f, 1);
    if (riding && panel != PN_SHOP) gfx.text(W - 100 * u, 34 * u, 1.5f * u, fmt("GIGI %d", D().g), .7f, .8f, .9f);
    // buronan, senjata, GPS, penanda NPC
    if (wanted > 0) { std::string st = fmt("BURONAN %s", std::string(std::min(5, 1 + (int)(heat / 2)), '*').c_str()); float a = .6f + .4f * std::sin(tAnim * 8); gfx.text(W - gfx.textW(st, 2.2f * u) - 8 * u, 40 * u, 2.2f * u, st, 1, .2f, .2f, a); gfx.text(W - gfx.textW("POLISI MENGEJAR", 1.5f * u) - 8 * u, 52 * u, 1.5f * u, "POLISI MENGEJAR", 1, .5f, .5f); }
    if (hasGps) {
        V3 me3 = riding ? D().pos : pos; float d = (gps - me3).len(), ang = std::atan2(gps.x - me3.x, gps.z - me3.z), rel = std::atan2(std::sin(ang - camYaw), std::cos(ang - camYaw));
        std::string g = fmt("GPS %dM %s", (int)d, std::fabs(rel) < .45f ? "^" : rel > 0 ? "<<" : ">>"); gfx.text(8 * u, 58 * u, 1.8f * u, g, .3f, .9f, 1);
    }
    if (!riding && !inArena && flashT > 0) gfx.rect(0, 0, (float)W, (float)H, 1, 1, .8f, .25f);
    for (auto& n : npcs) if ((n.quest || n.kind == 2) && n.alive) { float sx, sy; if ((n.pos - (riding ? D().pos : pos)).len() < 60 && project(n.pos + V3(0, 2.6f, 0), sx, sy)) { std::string t = n.kind == 2 ? "BEGAL" : (job.on ? "." : "!"); float ts = n.kind == 2 ? 1.6f * u : 3 * u; gfx.text(sx - gfx.textW(t, ts) / 2, sy, ts, t, n.kind == 2 ? 1.f : 1.f, n.kind == 2 ? .3f : .85f, n.kind == 2 ? .3f : .1f); } }
    // order aktif: info + penunjuk arah
    if (job.on) {
        V3 t = job.stage == 0 ? job.pick : job.drop; V3 me2 = riding ? own.pos : pos; float d = (t - me2).len();
        gfx.rect(W / 2 - 120 * u, 2 * u, 240 * u, 28 * u, 0, 0, 0, .5f);
        gfx.text(W / 2 - 114 * u, 5 * u, 1.8f * u, fmt("%s: %s", job.title.c_str(), job.stage ? "TUJUAN" : "AMBIL"), 1, .85f, .2f);
        gfx.text(W / 2 - 114 * u, 17 * u, 1.8f * u, job.kind >= 2 ? fmt("%dM   HADIAH $%d", (int)d, (int)job.pay) : fmt("%dM   %ds   $%d", (int)d, (int)std::max(0.f, job.t), (int)job.pay), job.t < 10 && job.kind < 2 ? 1.f : .9f, job.t < 10 && job.kind < 2 ? .3f : .9f, job.t < 10 && job.kind < 2 ? .3f : .9f);
        float ang = std::atan2(t.x - me2.x, t.z - me2.z), rel = std::atan2(std::sin(ang - camYaw), std::cos(ang - camYaw));   // + = tujuan di kiri layar
        const char* arrow = std::fabs(rel) < .45f ? "^ ^ ^" : rel > 0 ? "<< <<" : ">> >>";
        gfx.text(W / 2 - gfx.textW(arrow, 3 * u) / 2, 32 * u, 3 * u, arrow, 1, .85f, .2f);
    }
    // pesan singkat
    if (toastT > 0) {
        float a = std::min(1.f, toastT), ts = 1.9f * u, w = gfx.textW(toast, ts) + 14 * u; float x = (W - w) / 2, y = H * .72f;
        gfx.rect(x, y, w, 14 * u, 0, 0, 0, .55f * a); gfx.text(x + 7 * u, y + 3 * u, ts, toast, 1, 1, 1, a);
    }
    // HUD balapan
    if ((rs == R_COUNT || rs == R_RUN || rs == R_COOL) && rcMsgT > 0 && !rcMsg.empty()) {
        float ts = 7 * u; gfx.text((W - gfx.textW(rcMsg, ts)) / 2, H * .22f, ts, rcMsg, 1, .75f, .1f);
        if (rs == R_COUNT) { std::string sub = rcSub; gfx.text((W - gfx.textW(sub, 1.8f * u)) / 2, H * .22f + 62 * u, 1.8f * u, sub, 1, 1, 1); }
    }
    if (rs == R_RUN && me) {
        int pos2 = 1; for (auto& r : racers) if (&r != me) { float xr = r.fin >= 0 ? 1e9f : r.b->pos.x; if (xr > own.pos.x) pos2++; }
        std::string s2 = fmt("P%d/4   %.2f DTK", pos2, rt); gfx.text((W - gfx.textW(s2, 2.6f * u)) / 2, H * .22f, 2.6f * u, s2, 1, 1, 1);
    }
    if (rs == R_COOL && me && me->fin >= 0 && !me->dnf) { std::string s2 = fmt("ET %.2f DTK   %d KM/J", me->fin - me->rt, (int)me->spd); gfx.text((W - gfx.textW(s2, 2.2f * u)) / 2, H * .22f + 62 * u, 2.2f * u, s2, 1, 1, 1); }
    // label tempat di dunia (diproyeksikan ke layar)
    if (panel == PN_NONE) {
        std::vector<Label> ls; world.labelsNear(riding ? own.pos : pos, 70, ls);
        for (auto& l : ls) { float sx, sy; if (project(l.p, sx, sy)) { float ts = 1.5f * u, w = gfx.textW(l.t, ts); gfx.rect(sx - w / 2 - 3 * u, sy - 2 * u, w + 6 * u, 11 * u, 0, 0, 0, .5f); gfx.text(sx - w / 2, sy, ts, l.t, 1, .9f, .5f); } }
    }
    // tombol kendali (sentuh)
    if (panel == PN_NONE || panel == PN_RESULT) {
        float bw = 74 * u, bh = 26 * u, x = W - bw - 8 * u, y = H - bh - 8 * u;
        if (btn(1, x, y, bw, bh, riding ? "TURUN" : "NAIK")) tryEnterExit();
        y -= bh + 6 * u;
        std::string lab; int kind; ctxAction(lab, kind);
        if (!lab.empty() && btn(2, W - 150 * u - 8 * u, y, 150 * u, bh, lab, false, .35f, .1f, .1f)) {
            switch (kind) {
            case 1: panel = PN_FOOD; break;
            case 2: if (!riding) say("Naik motor dulu"); else if (money < 30) say("Uang kurang"); else { money -= 30; own.fuel = 100; say("Tangki penuh (-$30)"); } break;
            case 3: panel = PN_HOME; break;
            case 4: if (!riding) say("Bawa motormu ke bengkel (naik motor dulu)"); else { panel = PN_SHOP; tab = 0; scroll = 0; own.v = 0; } break;
            case 5: enterArena(); break;
            case 20: leaveArena(false); break;
            case 21: registerRace(); break;
            case 6: panel = PN_ARMS; break;
            case 7: talk(ctxNpc); break;
            }
        }
        y = H - bh - 8 * u;
        if (btn(3, x - bw - 6 * u, y, bw, bh, "HP")) panel = PN_PHONE;
        if (!riding && !inArena && panel == PN_NONE) {
            static const char* WN[4] = {"TINJU", "PEMUKUL", "PISAU", "PISTOL"};
            if (btn(5, W - bw - 8 * u, y - 2 * (bh + 6 * u) - 32 * u, bw, 30 * u, "SERANG", false, .5f, .1f, .1f)) attack();
            if (btn(6, W - bw * 2 - 14 * u, y - 2 * (bh + 6 * u) - 32 * u, bw, 30 * u, std::string(WN[wp]) + (wp == 3 ? fmt(" %d", ammo) : std::string()))) cycleWeapon();
        }
        if (!riding && btn(4, x - 2 * (bw + 6 * u), y, bw, bh, "LARI", run)) run = !run;
    }
    if (panel == PN_PHONE) panelPhone(); else if (panel == PN_HOME) panelHome(); else if (panel == PN_FOOD) panelFood();
    else if (panel == PN_SHOP) panelShop(); else if (panel == PN_RESULT) panelResult(); else if (panel == PN_DEALER) panelDealer(); else if (panel == PN_ARMS) panelArms(); else if (panel == PN_DIALOG) panelDialog(); else if (panel == PN_MAP) panelMap();
    drawRain(); drawJailOverlay();
    if (fade > 0) gfx.rect(0, 0, (float)W, (float)H, 0, 0, 0, fade);
    gfx.end2D();
    btns = btnsNext; clicked = -1;
}


// ---------------------------------------------------------------- panel baru
void Game::panelDealer() {
    float w = 250 * u, h = 150 * u, x = (W - w) / 2, y = (H - h) / 2; box(gfx, x, y, w, h);
    gfx.text(x + 10 * u, y + 8 * u, 2.2f * u, "DEALER MOTOR", 1, .8f, .2f); static const int PR[3] = {0, 400, 900};
    for (int i = 0; i < 3; i++) {
        std::string tag = i == own.base ? "AKTIF" : haveBase[i] ? "PAKAI" : fmt("BELI $%d", PR[i]);
        if (btn(410 + i, x + 10 * u, y + 26 * u + i * 28 * u, w - 20 * u, 24 * u, fmt("%s  %dCC   %s", BASE[i].nm, BASE[i].cc, tag.c_str()), i == own.base)) {
            if (haveBase[i]) switchBase(i); else if (money >= PR[i]) { money -= PR[i]; haveBase[i] = true; switchBase(i); say("Motor baru dibeli"); } else say("Uang kurang");
        }
    }
    if (btn(413, x + 10 * u, y + h - 28 * u, w - 20 * u, 22 * u, "TUTUP")) panel = PN_NONE;
}
void Game::panelArms() {
    float w = 270 * u, h = 190 * u, x = (W - w) / 2, y = (H - h) / 2; box(gfx, x, y, w, h);
    gfx.text(x + 10 * u, y + 8 * u, 2.2f * u, "PENJUAL GELAP", 1, .3f, .3f); gfx.text(x + 10 * u, y + 22 * u, 1.3f * u, "PERINGATAN: SENJATA ILEGAL. DITANGKAP = DISITA DAN DIPENJARA", 1, .6f, .6f);
    static const char* N[4] = {"TINJU", "PEMUKUL $300", "PISAU $800", "PISTOL $2500"}; static const int P[4] = {0, 300, 800, 2500};
    for (int i = 1; i < 4; i++) {
        std::string tag = haveWp[i] ? (wp == i ? "DIPAKAI" : "PAKAI") : "BELI";
        if (btn(420 + i, x + 10 * u, y + 34 * u + (i - 1) * 26 * u, w - 20 * u, 22 * u, fmt("%s   %s", N[i], tag.c_str()), wp == i)) {
            if (haveWp[i]) wp = i; else if (money >= P[i]) { money -= P[i]; haveWp[i] = true; wp = i; if (i == 3) ammo += 24; say("Senjata dibeli"); } else say("Uang kurang");
        }
    }
    if (btn(430, x + 10 * u, y + 114 * u, w - 20 * u, 22 * u, fmt("PELURU +12  $150   (MILIK %d)", ammo))) { if (!haveWp[3]) say("Belum punya pistol"); else if (money >= 150) { money -= 150; ammo += 12; say("Peluru ditambah"); } else say("Uang kurang"); }
    if (btn(431, x + 10 * u, y + h - 28 * u, w - 20 * u, 22 * u, "TUTUP")) panel = PN_NONE;
}
void Game::panelDialog() {
    float w = 290 * u, h = 140 * u, x = (W - w) / 2, y = (H - h) / 2; box(gfx, x, y, w, h);
    std::string line, all = dlgText; float ty = y + 10 * u; size_t i = 0;
    while (i <= all.size()) {
        char c = i < all.size() ? all[i] : '\n';
        if (c == '\n' || line.size() > 40) { if (c != '\n') line += c; gfx.text(x + 10 * u, ty, 1.8f * u, line, 1, 1, 1); ty += 11 * u; line.clear(); } else line += c;
        i++;
    }
    Npc* np = nullptr; for (auto& n : npcs) if (n.uid == dlgNpc) np = &n;
    if (np && np->quest && !job.on) { if (btn(440, x + 10 * u, y + h - 30 * u, 136 * u, 22 * u, "TERIMA", false, .1f, .35f, .15f)) startQuest(dlgNpc); if (btn(441, x + 154 * u, y + h - 30 * u, 126 * u, 22 * u, "TOLAK")) panel = PN_NONE; }
    else if (btn(441, x + 10 * u, y + h - 30 * u, w - 20 * u, 22 * u, "TUTUP")) panel = PN_NONE;
}
void Game::panelMap() {
    float cell = std::min((W - 20 * u) / 25.f, (H - 56 * u) / 20.f), mx0 = (W - 25 * cell) / 2, my0 = 20 * u;
    gfx.rect(0, 0, (float)W, (float)H, 0, 0, 0, .78f);
    gfx.text(mx0, 6 * u, 2 * u, "PETA KOTA   KETUK UNTUK PASANG GPS", 1, .8f, .2f);
    btnsNext.push_back({400, mx0, my0, 25 * cell, 20 * cell});
    static const uint32_t ZC[5] = {0x6a6e75, 0x6f9a5a, 0x7c7f86, 0x8a7a55, 0xe3d49a};
    for (int cz = ZN; cz <= ZS; cz++) for (int cx = -XW; cx <= XW; cx++) {
        V3 c = hexc(isRiver(cx, cz) ? 0x2a6fb0 : ZC[zoneOf(cx, cz)]); gfx.rect(mx0 + (cx + XW) * cell, my0 + (cz - ZN) * cell, cell - 1, cell - 1, c.x, c.y, c.z, 1);
        Poi q; if (poiOfChunk(cx, cz, q)) {
            static const uint32_t PC[9] = {0x2ecc71, 0xe74c3c, 0xf1c40f, 0xffffff, 0xff4040, 0xff7a1a, 0xc86bff, 0x8b1a1a, 0x444444}; V3 pc = hexc(PC[q.type]); float big = q.type >= 3 ? .5f : .3f;
            gfx.rect(mx0 + (q.x / CS + XW) * cell - cell * big / 2, my0 + (q.z / CS - ZN) * cell - cell * big / 2, cell * big, cell * big, pc.x, pc.y, pc.z, 1);
        }
    }
    auto mk2 = [&](V3 p, float r, float g, float b, float s) { gfx.rect(mx0 + (p.x / CS + XW) * cell - cell * s / 2, my0 + (p.z / CS - ZN) * cell - cell * s / 2, cell * s, cell * s, r, g, b, 1); };
    if (job.on) mk2(job.stage ? job.drop : job.pick, job.stage ? .2f : 1, 1, job.stage ? .4f : .1f, .5f);
    if (hasGps) mk2(gps, .2f, .9f, 1, .6f); if (copOn) mk2(cop.pos, 1, .2f, .2f, .45f);
    mk2(riding ? D().pos : pos, 1, 1, 0, .6f);
    gfx.text(mx0, my0 + 20 * cell + 3 * u, 1.3f * u, "KUNING=KAMU  HIJAU=WARUNG  MERAH=RESTO/RS  KUNING TUA=SPBU  PUTIH=RUMAH  ORANYE=BENGKEL  UNGU=ARENA", .8f, .85f, .9f);
    if (clicked == 400) { clicked = -1; float wx = ((tapX - mx0) / cell - XW) * CS, wz = ((tapY - my0) / cell + ZN) * CS; gps = V3(wx, 0, wz); hasGps = true; say("GPS dipasang"); }
    if (btn(401, W - 120 * u, 4 * u, 56 * u, 14 * u, "HAPUS GPS")) hasGps = false;
    if (btn(402, W - 60 * u, 4 * u, 52 * u, 14 * u, "TUTUP")) panel = PN_NONE;
}
void Game::drawRain() {
    if (!raining || panel == PN_MAP) return;
    for (int i = 0; i < 110; i++) { float fx = std::fmod(i * 97.13f + tAnim * 40, 1000.f) / 1000.f, fy = std::fmod(i * 31.7f + tAnim * 900 * (.8f + (i % 5) * .08f), 1000.f) / 1000.f; gfx.rect(fx * W, fy * H, 1.5f, 11 * u, .75f, .85f, 1, .35f); }
    gfx.rect(0, 0, (float)W, (float)H, .1f, .15f, .25f, .12f);
}
void Game::drawJailOverlay() {
    if (jailT <= 0) return; gfx.rect(0, 0, (float)W, (float)H, 0, 0, 0, .82f);
    std::string a = "LAPAS KOTA", b = fmt("%d HARI   TERSISA %d DETIK", jailDays, (int)jailT + 1); gfx.text((W - gfx.textW(a, 5 * u)) / 2, H * .35f, 5 * u, a, .8f, .8f, .85f); gfx.text((W - gfx.textW(b, 2.4f * u)) / 2, H * .35f + 50 * u, 2.4f * u, b, 1, .8f, .3f);
}
