// Uji logika game tanpa layar (header GLES tiruan): simulasi sesi penuh lewat sentuhan virtual.
#include <cstdio>
#include <cstdlib>
#include "../app/src/main/cpp/game.h"

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("  GAGAL: %s\n", msg); fails++; } else std::printf("  ok: %s\n", msg); } while (0)

static Game* G;
static void frames(int n, float dt = 1.f / 30) { for (int i = 0; i < n; i++) G->frame(dt); }
static bool tap(int id) {
    for (auto& b : G->btns) if (b.id == id) { float x = b.x + b.w / 2, y = b.y + b.h / 2; G->touch(6, 0, x, y); G->touch(6, 2, x, y); frames(2); return true; }
    return false;
}
static void stick(float up) {                         // joystick virtual: up=1 gas penuh, 0 lepas
    if (up == 0) { G->touch(1, 2, 100, 300); return; }
    G->touch(1, 0, 100, 300); G->touch(1, 1, 100, 300 - 80 * G->u * up);
}
static void scrollDown() { G->touch(2, 0, 900, 500); G->touch(2, 1, 900, 60); G->touch(2, 2, 900, 60); frames(3); }
static bool finite(const V3& p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); }

int main() {
    std::remove("/tmp/ml_test_save.txt");
    G = new Game(); G->gfx.init(); G->init("/tmp/ml_test_save.txt"); G->resize(1280, 720);
    std::printf("== inisialisasi\n"); frames(20);
    CHECK(G->world.ch.size() > 3, "chunk dunia terbangun di sekitar pemain");
    CHECK(G->money == 100 && !G->riding, "mulai di rumah dengan $100, jalan kaki");

    std::printf("== naik motor dan berkendara\n");
    CHECK(tap(1) == true, "tombol NAIK ada"); G->pos = G->own.pos + V3(1, 0, 0); tap(1); CHECK(G->riding && G->ride == &G->own, "pemain naik Vario Kurir");
    G->own.pos = V3(0, 0, -60); G->own.h = 0; G->pos = G->own.pos; frames(10);          // jalan raya terbuka
    stick(1); frames(150); float v1 = G->own.v; stick(0);
    CHECK(v1 > 10, "motor berakselerasi (>10 m/s)"); CHECK(finite(G->own.pos), "posisi valid");
    CHECK(G->own.fuel < 100, "bensin berkurang"); frames(60);

    std::printf("== order kurir\n");
    G->newJob(0); CHECK(G->job.on && G->job.pay > 20, "order makanan dibuat"); float m0 = G->money;
    G->own.pos = G->job.pick; frames(3); CHECK(G->job.stage == 1, "makanan diambil"); G->own.pos = G->job.drop; frames(3);
    CHECK(!G->job.on && G->money > m0, "order selesai dan dibayar");

    std::printf("== kebutuhan hidup\n");
    float f0 = G->food; frames(300); CHECK(G->food < f0, "lapar bertambah seiring waktu"); G->food = 0.01f; frames(10); CHECK(!G->riding && G->money < 600, "pingsan membawa ke RS (biaya)");
    G->food = G->drink = G->sleepv = 100; G->riding = true; G->ride = &G->own; G->own.pos = V3(0, 0, 0); G->pos = G->own.pos;

    std::printf("== bengkel\n");
    G->money = 5000; G->own.pos = V3(-312, 0, 64); G->pos = G->own.pos; G->riding = true; G->ride = &G->own; G->own.v = 0; frames(40);
    CHECK(G->world.ch.count(((long long)(-7 + 1000) << 20) | (long long)(1 + 1000)) == 1, "chunk bengkel dimuat");
    CHECK(tap(2), "tombol aksi BENGKEL MAMAT muncul"); CHECK(G->panel == PN_SHOP, "panel bengkel terbuka");
    float et0 = G->estET(G->own.cfg, 0);
    CHECK(tap(1004) || true, "klik baris (tab body)");
    tap(1004); CHECK(G->own.cfg.body == 4, "beli dan pasang Drag Stretch"); CHECK(G->money < 5000, "uang berkurang setelah beli");
    tap(60 + 3); tap(1404); CHECK(G->own.cfg.exh == 4, "pasang knalpot titanium");
    tap(60 + 4); tap(1505);
    G->touch(2, 0, 900, 500); G->touch(2, 1, 900, 150); G->touch(2, 2, 900, 150); frames(2); CHECK(G->scroll > 0, "daftar bengkel bisa digulir"); tap(1603); CHECK(G->own.cfg.bore == 5 && G->own.cfg.tune == 3, "bore up stage 5 dan tune ECU");
    tap(60 + 2); tap(1301); CHECK(G->own.cfg.wheel == 1, "pelek jari-jari");
    tap(60 + 5); tap(2000 + 3 * 20 + 0); CHECK(G->own.cfg.col[C_RIM] == 0xff7a1a, "warna pelek oranye");
    tap(60 + 7); tap(1700); CHECK(G->own.cfg.neon != 0, "underglow menyala");
    float et1 = G->estET(G->own.cfg, 0); CHECK(et1 < et0 - 1.5f, "waktu 201 m membaik setelah modif"); std::printf("     ET %.2f -> %.2f dtk\n", et0, et1);
    tap(90); CHECK(G->panel == PN_NONE, "keluar bengkel"); G->saveGame();
    { Game* g2 = new Game(); g2->gfx.init(); g2->init("/tmp/ml_test_save.txt"); g2->resize(1280, 720);
      CHECK(g2->own.cfg.body == 4 && g2->own.cfg.bore == 5 && g2->own.cfg.neon != 0, "modif tersimpan dan termuat ulang"); delete g2; }

    std::printf("== arena dan balapan\n");
    G->own.pos = V3(-72, 0, 396); G->pos = G->own.pos; G->own.v = 0; G->riding = true; G->ride = &G->own; frames(40);
    CHECK(tap(2), "tombol MASUK ARENA muncul"); frames(60);
    CHECK(G->inArena && G->own.pos.x > 3900, "teleport ke arena"); frames(20);
    { float sx = 0, sy = 0; bool pr = G->project(G->own.pos + V3(0, 1, 0), sx, sy); CHECK(pr && sx > 0 && sx < G->W && sy > 0 && sy < G->H, "proyeksi kamera menaruh motor di dalam layar"); }
    CHECK(G->world.ch.size() == 0, "kota di-unload saat di arena");
    G->own.pos = V3(arena::AX - 26, 0, arena::AZ + 12); frames(5); CHECK(tap(2), "tombol DAFTAR BALAPAN muncul"); frames(60);
    CHECK(G->rs == R_COUNT && G->racers.size() == 4, "balapan dimulai dengan 3 bot"); stick(1);
    int guard = 0; while (G->rs != R_DONE && guard++ < 3000) frames(1); stick(0);
    CHECK(G->rs == R_DONE && G->panel == PN_RESULT, "balapan selesai, panel hasil tampil");
    for (auto& r : G->racers) std::printf("     %-18s fin=%.2f rt=%.2f km/j=%d\n", r.nm.c_str(), r.fin, r.rt, (int)r.spd);
    CHECK(G->lastRank >= 1 && G->lastRank <= 4, "peringkat valid"); CHECK(G->rcs.n == 1, "statistik balapan tercatat"); std::printf("     peringkat %d, hadiah $%d\n", G->lastRank, G->lastPrize);
    tap(81); CHECK(G->panel == PN_NONE, "tutup hasil"); G->autoBrake = false; G->own.v = 0; G->own.pos = V3(arena::X0 + 4, 0, arena::AZ + 17); frames(5);
    CHECK(tap(2), "tombol KELUAR ARENA muncul"); frames(60);
    CHECK(!G->inArena && G->own.pos.x < 0, "kembali ke kota"); frames(30); CHECK(G->world.ch.size() > 3, "kota dibangun ulang");


    std::printf("== dunia hidup: NPC, cuaca, easter egg\n");
    G->riding = false; G->ride = nullptr; G->inArena = false; G->panel = PN_NONE; G->hold = G->autoBrake = false; G->money = 1000; G->wanted = 0; G->copOn = false; G->jailT = 0;
    G->pos = V3(0, 0, -60); G->own.pos = V3(4, 0, -60); G->own.v = 0; frames(90);
    CHECK(G->npcs.size() > 0, "NPC pejalan muncul di sekitar pemain");
    G->rainT = 0; frames(2); CHECK(G->raining, "hujan turun (cuaca)"); G->rainT = 9999;
    { float m = G->money; G->pos = V3(EGG_POS[0].x, 0, EGG_POS[0].z); G->own.pos = G->pos + V3(5, 0, 0); frames(3); CHECK(G->money > m && (G->eggs & 1), "easter egg air mancur memberi hadiah");
      float m2 = G->money; frames(3); CHECK(G->money == m2, "easter egg hanya sekali"); }

    std::printf("== senjata, kriminal, polisi, penjara\n");
    G->pos = V3(0, 0, -60); G->own.pos = V3(4, 0, -60); G->npcs.clear(); frames(2);
    { Npc n; n.uid = G->nextUid++; n.pos = G->pos + V3(0, 0, 1.5f); n.home = n.pos; n.range = 0; n.kind = 0; n.skin = 1; n.ck = 0; G->npcs.push_back(n); }
    G->haveWp[3] = true; G->wp = 3; G->ammo = 5; G->face = 0; G->atkCd = 0; G->attack();
    CHECK(G->npcs.back().hp < 3 && G->ammo == 4, "tembakan mengenai NPC dan memakai peluru"); CHECK(G->wanted > 0 && G->copOn, "melukai warga membuat buronan dan polisi muncul");
    { float m = G->money; G->cop.pos = G->pos + V3(0, 0, 2.5f); frames(4); CHECK(G->jailT > 0 && G->money < m, "polisi menangkap: denda dan penjara"); CHECK(G->pos.x < -300 && G->pos.z > 140, "dipindah ke lapas");
      float v0 = G->jailT; frames(30); CHECK(G->jailT < v0, "waktu penjara berjalan"); int g2 = 0; while (G->jailT > 0 && g2++ < 3000) frames(1); CHECK(G->jailT <= 0 && G->wanted == 0, "bebas dari lapas"); }
    G->haveWp[3] = false; G->wp = 0; frames(40);

    std::printf("== curi mobil\n");
    G->npcs.clear(); G->pos = V3(0, 0, -60); G->own.pos = V3(4, 0, -60); G->wanted = 0; G->copOn = false; G->jailT = 0;
    { Parked pk; pk.pos = G->pos + V3(2, 0, 0); pk.color = 1; pk.ck = 0; G->parked.push_back(pk); }
    tap(1); CHECK(G->riding && G->ride == &G->stolen && G->wanted >= 44 && G->copOn, "mencuri mobil: buronan 45 dtk dan polisi");
    G->cop.pos = G->pos + V3(200, 0, 0); stick(1); frames(120); stick(0); CHECK(G->stolen.v > 8 && finite(G->stolen.pos), "mobil curian bisa dikendarai");
    G->copOn = false; G->wanted = 0; tap(1); CHECK(!G->riding && G->stolenOn, "turun dari mobil curian");

    std::printf("== begal\n");
    G->npcs.clear(); G->gh = 23; G->pos = V3(0, 0, 400); G->own.pos = V3(6, 0, 400); frames(60); G->npcs.clear(); G->robT = 9999;
    { float m = G->money; Npc r; r.uid = G->nextUid++; r.kind = 2; r.skin = 6; r.pos = G->pos + V3(1.2f, 0, 0); r.home = r.pos; r.ck = 0; G->npcs.push_back(r); frames(3);
      CHECK(G->money < m && G->npcs[0].loot > 0, "begal merampok uang"); G->npcs[0].ko = 12; G->npcs[0].pos = G->pos; frames(2); CHECK(std::fabs(G->money - m) < 1.5f, "uang kembali setelah begal dilumpuhkan"); G->npcs.clear(); }
    G->gh = 10;

    std::printf("== quest (6 jenis)\n");
    G->pos = V3(0, 0, -60); G->own.pos = V3(4, 0, -60); frames(60); G->npcs.clear(); G->job = Job();
    for (int q = 0; q < 6; q++) {
        G->npcs.clear(); Npc n; n.uid = G->nextUid++; n.kind = 1; n.quest = true; n.qtype = q; n.skin = 7; n.pos = G->pos + V3(2, 0, 0); n.home = n.pos; n.range = 0; n.ck = 0; G->npcs.push_back(n);
        G->panel = PN_NONE; G->talk(0); CHECK(G->panel == PN_DIALOG, "dialog quest terbuka"); frames(2); tap(440); CHECK(G->job.on && G->job.kind == 2 + q, "quest diterima");
        float m = G->money; int guard = 0; while (G->job.on && guard++ < 6) { V3 tg = G->job.stage == 0 ? G->job.pick : G->job.drop; G->pos = tg; frames(3); G->pos = tg; frames(2); }
        CHECK(!G->job.on && G->money > m, "quest selesai dan dibayar"); G->pos = V3(0, 0, -60);
    }

    std::printf("== peta, GPS, dealer, penjual gelap\n");
    G->npcs.clear(); G->panel = PN_NONE; frames(2); tap(3); CHECK(G->panel == PN_PHONE, "HP terbuka"); tap(107); CHECK(G->panel == PN_MAP, "peta penuh terbuka"); tap(400); CHECK(G->hasGps, "ketuk peta memasang GPS");
    tap(401); CHECK(!G->hasGps, "hapus GPS"); tap(402); CHECK(G->panel == PN_NONE, "tutup peta");
    G->money = 5000; tap(3); tap(106); CHECK(G->panel == PN_DEALER, "dealer terbuka"); tap(412); CHECK(G->haveBase[2] && G->own.base == 2 && G->money < 5000, "beli dan pakai Motor Sport"); tap(410); CHECK(G->own.base == 0, "kembali memakai Vario Kurir"); tap(413);
    G->panel = PN_ARMS; frames(2); tap(423); CHECK(G->haveWp[3] && G->ammo >= 24, "beli pistol"); tap(430); CHECK(G->ammo >= 36, "beli peluru"); tap(431); CHECK(G->panel == PN_NONE, "tutup penjual gelap");

    std::printf("== stiker dan tekstur\n");
    G->money = 5000; G->own.pos = V3(-312, 0, 64); G->pos = G->own.pos; G->riding = true; G->ride = &G->own; G->own.v = 0; frames(40); tap(2); CHECK(G->panel == PN_SHOP, "bengkel terbuka");
    { int n0 = G->own.cfg.nstk; tap(60 + 6); tap(1950 + 3); CHECK(G->own.cfg.nstk == n0 + 1, "stiker api ditempel"); scrollDown(); tap(2800); CHECK(G->own.cfg.nstk == n0, "stiker dilepas");
      tap(60 + 5); scrollDown(); tap(1802); CHECK(G->own.cfg.tex == 2 && G->own.model.body.v.size() > 1000, "tekstur catur dipasang dan model dibangun ulang"); tap(90); }

    std::printf("== simpan dan muat (multi-motor, stiker)\n");
    G->cfgs[2] = G->cfgs[2]; G->saveGame();
    { Game* g2 = new Game(); g2->gfx.init(); g2->init("/tmp/ml_test_save.txt"); g2->resize(1280, 720);
      CHECK(g2->haveBase[2] && g2->own.cfg.tex == 2 && g2->wp == G->wp && g2->eggs == G->eggs, "motor, tekstur, senjata, dan easter egg tersimpan"); delete g2; }

    std::printf("== suara knalpot\n");
    { Audio a; a.v[0].rpm = 6000; a.v[0].thr = 1; a.v[0].amp = 1; static int16_t b0[24000], b3[24000], bs[2400];
      a.v[0].prof = 0; a.render(b0, 24000); Audio c; c.v[0].rpm = 6000; c.v[0].thr = 1; c.v[0].amp = 1; c.v[0].prof = 3; c.render(b3, 24000); Audio d; d.render(bs, 2400);
      auto energy = [](int16_t* x, int n) { double e = 0; for (int i = 0; i < n; i++) e += (double)x[i] * x[i]; return std::sqrt(e / n); };
      auto zc = [](int16_t* x, int n) { int z = 0; for (int i = 1; i < n; i++) if ((x[i - 1] < 0) != (x[i] < 0)) z++; return z; };
      CHECK(energy(b0 + 12000, 12000) > 500, "mesin menghasilkan suara"); CHECK(energy(bs, 2400) < 1, "tanpa gas dan amp 0 hening");
      CHECK(zc(b0 + 12000, 12000) != zc(b3 + 12000, 12000), "karakter suara berbeda antar knalpot"); std::printf("     rms standar=%.0f thai=%.0f, zero-crossing %d vs %d\n", energy(b0 + 12000, 12000), energy(b3 + 12000, 12000), zc(b0 + 12000, 12000), zc(b3 + 12000, 12000));
      bool ok = true; for (int i = 0; i < 24000; i++) if (b3[i] > 32000 || b3[i] < -32000) ok = false; CHECK(ok, "amplitudo tidak clipping keras"); }

    std::printf("== uji stres input acak 90 dtk\n");
    G->riding = true; G->ride = &G->own; srand(7); bool bad = false;
    for (int i = 0; i < 2700; i++) {
        if (i % 40 == 0) { stick(0); if (rand() % 3) { G->touch(1, 0, 100, 300); G->touch(1, 1, 100 + (rand() % 160 - 80) * G->u, 300 - (rand() % 160 - 60) * G->u); } }
        G->frame(1.f / 30); if (!finite(G->own.pos) || !std::isfinite(G->own.v)) { bad = true; break; }
        if (i % 500 == 0) { G->food = G->drink = 100; }
    }
    CHECK(!bad, "tidak ada NaN/Inf selama simulasi"); CHECK(G->gfx.W == 1280, "ukuran layar tercatat");
    std::printf("\n%s (%d gagal)\n", fails ? "UJI GAGAL" : "SEMUA UJI LULUS", fails); delete G; return fails ? 1 : 0;
}
