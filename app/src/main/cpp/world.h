// Dunia kota berbasis chunk 48x48 m (port dari world/chunks + districts): zona, bangunan, tabrakan, bengkel, gerbang arena, arena drag
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "gfx.h"

constexpr float CS = 48.f, ROADW = 10.f;
constexpr int XW = 12, ZN = -7, ZS = 12;
enum Zone { Z_CORE, Z_RES, Z_IND, Z_SLUM, Z_BEACH };
enum PoiType { P_WARUNG, P_RESTO, P_SPBU, P_HOME, P_HOSPITAL, P_BENGKEL, P_GATE, P_ARMS, P_JAIL };
struct Box { float x0, x1, z0, z1; };
struct Poi { int type; float x, z; };
struct Label { V3 p; std::string t; };

inline bool inW(int cx, int cz) { return cx >= -XW && cx <= XW && cz >= ZN && cz <= ZS; }
Zone zoneOf(int cx, int cz);
bool isRiver(int cx, int cz);                        // baris sungai (lot dalam berair, jalan di tepi tetap bisa dilalui)
bool poiOfChunk(int cx, int cz, Poi& out);          // titik layanan chunk tanpa membangun chunk (untuk peta)
static const V3 EGG_POS[3] = {{120, 0, 72}, {72, 0, 26}, {-237.5f, 0, -237.5f}};   // air mancur, kucing oren, kerbau
const char* zoneName(Zone z);

struct Chunk { int cx = 0, cz = 0; Gpu lit, emis, glow; std::vector<Box> bx; std::vector<Poi> poi; std::vector<Label> lb; };

// Arena drag di koordinat jauh di luar kota (x=4000, z=4008): lintasan lurus 201 m, 4 lajur
namespace arena {
constexpr float AX = 4000, AZ = 4008, LEN = 201, FIN = AX + LEN, X0 = 3935, X1 = 4331;
constexpr float LANE[4] = {-4.5f, -1.5f, 1.5f, 4.5f};
inline bool inside(float x) { return x > 3000; }
}

struct World {
    Gfx* gfx = nullptr;
    std::unordered_map<long long, Chunk> ch;
    Gpu sea, ground, aStatic, aEmis, aGlow, lampOn[4], lampOff[4];
    std::vector<Box> aBx; std::vector<Label> aLb; bool arenaBuilt = false;
    void init(Gfx* g);
    void update(V3 center, int maxBuild);                    // muat/buang chunk di sekitar pemain
    void draw(V3 eye, float night, int lamps);               // lamps: 0-3 amber menyala, 4 = hijau
    bool push(V3& p, float r);                               // dorong keluar dari kotak tabrakan
    bool poiNear(V3 p, float r, Poi& out) const;
    void labelsNear(V3 p, float r, std::vector<Label>& out) const;
    void buildArena();
    void reset();                                            // buang semua chunk (game baru)
};
