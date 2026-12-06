// Dunia hidup: NPC, senjata, kriminal, polisi, begal, penjara, quest, cuaca, easter egg, GPS, dealer, suara
#include <cstdio>
#include "game.h"

namespace {
const uint32_t SHIRT[8] = {0xe74c3c, 0x3498db, 0xf1c40f, 0x2ecc71, 0xecf0f1, 0x9b59b6, 0x2a2d33, 0xffc300};   // 6 = begal, 7 = pemberi quest
const uint32_t CARC[6] = {0xc0392b, 0x2c6fbb, 0xe8e8e8, 0x222222, 0xe0a800, 0x2e8b57};
const float WR[4] = {2.6f, 2.8f, 3.0f, 30.f}; const int WD[4] = {1, 2, 3, 4}, WC[4] = {1, 2, 3, 5};
const char* const CHAT[8] = {"Macet banget hari ini.", "Hati-hati, malam hari banyak begal di distrik kumuh.", "Ada bengkel motor keren di distrik industri, namanya Mamat Racing.",
    "Katanya ada arena drag di distrik kumuh. Hadiah juara satu gede lho!", "Hujan begini order ojol pasti ramai.", "Pernah lihat UFO di atas taman kota? Katanya malam hari.", "Jangan ngebut, nanti ditilang polisi.", "Aku dengar ada kerbau misterius di pojok kota..."};
const char* const QTXT[6] = {"Kak, tolong antar saya ke sekolah, sudah telat banget!", "Tolong belikan makan siang di warung terdekat, lalu antar ke sini ya.", "Bisa tolong belikan belanjaan di warung, lalu antar ke sini?",
    "Tukang kehabisan bensin. Belikan bensin eceran di SPBU lalu bawa ke sini, ya.", "Saya turis. Tolong antar ke Taman Kota, yang ada air mancurnya!", "Kucing saya hilang! Tolong cari di sekitar sini, lalu kabari saya."};
const char* const QNAME[6] = {"ANTAR PELAJAR", "BELIKAN MAKAN", "BELANJAAN IBU", "BENSIN TUKANG", "ANTAR TURIS", "KUCING HILANG"};

V3 randRoad(Rng& r, V3 near, float dmin, float dmax) {
    for (int k = 0; k < 40; k++) {
        float a = r.range(0, 2 * PI), d = r.range(dmin, dmax); V3 p = near + V3(std::sin(a), 0, std::cos(a)) * d;
        if (r.next() < .5f) p.z = std::round(p.z / CS) * CS + r.range(-2, 2); else p.x = std::round(p.x / CS) * CS + r.range(-2, 2);
        int cx = (int)std::floor(p.x / CS), cz = (int)std::floor(p.z / CS);
        if (inW(cx, cz) && p.z > ZN * CS + 30 && p.z < (ZS + 1) * CS - 20 && p.x > -XW * CS + 20 && p.x < (XW + 1) * CS - 20) { p.y = 0; return p; }
    }
    return near;
}
}

// ===================================================================== inisialisasi
void Game::initExt() {
    for (int i = 0; i < 8; i++) {
        Mesh m; V3 sh = hexc(SHIRT[i]), jc = i == 6 ? hexc(0x15161a) : hexc(0x2b3a52);
        pBox(m, M4::T({0, 1.5f, 0}), {.46f, .7f, .28f}, sh); pSph(m, M4::T({0, 2.08f, 0}), {.17f, .17f, .17f}, hexc(i == 6 ? 0xc89a74 : 0xffd9b0), 6);
        pSph(m, M4::T({0, 2.12f, 0}), {.2f, .16f, .2f}, i == 6 ? hexc(0x111111) : hexc(0x2a2018), 6);
        for (int s = -1; s <= 1; s += 2) { pBox(m, M4::T({s * .12f, .58f, 0}), {.2f, 1.1f, .22f}, jc); pBox(m, M4::T({s * .32f, 1.45f, 0}), {.12f, .62f, .14f}, sh); }
        gfx.upload(npcG[i], m);
    }
    for (int i = 0; i < 6; i++) { CarModel c = buildCar(CARC[i], false); gfx.upload(carG[i], c.body); }
    CarModel cp = buildCar(0xf4f4f6, true); gfx.upload(copG, cp.body); gfx.upload(copR, cp.lightR); gfx.upload(copB, cp.lightB);
}
void Game::extNewGame() {
    npcs.clear(); parked.clear(); spawned.clear(); stolenOn = false; stolenCrime = false; copOn = false; wp = 0; ammo = 0; haveWp[0] = true; haveWp[1] = haveWp[2] = haveWp[3] = false;
    wanted = heat = 0; jailT = 0; robT = 20; raining = false; rainT = 70; eggs = 0; hasGps = false; dlgNpc = -1; atkCd = 0; flashT = 0; stolen = Bike();
}

// ===================================================================== NPC hidup di sekitar pemain
void Game::spawnChunkLife() {
    if (inArena) return;
    for (auto& kv : world.ch) {
        if (spawned.count(kv.first)) continue; spawned.insert(kv.first); const Chunk& c = kv.second; Zone zn = zoneOf(c.cx, c.cz);
        if (isRiver(c.cx, c.cz)) continue; Rng r((uint32_t)(kv.first * 2654435761u) ^ 0x9e3779b9u); float ox = c.cx * CS, oz = c.cz * CS;
        int n = zn == Z_BEACH ? r.irange(1, 2) : r.irange(2, 4);
        for (int i = 0; i < n; i++) {
            Npc p; p.uid = nextUid++; p.ck = kv.first; p.axisX = r.next() < .5f; float off = r.range(-3, 3), along = r.range(10, 38);
            p.pos = p.axisX ? V3(ox + along, 0, oz + off) : V3(ox + off, 0, oz + along); p.home = p.pos; p.range = r.range(6, 16); p.dir = r.next() < .5f ? 1.f : -1.f; p.skin = r.irange(0, 5);
            if (i == 0 && r.next() < .2f) { p.kind = 1; p.quest = true; p.qtype = r.irange(0, 5); p.skin = 7; p.range = 2; }
            npcs.push_back(p);
        }
        if (zn != Z_BEACH && r.next() < .3f) { Parked pk; pk.ck = kv.first; pk.pos = V3(ox + 4.2f, 0, oz + r.range(10, 38)); pk.h = 0; pk.color = r.irange(0, 5); parked.push_back(pk); }
    }
    for (auto it = spawned.begin(); it != spawned.end();) { if (!world.ch.count(*it)) { long long k = *it; npcs.erase(std::remove_if(npcs.begin(), npcs.end(), [&](const Npc& n) { return n.ck == k && n.kind != 2; }), npcs.end()); parked.erase(std::remove_if(parked.begin(), parked.end(), [&](const Parked& p) { return p.ck == k; }), parked.end()); it = spawned.erase(it); } else ++it; }
}

void Game::updateNpcs(float dt) {
    V3 me2 = riding ? D().pos : pos;
    for (auto& n : npcs) {
        if (n.ko > 0) {
            n.ko -= dt; if (n.ko <= 0) { n.hp = 3; n.ko = 0; }
            if (n.kind == 2 && n.loot > 0 && (n.pos - me2).len() < 2.2f) { money += n.loot; say("Uangmu kembali dari begal"); n.loot = 0; }
            continue;
        }
        V3 d(0, 0, 0); float sp = 1.3f;
        if (n.kind == 2) {                                         // begal
            if (n.loot > 0) { V3 a = n.pos - me2; a.y = 0; d = a.norm(); sp = 6.5f; n.flee -= dt; if (n.flee <= 0) { n.alive = false; continue; } }
            else { V3 a = me2 - n.pos; a.y = 0; float dist = a.len(); d = a.norm(); sp = 5.2f;
                   if (dist > 160) { n.alive = false; continue; }
                   bool slow = !riding || std::fabs(D().v) < 6;
                   if (dist < 1.7f && slow && jailT <= 0 && !inArena) { float t = std::min(money, 40 + money * .12f); if (t > 0) { money -= t; n.loot = t; n.flee = 12; say("KAMU DIRAMPOK! Kejar dan lumpuhkan begalnya"); } } }
        } else if (n.flee > 0) { n.flee -= dt; V3 a = n.pos - me2; a.y = 0; d = a.norm(); sp = 6; }
        else { float dv = (n.axisX ? n.pos.x - n.home.x : n.pos.z - n.home.z); if (std::fabs(dv) > n.range) n.dir = dv > 0 ? -1.f : 1.f; d = n.axisX ? V3(n.dir, 0, 0) : V3(0, 0, n.dir); if (n.quest) sp = 0; }
        if (sp > 0) { V3 np = n.pos + d * (sp * dt); np.y = 0; if (world.push(np, .35f) && n.kind == 2) {} n.pos = np; if (d.len() > .01f) n.h = std::atan2(d.x, d.z); }
    }
    npcs.erase(std::remove_if(npcs.begin(), npcs.end(), [](const Npc& n) { return !n.alive; }), npcs.end());
    // quest "kembali ke pemberi": tujuan mengikuti posisi NPC
    if (job.on && job.stage == 1 && (job.kind == 3 || job.kind == 4 || job.kind == 5 || job.kind == 7) && job.npc > 0) for (auto& n : npcs) if (n.uid == job.npc) job.drop = n.pos;
}

void Game::updateRobbers(float dt) {
    robT -= dt; if (robT > 0 || inArena || jailT > 0) return; robT = 30 + (float)(rand() % 25);
    V3 me2 = riding ? D().pos : pos; Zone zn = zoneOf((int)std::floor(me2.x / CS), (int)std::floor(me2.z / CS));
    bool zoneOk = zn == Z_SLUM || zn == Z_IND || zn == Z_BEACH; bool nightOk = night() > .5f || (zn == Z_SLUM && rand() % 10 < 3);
    int cnt = 0; for (auto& n : npcs) if (n.kind == 2) cnt++;
    if (!zoneOk || !nightOk || cnt >= 2) return;
    Rng r((uint32_t)rand()); Npc b; b.uid = nextUid++; b.kind = 2; b.skin = 6; b.pos = randRoad(r, me2, 40, 60); b.home = b.pos; b.hp = 3;
    npcs.push_back(b); say("Waspada! Ada begal di sekitar sini");
}

// ===================================================================== senjata, kriminal, polisi, penjara
void Game::cycleWeapon() { for (int k = 1; k <= 4; k++) { int w = (wp + k) % 4; if (haveWp[w]) { wp = w; return; } } }
void Game::crime(int w) { heat += w; wanted = std::max(wanted, std::min(90.f, 20 + heat * 10)); if (!copOn) spawnCop(); }
void Game::attack() {
    if (atkCd > 0 || riding || jailT > 0 || inArena) return;
    atkCd = wp == 3 ? .35f : .5f;
    if (wp == 3) { if (ammo <= 0) { say("Peluru habis. Beli di penjual gelap"); return; } ammo--; flashT = .12f; }
    V3 f(std::sin(face), 0, std::cos(face)); int best = -1; float bd = 1e9f;
    for (size_t i = 0; i < npcs.size(); i++) {
        Npc& n = npcs[i]; if (!n.alive || n.ko > 0) continue; V3 d = n.pos - pos; d.y = 0; float dist = d.len(); if (dist > WR[wp]) continue;
        if (dist > .05f && dot(f, d.norm()) < (wp == 3 ? .96f : .3f)) continue; if (dist < bd) { bd = dist; best = (int)i; }
    }
    if (best >= 0) {
        Npc& n = npcs[best]; n.hp -= WD[wp]; n.flee = std::max(n.flee, n.kind == 2 ? 0.f : 3.f);
        if (n.kind != 2) crime(WC[wp]);
        if (n.hp <= 0) { n.ko = 12; n.hp = 0; if (n.kind != 2) crime(3); else say(n.loot > 0 ? "Begal tumbang! Ambil uangmu kembali" : "Begal tumbang"); }
    } else if (wp == 3) { for (auto& n : npcs) if (n.kind != 2 && (n.pos - pos).len() < 30) { crime(1); break; } }
}
void Game::spawnCop() {
    static Rng r(4242); V3 me2 = riding ? D().pos : pos; copOn = true; cop = Bike(); cop.type = 2; cop.ready = true; cop.st = {1, 1, 1, 1, 0};
    cop.pos = randRoad(r, me2, 50, 62); cop.h = std::atan2(me2.x - cop.pos.x, me2.z - cop.pos.z); say("POLISI MENGEJAR! Kabur atau sembunyi sampai buronan hilang");
}
void Game::arrest() {
    float fine = std::min(money, 150 + heat * 50); money -= fine; jailDays = std::min(7, 1 + (int)(heat / 3)); jailT = 8 + jailDays * 6;
    if (heat >= 5 && haveWp[3]) { haveWp[3] = false; ammo = 0; if (wp == 3) wp = 0; }
    wanted = 0; heat = 0; copOn = false; riding = false; ride = nullptr; job.on = false; pos = V3(-384 + 24, 0, 144 + 24); own.v = 0; panel = PN_NONE;
    char b[120]; std::snprintf(b, sizeof b, "TERTANGKAP! Denda $%d dan penjara %d hari", (int)fine, jailDays); say(b);
}
void Game::updateCop(float dt) {
    if (wanted > 0) { wanted -= dt; if (wanted <= 0) { wanted = 0; copOn = false; heat = 0; say("Polisi kehilangan jejakmu"); } }
    if (!copOn || inArena) return;
    V3 me2 = riding ? D().pos : pos, dv = me2 - cop.pos; dv.y = 0; float dist = dv.len();
    if (dist > 260) { spawnCop(); return; }
    float tgt = std::atan2(dv.x, dv.z);
    float dh = std::atan2(std::sin(tgt - cop.h), std::cos(tgt - cop.h)); cop.h += clampf(dh, -2.2f * dt, 2.2f * dt);
    float spd = riding ? 19.f : 12.f; cop.v += (spd - cop.v) * std::min(1.f, dt * 1.5f);
    V3 fw(std::sin(cop.h), 0, std::cos(cop.h)), np = cop.pos + fw * (cop.v * dt), a1 = np + fw * 1.3f, b1 = np - fw * 1.3f;
    bool hit = world.push(a1, .9f) | world.push(b1, .9f); cop.pos = (a1 + b1) * .5f; cop.pos.y = 0; if (hit) cop.v *= .6f;
    if (dist < 3.4f && jailT <= 0) arrest();
}

// ===================================================================== interaksi: naik/turun, bicara, quest
void Game::tryEnterExit() {
    if (riding) {
        if (rs == R_COUNT || rs == R_RUN) return; Bike& d = D(); d.v = 0; V3 f(std::sin(d.h), 0, std::cos(d.h));
        pos = d.pos + V3(-f.z, 0, f.x) * (d.type ? 2.4f : 1.3f); if (&d == &stolen) stolenOn = true; riding = false; ride = nullptr; return;
    }
    if (stolenOn && (stolen.pos - pos).len() < 5) { ride = &stolen; riding = true; face = stolen.h; return; }
    for (size_t i = 0; i < parked.size(); i++) if ((parked[i].pos - pos).len() < 4.5f) {
        stolen = Bike(); stolen.type = 1; stolen.pos = parked[i].pos; stolen.h = parked[i].h; stolen.base = parked[i].color; stolen.st = {1, 1, 1, 1, 0}; stolen.ready = true;
        parked.erase(parked.begin() + i); stolenOn = true; ride = &stolen; riding = true; face = stolen.h;
        wanted = std::max(wanted, 45.f); heat += 1; if (!copOn) spawnCop(); say("Kamu mencuri mobil! Polisi mengejar"); return;
    }
    if ((own.pos - pos).len() < 4.5f) { ride = &own; riding = true; face = own.h; return; }
    say("Dekati motormu (atau mobil) dulu");
}
void Game::talk(int idx) {
    if (idx < 0 || idx >= (int)npcs.size()) return; Npc& n = npcs[idx]; dlgNpc = n.uid; panel = PN_DIALOG;
    if (n.quest && !job.on) dlgText = std::string(QTXT[n.qtype]) + "\n\nHadiah sekitar $" + std::to_string(60 + n.qtype * 15);
    else if (n.quest) dlgText = "Selesaikan order atau quest-mu dulu, ya.";
    else dlgText = CHAT[(n.uid * 7 + (int)gh) % 8];
}
void Game::startQuest(int uid) {
    Npc* np = nullptr; for (auto& n : npcs) if (n.uid == uid) np = &n; if (!np || job.on) return; static Rng r(999);
    V3 me2 = riding ? D().pos : pos; Job j; j.on = true; j.kind = 2 + np->qtype; j.npc = uid; j.t = j.limit = 9999; j.title = QNAME[np->qtype]; j.drop = np->pos;
    auto nearestPoi = [&](int type, V3& out) { float best = 1e9f; bool f = false; for (auto& kv : world.ch) for (auto& q : kv.second.poi) if (q.type == type) { float d = (V3(q.x, 0, q.z) - me2).len(); if (d < best) { best = d; out = V3(q.x, 0, q.z); f = true; } } return f; };
    switch (np->qtype) {
    case 0: j.pick = np->pos; j.stage = 1; j.drop = randRoad(r, np->pos, 150, 320); j.pay = 60 + (j.drop - np->pos).len() * .3f; break;
    case 1: case 2: if (!nearestPoi(P_WARUNG, j.pick) && !nearestPoi(P_RESTO, j.pick)) j.pick = randRoad(r, me2, 60, 120); j.pay = 90 + np->qtype * 5; break;
    case 3: if (!nearestPoi(P_SPBU, j.pick)) j.pick = randRoad(r, me2, 60, 120); j.pay = 100; break;
    case 4: j.pick = np->pos; j.stage = 1; j.drop = EGG_POS[0] + V3(6, 0, 0); j.pay = 70 + (j.drop - np->pos).len() * .2f; break;
    default: j.pick = randRoad(r, np->pos, 40, 110); j.pay = 110; break;
    }
    job = j; panel = PN_NONE; say(std::string("Quest: ") + QNAME[np->qtype]);
}
void Game::switchBase(int b) {
    if (b < 0 || b > 2 || !haveBase[b] || b == own.base) return; cfgs[own.base] = own.cfg; own.base = b; own.cfg = cfgs[b]; own.v = 0; rebuild(own, false); say(std::string(BASE[b].nm) + " dipakai");
}
bool Game::nearEgg(int& which) {
    V3 me2 = riding ? D().pos : pos; for (int i = 0; i < 3; i++) if (!(eggs >> i & 1) && (V3(EGG_POS[i].x, 0, EGG_POS[i].z) - me2).len() < 3.2f) { which = i; return true; }
    return false;
}

// ===================================================================== siklus per frame
void Game::updateAudio(float dt) {
    (void)dt; audio.on = soundOn;
    auto& v0 = audio.v[0]; Bike& d = D(); bool eng = riding && d.type == 0 && panel != PN_SHOP && jailT <= 0;
    if (eng) {
        float thr = std::max(0.f, jy), rpm = (d.v < 2.5f && thr > .05f) ? 1500 + thr * 7000 : d.rpm;
        v0.rpm = rpm; v0.thr = thr; v0.amp = 1.f; v0.prof = d.cfg.exh;
        if (prevThr > .5f && thr < .1f && rpm > 5500) audio.pop(0);
        prevThr = thr;
    } else { v0.amp = 0; prevThr = 0; }
    for (int i = 0; i < 3; i++) {
        auto& v = audio.v[i + 1]; if (rs == R_IDLE || !bots[i].ready) { v.amp = 0; continue; }
        float dist = (bots[i].pos - (riding ? D().pos : pos)).len(), thr = bots[i].v > .5f ? 1.f : (rs == R_COUNT && treeN >= 2 ? .85f : .2f);
        v.amp = std::max(0.f, 1 - dist / 120) * .8f; v.thr = thr; v.rpm = (bots[i].v < 2.5f && thr > .5f) ? 1500 + thr * 7000 : bots[i].rpm; v.prof = bots[i].cfg.exh;
    }
}

void Game::extUpdate(float dt) {
    tAnim += dt; if (atkCd > 0) atkCd -= dt; if (flashT > 0) flashT -= dt;
    if (!inArena) spawnChunkLife();
    updateNpcs(dt); updateRobbers(dt); updateCop(dt); updateAudio(dt);
    // cuaca
    rainT -= dt; if (rainT <= 0) { raining = !raining; rainT = raining ? 70 + (float)(rand() % 80) : 150 + (float)(rand() % 200); say(raining ? "Hujan turun. Bayaran order +15%" : "Hujan reda"); }
    // easter egg (hanya di luar arena)
    int w = 0; if (!inArena && nearEgg(w)) { static const int R[3] = {30, 25, 40}; static const char* M[3] = {"Air mancur ajaib! +$30", "Kucing oren di atas sana! +$25", "Kerbau misterius... +$40"}; eggs |= 1 << w; money += R[w]; say(M[w]); }
    if (hasGps && ((riding ? D().pos : pos) - gps).len() < 10) { hasGps = false; say("Tiba di tujuan GPS"); }
    if (stolenOn && !riding && (stolen.pos - pos).len() > 220) stolenOn = false;
    if (inArena) { wanted = 0; copOn = false; }
}

void Game::extDraw(V3 eye) {
    M4 I;
    for (auto& n : npcs) {
        if (!n.alive || (n.pos - eye).len() > 110) continue;
        if (n.ko > 0) gfx.draw(npcG[n.skin], M4::T({n.pos.x, .28f, n.pos.z}) * M4::RY(n.h) * M4::RX(-PI / 2)); else gfx.draw(npcG[n.skin], M4::T(n.pos) * M4::RY(n.h));
    }
    for (auto& p : parked) if ((p.pos - eye).len() < 140) gfx.draw(carG[p.color], M4::T(p.pos) * M4::RY(p.h));
    if (stolenOn || ride == &stolen) gfx.draw(carG[stolen.base % 6], M4::T(stolen.pos) * M4::RY(stolen.h));
    if (copOn) { M4 M = M4::T(cop.pos) * M4::RY(cop.h); gfx.draw(copG, M); gfx.draw(((int)(tAnim * 6)) % 2 ? copR : copB, M, 1); }
    (void)I;
}
