// muscle.h -- a woven muscle: flat strands braided over a soft core, thick in the middle and drawn in to a ferrule at each end, as in the
// pneumatic and polymer muscles in laboratories today, only finer. Also plain bundles (tendons, cables).
#pragma once
#include "knit.h"
namespace h5 {
struct Muscle {
    int carriers = 12;             // strands going each way round
    int per = 7;                   // fibres side by side in a strand
    float angle = 32;              // how steeply they wind, in degrees from the muscle's length
    float fill = 0.92f;            // how much of the surface they cover
    float neck = 0.42f;            // how thin it is where it meets a ferrule, to its belly
    float belly = 0.5f;            // where along it the belly is
    uint32_t seed = 1; float detail = 1;
    // path.r holds the belly's radius
    void braid(const Path& path, Strands& out) const {
        const int n = 260; auto F = path.frames(n, V3(1, 0.1f, 0.2f)); std::vector<float> R(n), Th(n), L(n); float len = 0;
        for (int i = 0; i < n; i++) { float t = i / float(n - 1), u = t < belly ? 0.5f * t / belly : 0.5f + 0.5f * (t - belly) / (1 - belly), s = std::max(0.f, std::sin(kPi * u)); R[i] = path.rad(t) * mix(neck, 1, std::pow(s, 0.85f)); if (i) len += length(F[i].o - F[i - 1].o); L[i] = len; Th[i] = i ? Th[i - 1] + (L[i] - L[i - 1]) * std::tan(angle * kPi / 180) / (0.5f * (R[i] + R[i - 1])) : 0; }
        for (int dir = 0; dir < 2; dir++) for (int k = 0; k < carriers; k++) for (int f = 0; f < per; f++) {
            Rng G(seed, dir * 1000 + k, f); float sd = dir ? -1 : 1, off = (f - (per - 1) * 0.5f) / per, id = G(), wob = G(0, kTau); out.begin();
            const int m = std::max(40, int(len * 26 * detail)); for (int q = 0; q <= m; q++) {
                float x = q / float(m) * (n - 1); int i = std::min(int(x), n - 2); float s = x - i, r = mix(R[i], R[i + 1], s), th = mix(Th[i], Th[i + 1], s), wide = kTau / carriers * fill, fr = 0.5f * r * std::cos(angle * kPi / 180) * wide / per * 1.04f;
                float a = sd * th + kTau * k / carriers + off * wide, over = sd * std::cos(carriers * th) * 0.95f, h = over / (1 + 0.55f * std::fabs(over)) * 1.35f; V3 o = mix(F[i].o, F[i + 1].o, s), X = mix(F[i].x, F[i + 1].x, s), Y = mix(F[i].y, F[i + 1].y, s);
                out.add(o + (X * std::cos(a) + Y * std::sin(a)) * (r + fr * h + 0.12f * fr * std::sin(wob + 0.7f * q)), fr * (0.92f + 0.1f * G()), q / float(m), id);
            }
        }
    }
    static void bundle(const Path& path, int count, float twist, uint32_t seed, Strands& out, float detail = 1) {      // count fibres lying together, twisted a little
        const int n = 120; auto F = path.frames(n, V3(1, 0.1f, 0.2f)); for (int f = 0; f < count; f++) { Rng G(seed, 3, f); float rr = std::sqrt((f + 0.5f) / count), a0 = f * 2.39996f, id = G(); out.begin(); for (int i = 0; i < n; i++) { float t = i / float(n - 1), r = path.rad(t), a = a0 + twist * t * kTau, fr = r * std::sqrt(0.75f / count); out.add(F[i].o + (F[i].x * std::cos(a) + F[i].y * std::sin(a)) * std::max(0.f, r - fr) * rr, count == 1 ? r : fr, t, id); } }
    }
};
}  // namespace h5
