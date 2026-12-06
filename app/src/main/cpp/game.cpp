// Logika inti: siklus hidup, fisika motor, kebutuhan, order kurir, arena + balapan, render 3D. UI ada di game_ui.cpp
#include "game.h"
#include <cstdio>
#include <cstdlib>

static float wrapPi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static const float GM_[5] = {7, 13, 18, 22, 25}, GF_[5] = {24, 18, 13, 9, 6};      // tabel gigi motor (sama dengan game JS)
static const float GMC[5] = {8, 14, 20, 26, 30}, GFC[5] = {20, 15, 11, 8, 6};      // mobil

// ===================================================================== siklus hidup
void Game::init(const std::string& save) {
    savePath = save; world.init(&gfx);
    for (int k = 0; k < 3; k++) {                                   // beam penanda: kuning (ambil), hijau (antar), biru muda (GPS)
        Mesh b; pBox(b, M4::T({0, 40, 0}), {1.2f, 80, 1.2f}, k == 0 ? V3(1, .85f, .1f) : k == 1 ? V3(.2f, 1, .4f) : V3(.2f, .9f, 1), .35f); gfx.upload(beam[k], b);
    }
    Mesh r; V3 sh = hexc(0xff7a1a), jc = hexc(0x2b3a52);                // sosok pemain (berdiri)
    pBox(r, M4::T({0, 1.5f, 0}), {.46f, .7f, .28f}, sh); pSph(r, M4::T({0, 2.08f, 0}), {.17f, .17f, .17f}, hexc(0xffd9b0), 6); pSph(r, M4::T({0, 2.12f, 0}), {.2f, .16f, .2f}, hexc(0x1f2430), 6);
    for (int s = -1; s <= 1; s += 2) { pBox(r, M4::T({s * .12f, .58f, 0}), {.2f, 1.1f, .22f}, jc); pBox(r, M4::T({s * .32f, 1.45f, 0}), {.12f, .62f, .14f}, sh); }
    gfx.upload(rider, r);
    initExt(); audio.start(); loadGame();
}
void Game::resize(int w, int h) { W = w; H = h; u = h / 360.f; gfx.resize(w, h); }

void Game::newGame() {
    money = 100; food = drink = sleepv = 100; gh = 8; appLevel = 0; combo = 0; job = Job(); rcs = RaceStats(); panel = PN_NONE; inArena = false; rs = R_IDLE;
    cleanupRace(); world.reset();
    own = Bike(); own.cfg = BikeCfg(); own.base = 0; own.pos = V3(-42, 0, 14); own.h = 0; rebuild(own, false); ride = nullptr;
    pos = V3(-37, 0, 14); face = 0; camYaw = 0; riding = false;
    for (int i = 0; i < 3; i++) haveBase[i] = i == 0;
    cfgs[0] = own.cfg; cfgs[1] = BikeCfg(); cfgs[1].nstk = 0; cfgs[1].col[C_BODY] = 0xe8e8e8; cfgs[2] = BikeCfg(); cfgs[2].nstk = 0; cfgs[2].box = false; cfgs[2].col[C_BODY] = 0xd62828;
    extNewGame();
    say("Selamat datang di Metro Life. Naiki Vario Kurirmu dan terima order lewat HP");
}

void Game::rebuild(Bike& b, bool rider, uint32_t shirt, uint32_t helm) {
    b.st = bikeStats(b.cfg, b.base); b.model = buildBike(b.cfg, b.base, b.base == 2, rider, shirt, helm);
    gfx.upload(b.body, b.model.body); gfx.upload(b.wh[0], b.model.wheel[0]); gfx.upload(b.wh[1], b.model.wheel[1]); gfx.upload(b.glow, b.model.glow); b.ready = true;
}

float Game::night() const {
    float h = gh; if (h >= 19.5f || h < 5) return 1; if (h >= 17.5f) return (h - 17.5f) / 2; if (h >= 5 && h < 6.5f) return 1 - (h - 5) / 1.5f; return 0;
}

// ===================================================================== simpan / muat
static void clampCfg(BikeCfg& c) {
    c.body = std::min(5, std::max(0, c.body)); c.frame = std::min(2, std::max(0, c.frame)); c.exh = std::min(5, std::max(0, c.exh)); c.bore = std::min(5, std::max(0, c.bore));
    c.tune = std::min(3, std::max(0, c.tune)); c.wheel = std::min(2, std::max(0, c.wheel)); c.tex = std::min(3, std::max(0, c.tex)); c.nstk = std::min(STK_MAX, std::max(0, c.nstk));
    for (int i = 0; i < STK_MAX; i++) { c.stk[i].d = std::min(S_N - 1, std::max(0, c.stk[i].d)); c.stk[i].slot = std::min(2, std::max(0, c.stk[i].slot)); }
}
void Game::saveGame() {
    FILE* f = std::fopen(savePath.c_str(), "w"); if (!f) return; cfgs[own.base] = own.cfg;
    std::fprintf(f, "money %d\ngh %.2f\napp %d\nrc %d %d %.2f %d\nact %d\neggs %d\nwp %d %d %d %d %d %d\nsnd %d\n", (int)money, gh, appLevel, rcs.n, rcs.w, rcs.best, rcs.earn, own.base, eggs, wp, ammo, haveWp[1], haveWp[2], haveWp[3], (int)heat, soundOn ? 1 : 0);
    for (int i = 0; i < 3; i++) {
        const BikeCfg& c = cfgs[i];
        std::fprintf(f, "b %d %d %d %d %d %d %d %d %d %d %d %u %u %u\n", i, haveBase[i] ? 1 : 0, c.body, c.frame, c.exh, c.bore, c.tune, c.wheel, c.box ? 1 : 0, c.tex, c.nstk, c.neon, c.texCol, c.oTex);
        std::fprintf(f, "k %d %u %u %u %u %u %u\n", i, c.col[0], c.col[1], c.col[2], c.col[3], c.col[4], c.col[5]);
        std::fprintf(f, "o %d %u %u %u %u %u %u %d\n", i, c.oBody, c.oFrame, c.oExh, c.oBore, c.oTune, c.oWheel, c.oNeon ? 1 : 0);
        for (int k = 0; k < STK_MAX; k++) std::fprintf(f, "s %d %d %d %d %u\n", i, k, c.stk[k].d, c.stk[k].slot, c.stk[k].c);
    }
    std::fclose(f);
}
void Game::loadGame() {
    FILE* f = std::fopen(savePath.c_str(), "r"); newGame(); if (!f) return; char k[16]; int act = 0;
    while (std::fscanf(f, "%15s", k) == 1) {
        int a[16] = {0}; unsigned u[8] = {0}; float fl = 0; std::string t = k;
        if (t == "money") { if (std::fscanf(f, "%d", &a[0]) == 1) money = (float)a[0]; }
        else if (t == "gh") { if (std::fscanf(f, "%f", &fl) == 1) gh = fl; }
        else if (t == "app") { if (std::fscanf(f, "%d", &a[0]) == 1) appLevel = a[0]; }
        else if (t == "act") { if (std::fscanf(f, "%d", &a[0]) == 1) act = std::min(2, std::max(0, a[0])); }
        else if (t == "eggs") { if (std::fscanf(f, "%d", &a[0]) == 1) eggs = a[0]; }
        else if (t == "snd") { if (std::fscanf(f, "%d", &a[0]) == 1) soundOn = a[0] != 0; }
        else if (t == "rc") { if (std::fscanf(f, "%d %d %f %d", &a[0], &a[1], &fl, &a[2]) == 4) { rcs.n = a[0]; rcs.w = a[1]; rcs.best = fl; rcs.earn = a[2]; } }
        else if (t == "wp") { if (std::fscanf(f, "%d %d %d %d %d %d", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]) == 6) { wp = a[0]; ammo = a[1]; haveWp[1] = a[2]; haveWp[2] = a[3]; haveWp[3] = a[4]; heat = (float)a[5]; } }
        else if (t == "b") { if (std::fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %u %u %u", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6], &a[7], &a[8], &a[9], &a[10], &u[0], &u[1], &u[2]) == 14 && a[0] >= 0 && a[0] < 3) {
            BikeCfg& c = cfgs[a[0]]; haveBase[a[0]] = a[1]; c.body = a[2]; c.frame = a[3]; c.exh = a[4]; c.bore = a[5]; c.tune = a[6]; c.wheel = a[7]; c.box = a[8]; c.tex = a[9]; c.nstk = a[10]; c.neon = u[0]; c.texCol = u[1]; c.oTex = u[2]; } }
        else if (t == "k") { if (std::fscanf(f, "%d %u %u %u %u %u %u", &a[0], &u[0], &u[1], &u[2], &u[3], &u[4], &u[5]) == 7 && a[0] >= 0 && a[0] < 3) for (int q = 0; q < 6; q++) cfgs[a[0]].col[q] = u[q]; }
        else if (t == "o") { if (std::fscanf(f, "%d %u %u %u %u %u %u %d", &a[0], &u[0], &u[1], &u[2], &u[3], &u[4], &u[5], &a[1]) == 8 && a[0] >= 0 && a[0] < 3) { BikeCfg& c = cfgs[a[0]]; c.oBody = u[0]; c.oFrame = u[1]; c.oExh = u[2]; c.oBore = u[3]; c.oTune = u[4]; c.oWheel = u[5]; c.oNeon = a[1] != 0; } }
        else if (t == "s") { if (std::fscanf(f, "%d %d %d %d %u", &a[0], &a[1], &a[2], &a[3], &u[0]) == 5 && a[0] >= 0 && a[0] < 3 && a[1] >= 0 && a[1] < STK_MAX) { Stk& sk = cfgs[a[0]].stk[a[1]]; sk.d = a[2]; sk.slot = a[3]; sk.c = u[0]; } }
        else break;
    }
    std::fclose(f);
    for (int i = 0; i < 3; i++) clampCfg(cfgs[i]);
    if (!haveBase[act]) act = 0; own.base = act; own.cfg = cfgs[act]; rebuild(own, false);
}

// ===================================================================== fisika motor (port drive() baru dari bike-shop.js)
void Game::drive(Bike& b, float iy, float dt) {
    const float* GM = b.type ? GMC : GM_; const float* GF = b.type ? GFC : GF_;
    const float pw = b.st.pw, mv = b.st.mv, ma = b.st.ma, mt = b.st.mt, fl = b.fuel, fk = fl >= 25 ? 1.f : .4f + .6f * fl / 25, ms = GM[b.g - 1] * pw * mv * fk;
    const bool f = fl > 0;
    if (b.autoG && b.v > 0) { if (b.v > ms * .93f && b.g < 5) b.g++; else if (b.g > 1 && b.v < GM[b.g - 2] * pw * mv * fk * .6f) b.g--; }
    float a = 0;
    if (iy > .05f && f) { if (b.v < 0) a = 34 * iy; else if (b.v < ms) a = GF[b.g - 1] * pw * ma * iy * (1 - b.v / ms * (.5f / mt)); else a = -6; }
    else if (iy < -.05f) a = b.v > .5f ? 34 * iy : (b.v > -6 ? 7 * iy : 0);
    else a = b.v > 0 ? -2.5f : b.v < 0 ? 2.5f : 0;
    a -= b.v * std::fabs(b.v) * .012f; b.v += a * dt;
    if (std::fabs(b.v) < .15f && std::fabs(iy) < .05f) b.v = 0;
    b.v = std::max(-6.f, std::min(ms + 1.5f, b.v));
    b.rpm += ((1500 + clampf(std::fabs(b.v) / std::max(1.f, ms), 0, 1.05f) * 8800) - b.rpm) * std::min(1.f, dt * 6);
}
float Game::estET(const BikeCfg& c, int base) {
    Bike t; t.cfg = c; t.base = base; t.st = bikeStats(c, base); float x = 0, tt = 0;
    while (x < 201 && tt < 60) { drive(t, 1, 1.f / 60); x += t.v / 60; tt += 1.f / 60; }
    return tt;
}
void Game::stepBike(Bike& b, float steer, float thr, float dt) {
    bool isOwn = &b == &own;
    if (isOwn && hold) { b.v = 0; return; }
    float iy = thr; if (isOwn && autoBrake) iy = std::min(iy, -.8f);
    drive(b, iy, dt);
    float turn = steer * dt * clampf(std::fabs(b.v) / 3, 0, 1) * 1.9f * (1 - std::min(.5f, std::fabs(b.v) / 55)); b.h -= b.v < 0 ? -turn : turn;
    b.pos = b.pos + V3(std::sin(b.h), 0, std::cos(b.h)) * (b.v * dt);
    b.lean += (steer * .35f * std::min(1.f, std::fabs(b.v) / 12) - b.lean) * std::min(1.f, dt * 6);
    bool strong = thr > .5f && b.v > 1 && b.v < 15 && b.st.ma > 1.18f && b.g <= 2;                      // wheelie saat start kuat
    float tgt = strong ? -.32f * std::min(1.f, (b.st.ma - 1.1f) / .4f) : 0; b.wl += (tgt - b.wl) * std::min(1.f, dt * (strong ? 5 : 3));
    b.spin += b.v * dt / .36f; b.fuel = std::max(0.f, b.fuel - std::fabs(b.v) * .01f * dt);
}

// ===================================================================== transisi layar
void Game::startFade(const std::function<void()>& mid) { if (fadePhase) return; fadePhase = 1; fade = 0; fadeMid = mid; }

// ===================================================================== order kurir
static V3 roadPoint(Rng& r, V3 near, float dmin, float dmax) {
    for (int k = 0; k < 40; k++) {
        float a = r.range(0, 2 * PI), d = r.range(dmin, dmax); V3 p = near + V3(std::sin(a), 0, std::cos(a)) * d;
        bool alongX = r.next() < .5f; if (alongX) p.z = std::round(p.z / CS) * CS + r.range(-2, 2); else p.x = std::round(p.x / CS) * CS + r.range(-2, 2);
        int cx = (int)std::floor(p.x / CS), cz = (int)std::floor(p.z / CS);
        if (inW(cx, cz) && p.z > ZN * CS + 30 && p.z < (ZS + 1) * CS - 20 && p.x > -XW * CS + 20 && p.x < (XW + 1) * CS - 20) { p.y = 0; return p; }
    }
    return near;
}
void Game::newJob(int kind) {
    static Rng r(12345 + (uint32_t)(gh * 100)); V3 c = riding ? D().pos : pos;
    job = Job(); job.on = true; job.kind = kind; job.pick = roadPoint(r, c, 70, 220); job.drop = roadPoint(r, job.pick, 150, 450);
    float d = (job.drop - job.pick).len(); job.limit = job.t = d / 9 + 45 + (job.pick - c).len() / 9;
    job.pay = (20 + d * .25f + std::pow(d / 200, 2.f) * 8) * (1 + appLevel * .25f) * (night() > .5f ? 1.25f : 1) * (raining ? 1.15f : 1.f); job.title = kind ? "PENUMPANG" : "MAKANAN";
    say(kind ? "Order penumpang: jemput di titik kuning" : "Order makanan: ambil di titik kuning");
}
void Game::jobTick(float dt) {
    if (!job.on) return; job.t -= dt;
    if (job.t < -60 && job.kind < 2) { job.on = false; combo = 0; say("Order dibatalkan (terlalu lama)"); return; }
    bool quest = job.kind >= 2; if (!quest && !riding) return;
    V3 tg = job.stage == 0 ? job.pick : job.drop, me2 = riding ? D().pos : pos;
    if ((me2 - tg).len() < (quest ? 4.5f : 7.f)) {
        if (job.stage == 0) { job.stage = 1; say(quest ? "Bagus! Sekarang antar / kembali ke titik hijau" : job.kind ? "Penumpang naik. Antar ke titik hijau" : "Makanan diambil. Antar ke titik hijau"); }
        else {
            float pay = quest ? job.pay : job.pay * (job.t > 0 ? 1.3f : 1.f) + std::min(combo, 5) * 5.f; money += pay; if (!quest) combo++;
            char b[96]; std::snprintf(b, sizeof b, quest ? "Quest selesai: +$%d" : "Order selesai: +$%d%s (combo %d)", (int)pay, job.t > 0 ? " bonus cepat" : "", combo); say(b); job.on = false; job.npc = -1;
        }
    }
}

// ===================================================================== kebutuhan hidup
void Game::faint() {
    money -= 500; food = drink = 55; sleepv = std::min(100.f, sleepv + 25); gh += 5; if (gh >= 24) gh -= 24; job.on = false; riding = false; ride = nullptr;
    pos = V3(24, 0, 60); own.pos = V3(27, 0, 60); own.v = 0; own.h = 0; say("Kamu pingsan dan dibawa ke rumah sakit. Biaya $500");
}

// ===================================================================== arena
void Game::enterArena() {
    if (fadePhase || !riding || ride != &own) { say("Naik motor milikmu dulu untuk masuk arena"); return; }
    startFade([this] {
        job.on = false; world.buildArena(); inArena = true; retPos = own.pos; retH = own.h;
        own.v = 0; own.g = 1; own.pos = V3(arena::AX - 28, 0, arena::AZ + 6); own.h = PI / 2; own.fuel = std::max(own.fuel, 60.f);
        camYaw = PI / 2; rs = R_IDLE; say("Selamat datang di Arena Drag. Temui panitia di area pit untuk daftar balapan");
    });
}
void Game::leaveArena(bool quick) {
    auto doit = [this] {
        cleanupRace(); hold = autoBrake = false; inArena = false; treeN = 0; panel = PN_NONE; rs = R_IDLE;
        own.v = 0; own.pos = retPos; own.h = retH; own.wl = own.lean = 0; pos = riding ? own.pos : retPos + V3(2.6f, 0, 0); camYaw = retH;
    };
    if (quick) { doit(); return; }
    if (!fadePhase) startFade(doit);
}

// ===================================================================== balapan
void Game::cleanupRace() {
    for (auto& b : bots) { gfx.release(b.body); gfx.release(b.wh[0]); gfx.release(b.wh[1]); gfx.release(b.glow); b.ready = false; }
    racers.clear(); me = nullptr; rs = R_IDLE; treeN = 0;
}
void Game::registerRace() {
    if (fadePhase) return;
    if (!riding || ride != &own) { say("Naik motor milikmu dulu untuk balapan"); return; }
    panel = PN_NONE; startFade([this] { setupRace(); });
}
void Game::setupRace() {
    cleanupRace(); static Rng r(777); int lane[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; i--) { int j = (int)(r.next() * (i + 1)) % (i + 1); std::swap(lane[i], lane[j]); }
    static const int pool[3][3] = {{0, 1, 2}, {2, 3, 4}, {3, 4, 5}}; int used[3] = {-1, -1, -1};
    racers.clear(); racers.reserve(4); racers.push_back(Racer()); racers[0].me = true; racers[0].nm = "KAMU"; racers[0].b = &own;
    for (int i = 0; i < 3; i++) {
        int pick; do { pick = pool[i][(int)(r.next() * 3) % 3]; } while (pick == used[0] || pick == used[1]);
        used[i] = pick; Bike& b = bots[i]; const BotDef& d = BOTS[pick];
        b = Bike(); b.cfg = d.cfg; b.base = d.base; rebuild(b, true, d.cfg.col[C_BODY], d.helm);
        b.st.pw *= .97f + r.next() * .06f; b.fuel = 100; b.h = PI / 2; b.pos = V3(arena::AX - 1.4f, 0, arena::AZ + arena::LANE[lane[i + 1]]);
        Racer rc; rc.nm = d.nm; rc.b = &b; rc.rt = (d.tier >= 3 ? .1f : .18f) + r.next() * (d.tier >= 3 ? .15f : .27f); racers.push_back(rc);
    }
    me = &racers[0]; me->rt = -1;
    own.v = 0; own.g = 1; own.wl = own.lean = 0; own.fuel = 100; own.h = PI / 2; own.pos = V3(arena::AX - 1.4f, 0, arena::AZ + arena::LANE[lane[0]]); camYaw = PI / 2;
    hold = true; autoBrake = false; rs = R_STAGE;
    // rt bot menyimpan jeda reaksi; fin = -1 (belum finis)
    for (size_t i = 1; i < racers.size(); i++) racers[i].fin = -1;
}
void Game::raceTick(float dt) {
    if (!inArena) return;
    if ((rs == R_COUNT || rs == R_RUN || rs == R_COOL) && !riding) { cleanupRace(); hold = autoBrake = false; say("Balapan dibatalkan: kamu turun dari motor"); return; }
    if (rs == R_STAGE) { rs = R_COUNT; rt = 0; rcMsg = "SIAP"; rcSub = "Tahan gas lalu lepas saat lampu hijau"; rcMsgT = 99; return; }
    if (rs == R_COUNT) {
        rt += dt; float s = rt - 1.6f; int n = s < 0 ? 0 : s < .8f ? 1 : s < 1.6f ? 2 : s < 2.4f ? 3 : 4; treeN = n;
        rcMsg = n == 0 ? "SIAP" : n < 4 ? std::string(n, '*') : "GO!";
        if (n >= 4) { rs = R_RUN; rt = 0; hold = false; rcMsgT = .7f; }
        return;
    }
    if (rs != R_RUN && rs != R_COOL) return;
    rt += dt; Bike& pb = own;
    if (me->rt < 0 && jy > .3f) me->rt = rt;
    if (me->fin < 0) {
        float front = pb.pos.x + 1.0f;
        if (front >= arena::FIN) { me->fin = rt; me->spd = std::fabs(pb.v) * 3.6f; if (me->rt < 0) me->rt = me->fin; autoBrake = true; rs = R_COOL; finishWait = 0; rcMsg = "FINISH!"; rcSub = ""; rcMsgT = 99; }
        else if (rt > 45) { me->fin = 99; me->dnf = true; autoBrake = true; rs = R_COOL; }
    }
    for (size_t i = 1; i < racers.size(); i++) {
        Racer& r = racers[i]; Bike& b = *r.b;
        if (r.fin < 0) {
            float thr = 0; if (rt >= r.rt) { drive(b, 1, dt); thr = 1; }
            float px = b.pos.x + 1.0f; b.pos.x += b.v * dt; float nx = b.pos.x + 1.0f;
            if (nx >= arena::FIN) { r.fin = rt - dt * std::min(1.f, (nx - arena::FIN) / std::max(.001f, nx - px)); r.spd = std::fabs(b.v) * 3.6f; }
            bool strong = thr > .5f && b.v > 1 && b.v < 15 && b.st.ma > 1.18f && b.g <= 2; float tg = strong ? -.32f * std::min(1.f, (b.st.ma - 1.1f) / .4f) : 0; b.wl += (tg - b.wl) * std::min(1.f, dt * 5);
        } else if (b.v > .3f) { drive(b, -1, dt); b.pos.x += b.v * dt; b.wl *= .9f; }
        b.spin += b.v * dt / .36f;
    }
    if (rs == R_RUN) { rcMsgT = 99; }
    if (rs == R_COOL) { finishWait += dt; bool all = true; for (auto& r : racers) if (r.fin < 0) all = false; if (all || finishWait > 8) finishRace(); }
}
void Game::finishRace() {
    rs = R_DONE; rcMsgT = 0; std::vector<Racer*> o; for (auto& r : racers) o.push_back(&r);
    std::sort(o.begin(), o.end(), [](Racer* a, Racer* b) {
        if (a->fin >= 0 && b->fin >= 0) return a->fin < b->fin; if (a->fin >= 0) return true; if (b->fin >= 0) return false; return a->b->pos.x > b->b->pos.x; });
    int rank = 1; for (size_t i = 0; i < o.size(); i++) if (o[i] == me) rank = (int)i + 1;
    lastRank = me->dnf ? 5 : rank; lastPrize = (!me->dnf && rank <= 3) ? PRIZE[rank - 1] : 0; money += lastPrize;
    rcs.n++; if (rank == 1 && !me->dnf) rcs.w++; rcs.earn += lastPrize; float et = me->fin - me->rt; if (!me->dnf && (rcs.best <= 0 || et < rcs.best)) rcs.best = et;
    std::stable_sort(racers.begin(), racers.end(), [](const Racer& a, const Racer& b) {
        if (a.fin >= 0 && b.fin >= 0) return a.fin < b.fin; return a.fin >= 0 && b.fin < 0; });
    me = nullptr; for (auto& r : racers) if (r.me) me = &r;
    panel = PN_RESULT; saveGame();
}

// ===================================================================== input sentuh
void Game::touch(int id, int action, float x, float y) {
    if (id < 0 || id >= 8) return; Ptr& p = ptr[id];
    if (action == 0) {
        p = Ptr(); p.on = true; p.x = p.sx = x; p.y = p.sy = y;
        for (int i = (int)btns.size() - 1; i >= 0; i--) { const Btn& b = btns[i]; if (x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h) { p.role = 1; p.btn = b.id; return; } }
        p.role = panel != PN_NONE ? 4 : (x < W * .45f ? 2 : 3);
    } else if (action == 1 && p.on) {
        float dx = x - p.x, dy = y - p.y; p.x = x; p.y = y;
        if (p.role == 1 && panel != PN_NONE && std::hypot(x - p.sx, y - p.sy) > 8 * u) { p.role = 4; p.btn = -1; }   // geser di atas baris = gulir, bukan tekan
        if (p.role == 3) { camYaw -= dx * .006f; dragT = 3; } else if (p.role == 4) { scroll = clampf(scroll - dy, 0, scrollMax); }
    } else if (action == 2 && p.on) {
        if (p.role == 1) { tapX = x; tapY = y; }
        if (p.role == 1) for (const Btn& b : btns) if (b.id == p.btn && x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h) { clicked = b.id; break; }
        p.on = false; p.role = 0;
    }
}

// ===================================================================== update
void Game::update(float dt) {
    // joystick
    jx = jy = 0; for (auto& p : ptr) if (p.on && p.role == 2) { float r = 80 * u, vx = clampf((p.x - p.sx) / r, -1, 1), vy = clampf(-(p.y - p.sy) / r, -1, 1); jx = vx; jy = vy; }
    // fade
    if (fadePhase == 1) { fade += dt * 2.2f; if (fade >= 1) { fade = 1; if (fadeMid) { auto f = fadeMid; fadeMid = nullptr; f(); } fadePhase = 2; } }
    else if (fadePhase == 2) { fade -= dt * 2.2f; if (fade <= 0) { fade = 0; fadePhase = 0; } }
    if (toastT > 0) toastT -= dt; if (dragT > 0) dragT -= dt;
    if (panel == PN_SHOP && riding) { D().v = 0; camYaw += dt * .5f; }
    // waktu & kebutuhan
    gh += dt * 24 / 720; if (gh >= 24) gh -= 24;
    if (!inArena) { food = std::max(0.f, food - .1f * dt); drink = std::max(0.f, drink - .15f * dt); sleepv = std::max(0.f, sleepv - .09f * dt);
        if (food <= 0 || drink <= 0) faint(); }
    // gerak
    bool shopOpen = panel == PN_SHOP;
    if (jailT > 0) { jx = jy = 0; jailT -= dt; if (jailT <= 0) { pos = V3(-384 + 24, 0, 144 - 3); say("Kamu bebas dari lapas. Jangan ulangi lagi"); } }
    if (riding) {
        Bike& d = D();
        if (!shopOpen && jailT <= 0) stepBike(d, jx, jy, dt); else d.v = 0;
        bool hit = false;
        if (d.type) { V3 fw(std::sin(d.h), 0, std::cos(d.h)), a1 = d.pos + fw * 1.3f, b1 = d.pos - fw * 1.3f; bool h1 = world.push(a1, .9f), h2 = world.push(b1, .9f); hit = h1 || h2; d.pos = (a1 + b1) * .5f; }
        else hit = world.push(d.pos, .7f);
        if (hit) d.v *= .55f;
        if (!inArena) { d.pos.x = clampf(d.pos.x, -XW * CS, (XW + 1) * CS); d.pos.z = clampf(d.pos.z, ZN * CS + 40, (ZS + 1) * CS); }
        pos = d.pos; face = d.h; if (dragT <= 0 && std::fabs(d.v) > 3) camYaw += wrapPi(d.h - camYaw) * std::min(1.f, dt * 2.5f);
        d.spin = std::fmod(d.spin, 2 * PI);
    } else {
        float sp = run ? 8.f : 4.2f, mag = std::sqrt(jx * jx + jy * jy);
        if (mag > .1f && !shopOpen && jailT <= 0) {
            V3 f(std::sin(camYaw), 0, std::cos(camYaw)), rt2(-f.z, 0, f.x), d = (f * jy + rt2 * jx); if (d.len() > 1) d = d.norm();
            pos = pos + d * (sp * dt); face += wrapPi(std::atan2(d.x, d.z) - face) * std::min(1.f, dt * 10);
        }
        world.push(pos, .4f);
        if (!inArena) { pos.x = clampf(pos.x, -XW * CS, (XW + 1) * CS); pos.z = clampf(pos.z, ZN * CS + 40, (ZS + 1) * CS); }
        own.v = std::max(0.f, own.v - 4 * dt);
        if (own.v > 0.05f) { own.pos = own.pos + V3(std::sin(own.h), 0, std::cos(own.h)) * (own.v * dt); }
    }
    own.spin += 0;
    world.update(riding ? D().pos : pos, 2);          // saat di arena hanya membuang chunk kota
    jobTick(dt); raceTick(dt); extUpdate(dt);
    saveT += dt; if (saveT > 15) { saveT = 0; saveGame(); }
}

bool Game::project(V3 p, float& sx, float& sy) const {
    const float* m = vpMat.m; float cx = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], cy = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], cw = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (cw < .5f) return false; sx = (cx / cw * .5f + .5f) * W; sy = (1 - (cy / cw * .5f + .5f)) * H; return true;
}

// ===================================================================== render 3D
void Game::drawBike(Bike& b, V3 eye) {
    (void)eye; if (!b.ready) return;
    float lift = std::max(0.f, std::sin(-b.wl)); M4 M = M4::T({b.pos.x, b.pos.y + lift, b.pos.z}) * M4::RY(b.h) * M4::RX(b.wl) * M4::RZ(b.lean);
    gfx.draw(b.body, M);
    for (int w = 0; w < 2; w++) gfx.draw(b.wh[w], M * M4::T({0, b.model.wr[w], b.model.wz[w]}) * M4::RX(b.spin));
    if (b.glow.ok()) gfx.draw(b.glow, M4::T({b.pos.x, 0, b.pos.z}) * M4::RY(b.h), 1, true);
}

void Game::render() {
    float n = night(); V3 day(.58f, .76f, .95f), nt(.03f, .05f, .12f), sky = day * (1 - n) + nt * n; if (raining) sky = sky * .62f;
    V3 tgt = riding ? D().pos : pos; float dist = riding ? 7.5f : 5.5f, hgt = riding ? 3.3f : 2.6f;
    V3 f(std::sin(camYaw), 0, std::cos(camYaw)); camEye = tgt - f * dist + V3(0, hgt, 0);
    if (panel == PN_SHOP) { camEye = tgt + V3(std::sin(camYaw), 0, std::cos(camYaw)) * 4.2f + V3(0, 1.3f, 0); }
    M4 view = M4::look(camEye, tgt + V3(0, panel == PN_SHOP ? 1.0f : 1.4f, 0), V3(0, 1, 0)), proj = M4::persp(65 * PI / 180, (float)W / H, .3f, 700);
    vpMat = proj * view;
    V3 sun = V3(.4f, .8f, .35f).norm(), amb = V3(.58f, .6f, .66f) * (1 - n) + V3(.2f, .22f, .32f) * n; if (raining) amb = amb * .8f;
    gfx.begin3D(view, proj, camEye, sun, amb, sky, 70, (280 - 120 * n) * (raining ? .6f : 1.f), sky);
    world.draw(camEye, n, treeN);
    drawBike(own, camEye); extDraw(camEye); if (rs != R_IDLE) for (int i = 0; i < 3; i++) drawBike(bots[i], camEye);
    // sosok pemain (berdiri). Saat berkendara digambar menumpang pada motor, sedikit direndahkan.
    if (!riding) gfx.draw(rider, M4::T(pos) * M4::RY(face));
    else { Bike& d = D(); if (d.type == 0) gfx.draw(rider, M4::T({d.pos.x, d.pos.y + std::max(0.f, std::sin(-d.wl)) - .38f, d.pos.z}) * M4::RY(d.h) * M4::RX(d.wl) * M4::RZ(d.lean) * M4::T({0, 0, -.45f})); }
    if (job.on) { const V3& t = job.stage == 0 ? job.pick : job.drop; gfx.draw(beam[job.stage ? 1 : 0], M4::T(t), 1, true); }
    if (hasGps) gfx.draw(beam[2], M4::T(gps), 1, true);
}

void Game::frame(float dt) {
    dt = std::min(dt, .05f); update(dt); render(); drawUI(dt);
}
