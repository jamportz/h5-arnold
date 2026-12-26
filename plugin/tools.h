// tools.h -- other hands for the same wrist. Each in a hand's frame: 0 the wrist, y to the fingers, z out of the palm.
#pragma once
#include "sdf.h"
#include "iris.h"
namespace h5 {
struct Tools {
    static float collar(V3 p, float R, float L, float r1) {      // what each of them grows out of: white, turned, narrowing to its work
        const float r = length(p.x, p.z), y = p.y; float d = round_inter(r - mix(R, r1, smooth(0.18f * L, 0.98f * L, y)), std::fabs(y - 0.5f * L) - 0.5f * L, 0.22f); return line(d, r - R, y - 0.42f, 0.022f, 0.06f, 0.03f) * 0.85f;
    }
    static float path2(float x, float y, const V2* q, const float* w, int n) { float d = 1e9f; for (int i = 0; i + 1 < n; i++) { const float ax = q[i].x, ay = q[i].y, bx = q[i + 1].x - ax, by = q[i + 1].y - ay, t = sat(((x - ax) * bx + (y - ay) * by) / (bx * bx + by * by)); d = smin(d, length(x - ax - bx * t, y - ay - by * t) - mix(w[i], w[i + 1], t), 0.5f); } return d; }
    static float jaw(V3 p, char what) {                       // a firm hand: two broad jaws, ribbed rubber on the side that holds
        const float x = std::fabs(p.x); static const V2 a[5] = {{1.3f, 2.6f}, {3.9f, 4.6f}, {4.9f, 8.2f}, {4.3f, 12.0f}, {2.9f, 14.6f}}; static const float w[5] = {1.05f, 1.0f, 0.85f, 0.72f, 0.55f}; static const V2 b[4] = {{3.2f, 5.6f}, {3.95f, 8.4f}, {3.45f, 11.8f}, {2.30f, 14.1f}}; static const float v[4] = {0.45f, 0.55f, 0.55f, 0.42f};
        if (what == 'r') { const float d = path2(x, p.y, b, v, 4); return round_inter(d + 0.07f * std::cos((p.y - 0.2f * x) * kTau / 0.62f), std::fabs(p.z) - 2.05f, 0.45f) * 0.8f; } float d = round_inter(path2(x, p.y, a, w, 5), std::fabs(p.z) - 2.35f + 0.05f * (p.y - 4) * smooth(3, 5, p.y), 0.65f); d = round_sub(d, path2(x, p.y, b, v, 4) - 0.10f, 0.08f); return line(d, std::fabs(p.z) - 2.35f, length(x - 3.9f, p.y - 4.6f) - 0.62f, 0.02f, 0.06f, 0.02f) * 0.8f;
    }
    static float trowel(V3 p) {                               // for bulbs
        const float y0 = 5.2f, L = 12.6f, t = (p.y - y0) / L, u = sat(t), w = 3.35f * std::pow(std::max(0.f, std::sin(kPi * std::pow(u * 0.985f + 0.012f, 0.62f))), 0.72f) * (1 - 0.10f * u); const float z = p.z + 0.75f - 0.105f * p.x * p.x; float d = round_inter(std::fabs(z) - 0.065f, std::max(std::fabs(p.x) - w, std::max(-t, t - 1) * L), 0.05f) * 0.72f;
        d = smin(d, capsule(p, V3(0, 2.2f, 0), V3(0, 4.4f, -0.05f), 0.46f), 0.4f); return smin(d, cone(p, V3(0, 4.4f, -0.05f), V3(0, 7.2f, -0.72f), 0.46f, 0.22f), 0.35f);
    }
    // hairs of a brush: they leave a ring close together and open out. R0, R1: the bunch at its foot and at its head; L: how long
    static void tuft(V3 o, float R0, float R1, float L, int count, float thick, uint32_t seed, Strands& S) {
        for (int i = 0; i < count; i++) { Rng R(seed, 5, i); const float q = std::sqrt((i + 0.5f) / count), a = i * 2.39996f, b = a + R(-0.10f, 0.10f), l = L * (1 - 0.30f * q * q) * R(0.90f, 1.03f), id = R(), sw = R(-0.16f, 0.16f), sv = R(-0.16f, 0.16f), ph = R(0, kTau); S.begin(); const int n = 8; for (int k = 0; k <= n; k++) { const float t = k / float(n), r = q * mix(R0, R1, t * t * (1.6f - 0.6f * t)); S.add(o + V3(r * std::cos(mix(a, b, t)) + sw * t * t + 0.03f * std::sin(ph + 5 * t), l * t, r * std::sin(mix(a, b, t)) + sv * t * t + 0.03f * std::cos(ph + 4 * t)), thick * (1 - 0.62f * t * t), t, id); } }
    }
};
}  // namespace h5
