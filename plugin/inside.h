// inside.h -- what is under his shells, for when he is taken apart. Turned parts stand on y; a lens looks along z. Centimetres.
#pragma once
#include "head.h"
#include "mesh.h"
#include "sdf.h"
#include "shell.h"
namespace h5 {
struct Inside {
    // ---- the one joint he has everywhere. The half that goes in: a steel nose with three lugs, an orange collar to turn, gold rings on its face, and
    // an eye of light in the middle that carries what he feels. R: its radius; it goes in along y
    static float click(V3 p, float R, char what) {
        p = p / R; const float r = length(p.x, p.z), y = p.y, a = std::atan2(p.x, p.z); float d = 9;
        if (what == 's') {
            Ring g = around(p.z, p.x, 0, 3, 0.35f); d = std::min(round_inter(r - 1.0f, std::fabs(y - 0.06f) - 0.06f, 0.02f), round_inter(r - 0.80f, std::fabs(y - 0.34f) - 0.30f, 0.03f));
            if (g.q.x > 0) d = std::min(d, round_inter(round_inter(r - 0.925f, std::fabs(y - 0.54f) - 0.060f, 0.02f), std::fabs(g.q.y) - 0.23f, 0.03f)); d = round_sub(d, std::max(r - 0.70f, 0.52f - y), 0.02f);
        } else if (what == 'o') d = round_inter(std::fabs(r - 0.87f) - (0.105f + 0.010f * std::cos(54 * a)), std::fabs(y - 0.215f) - 0.085f, 0.03f);
        else if (what == 'f') d = round_inter(r - 0.70f, std::fabs(y - 0.50f) - 0.045f, 0.01f);
        else if (what == 'g') { for (int i = 0; i < 4; i++) d = std::min(d, round_inter(std::fabs(r - 0.245f - 0.122f * i) - 0.034f, std::fabs(y - 0.552f) - 0.016f, 0.008f)); }
        else if (what == 'e') d = round_inter(length(V3(p.x, y - 0.44f, p.z)) - 0.19f, r - 0.135f, 0.01f);
        return d * R;
    }
    // the half that receives it: a steel ring with three ways in, and gold springs waiting on a dark floor
    static float socket(V3 p, float R, char what) {
        p = p / R; const float r = length(p.x, p.z), y = p.y, a = std::atan2(p.x, p.z); float d = 9;
        if (what == 's') { Ring g = around(p.z, p.x, 0, 3, 0.35f); d = round_inter(round_inter(r - 1.0f, std::fabs(y - 0.20f) - 0.20f, 0.03f), 0.835f - r, 0.02f); if (g.q.x > 0) d = round_sub(d, std::max(std::fabs(g.q.y) - 0.25f, std::max(r - 0.945f, 0.10f - y)), 0.02f); d = line(d, r - 1.0f, y - 0.20f, 0.012f, 0.03f, 0.01f); }
        else if (what == 'f') d = round_inter(r - 0.86f, std::fabs(y - 0.05f) - 0.05f, 0.01f);
        else if (what == 'g') { const int n[4] = {8, 14, 18, 24}; for (int i = 0; i < 4; i++) { Ring g = around(p.x, p.z, 0.245f + 0.122f * i, n[i]); d = std::min(d, length(V3(g.q.x, (y - 0.10f) * 0.8f, g.q.y)) - 0.030f); } }
        else if (what == 'o') { d = length(r - 0.885f, y - 0.40f) - 0.028f; d = std::min(d, std::max(std::max(std::fabs(a - 0.35f) - 0.035f, std::fabs(r - 1.0f) - 0.012f), std::fabs(y - 0.29f) - 0.06f)); }
        return d * R;
    }

    // ---- a motor: gears, coils, bearings. All turn on y
    // teeth with straight flanks at 20 degrees. R: the pitch circle; n teeth; H: half the thickness; in: the bore, or for a ring gear the outside; lean: a helix; a0: where the first tooth is
    static float gear(V3 p, float R, int n, float H, float in, float lean, float a0, bool ring) {
        const float m = 2 * R / n, r = length(p.x, p.z), t = kTau / n; float u = (std::atan2(p.x, p.z) - a0 + lean * p.y) / t; u -= std::round(u); const float x = u * t * r, y = ring ? R - r : r - R;
        float d = smax((std::fabs(x) - (0.25f * t * R - 0.02f * m - 0.36f * y)) * 0.94f, y - 0.95f * m, 0.35f * m); d = smin(d, y + 1.15f * m, 0.5f * m); d = std::max(d, ring ? r - in : in - r); return round_inter(d, std::fabs(p.y) - H, 0.18f * m) * 0.92f;
    }
    static float planet(V3 p, float R, int n, float H) {      // a planet wheel: a gear with five round windows and a hub
        const float r = length(p.x, p.z), m = 2 * R / n, in = R - 2.3f * m; float d = gear(p, R, n, H, 0.16f * R, 0, 0, false); d = round_sub(d, std::max(std::max(r - in, 0.38f * R - r), 0.55f * H - std::fabs(p.y)), 0.02f); Ring g = around(p.x, p.z, 0.5f * (in + 0.38f * R), 5); return round_sub(d, length(g.q) - 0.17f * R, 0.02f);
    }
    static float carrier(V3 p, float C, float r0, float H) {      // what holds four planets: a cross with round ends, waisted between
        p = vabs(p); if (p.x < p.z) std::swap(p.x, p.z); float d = smin(length(p.x - C, p.z) - r0, std::max(p.z - 0.45f * r0 * (1 + 0.5f * std::pow(p.x / C - 0.5f, 2.f)), p.x - C), 0.8f * r0); d = smin(d, length(p.x, p.z) - 1.25f * r0, 0.9f * r0); d = round_sub(d, length(p.x - C, p.z) - 0.42f * r0, 0.02f); d = round_sub(d, length(p.x, p.z) - 0.55f * r0, 0.02f); return round_inter(d, p.y - H, 0.05f);
    }
    static float coils(V3 p, float R, float H, int n) {       // copper wound round every tooth of the stator, turn beside turn
        Ring g = around(p.x, p.z, R, n); const float wide = kPi * R / n * 0.93f, x = g.q.x, y = g.q.y; float loop = std::fabs(rect(y, p.y, wide * 0.74f, H - 0.24f * wide, 0.62f * wide)) - 0.24f * wide; float d = round_inter(loop, std::fabs(x) - 0.13f * R, 0.05f); return (d + 0.016f * std::cos(x * kTau / 0.075f)) * 0.85f;
    }
    static float hub(V3 p, float R, float H, char what) {     // the same motor shut: copper between two rims of steel, and its dark middle
        const float r = length(p.x, p.z), y = std::fabs(p.y); if (what == 'c') { const float n = std::round(kTau * R / 0.155f), f = std::atan2(p.x, p.z) * n / kTau, u = 2 * (f - std::round(f)); return round_inter(r - (R - 0.26f + 0.075f * std::sqrt(std::max(0.f, 1 - u * u))), y - H + 0.85f, 0.12f) * 0.8f; }
        if (what == 'o') return round_inter(std::fabs(r - R + 0.06f) - 0.10f, std::fabs(y - H + 1.02f) - 0.085f, 0.04f); float d = round_inter(std::fabs(r - R + 0.42f) - 0.42f, std::fabs(y - H + 0.46f) - 0.46f, 0.09f); return line(d, r - R, y - H + 0.40f, 0.035f, 0.07f, 0.03f);
    }
    static float iron(V3 p, float R, float H, int n) {        // thin plates stacked: a ring, with a tooth in the middle of each coil
        const float r = length(p.x, p.z); Ring g = around(p.x, p.z, R, n); float d = std::fabs(r - 1.21f * R) - 0.07f * R; d = std::min(d, std::max(std::fabs(g.q.y) - kPi * R / n * 0.30f, std::max(r - 1.2f * R, 0.86f * R - r))); d = std::min(d, std::max(std::fabs(r - 0.865f * R) - 0.02f * R, std::fabs(g.q.y) - kPi * R / n * 0.72f));
        return round_inter(d, std::fabs(p.y) - H, 0.02f) + 0.006f * std::cos(p.y * kTau / 0.05f);
    }
    static float rotor(V3 p, float R, float H, int n, bool magnets) {      // magnets in a ring, and the steel cup that carries them
        const float r = length(p.x, p.z); Ring g = around(p.x, p.z, R, n); if (magnets) return round_inter(round_inter(std::fabs(r - R) - 0.055f * R, std::fabs(p.y) - H, 0.03f), std::fabs(g.q.y) - kPi * R / n * 0.93f, 0.03f);
        float d = round_inter(std::fabs(r - 0.90f * R) - 0.05f * R, std::fabs(p.y) - H, 0.03f); d = std::min(d, round_inter(r - 0.9f * R, std::fabs(p.y + 0.72f * H) - 0.12f * H, 0.03f)); Ring h = around(p.x, p.z, 0.58f * R, 9); d = round_sub(d, length(h.q) - 0.14f * R, 0.03f); d = std::min(d, round_inter(r - 0.26f * R, std::fabs(p.y) - H, 0.04f)); return round_sub(d, r - 0.13f * R, 0.02f);
    }
    static float bearing(V3 p, float R, char what) {          // two races, the balls between them, and a brass cage that keeps them apart
        const float b = 0.105f * R, C = 0.80f * R, r = length(p.x, p.z), H = 0.125f * R; const int n = 16; Ring g = around(p.x, p.z, C, n);
        if (what == 'b') return length(V3(g.q.x, p.y, g.q.y)) - b; if (what == 'c') { float d = round_inter(std::fabs(r - C) - 0.35f * b, std::fabs(p.y) - 0.62f * H, 0.01f); return round_sub(d, length(V3(g.q.x, p.y, g.q.y)) - 1.10f * b, 0.01f); }
        float d = std::min(round_inter(std::fabs(r - 0.93f * R) - 0.07f * R, std::fabs(p.y) - H, 0.03f), round_inter(std::fabs(r - 0.67f * R) - 0.07f * R, std::fabs(p.y) - H, 0.03f)); return round_sub(d, length(r - C, p.y) - 1.06f * b, 0.01f);
    }

    // ---- shells, hollow, and halves of them. d: the shell's own distance as a solid; k: the same with no lines cut in it, which is what it is hollowed by; cut: a distance that is under 0 in the half that is kept; x, y: places on it, for the ribs
    static float hollow(float d, float k, float cut, float x, float y, float thick, float pitch, char what) {
        if (what == 'o') return round_inter(std::fabs(k + 0.55f * thick) - 0.19f * thick, std::fabs(cut + 0.01f) - 0.055f, 0.03f);      // a bead of orange rubber along the edge
        auto rib = [&](float a) { float s = (x * std::cos(a) + y * std::sin(a)) / pitch; return std::fabs(s - std::round(s)) * pitch - 0.055f; }; const float e = std::min(rib(kPi / 2), std::min(rib(kPi / 6), rib(5 * kPi / 6)));      // inside, a web of triangles, as on a spacecraft
        float s = std::max(d, -(k + thick)); s = smin(s, std::max(std::max(e, -(k + thick + 0.34f)), k + 0.5f * thick), 0.12f); return round_inter(s, cut, 0.045f);
    }
    static float limb_half(V3 p, float L, float r0, float r1, float belly, float j0, float j1, float side, char what) {
        const float t = p.y / L, u = sat(t), r = mix(r0, r1, u * u * (3 - 2 * u)) + 0.05f * r0 * std::sin(kPi * u), zc = belly * std::sin(kPi * std::pow(u, 0.75f)); float k = round_inter(length(p.x, (p.z - zc) / 1.05f) - r, std::max(-p.y, p.y - L), 0.4f); k = smax(k, j0 + 0.30f - length(p.y, p.z), 0.35f); k = smax(k, j1 + 0.30f - length(p.y - L, p.z), 0.35f);
        return hollow(Shells::limb(p, L, r0, r1, belly, j0, j1) / 0.85f, k, 0.02f - side * p.x, p.z, p.y, 0.30f, 2.6f, what) * 0.8f;
    }
    static float case_half(V3 p, const Suit& Z, float sy, float sx, float R, bool front, char what) {      // his chest, or his back
        V3 q; Shells::around(p, Z, q); const float c = p.z - q.z + 0.6f, x = std::fabs(p.x); float k = Shells::loft(p, Z, 0.8f); if (k > 2) return k * 0.66f; k = smax(k, -std::max(length(p.y - sy, p.z) - R, sx - x), 0.45f); k = round_sub(k, std::max(length(p.x, p.z) - 4.5f, sy + 3.4f - p.y), 0.5f);
        return hollow(Shells::chest(p, Z, sy, sx, R) / 0.7f, k, front ? -c : c, p.x, p.y, 0.36f, 3.0f, what) * 0.66f;
    }

    // ---- bones that were grown rather than drawn: stout where they are held, open where nothing pulls
    static float bone(V3 p, float L, float R) {
        const float t = p.y / L, e = std::min(p.y, L - p.y), w = R * (0.56f + 0.44f * smooth(0.30f * L, 0.02f * L, e)), r = length(p.x, p.z), a = std::atan2(p.x, p.z); float d = round_inter(r - w, -e, 0.35f * R); const float rows = std::round(L / (1.75f * R)), h = L / rows;
        const float v = p.y / h, tw = a + 0.55f * t * kTau; float best = 9; for (int k = 0; k < 2; k++) { float vv = v + 0.5f * k, i = std::round(vv), y = (vv - i) * h, u = (tw + kPi / 3 * k) / (kTau / 3); u -= std::round(u); float x = u * kTau / 3 * w; best = std::min(best, (length(x / (0.62f * w), y / (0.40f * h)) - 1) * std::min(0.62f * w, 0.40f * h)); }
        d = smax(d, -std::max(best, 1.3f * R - e), 0.22f * R); return smax(d, -std::max(r - 0.62f * w, 0.9f * R - e), 0.10f * R) * 0.75f;
    }
    // his ribs: on the trunk's surface, a web of rounded windows, small where the arms and the neck pull and wide between. The same left and right
    struct Ribs {
        std::vector<V3> s; std::vector<int> cell; std::vector<std::vector<int>> near; V3 lo; int nx, ny, nz; float g = 2.0f; const Suit* Z; float sy, sx, R;
        Ribs(const Suit& z, float sy_, float sx_, float R_) : Z(&z), sy(sy_), sx(sx_), R(R_) {
            const float y0 = z.trunk_y.front(), y1 = z.trunk_y.back(); Rng G(46, 5); auto want = [&](V3 p) { float a = length(V3(p.x - 0.8f * sx, (p.y - sy) * 0.9f, p.z)), b = y1 - p.y; return 2.0f + 2.7f * smooth(2.0f, 15.0f, std::min(a, b * 1.3f)); };
            for (int k = 0; k < 14000; k++) { float y = mix(y0 - 1, y1 + 1, G()), A = kPi * G(); V3 q = z.section(clamp(y, y0, y1)); float e = 2 / z.square, c = std::cos(A), S = std::sin(A); V3 p(q.x * std::pow(std::fabs(S), e), y, q.z + q.y * (c < 0 ? -1 : 1) * std::pow(std::fabs(c), e)); if (p.x < 0.35f * want(p) && p.x > 0.02f) { if (G() < 0.5f) continue; p.x = 0; } float w = want(p); bool ok = true; for (auto& o : s) { V3 d = o - p; d.y *= 0.72f; if (length(d) < w * 0.82f) { ok = false; break; } } if (ok) s.push_back(p); }      // windows are a little taller than wide
            const size_t n = s.size(); for (size_t i = 0; i < n; i++) if (s[i].x > 0.01f) s.push_back({-s[i].x, s[i].y, s[i].z}); lo = V3(-20, y0 - 2, -16); nx = 20; ny = int((y1 - y0 + 4) / g) + 1; nz = 16; near.resize(size_t(nx) * ny * nz);
            for (int k = 0; k < nz; k++) for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { V3 c = lo + V3(i + 0.5f, j + 0.5f, k + 0.5f) * g; float m = 1e9f; for (auto& q : s) m = std::min(m, dist(c, q)); auto& v = near[i + nx * (j + size_t(ny) * k)]; for (size_t q = 0; q < s.size(); q++) if (dist(c, s[q]) < m + 7.5f) v.push_back(int(q)); }
        }
        static float dist(V3 a, V3 b) { V3 d = a - b; d.y *= 0.72f; return length(d); }
        float operator()(V3 p) const {
            V3 k; const float in = Shells::around(p, *Z, k) + 0.75f, y0 = Z->trunk_y.front(), y1 = Z->trunk_y.back(), x = std::fabs(p.x); const float out = std::max(y0 - p.y, p.y - y1); if (in > 3 || out > 2) return std::max(in - 1, out) * 0.7f;
            int i = std::min(std::max(int((p.x - lo.x) / g), 0), nx - 1), j = std::min(std::max(int((p.y - lo.y) / g), 0), ny - 1), l = std::min(std::max(int((p.z - lo.z) / g), 0), nz - 1); const auto& v = near[i + nx * (j + size_t(ny) * l)]; int a = -1; float m = 1e9f; for (int q : v) { float d = dist(p, s[q]); if (d < m) { m = d; a = q; } }
            float e = 1e9f, sum = 0; const float K = 0.62f; V3 A = s[a]; for (int q : v) if (q != a) { V3 B = s[q], ab = B - A, mid = (A + B) * 0.5f, n(ab.x, ab.y * 0.5184f, ab.z); float d = dot(mid - p, n) / length(n); sum += std::exp(-d / K); } e = -K * std::log(sum + 1e-9f);      // how far to the edge of its window, the corners rounded
            const float thick = 0.52f, wide = 0.40f + 0.22f * smooth(10, 3, length(V3(x - 0.8f * sx, p.y - sy, p.z))); float d = (length(std::max(e + 0.05f, 0.f) / wide, in / thick) - 1) * 0.40f; if (e < 0) d = std::min(d, std::fabs(in) - thick);
            const float rs = length(p.y - sy, p.z), tube = round_inter(std::fabs(rs - R) - 0.50f, std::fabs(x - sx + 0.9f) - 1.9f, 0.3f), col = length(in, std::max(y1 - 0.5f - p.y, 0.f)) - 0.62f, hem = length(in, std::max(p.y - y0 - 0.5f, 0.f)) - 0.66f;
            d = smax(d, R - rs - 3 * std::max(0.f, sx - 3.2f - x), 0.3f); d = smin(d, tube, 0.9f); d = smin(d, col, 0.7f); d = smin(d, hem, 0.7f);      // what the arms, the neck and the waist turn into is part of the same piece
            return std::max(d, out - 0.4f) * 0.62f;
        }
    };

    // ---- the rest of him
    // fins that carry his heat away, on pipes of copper: W, H, D half its sides; thin plates across y, holes for the pipes
    static float fins(V3 p, V3 b, float pitch, char what) {
        if (what == 'p') { float d = 1e9f; for (int i = -1; i <= 1; i++) for (int s = -1; s <= 1; s += 2) d = std::min(d, round_inter(length(p.x - i * 0.62f * b.x, p.z - s * 0.42f * b.z) - 0.42f, std::fabs(p.y) - b.y - 0.5f, 0.2f)); return d; }
        const float n = std::floor(b.y / pitch), i = clamp(std::round(p.y / pitch), -n, n), bow = 0.16f * b.z * (p.x / b.x) * (p.x / b.x); float e = rect(p.x, p.z - bow, b.x, b.z * (1 - 0.10f * std::fabs(p.y) / b.y), 0.9f); for (int k = -1; k <= 1; k++) for (int s = -1; s <= 1; s += 2) e = std::max(e, 0.44f - length(p.x - k * 0.62f * b.x, p.z - s * 0.42f * b.z)); return round_inter(e, std::fabs(p.y - i * pitch) - 0.045f, 0.02f);
    }
    static float vertebra(V3 p, char what) {                  // one bead of his spine: a rounded triangle with a wing each side and a hole for the light
        const float r = length(p.x, p.z), a = std::atan2(p.x, -p.z), H = 0.78f - 0.10f * smooth(0.6f, 2.0f, r); float R = 1.72f + 0.22f * std::cos(3 * a), d = r - R; const float wing = cone(V3(std::fabs(p.x), p.y, p.z), V3(1.0f, 0.05f, 0.3f), V3(2.95f, 0.30f, 0.9f), 0.60f, 0.34f), back = cone(p, V3(0, 0, -1.0f), V3(0, -0.45f, -2.75f), 0.55f, 0.30f);
        if (what == 'g') { float g = round_inter(std::fabs(r - 0.92f) - 0.11f, std::fabs(std::fabs(p.y) - H - 0.01f) - 0.05f, 0.02f); return std::min(g, std::max(length(V3(std::fabs(p.x) - 2.95f, p.y - 0.30f, p.z - 0.9f)) - 0.40f, 0.12f - std::fabs(std::fabs(p.x) - 2.98f) - 0.0f + (std::fabs(p.x) < 2.8f ? 1.f : 0.f))); }
        d = round_inter(d, std::fabs(p.y) - H, 0.30f); d = smin(d, wing, 0.5f); d = smin(d, back, 0.5f); return round_sub(d, r - 0.62f, 0.12f) * 0.9f;
    }
    // a battery, one for each side of him: an aluminium case, a white end to pull it by, five lamps that say how full, gold to meet the gold inside him. b: half its sides; it comes out along x
    static float pack(V3 p, V3 b, char what) {
        const float in = b.x - 1.5f; auto body = [&](float g) { return rect(p.y, p.z - 0.05f * p.x * p.x / b.x, b.y - g, b.z - g, 1.1f); };
        if (what == 's') { float d = round_inter(body(0), std::max(-b.x - p.x, p.x - in), 0.12f); for (int k = -8; k <= 1; k++) d = line(d, body(0), p.y - 0.11f * k * b.y, 0.035f, 0.06f, 0.02f); return line(d, body(0), p.x + b.x - 0.7f, 0.04f, 0.06f, 0.02f) * 0.85f; }
        if (what == 'w') { float d = round_inter(body(-0.14f), std::fabs(p.x - 0.5f * (in + b.x) - 0.03f) - 0.5f * (b.x - in) + 0.02f, 0.35f); d = sink(d, p.x - b.x + 0.0f, rect(p.y - 0.52f * b.y, p.z, 2.0f, 0.42f, 0.4f), 0.16f, 0.05f, 0.04f); return d * 0.9f; }
        if (what == 'l') { const float y = p.y - 0.52f * b.y, i = clamp(std::round(y / 0.72f), -2.f, 2.f); return round_inter(length(y - i * 0.72f, p.z) - 0.20f, std::fabs(p.x - b.x + 0.14f) - 0.05f, 0.03f); }      // the lamps
        if (what == 'o') { V3 q(p.x - b.x, p.y + 0.34f * b.y, p.z); const float A = 1.45f; float d = q.x > 0.7f ? std::fabs(length(q.x - 0.7f, q.y) - A) - 0.10f : std::max(std::fabs(std::fabs(q.y) - A) - 0.10f, -0.5f - q.x); return round_inter(d, std::fabs(q.z) - 0.75f, 0.05f); }
        const float i = clamp(std::round(p.y / 0.62f), -5.f, 5.f); return round_inter(rect(p.y - 0.62f * i, p.z, 0.20f, 0.9f, 0.05f), std::fabs(p.x + b.x + 0.02f) - 0.07f, 0.03f);      // the gold
    }
    // his processor. Chips on plates of glass, standing in a clear coolant, in a glass tank, in a finned frame. b: half the tank
    static float chip(V3 p, V3 b, char what) {
        const int n = 5; const float gap = 1.55f * b.z / n, zi = clamp(std::round(p.z / gap), -2.f, 2.f), z = p.z - zi * gap; const V3 w(0.88f * b.x, 0.84f * b.y, 0.055f);
        if (what == 'g') return std::max(box(p, b, 0.45f), -box(p, b - V3(0.32f), 0.25f)); if (what == 'l') return std::max(box(p, b - V3(0.16f), 0.30f), p.y - 0.80f * b.y);      // the tank; the coolant reaches into the glass, whose own surface wins
        if (what == 'w') return box(V3(p.x, p.y + 0.05f * b.y, z), w, 0.05f); const float X = p.x, Y = p.y + 0.05f * b.y; const int k = int(zi) + 2;
        auto die = [&](float x, float y, float a, float c) { return rect(X - x, Y - y, a, c, 0.03f); }; float e = die(0, 0, 0.26f * b.x, 0.30f * b.y); for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) e = std::min(e, die(s * 0.55f * b.x, t * 0.42f * b.y, 0.15f * b.x, 0.22f * b.y));
        if (what == 'd') return round_inter(e, std::fabs(z - 0.115f) - 0.06f, 0.02f); if (what == 'r') { float r = std::fabs(e - 0.16f) - 0.035f; return round_inter(r, std::fabs(z - 0.062f) - 0.012f, 0.006f); }      // the dies, and a rim of gold round each
        if (what == 'e') {                                        // light, from the middle one to each of the others, in lines as fine as can be seen
            const float A = std::fabs(X), B = std::fabs(Y); float d = 9; for (int i = 0; i < 6; i++) { const float y0 = (0.03f + 0.040f * i) * b.y, x1 = (0.285f + 0.017f * (5 - i)) * b.x, y1 = (0.27f + 0.048f * i) * b.y; auto seg = [&](float x, float y, float u, float v) { return rect(A - 0.5f * (x + u), B - 0.5f * (y + v), 0.5f * std::fabs(u - x) + 0.007f, 0.5f * std::fabs(v - y) + 0.007f, 0.005f); }; d = std::min(d, std::min(seg(0.26f * b.x, y0, x1, y0), std::min(seg(x1, y0, x1, y1), seg(x1, y1, 0.40f * b.x, y1)))); }
            return round_inter(d, std::fabs(z - 0.064f) - 0.012f, 0.004f);
        }
        if (what == 'f') {                                        // the frame: two rails and a back, with fins above and below
            float d = round_inter(rect(p.x, p.y, b.x + 0.95f, b.y + 1.5f, 0.8f), std::fabs(p.z) - b.z - 0.25f, 0.12f); d = round_sub(d, std::max(rect(p.x, p.y, b.x - 0.45f, b.y - 0.40f, 0.5f), -p.z - b.z + 0.2f), 0.10f); d = round_sub(d, box(p, b + V3(0.03f), 0.45f), 0.02f); const float f = p.x / 0.42f; return round_sub(d, std::max(std::fabs(f - std::round(f)) * 0.42f - 0.11f, b.y + 0.62f - std::fabs(p.y)), 0.03f);
        }
        if (what == 'o') { V3 q(p.x, p.y + b.y + 1.5f, p.z); return round_inter(q.y < -0.7f ? std::fabs(length(q.x, q.y + 0.7f) - 1.5f) - 0.10f : std::max(std::fabs(std::fabs(q.x) - 1.5f) - 0.10f, q.y - 0.3f), std::fabs(q.z) - 0.8f, 0.05f); }
        const float i = clamp(std::round(p.x / 0.40f), -12.f, 12.f); return round_inter(rect(p.x - 0.40f * i, p.y, 0.13f, 0.8f, 0.04f), std::fabs(p.z + b.z + 0.27f) - 0.05f, 0.02f);      // where it meets the rest of him
    }
    // his main board: a tall thin plate, things on it that no two places have alike. what: b the plate, c the chips, m the metal, g the gold
    static float board(V3 p, float W, float H, char what) {
        const float t = 0.09f, z = p.z; if (what == 'b') { float d = round_inter(rect(p.x, p.y, W, H, 0.5f), std::fabs(z) - t, 0.02f); for (int s = -1; s <= 1; s += 2) for (int u = -1; u <= 1; u += 2) d = std::max(d, 0.20f - length(p.x - s * (W - 0.5f), p.y - u * (H - 0.5f))); return d; }
        if (what == 'g') { float d = std::max(std::fabs(std::fabs(p.x) - W + 0.22f) - 0.13f, std::fabs(fract(p.y / 0.42f) - 0.5f) * 0.42f - 0.13f); d = std::max(d, std::fabs(p.y) - H + 1.2f); for (int s = -1; s <= 1; s += 2) for (int u = -1; u <= 1; u += 2) d = std::min(d, std::fabs(length(p.x - s * (W - 0.5f), p.y - u * (H - 0.5f)) - 0.29f) - 0.08f); return round_inter(d, std::fabs(std::fabs(z) - t) - 0.012f, 0.006f); }
        float d = 9; const float c = 1.15f; const int I = int(std::floor(p.x / c)), J = int(std::floor(p.y / c)); for (int j = J - 1; j <= J + 1; j++) for (int i = I - 1; i <= I + 1; i++) {
            const float cx = (i + 0.5f) * c, cy = (j + 0.5f) * c; if (std::fabs(cx) > W - 0.8f || std::fabs(cy) > H - 0.8f) continue; Rng G(77, uint32_t(i + 50), uint32_t(j + 90)); const float q = G(); const int big = ((j % 6) + 6) % 6; if (big < 2 && std::abs(2 * i + 1) < 3) continue;      // every so often a large one in the middle takes the room of four
            const int k = q < 0.42f ? 0 : q < 0.70f ? 1 : q < 0.93f ? 2 : 3; if (k == 3) continue; if ((k == 0) != (what == 'c') && !(k == 1 && what == 'c')) { if (what == 'c') continue; }
            if (what == 'c') { if (k == 0) d = std::min(d, box(p - V3(cx + G(-0.1f, 0.1f), cy + G(-0.1f, 0.1f), t + 0.10f), V3(G(0.26f, 0.46f), G(0.26f, 0.46f), 0.10f), 0.03f)); if (k == 1) for (int m = 0; m < 3; m++) d = std::min(d, box(p - V3(cx - 0.3f + 0.3f * m, cy, t + 0.06f), V3(0.08f, 0.16f, 0.06f), 0.02f)); }
            else { if (k == 1) for (int m = 0; m < 3; m++) d = std::min(d, box(V3(p.x - cx + 0.3f - 0.3f * m, std::fabs(p.y - cy) - 0.17f, p.z - t - 0.06f), V3(0.085f, 0.05f, 0.065f), 0.015f)); if (k == 2) { if (q < 0.80f) d = std::min(d, round_inter(length(p.x - cx, p.y - cy) - 0.36f, std::fabs(z - t - 0.27f) - 0.27f, 0.06f)); else d = std::min(d, box(p - V3(cx, cy, t + 0.13f), V3(0.44f, 0.36f, 0.13f), 0.05f)); } }
        }
        const float jj = std::floor(p.y / (6 * c)); for (int o = -1; o <= 1; o++) { const float cy = (jj + o) * 6 * c + c; if (std::fabs(cy) > H - 1.6f) continue; if (what == 'c') d = std::min(d, box(p - V3(0, cy, t + 0.10f), V3(0.98f, 0.98f, 0.10f), 0.03f)); else d = std::min(d, box(p - V3(0, cy, t + 0.21f), V3(0.66f, 0.66f, 0.05f), 0.02f)); }
        return d;
    }
    static float marks(V3 p, float R, int n) {                // a disc of glass that says how far he has turned: n fine lines, and a coarser ring inside
        const float r = length(p.x, p.z); Ring g = around(p.x, p.z, 0.90f * R, n), c = around(p.x, p.z, 0.78f * R, 32); float d = std::max(std::fabs(g.q.y) - 0.24f * kTau * 0.9f * R / n, std::fabs(g.q.x) - 0.045f * R); d = std::min(d, std::max(std::fabs(c.q.y) - (Rng(5, c.i)() < 0.5f ? 0.040f : 0.075f) * R, std::fabs(c.q.x) - 0.030f * R)); return round_inter(std::min(d, std::fabs(r - 0.97f * R) - 0.006f * R), std::fabs(p.y) - 0.012f, 0.004f);
    }
    static float bubbles(V3 p, const std::vector<float>& s) { float d = 1e9f; for (size_t i = 0; i + 3 < s.size(); i += 4) d = std::min(d, length(p - V3(s[i], s[i + 1], s[i + 2])) - s[i + 3]); return d; }

    // his head's shell in two halves, hollow; the eyes' holes are in the front one
    static float skull_half(const Head& H, V3 p, bool front, char what) {
        const float s = H.skull(p), cut = (front ? -1.f : 1.f) * (p.z + 1.9f - 0.10f * p.y); if (s > 1.5f) return s * 0.8f; if (what == 'm') { const float a = std::atan2(p.x, p.y), t = kTau / 12, i = std::round(a / t), b = i * t; V3 n(std::sin(b), std::cos(b), 0); float R = 3; for (int k = 0; k < 14; k++) R -= H.skull(V3(n.x * R, n.y * R, -1.9f + 0.1f * n.y * R)) + 1.05f; V3 q = p - V3(n.x * R, n.y * R, -1.9f + 0.10f * n.y * R - 0.30f); return round_inter(length(q.x, q.y) - 0.42f, std::fabs(q.z) - 0.34f, 0.05f); }
        float d = hollow(s, s, cut, p.x, p.y, 0.42f, 3.1f, what); if (what == 'o') { if (front) return 9; return d * 0.8f; } if (front && p.z > 0) d = round_sub(d, H.eyeball(p) - (H.ball + 0.60f), 0.16f); const float ex = std::fabs(p.x), er = length(p.y + 1.0f, p.z + 1.9f); if (ex > 9) d = round_sub(d, er - 4.62f, 0.08f); d = round_sub(d, std::max(length(p.x, p.z + 0.4f) - 4.7f, p.y + 9.0f), 0.12f);
        if (front) { const float in = H.shell(p); d = std::max(d, in); } else { d = round_sub(d, box(p - V3(0, 13.5f, -1.2f), V3(1.36f, 1.9f, 0.66f), 0.12f), 0.05f); } return d * 0.8f;
    }
    // a speaker for an ear, pulled out along x: k 0 the cone, 1 its coil, 2 the magnet, 3 the basket
    static float speaker(V3 p, int k) {
        const float r = length(p.y, p.z), x = p.x; if (k == 0) { float z = 0.9f - 0.42f * std::max(r - 0.9f, 0.f) + 0.10f * std::cos((r - 0.9f) * 9.0f) * smooth(2.3f, 2.8f, r); if (r < 0.95f) z = 0.55f + 0.42f * (1 - r * r); return round_inter(std::fabs(x + z) - 0.045f, r - 3.55f, 0.03f) * 0.7f; } if (k == 1) return round_inter(std::fabs(r - 0.95f) - 0.09f, std::fabs(x) - 0.55f, 0.03f) + 0.012f * std::cos(x * kTau / 0.085f);
        if (k == 2) { float d = round_inter(r - 1.75f, std::fabs(x) - 0.55f, 0.08f); return round_sub(d, std::max(std::fabs(r - 0.95f) - 0.13f, -x - 0.2f), 0.02f); } float d = round_inter(std::fabs(r - 3.5f) - 0.22f, std::fabs(x) - 0.12f, 0.05f); return d;
    }
    // a lens on z: how much its front and its back bulge (1 over the radius; under 0: hollow), its thickness in the middle, its radius, a bevel
    static float lens(V3 p, float c1, float c2, float t, float R, float b) {
        auto face = [](float z, float r, float c) { if (std::fabs(c) < 1e-4f) return z; const float q = 1 / c, l = length(r, z + q); return c > 0 ? l - q : -q - l; }; const float r = length(p.x, p.y); return round_inter(round_inter(face(p.z - 0.5f * t, r, c1), face(-p.z - 0.5f * t, r, c2), b), r - R, b);
    }

    // ---- an eye, drawn out along z
    static float mount(V3 p, float in, float R, float H) {    // the black ring that holds a lens: stepped, threaded outside, ribbed inside so that it throws no light back
        const float r = length(p.x, p.y), z = std::fabs(p.z); float d = round_inter(r - R, z - H, 0.05f); d = std::max(d, in + 0.05f * std::fabs(fract(p.z / 0.10f) - 0.5f) - r); d = round_sub(d, std::max(r - in - 0.45f * (R - in), H - 0.16f - p.z), 0.02f); if (p.z < 0) d = std::max(d, R - 0.035f * std::fabs(2 * fract(p.z / 0.085f) - 1) - 0.0f - R + (r - R + 0.035f)); return line(d, r - R, p.z - 0.3f * H, 0.03f, 0.05f, 0.02f) * 0.9f;
    }
    static float blades(V3 p, float R, float open, int n) {   // an iris of n thin blades, each lying over the next
        const float a = std::atan2(p.y, p.x), t = kTau / n; const int i0 = int(std::round(a / t)); float d = 9; for (int i = i0 - 4; i <= i0 + 4; i++) { const float f = i * t, c = std::cos(f), s = std::sin(f), u = p.x * c + p.y * s, v = -p.x * s + p.y * c; const float z = p.z - 0.045f * v; float e = std::max(open + 0.05f * v * v - u, std::fabs(v - 0.2f) - 0.80f * R); d = std::min(d, round_inter(e, std::fabs(z) - 0.010f, 0.006f)); } return std::max(d, length(p.x, p.y) - R) * 0.9f;
    }
    static float iris_ring(V3 p, float R) { const float r = length(p.x, p.y), a = std::atan2(p.y, p.x); float d = round_inter(std::fabs(r - R - 0.10f) - 0.26f - 0.012f * std::cos(90 * a) * smooth(R + 0.2f, R + 0.36f, r), std::fabs(p.z) - 0.30f, 0.05f); return round_sub(d, std::max(r - R - 0.02f, std::fabs(p.z) - 0.16f), 0.02f); }
    // a lens that is two liquids, sealed in a box of glass: water, and a drop of oil that bulges as it is told to. w the glass, a the water, o the oil, b a bubble, g the gold rings that tell it, s one of the two steel rings that hold it
    static float liquid(V3 p, float R, char what) {
        const float r = length(p.x, p.y), z = std::fabs(p.z), H = 0.46f * R, in = 0.86f * R; if (what == 's') { Ring g = around(p.x, p.y, 1.13f * R, 6); float d = round_inter(std::fabs(r - 1.05f * R) - 0.17f * R, z - 0.20f * H, 0.05f); d = round_sub(d, std::max(length(g.q) - 0.040f * R, -p.z), 0.01f); d = round_sub(d, std::max(r - 1.01f * R, -p.z), 0.02f); return line(d, r - 1.22f * R, p.z, 0.025f, 0.05f, 0.02f); }
        if (what == 'g') return round_inter(std::fabs(r - 0.835f * R) - 0.022f * R, std::fabs(z - 0.56f * H) - 0.14f * H, 0.02f); if (what == 'w') return std::max(round_inter(r - R, z - H, 0.06f), -round_inter(r - in, z - 0.74f * H, 0.03f)); if (what == 'a') return round_inter(r - in - 0.02f * R, z - 0.78f * H, 0.02f);      // the water reaches a little into the glass, and the glass wins
        if (what == 'o') { const float q = 1.30f * in, m = length(r, p.z + q - 0.36f * H) - q; return std::max(std::max(m, -p.z - 0.79f * H), r - in - 0.021f * R); }      // the oil lies at the back, and wins over the water
        return length(V3(p.x + 0.50f * in, p.y - 0.66f * in, p.z - 0.655f * H) * V3(1, 1, 1.25f)) - 0.075f * R;
    }
    static float sensor(V3 p, char what) {                    // b its ceramic bed, d the eye's own film, g gold
        const float x = std::fabs(p.x), y = std::fabs(p.y); if (what == 'b') { float d = box(p, V3(1.62f, 1.62f, 0.22f), 0.10f); d = round_sub(d, std::max(rect(p.x, p.y, 1.30f, 1.30f, 0.06f), 0.10f - p.z), 0.02f); return round_sub(d, std::max(rect(p.x, p.y, 1.06f, 1.06f, 0.05f), 0.0f - p.z), 0.02f); }
        if (what == 'd') return round_inter(rect(p.x, p.y, 0.90f, 0.90f, 0.03f), std::fabs(p.z - 0.05f - 0.018f * (x * x + y * y)) - 0.03f, 0.01f);
        const float a = std::max(x, y), b = std::min(x, y), i = std::min(std::round(b / 0.105f), 8.f); return round_inter(rect(a - 1.18f, b - 0.105f * i, 0.07f, 0.032f, 0.01f), std::fabs(p.z - 0.105f) - 0.012f, 0.005f);
    }
    static float cup(V3 p, char what) {                       // what an eye turns in: a bowl grown like his bones, a ring to hold it, places for six muscles
        const float l = length(p), r = length(p.x, p.y), a = std::atan2(p.y, p.x); if (what == 's') { Ring g = around(p.x, p.y, 6.35f, 12); return std::max(length(V3(g.q.x, g.q.y, p.z + 0.62f)) - 0.20f, 0.02f - std::max(std::fabs(g.q.x + g.q.y) * 0.5f, std::fabs(p.z + 0.42f) - 0.10f)); }
        const float th = std::atan2(r, -p.z), R = 6.0f; float best = 9; const float rows[3] = {0.42f, 0.80f, 1.16f}, w[3] = {0.150f, 0.185f, 0.160f}; const int n[3] = {6, 11, 14}; for (int i = 0; i < 3; i++) { float t = kTau / n[i], u = a / t + 0.5f * (i & 1); u = (u - std::round(u)) * t * std::sin(rows[i]); best = std::min(best, (length(u / (w[i] * (i == 1 ? 1.15f : 1.f)), (th - rows[i]) / w[i]) - 1) * w[i]); }
        float d = std::fabs(l - R) - 0.24f; d = smax(d, -best * R, 0.25f); d = std::max(d, p.z + 0.3f); d = smin(d, round_inter(std::fabs(r - 6.25f) - 0.50f, std::fabs(p.z + 0.72f) - 0.24f, 0.08f), 0.3f); d = smin(d, round_inter(std::fabs(r - 1.75f) - 0.35f, std::fabs(p.z + 5.95f) - 0.45f, 0.10f), 0.4f); return d * 0.8f;
    }
    static float half_ball(V3 p, float side) { const float l = length(p); float d = std::max(l - 5.62f, 5.32f - l); d = round_inter(d, 0.35f - side * p.y, 0.10f); return d; }      // a lid, whole
};
}  // namespace h5
