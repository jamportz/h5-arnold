// dandelion.h -- a dandelion clock: a dimpled head, a seed on a thread in every dimple, and on every thread a parasol of hairs.
#pragma once
#include "knit.h"
namespace h5 {
struct Clock {
    int seeds = 170, hairs = 96; uint32_t seed = 3; V3 bare{0, 0, 0}; float gone = 0;      // seeds facing `bare` have flown: gone 0 none, 1 half the head
    void one(V3 o, V3 ax, uint32_t id, Strands& fluff, Strands& nut, float open = 1) const {
        Rng R(seed, 7, id); V3 X = any_perp(ax), Y = cross(ax, X); const float L = R(1.06f, 1.24f); V3 lean = (X * R.n() + Y * R.n()) * 0.035f, top = o + ax * (0.34f + L) + lean * 2.f;
        nut.begin(); for (int k = 0; k <= 8; k++) { float t = k / 8.f; nut.add(o + ax * (0.34f * t), 0.010f + 0.036f * std::pow(std::sin(kPi * std::min(1.f, t * 0.93f + 0.05f)), 0.8f), t, R.s * 2.3e-10f); }
        fluff.begin(); for (int k = 0; k <= 8; k++) { float t = k / 8.f; fluff.add(mix(o + ax * 0.33f, top, t) + lean * std::sin(kPi * t) * 1.5f, 0.0042f - 0.0012f * t, t, 0.2f); }
        for (int h = 0; h < hairs; h++) {
            float a = kTau * (h + R(-0.35f, 0.35f)) / hairs, el = R(0.10f, 0.62f) * open + (1 - open) * 1.25f, len = R(0.58f, 0.74f); V3 out = X * std::cos(a) + Y * std::sin(a), d = normalize(out * std::cos(el) + ax * std::sin(el)); float sag = R(-0.05f, 0.10f), id2 = R(); fluff.begin();
            for (int k = 0; k <= 7; k++) { float t = k / 7.f; fluff.add(top + d * (len * t) + ax * (0.11f * t * t + sag * t * t) , 0.0019f * (1 - 0.72f * t), t, id2); }
            if (h % 2 == 0) for (int b = 0; b < 5; b++) { float t = R(0.25f, 0.95f); V3 p = top + d * (len * t) + ax * ((0.11f + sag) * t * t), q = normalize(d * 0.8f + R.dir() * 0.8f); fluff.begin(); for (int k = 0; k <= 3; k++) fluff.add(p + q * (0.030f * k / 3), 0.0009f * (1 - 0.6f * k / 3), t, id2); }      // barbs, which are what catch the light
        }
    }
    void head(V3 o, V3 up, Strands& fluff, Strands& nut, Strands& green) const {
        V3 X = any_perp(up), Y = cross(up, X); for (int i = 0; i < seeds; i++) {
            float z = 1 - 1.86f * (i + 0.5f) / seeds, a = i * 2.39996f, r = std::sqrt(1 - z * z); V3 d = X * (r * std::cos(a)) + Y * (r * std::sin(a)) + up * z; Rng R(seed, 2, i); d = normalize(d + R.dir() * 0.06f);
            if (gone > 0 && dot(d, normalize(bare)) > 1 - gone + R(-0.18f, 0.18f)) continue; one(o + d * 0.40f, d, uint32_t(i), fluff, nut);
        }
        for (int i = 0; i < 26; i++) { Rng R(seed, 9, i); float a = kTau * (i + R(-0.3f, 0.3f)) / 26; V3 d = X * std::cos(a) + Y * std::sin(a); green.begin(); for (int k = 0; k <= 8; k++) { float t = k / 8.f; green.add(o - up * (0.34f + 0.95f * t * t * R(0.9f, 1.1f)) + d * (0.20f + 0.42f * std::sin(t * 2.2f)), 0.055f * (1 - 0.8f * t * t), t, R()); } }      // the leaves under it, folded back
    }
};
}  // namespace h5
