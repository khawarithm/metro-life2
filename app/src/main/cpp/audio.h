// Suara mesin dan knalpot sintetis (tanpa berkas audio). Karakter suara mengikuti knalpot yang dipasang.
// Game menulis parameter (rpm, gas, volume, knalpot) lewat atomic; thread audio memanggil render().
#pragma once
#include <atomic>
#include <cstdint>

struct VoiceParams { std::atomic<float> rpm{1500}, thr{0}, amp{0}; std::atomic<int> prof{0}, pops{0}; };

struct Audio {
    static constexpr int RATE = 24000, VOICES = 4;
    VoiceParams v[VOICES]; std::atomic<bool> on{true};
    void render(int16_t* out, int frames);          // mono 16-bit
    bool start(); void stop();                       // backend Android (AAudio); di host tidak melakukan apa-apa
    void pop(int voice) { v[voice].pops.fetch_add(1); }
private:
    struct St { float ph[3] = {0, 0, 0}, lp = 0, rpm = 1500, thr = 0, amp = 0, popE = 0, nz = 0; uint32_t rng = 12345; } st[VOICES];
    void* stream = nullptr;
};
