// shell.h -- the grown-up H5's hard parts: white shells for his limbs, copper joints, shoes, and things to wear that are not knitted.
#pragma once
#include "mesh.h"
#include "sdf.h"
#include "suit.h"
namespace h5 {
struct Shells {
    // a limb between two joints whose axles lie along x. y runs from the upper joint (0) to the lower one (L); the calf or the forearm swells toward `belly`
    static float limb(V3 p, float L, float r0, float r1, float belly, float j0, float j1) {
        float t = p.y / L, u = sat(t), r = mix(r0, r1, u * u * (3 - 2 * u)) + 0.05f * r0 * std::sin(kPi * u), zc = belly * std::sin(kPi * std::pow(u, 0.75f)); V3 q(p.x, 0, (p.z - zc) / 1.05f); float d = length(q.x, q.z) - r; const float skin = d;
        d = round_inter(d, std::max(-p.y, p.y - L), 0.4f); d = smax(d, j0 + 0.30f - length(p.y, p.z), 0.35f); d = smax(d, j1 + 0.30f - length(p.y - L, p.z), 0.35f);
        d = line(d, skin, p.y - 0.20f * L, 0.022f, 0.07f, 0.03f); if (p.x > 0) d = line(d, skin, p.z - zc, 0.022f, 0.07f, 0.03f);
        for (int s = -1; s <= 1; s += 2) d = sink(d, skin, length(p.y - 0.20f * L - 1.3f, (p.z - zc) - 1.5f * s) - 0.20f, 0.10f, 0.02f, 0.01f); return d * 0.85f;
    }
    static float core(V3 p, float R, float w) { float r = length(p.y, p.z), x = std::fabs(p.x); float d = round_inter(r - R, x - w, 0.22f); return line(d, r - R, x - w * 0.45f, 0.10f, 0.12f, 0.04f); }                       // the motor's black body
    static float face(V3 p, float R, float w) { float r = length(p.y, p.z), x = std::fabs(p.x) - w; float d = round_inter(std::fabs(r - 0.60f * R) - 0.27f * R, std::fabs(x) - 0.16f, 0.06f); return d + 0.012f * std::cos(r * kTau / 0.16f) * smooth(0.0f, 0.1f, x); }      // copper, turned: fine rings
    static float cap(V3 p, float R, float w) { float r = length(p.y, p.z), x = std::fabs(p.x) - w; float d = round_inter(r - 0.30f * R, std::fabs(x) - 0.26f, 0.10f); return std::max(d, -(std::max(r - 0.10f * R, 0.12f - x))); }
    // a shoe: 0 the ankle's place on the floor, z to the toe
    static float shoe(V3 p) {
        float d = cone(p, V3(0, 9.0f, -1.2f), V3(0, 5.4f, -1.6f), 3.95f, 4.5f); d = smin(d, pebble(p - V3(0, 4.2f, 4.2f), V3(4.7f, 4.2f, 11.2f), 0.35f), 3.2f); d = smin(d, pebble(p - V3(0.2f, 3.6f, 9.2f), V3(5.0f, 3.2f, 7.4f), 0.35f), 2.2f); d = smax(d, 1.35f - p.y, 0.5f); d = smax(d, p.y - 10.4f, 0.5f); d = smax(d, 3.45f - length(V3(p.x, (p.y - 13.4f) * 1.0f, p.z + 1.0f)), 0.2f);
        const float skin = d; d = line(d, skin, p.z - 9.4f - 0.05f * p.x * p.x * -1.f, 0.022f, 0.07f, 0.03f); return line(d, skin, p.y - 3.1f - 0.02f * p.z, 0.022f, 0.07f, 0.03f) * 0.85f;
    }
    static float tread(V3 p) { V3 q(p.x, std::max(p.y, 2.2f), p.z); float in = shoe_plan(q); float d = round_inter(in - 0.22f, std::fabs(p.y - 0.95f) - 0.95f, 0.35f); for (int k = -6; k <= 6; k++) d = std::max(d, -(rect(p.z - 4.5f - 1.75f * k, p.y, 0.22f, 0.30f, 0.05f))); return d * 0.8f; }
    static float shoe_plan(V3 p) { float d = smin(length(p.x, p.z + 1.6f) - 4.5f, length(p.x / 4.7f, (p.z - 4.2f) / 11.2f) * 4.7f - 4.7f, 3.2f); return smin(d, length((p.x - 0.2f) / 5.0f, (p.z - 9.2f) / 7.4f) * 5.0f - 5.0f, 2.2f); }
    static float boot(V3 p) {             // a wellington, over the shoe and halfway up the shin
        float s = shoe(V3(p.x, p.y, p.z)) - 0.55f; const float zc = -1.0f + 3.3f * sat((p.y - 9.f) / 24.f); float leg = cone(p, V3(0, 33, 2.4f), V3(0, 8, -1.0f), 6.9f, 4.9f); float d = smin(s, leg, 2.2f); d = std::max(d, p.y - 33.0f); d = round_sub(d, cone(p, V3(0, 40, 3.35f), V3(0, 9, -0.95f), 7.25f, 4.4f), 0.1f); d = round_union(d, round_inter(std::fabs(length(p.x, p.z - zc) - 6.82f) - 0.30f, std::fabs(p.y - 32.4f) - 0.62f, 0.15f), 0.1f); return std::max(d, 0.02f - p.y) * 0.8f;
    }
    // his trunk's shells: lofts through rows of (height, half-width, half-depth, middle), as his jumper is, so that one is cut to the other
    static float around(V3 p, const Suit& s, V3& k) { k = s.section(clamp(p.y, s.trunk_y.front(), s.trunk_y.back())); float l = std::pow(std::pow(std::fabs(p.x) / k.x, s.square) + std::pow(std::fabs(p.z - k.z) / k.y, s.square), 1 / s.square); return (l - 1) * std::min(k.x, k.y); }
    static float loft(V3 p, const Suit& s, float r) { V3 k; return round_inter(around(p, s, k), std::max(s.trunk_y.front() - p.y, p.y - s.trunk_y.back()), r); }
    static float chest(V3 p, const Suit& s, float sy, float sx, float R) {      // sy, sx: the shoulders' height, and how far out their sockets start; R: a socket's radius
        const float skin = loft(p, s, 0.8f); float d = skin; if (d > 2) return d * 0.7f; V3 k; around(p, s, k); const float x = std::fabs(p.x);
        d = smax(d, -std::max(length(p.y - sy, p.z) - R, sx - x), 0.45f); d = round_sub(d, std::max(length(p.x, p.z) - 4.5f, sy + 3.4f - p.y), 0.5f);
        d = line(d, skin, p.z - k.z + 0.6f, 0.025f, 0.09f, 0.04f); if (p.z > 0) { d = line(d, skin, rect(p.x, p.y - (sy - 13.6f), 7.4f, 8.6f, 2.6f), 0.022f, 0.08f, 0.035f); d = sink(d, skin, length(p.x - 3.9f, p.y - (sy - 9.0f)) - 1.86f, 0.22f, 0.06f, 0.05f); }
        else for (int i = -3; i <= 3; i++) d = sink(d, skin, rect(p.x, p.y - (sy - 12.f) - 0.85f * i, 3.4f - 0.18f * std::abs(i), 0.17f, 0.16f), 0.35f, 0.04f, 0.03f);      // on his back he breathes: slots for warm air
        return d * 0.7f;
    }
    static float pelvis(V3 p, const Suit& s, float hy, float hx, float R) { const float skin = loft(p, s, 0.8f); float d = skin; if (d > 2) return d * 0.7f; V3 k; around(p, s, k); d = smax(d, -std::max(length(p.y - hy, p.z) - R, hx - std::fabs(p.x)), 0.5f); return line(d, skin, p.z - k.z + 0.6f, 0.025f, 0.09f, 0.04f) * 0.7f; }
    static float waist(V3 p, const Suit& s) { V3 k; float d = around(p, s, k) + 0.20f * std::cos(p.y * kTau / 1.30f); return round_inter(d, std::max(s.trunk_y.front() - p.y, p.y - s.trunk_y.back()), 0.3f) * 0.62f; }
    static float harness(V3 p, const Suit& s, float top, int what) {              // straps for a pack: over the shoulders, down the front, back under the arms; and a little one across. top: the shoulders' height
        V3 k; const float in = around(p, s, k) - 0.62f, x = std::fabs(p.x), y = p.y - top, u = std::max(0.f, -y - 14.f); if (in > 3) return in * 0.6f;
        if (what == 1) return std::max(std::max(std::fabs(in - 0.12f) - 0.10f, std::fabs(y + 9.5f) - 0.62f), std::max(x - 7.2f, k.z - p.z)) * 0.6f;
        float down = std::max(std::fabs(x - 7.5f - 0.045f * u * u) - 1.55f, -y - 26.5f), under = std::max(std::fabs(y + 25.6f) - 1.5f, std::max(p.z - k.z - 2.0f, 9.5f - x)); return round_inter(std::fabs(in) - 0.24f, std::min(down, under) * 0.75f, 0.10f) * 0.55f;
    }
    // an apron: a sheet that lies on whatever trunk it is given, with a bib and two straps
    static float apron(V3 p, const Suit& s) {
        const float hem = s.trunk_y.front(), up = s.trunk_y.back(), Y = clamp(p.y, hem + 0.6f, s.trunk_y.back() - 0.6f); V3 k = s.section(Y); float fl = p.y < hem ? 0.17f * (hem - p.y) : 0; const float wide = 5.0f * smooth(hem + 12, hem - 4, p.y);      // over his thighs it hangs flatter than his trunk is round
        float l = std::pow(std::pow(std::fabs(p.x) / (k.x + fl + wide), s.square) + std::pow(std::fabs(p.z - k.z) / (k.y + fl), s.square), 1 / s.square), in = (l - 1) * std::min(k.x, k.y) - 0.52f - 1.0f * smooth(hem + 15, hem - 1, p.y) - 0.12f * std::sin(p.x * 0.9f) * smooth(hem + 6, hem - 22, p.y);
        float top = up - 14.0f, bib = up - 31.0f, bot = hem - 24.0f, w = p.y > bib ? 7.6f + 5.8f * std::pow(sat(1 - (p.y - bib) / 7.f), 2.f) : 13.4f; float out = std::max(rect(p.x, p.y - 0.5f * (top + bot), w, 0.5f * (top - bot), 1.2f), -(p.z - k.z) - 1.0f), strap = std::max(std::fabs(std::fabs(p.x) - (6.6f - 0.16f * (p.y - top))) - 0.95f, std::max(top - 1.5f - p.y, p.y - up + 2.0f)); strap = std::max(strap, -(p.z - k.z) + -2.0f);
        float tie = std::max(std::fabs(p.y - hem - 14.0f) - 0.95f, -(p.z - k.z) - 30.f); float d = std::max(std::fabs(in) - 0.13f, std::min(std::min(out, strap), tie)); float pocket = std::max(std::fabs(in - 0.30f) - 0.11f, std::max(rect(p.x, p.y - hem - 2.5f, 8.2f, 6.2f, 1.2f), -(p.z - k.z))); d = std::min(d, pocket); return d * 0.55f;
    }
    static float loupe(V3 p) { float r = length(p.x, p.y); float d = round_inter(std::fabs(r - 3.75f - 0.10f * p.z) - 0.20f, std::fabs(p.z) - 1.35f, 0.08f); return line(d, std::fabs(r - 3.75f - 0.1f * p.z) - 0.2f, p.z - 0.5f, 0.05f, 0.06f, 0.02f); }      // a magnifier's barrel, its glass, and the arm it swings on
    static float loupe_glass(V3 p) { float r = length(p.x, p.y); return round_inter(std::max(length(p - V3(0, 0, -7.6f)) - 8.5f, length(p - V3(0, 0, 8.6f)) - 8.5f), r - 3.6f, 0.05f); }
};
}  // namespace h5
