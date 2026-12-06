// Logika game METRO LIFE (C++): fisika, kebutuhan, order, NPC, kriminal/polisi/penjara, quest, cuaca, peta/GPS, dealer, bengkel, arena + balapan, UI sentuh
#pragma once
#include <functional>
#include <string>
#include <unordered_set>
#include <vector>
#include "audio.h"
#include "bike.h"
#include "gfx.h"
#include "world.h"

struct Bike {
    V3 pos; float h = 0, v = 0, fuel = 100, lean = 0, wl = 0, spin = 0, rpm = 1500; int g = 1; bool autoG = true;
    BikeCfg cfg; int base = 0; Stats st{1, 1, 1, 1, 125}; BikeModel model; Gpu body, wh[2], glow; bool ready = false;
    int type = 0;            // 0 motor, 1 mobil, 2 mobil polisi (model bersama, tidak dibebaskan)
};
struct Job { bool on = false; int kind = 0, stage = 0; V3 pick, drop; float t = 0, limit = 0, pay = 0; std::string title; int npc = -1; };
struct Racer { bool me = false; std::string nm; Bike* b = nullptr; float rt = -1, fin = -1, spd = 0; bool dnf = false; };
struct Npc { int uid = 0; V3 pos, home; float h = 0, dir = 1, ko = 0, hp = 3, flee = 0, range = 8, loot = 0, talkCd = 0; int kind = 0, skin = 0, qtype = 0; bool axisX = false, quest = false, alive = true; long long ck = 0; };   // kind: 0 pejalan, 1 pemberi quest, 2 begal
struct Parked { V3 pos; float h = 0; int color = 0; long long ck = 0; };
enum Panel { PN_NONE, PN_PHONE, PN_SHOP, PN_HOME, PN_FOOD, PN_RESULT, PN_DEALER, PN_ARMS, PN_DIALOG, PN_MAP };
enum RaceState { R_IDLE, R_STAGE, R_COUNT, R_RUN, R_COOL, R_DONE };

struct Game {
    Gfx gfx; World world; Audio audio; std::string savePath;
    int W = 1280, H = 720; float u = 2;                      // u = skala UI (H/360)

    // ---- input sentuh ----
    struct Ptr { bool on = false; int role = 0, btn = -1; float x = 0, y = 0, sx = 0, sy = 0; };
    Ptr ptr[8]; float jx = 0, jy = 0, tapX = 0, tapY = 0; bool run = false;
    struct Btn { int id; float x, y, w, h; };
    std::vector<Btn> btns, btnsNext; int clicked = -1; float scroll = 0, scrollMax = 0;
    void touch(int id, int action, float x, float y);

    // ---- pemain & kendaraan ----
    V3 pos; float face = 0, camYaw = 0, dragT = 0; bool riding = false; Bike own; Bike* ride = nullptr;
    Bike& D() { return ride ? *ride : own; }               // kendaraan yang sedang dikendarai (atau motor milik)
    float money = 100, food = 100, drink = 100, sleepv = 100, gh = 8, saveT = 0, toastT = 0; std::string toast;
    int appLevel = 0, combo = 0; Job job; Gpu beam[3]; Gpu rider;
    struct RaceStats { int n = 0, w = 0; float best = 0; int earn = 0; } rcs;

    // ---- panel, bengkel ----
    Panel panel = PN_NONE; int tab = 0, stkSlot = 0; uint32_t stkCol = 0xffffff; float fade = 0; int fadePhase = 0; std::function<void()> fadeMid;
    // ---- arena & balapan ----
    bool inArena = false; V3 retPos; float retH = 0; RaceState rs = R_IDLE; float rt = 0; bool hold = false, autoBrake = false;
    Bike bots[3]; std::vector<Racer> racers; Racer* me = nullptr; float finishWait = 0; int lastRank = 0, lastPrize = 0; int treeN = 0;
    std::string rcMsg, rcSub; float rcMsgT = 0;

    // ---- dunia hidup: NPC, kriminal, senjata, polisi, penjara ----
    std::vector<Npc> npcs; std::vector<Parked> parked; std::unordered_set<long long> spawned; Gpu npcG[8], carG[6], copG, copR, copB, ufoG;
    Bike stolen; bool stolenOn = false, stolenCrime = false; Bike cop; bool copOn = false;
    int wp = 0, ammo = 0; bool haveWp[4] = {true, false, false, false}; float atkCd = 0, flashT = 0;
    float wanted = 0, heat = 0, jailT = 0, robT = 20; int jailDays = 0;
    // ---- cuaca, easter egg, GPS, dealer ----
    bool raining = false; float rainT = 70; int eggs = 0; bool hasGps = false; V3 gps; bool haveBase[3] = {true, false, false}; BikeCfg cfgs[3]; bool soundOn = true;
    std::string dlgText; int dlgNpc = -1, nextUid = 1; float tAnim = 0, prevThr = 0; int ctxNpc = -1;

    // ---- siklus hidup ----
    void init(const std::string& save);
    void resize(int w, int h);
    void frame(float dt);
    void saveGame(); void loadGame();

    // ---- inti ----
    void newGame();
    void update(float dt);
    void render();
    void drawUI(float dt);
    void say(const std::string& s) { toast = s; toastT = 3.2f; }
    float night() const;
    void rebuild(Bike& b, bool rider, uint32_t shirt = 0, uint32_t helm = 0);
    void drawBike(Bike& b, V3 eye);
    void drive(Bike& b, float iy, float dt);
    float estET(const BikeCfg& c, int base);
    void stepBike(Bike& b, float steer, float thr, float dt);
    void startFade(const std::function<void()>& mid);
    void newJob(int kind); void jobTick(float dt);
    void faint();
    void enterArena(); void leaveArena(bool quick); void registerRace(); void setupRace(); void raceTick(float dt); void finishRace(); void cleanupRace();
    bool project(V3 p, float& sx, float& sy) const;

    // ---- ext.cpp: NPC, kriminal, polisi, penjara, quest, cuaca, easter egg, GPS, dealer, suara ----
    void initExt(); void extUpdate(float dt); void extDraw(V3 eye); void extNewGame();
    void spawnChunkLife(); void updateNpcs(float dt); void updateCop(float dt); void updateRobbers(float dt); void updateAudio(float dt);
    void attack(); void cycleWeapon(); void crime(int w); void arrest(); void spawnCop();
    void tryEnterExit(); void talk(int idx); void startQuest(int idx); void questTick(float dt);
    void switchBase(int b); bool nearEgg(int& which);
    // ---- UI ----
    M4 vpMat; V3 camEye;
    bool btn(int id, float x, float y, float w, float h, const std::string& label, bool on = false, float r = .1f, float g = .16f, float b = .22f);
    void bar(float x, float y, float w, float h, float f, float r, float g, float b);
    void ctxAction(std::string& label, int& kind);
    void panelPhone(); void panelHome(); void panelFood(); void panelShop(); void panelResult(); void panelDealer(); void panelArms(); void panelDialog(); void panelMap();
    void drawRain(); void drawJailOverlay();
    void shopRow(int id, float x, float y, float w, const std::string& a, const std::string& tag, bool on);
    bool buyPart(uint32_t& owned, int idx, int price, const char* name);
};
