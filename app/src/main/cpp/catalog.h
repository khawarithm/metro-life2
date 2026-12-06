// Katalog modifikasi motor (port dari bike-catalog.js). Angka bisa disetel di sini.
#pragma once
#include <cstdint>
#include <cmath>

struct Part { const char* n; int p; float ma, mv, mt; const char* d; };
enum { B_ORI, B_TEL, B_THAI, B_VIET, B_DRAG, B_KARBON };
enum { E_ORI, E_SLIP, E_FF, E_THAI, E_TI, E_DRAG };
enum { W_MAG, W_JARI, W_RACING };

static const Part BODY[6] = {
    {"SKUTER ORIGINAL", 0, 1, 1, 1, "Bodi penuh + box kurir"},
    {"BODY DICOPOT", 80, 1.07f, 1.02f, 1.02f, "Rangka dan mesin terlihat, ringan"},
    {"THAILOOK SAWASDEE", 350, 1.03f, 1.04f, 1.03f, "Rendah, panjang, ramping"},
    {"VIET STYLE SAIGON X", 420, 1.04f, 1.04f, 1.03f, "Underbone sport moncong tajam"},
    {"DRAG STRETCH KOBRA", 600, 1.06f, 1.05f, 1.04f, "Gaya motor drag, jok panjang"},
    {"BODY KARBON SERAT X", 900, 1.10f, 1.06f, 1.04f, "Fairing sport, paling ringan"}};
static const Part FRAME[3] = {
    {"RANGKA STANDAR", 0, 1, 1, 1, "Bawaan pabrik"},
    {"CHROMOLY RINGAN", 250, 1.04f, 1.01f, 1, "Lebih ringan dan kuat"},
    {"SWINGARM PANJANG", 300, 1, 1.03f, 1.04f, "Roda belakang lebih mundur"}};
static const Part WHEEL[3] = {
    {"PELEK MAG 5 JARI", 0, 1, 1, 1, "Bawaan"},
    {"PELEK JARI-JARI", 90, 1.01f, 1, 1, "Kawat tipis ala motor drag"},
    {"PELEK RACING 7 JARI", 220, 1.02f, 1.01f, 1, "Forged ramping"}};
static const Part EXH[6] = {
    {"KNALPOT STANDAR", 0, 1, 1, 1, "Senyap"},
    {"SLIP-ON RAHAYU", 110, 1.02f, 1.01f, 1, "Suara bulat halus"},
    {"BRONG TORNADO FF", 180, 1.04f, 1.02f, 1.03f, "Kencang dan nyetor"},
    {"THAI PIPE MR-9", 260, 1.05f, 1.03f, 1.05f, "Cempreng ala Thailand"},
    {"TITANIUM SAKTI RX", 520, 1.07f, 1.05f, 1.06f, "Ujung biru bakar"},
    {"DRAG CANNON SAMBAR", 900, 1.09f, 1.07f, 1.08f, "Menggelegar"}};
static const Part BORE[6] = {
    {"SILINDER STANDAR", 0, 1, 1, 1, ""},       {"BORE UP STAGE 1", 120, 1.06f, 1.02f, 1.04f, ""},
    {"BORE UP STAGE 2", 300, 1.13f, 1.04f, 1.09f, ""}, {"BORE UP STAGE 3", 650, 1.22f, 1.07f, 1.15f, ""},
    {"BORE UP STAGE 4", 1200, 1.32f, 1.10f, 1.22f, ""}, {"BIG BORE ROKET ST5", 2200, 1.45f, 1.14f, 1.30f, ""}};
static const int BORE_CC[6] = {0, 15, 40, 65, 90, 125};
static const Part TUNE[4] = {
    {"TUNE STANDAR", 0, 1, 1, 1, ""},          {"CDI RACING", 90, 1.02f, 1.03f, 1, ""},
    {"PORTING + KEM RACING", 320, 1.04f, 1.06f, 1.05f, ""}, {"ECU PROGRAMMABLE", 800, 1.06f, 1.10f, 1.08f, ""}};
constexpr int NEON_PRICE = 120;

struct Base { const char* nm; float pw; int cc; };
static const Base BASE[3] = {{"VARIO KURIR", 1.0f, 125}, {"MOTOR MATIC", 0.85f, 110}, {"MOTOR SPORT", 1.3f, 150}};

// Stiker (piksel dari font / bitmap) dan tekstur bodi (pola dekal)
enum { S_KURIR, S_MR, S_NO1, S_API, S_PETIR, S_BINTANG, S_THAI, S_VIET, S_TURBO, S_DRAG, S_N };
static const char* const STK_NAME[S_N] = {"METRO KURIR", "MAMAT RACING", "NOMOR 1", "API", "PETIR", "BINTANG", "THAILOOK", "VIET STYLE", "TURBO", "DRAG KING"};
static const char* const STK_SLOT[3] = {"SISI", "DEPAN", "BELAKANG"};
static const char* const TEX_NAME[4] = {"POLOS", "GARIS BALAP", "KOTAK CATUR", "API"};
static const int TEX_PRICE[4] = {0, 30, 40, 80};
constexpr int STK_PRICE = 15, STK_MAX = 6;
struct Stk { int d = 0, slot = 0; uint32_t c = 0xffffff; };

// Konfigurasi satu motor: komponen terpasang, warna per bagian, dan kepemilikan (bitmask)
struct BikeCfg {
    int body = 0, frame = 0, exh = 0, bore = 0, tune = 0, wheel = 0;
    bool box = true; uint32_t neon = 0;                       // neon 0 = mati
    uint32_t col[6] = {0x1faa59, 0x23262c, 0x8a8f96, 0xe8e8e8, 0x16171b, 0xc9ced4};   // body, rangka, knalpot, pelek, jok, kaki
    uint32_t oBody = 1, oFrame = 1, oExh = 1, oBore = 1, oTune = 1, oWheel = 1; bool oNeon = false;
    Stk stk[STK_MAX]; int nstk = 1; int tex = 0; uint32_t texCol = 0xffffff, oTex = 1;
    BikeCfg() { stk[0].d = S_KURIR; }
};
enum { C_BODY, C_FRAME, C_EXH, C_RIM, C_SEAT, C_FORK };

struct Stats { float pw, ma, mv, mt; int cc; };
inline Stats bikeStats(const BikeCfg& c, int base) {
    const Part* ps[6] = {&BODY[c.body], &FRAME[c.frame], &EXH[c.exh], &BORE[c.bore], &TUNE[c.tune], &WHEEL[c.wheel]};
    Stats s{BASE[base].pw, 1, 1, 1, BASE[base].cc + BORE_CC[c.bore]};
    for (auto* p : ps) { s.ma *= p->ma; s.mv *= p->mv; s.mt *= p->mt; }
    if (c.box) s.ma *= .97f;
    return s;
}

// Bot balap
struct BotDef { const char* nm; int base; int tier; BikeCfg cfg; uint32_t helm; };
inline BikeCfg mkcfg(int body, int exh, int bore, int tune, int frame, int wheel, uint32_t col, uint32_t rim, uint32_t neon) {
    BikeCfg c; c.body = body; c.exh = exh; c.bore = bore; c.tune = tune; c.frame = frame; c.wheel = wheel; c.box = false; c.neon = neon;
    c.col[C_BODY] = col; c.col[C_RIM] = rim; return c;
}
static const BotDef BOTS[6] = {
    {"JONI SI ORI", 0, 1, mkcfg(B_ORI, E_ORI, 0, 0, 0, W_MAG, 0x2e8b57, 0xc9ced4, 0), 0x2e8b57},
    {"BANG UCUP", 1, 1, mkcfg(B_ORI, E_SLIP, 0, 0, 0, W_MAG, 0x2c6fbb, 0xc9ced4, 0), 0xe8e8e8},
    {"DEDI THAILOOK", 0, 2, mkcfg(B_THAI, E_THAI, 2, 1, 0, W_RACING, 0xe0a800, 0xff7a1a, 0xff3df0), 0x222222},
    {"KEVIN SAIGON", 2, 3, mkcfg(B_VIET, E_TI, 2, 2, 0, W_RACING, 0xd62828, 0x9b30ff, 0x3d7bff), 0xffffff},
    {"CAK SLAMET KOBRA", 0, 3, mkcfg(B_DRAG, E_FF, 4, 2, 2, W_JARI, 0xf4f4f6, 0x39ff14, 0), 0xffdd00},
    {"MAMAT JR (BOS)", 2, 4, mkcfg(B_KARBON, E_DRAG, 4, 3, 1, W_RACING, 0x111418, 0xff2a2a, 0xff2a2a), 0xff2a2a}};
static const int PRIZE[3] = {1000, 300, 150};            // juara 1, 2, 3 (1 "k" = $1 pada skala uang game)
