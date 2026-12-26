// iris.h -- fibres: a list of strands with a radius at each point, and H5's iris, which is a muscle: strands from a ring at the pupil to the rim.
#pragma once
#include "vec.h"
namespace h5 {
struct Strands {                    // strands of points, each point with its radius and two numbers for the shader (a tint, a mask)
    std::vector<V3> P; std::vector<float> r, a, b; std::vector<uint32_t> n;
    void begin() { n.push_back(0); }
    void add(V3 p, float rad, float u = 0, float v = 0) { P.push_back(p); r.push_back(rad); a.push_back(u); b.push_back(v); n.back()++; }
    void append(const Strands& s) { P.insert(P.end(), s.P.begin(), s.P.end()); r.insert(r.end(), s.r.begin(), s.r.end()); a.insert(a.end(), s.a.begin(), s.a.end()); b.insert(b.end(), s.b.begin(), s.b.end()); n.insert(n.end(), s.n.begin(), s.n.end()); }
};

// Three layers. At the back straight fibres, close together; over them bundles that part and join again and leave hollows between them; and
// round the pupil a ruff of short ones, the muscle that closes it. a: 0 at the pupil to 1 at the rim; b: a number for each strand.
inline Strands iris(float pupil, float rim, int strands, uint32_t seed) {
    Strands S; const float mid = mix(pupil, rim, 0.40f);
    auto z = [&](float r, float lift) { float t = (r - pupil) / (rim - pupil); return 2.42f - 0.42f * t + 0.16f * gauss(r - mid, 0.28f) * lift - 0.10f * gauss(t, 0.10f); };
    for (int i = 0; i < strands; i++) {                                    // the back
        Rng R(seed, 1, i); float a0 = kTau * (i + R(-0.5f, 0.5f)) / strands, id = R(), am = R(0.004f, 0.016f), ph = R(0, kTau), rad = R(0.011f, 0.019f); S.begin();
        for (int k = 0; k <= 22; k++) { float t = k / 22.f, r = mix(pupil + 0.03f, rim, t), a = a0 + am * std::sin(ph + t * 9) * (0.4f + t); S.add({r * std::cos(a), r * std::sin(a), z(r, 0.4f) - 0.12f + 0.02f * std::sin(ph + 13 * t)}, rad * (0.7f + 0.5f * t), t, id); }
    }
    const int bundles = std::max(12, strands / 16);
    for (int i = 0; i < bundles; i++) for (int side = 0; side < 2; side++) {      // the front: bundles that swing to a neighbour and back
        Rng B(seed, 2, i * 2 + side); float a0 = kTau * (i + 0.5f * side + B(-0.18f, 0.18f)) / bundles, sw = (side ? -1 : 1) * kTau / bundles * B(0.35f, 0.75f), at = B(0.35f, 0.65f), lift = B(0.5f, 1.25f), start = B(0.0f, 0.22f), id = B();
        const int nf = 11; for (int f = 0; f < nf; f++) {
            Rng R(seed, 3 + side, i * nf + f); float o = (f - nf / 2) * 0.0115f, ox = R(-0.006f, 0.006f), oz = R(-0.05f, 0.05f), rad = R(0.010f, 0.017f), ph = R(0, kTau); S.begin();
            for (int k = 0; k <= 26; k++) {
                float t = mix(start, 1, k / 26.f), r = mix(pupil + 0.05f, rim, t), bend = sw * gauss(t - at, 0.21f), spread = (0.55f + 0.9f * t) * (1 + 0.8f * smooth(0.75f, 1, t));
                float a = a0 + bend + (o + ox) * spread * 2.2f / r * 1.9f + 0.004f * std::sin(ph + 11 * t); S.add({r * std::cos(a), r * std::sin(a), z(r, lift) + oz * (0.5f + 0.5f * t) + 0.03f}, rad, t, mix(id, R.s * 2.3e-10f, 0.25f));
            }
        }
    }
    const int ruff = strands; for (int i = 0; i < ruff; i++) {             // the ruff
        Rng R(seed, 5, i); float a0 = kTau * (i + R(-0.4f, 0.4f)) / ruff, len = R(0.16f, 0.40f), id = R(), rad = R(0.012f, 0.020f), lean = R(-0.02f, 0.02f); S.begin();
        for (int k = 0; k <= 10; k++) { float t = k / 10.f, r = pupil - 0.035f + len * t, a = a0 + lean * t; S.add({r * std::cos(a), r * std::sin(a), 2.36f + 0.09f * std::sin(kPi * std::min(1.f, t * 1.15f)) - 0.06f * (1 - t) + 0.05f * t}, rad * (1 - 0.45f * t), -0.15f * (1 - t), id); }
    }
    return S;
}
}  // namespace h5
