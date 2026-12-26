// hand.h -- a hand of clear silicone over ceramic bones. Its frame: 0 the middle of the wrist, y to the fingers, z out of the palm, x toward the thumb.
// Joints, in degrees, 16 numbers: for each of three fingers (from the thumb's side) knuckle, middle, tip, and splay; then the thumb's root bend,
// tip bend, how far it stands out from the fingers, and how far round toward the palm it has come.
#pragma once
#include "mesh.h"
#include "sdf.h"
namespace h5 {
struct Hand {
    float a[16] = {14, 20, 12, 7, 12, 22, 13, 0, 16, 26, 15, -7, 12, 18, 48, 32};
    V3 f[3][4], th[4], ax[3], tax; float fr[4] = {1.06f, 0.98f, 0.90f, 0.80f}, tr[4] = {1.45f, 1.18f, 1.02f, 0.90f};
    static V3 lens(int k) { return k == 1 ? V3(3.35f, 2.45f, 1.75f) : k == 0 ? V3(3.10f, 2.25f, 1.70f) : V3(2.85f, 2.10f, 1.60f); }
    void solve() {
        const float r = kPi / 180; for (int k = 0; k < 3; k++) {
            float s = a[k * 4 + 3] * r, b = 0; V3 d(std::sin(s), std::cos(s), 0), l = lens(k); ax[k] = V3(std::cos(s), -std::sin(s), 0); f[k][0] = V3(2.45f - 2.45f * k, k == 1 ? 8.35f : 7.95f, 0.05f);
            for (int i = 0; i < 3; i++) { b += a[k * 4 + i] * r; f[k][i + 1] = f[k][i] + turn(d, ax[k], b) * l[i]; }
        }
        float e = a[14] * r, p = a[15] * r; V3 d(std::sin(e) * std::cos(p), std::cos(e), std::sin(e) * std::sin(p)), in = normalize(V3(-0.55f, 0.35f, 0.55f)); tax = normalize(cross(d, in)); th[0] = V3(2.25f, 1.55f, 0.45f); th[1] = th[0] + d * 2.75f; th[2] = th[1] + turn(d, tax, a[12] * r) * 2.75f; th[3] = th[2] + turn(d, tax, (a[12] + a[13]) * r) * 1.75f;
    }
    static float digit(V3 p, const V3* j, const float* r, V3 axis, int n, float crease) {     // its flesh: cones that run together, a soft pad under each length, creases where it bends
        float d = 1e9f; for (int i = 0; i < n; i++) d = i ? smin(d, cone(p, j[i], j[i + 1], r[i], r[i + 1]), 0.35f) : cone(p, j[0], j[1], r[0], r[1]);
        if (d > 0.8f) return d;
        for (int i = 0; i < n; i++) { V3 y = normalize(j[i + 1] - j[i]), z = normalize(cross(axis, y)), m = mix(j[i], j[i + 1], i == n - 1 ? 0.85f : 0.52f); float l = length(j[i + 1] - j[i]); V3 q = p - m - z * (r[i + 1] * 0.36f); d = smin(d, pebble(V3(dot(q, axis), dot(q, y), dot(q, z)), V3(r[i + 1] * 0.86f, l * (i == n - 1 ? 0.60f : 0.36f), r[i + 1] * 0.80f), 0.1f), 0.30f); }
        for (int i = 1; i < n; i++) { V3 y = normalize(j[i + 1] - j[i - 1]), z = normalize(cross(axis, y)), q = p - j[i]; float h = dot(q, y), f = smooth(-0.1f, 0.7f, dot(q, z)); d += crease * f * (gauss(h - 0.10f, 0.045f) + 0.8f * gauss(h + 0.14f, 0.045f)); }
        return d;
    }
    float flesh(V3 p, bool prints = false) const {
        V3 q = p - V3(0, 4.15f, 0.02f); float w = 1 - 0.12f * smooth(1.0f, -4.4f, q.y); float palm = pebble(V3(q.x / w, q.y, q.z), V3(3.95f, 4.75f, 1.42f), 0.55f);
        palm = smin(palm, pebble(p - V3(1.75f, 2.9f, 0.85f), V3(1.75f, 2.5f, 1.05f), 0.0f), 0.8f); palm = smin(palm, pebble(p - V3(-2.1f, 3.4f, 0.75f), V3(1.45f, 2.9f, 0.95f), 0.0f), 0.8f); palm = smin(palm, pebble(p - V3(0.1f, 7.0f, 0.70f), V3(3.5f, 1.0f, 0.90f), 0.2f), 0.6f);
        palm = smin(palm, cone(p, V3(0, -0.6f, 0), V3(0, 1.6f, 0), 2.35f, 2.2f), 1.0f); palm = std::max(palm, -p.y - 0.55f);
        float d = palm; for (int k = 0; k < 3; k++) d = std::min(d, smin(palm, digit(p, f[k], fr, ax[k], 3, 0.050f), 0.95f)); d = std::min(d, smin(palm, digit(p, th, tr, tax, 3, 0.045f), 1.3f));
        if (prints && std::fabs(d) < 0.05f) for (int k = 0; k < 4; k++) {     // ridges on each pad, round a whorl
            const V3 *j = k < 3 ? f[k] : th, A = k < 3 ? ax[k] : tax; V3 y = normalize(j[3] - j[2]), z = normalize(cross(A, y)), c = j[3] - y * 0.15f + z * 0.8f, v = p - c; float u = dot(v, A), h = dot(v, y), n = dot(v, z); if (n < -0.75f || length(u, h) > 1.6f) continue;
            float g = length(u * 1.25f, h + 0.25f * u * u - 0.12f) + 0.05f * std::sin(3 * u + 2 * h); d -= 0.0055f * std::sin(g * kTau / 0.052f) * smooth(-0.75f, -0.25f, n) * smooth(1.6f, 1.0f, length(u, h * 0.9f));
        }
        return d;
    }
    float bones(V3 p) const {
        float d = 1e9f; auto bone = [&](V3 a, V3 b, float r) { V3 y = normalize(b - a); V3 s = a + y * 0.22f, e = b - y * 0.30f; float m = cone(p, s, e, r * 0.80f, r * 0.66f); m = smin(m, length(p - s) - r * 1.12f, 0.18f); m = smin(m, length(p - e) - r * 0.95f, 0.18f); d = std::min(d, m); };
        for (int k = 0; k < 3; k++) { bone(V3(f[k][0].x * 0.42f, 1.0f, -0.12f), f[k][0], 0.44f); for (int i = 0; i < 3; i++) bone(f[k][i], i == 2 ? f[k][3] : f[k][i + 1], 0.42f - 0.055f * i); }
        for (int i = 0; i < 3; i++) bone(th[i], th[i + 1], 0.50f - 0.06f * i); d = std::min(d, round_inter(length(p.x, p.z) - 1.55f, std::fabs(p.y - 0.62f) - 0.30f, 0.10f)); return d;
    }
    float pins(V3 p) const {              // a hinge through each joint: orange rings, as everything that can come off is orange
        float d = 1e9f; auto pin = [&](V3 c, V3 A, float r) { V3 q = p - c; float h = dot(q, A); d = std::min(d, std::max(std::fabs(length(q - A * h) - r) - 0.05f, std::fabs(h) - r * 1.15f)); }; for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) pin(f[k][i], ax[k], 0.34f - 0.045f * i); for (int i = 1; i < 3; i++) pin(th[i], tax, 0.36f - 0.05f * i); return d;
    }
    float nails(V3 p) const {
        float d = 1e9f; for (int k = 0; k < 4; k++) { const V3 *j = k < 3 ? f[k] : th, A = k < 3 ? ax[k] : tax; const float r = k < 3 ? fr[3] : tr[3]; V3 y = normalize(j[3] - j[2]), z = normalize(cross(A, y)), c = j[3] + y * 0.10f, v = p - c; float u = dot(v, A), h = dot(v, y), n = -dot(v, z); if (length(v) > 2.2f) { d = std::min(d, length(v) - 1.4f); continue; }
            float s = length(V3(u, n, std::max(h, 0.f))) - r - 0.035f; float out = rect(u, h + 0.12f, 0.62f * r, 0.62f, 0.34f); d = std::min(d, std::max(round_inter(std::fabs(s - 0.015f) - 0.045f, out, 0.03f), -n)); }
        return d;
    }
    // tendons run in front of the bones and behind them: lines for h5_muscle are made from these in the scene's script
};
}  // namespace h5
