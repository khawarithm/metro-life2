#include <algorithm>
#include "audio.h"
#include <cmath>

namespace {
struct Prof { float oct, lp, dist, gain, h2; };
// indeks = knalpot: standar, slip-on, brong, thai pipe, titanium, drag cannon
const Prof PROF[6] = {{1.f, 1300, 2, .30f, .25f}, {1.f, 1900, 3, .36f, .35f}, {1.f, 2800, 7, .46f, .55f}, {1.5f, 4200, 9, .46f, .80f}, {1.25f, 5200, 5, .44f, .60f}, {.75f, 2600, 14, .60f, .50f}};
const float POPCH[6] = {0, 0, .25f, .18f, .08f, .60f};
}

void Audio::render(int16_t* out, int frames) {
    for (int i = 0; i < frames; i++) out[i] = 0;
    if (!on.load()) return;
    static float mixbuf[4096]; int done = 0;
    while (done < frames) {
        int n = std::min(frames - done, 4096); for (int i = 0; i < n; i++) mixbuf[i] = 0;
        for (int k = 0; k < VOICES; k++) {
            St& s = st[k]; VoiceParams& vp = v[k]; float tAmp = vp.amp.load(), tRpm = vp.rpm.load(), tThr = vp.thr.load();
            int pi = vp.prof.load(); if (pi < 0 || pi > 5) pi = 0; const Prof& p = PROF[pi];
            if (tAmp < .001f && s.amp < .001f) continue;
            if (vp.pops.load() > 0 && (s.rng = s.rng * 1664525u + 1013904223u, (s.rng >> 8) / 16777216.f < POPCH[pi])) s.popE = 1;
            if (vp.pops.load() > 0) vp.pops.fetch_sub(1);
            for (int i = 0; i < n; i++) {
                s.rpm += (tRpm - s.rpm) * .0006f; s.thr += (tThr - s.thr) * .0008f; s.amp += (tAmp - s.amp) * .0010f;
                float f = std::max(20.f, s.rpm / 60.f * p.oct) / RATE;
                s.ph[0] += f; s.ph[1] += f * 2.005f; s.ph[2] += f * .5f; for (float& ph : s.ph) ph -= std::floor(ph);
                float saw = 2 * s.ph[0] - 1, sq = s.ph[1] < .5f ? 1.f : -1.f, tri = 4 * std::fabs(s.ph[2] - .5f) - 1;
                float x = .55f * saw + p.h2 * .5f * sq + .45f * tri;
                float fc = p.lp * (.5f + s.rpm / 11000.f * .9f) * (.8f + s.thr * .4f), a = 1 - std::exp(-2 * 3.14159f * fc / RATE);
                s.lp += a * (x - s.lp);
                float y = std::tanh(s.lp * (1 + p.dist * .25f)) * p.gain * (.28f + s.thr * .72f) * s.amp;
                if (s.popE > .001f) { s.rng = s.rng * 1664525u + 1013904223u; float nz = ((s.rng >> 8) / 16777216.f - .5f) * 2; y += (nz - s.nz) * s.popE * .6f; s.nz = nz; s.popE *= .9985f; }
                mixbuf[i] += y;
            }
        }
        for (int i = 0; i < n; i++) { float y = mixbuf[i] * .8f; y = y > 1 ? 1 : y < -1 ? -1 : y; out[done + i] = (int16_t)(y * 30000); }
        done += n;
    }
}

#ifndef __ANDROID__
bool Audio::start() { return true; }
void Audio::stop() {}
#endif
