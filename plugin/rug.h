// rug.h -- a braided rug: one long plait of three, wound in a spiral and stitched to itself. One strand in three can carry light. And a darn.
#pragma once
#include "knit.h"
#include "mesh.h"
namespace h5 {
struct Rug {
    float radius = 62, pitch = 2.35f, thick = 0.46f, link = 3.0f; int fibres = 22; uint32_t seed = 4; float fuzz = 1; bool light = true; float crown = 0, tall = 0;      // crown, tall: for a hat, the crown's radius and height; the rest is brim
    V3 hat(V3 p) const {                  // how far out along the braid is how far down the hat
        const float s = length(p.x, p.z), e = 4.2f, top = crown - e, a1 = top, a2 = a1 + e * kPi / 2, a3 = a2 + tall - e - 2.2f, a4 = a3 + 2.2f * kPi / 2; float r, y, nr, ny;
        if (s < a1) { r = s; y = tall - 0.5f * (1 - s * s / (top * top)) * -1.2f; nr = 0; ny = 1; } else if (s < a2) { float a = (s - a1) / e; r = top + e * std::sin(a); y = tall - e + e * std::cos(a); nr = std::sin(a); ny = std::cos(a); } else if (s < a3) { r = crown + 0.03f * (s - a2); y = tall - e - (s - a2); nr = 1; ny = 0; } else if (s < a4) { float a = (s - a3) / 2.2f; r = crown + 0.03f * (a3 - a2) + 2.2f * (1 - std::cos(a)); y = 2.2f - 2.2f * std::sin(a); nr = std::cos(a); ny = std::sin(a); } else { r = crown + 0.03f * (a3 - a2) + 2.2f + (s - a4); y = -0.0085f * (s - a4) * (s - a4); nr = 0; ny = 1; }
        const float c = s > 1e-4f ? p.x / s : 0, d = s > 1e-4f ? p.z / s : 1, wave = s > a3 ? 0.05f * (s - a3) * std::sin(2 * std::atan2(c, d) + 0.7f) : 0; r += nr * p.y; y += ny * p.y + wave; return {r * c, y, r * d};
    }
    void build(Strands& W, Strands& L, Strands& H) const {
        std::vector<V3> C; std::vector<float> S; float a = 0, s = 0; const float r0 = 0.6f; while (true) { float r = r0 + pitch * a / kTau; if (r > radius) break; C.push_back({r * std::sin(a), 0, r * std::cos(a)}); S.push_back(s); float ds = link / 13; a += ds / std::max(r, 0.8f); s += ds; }
        const int n = int(C.size()), run = 3000, runs = (n + run - 1) / run; std::vector<Strands> w(runs * 3), l(runs * 3), h(runs * 3);
        parallel(runs * 3, [&](int job) {
            const int k = job % 3, q0 = std::max(0, (job / 3) * run - 3), q1 = std::min(n, (job / 3 + 1) * run + 3); std::vector<V3> P; for (int i = q0; i < q1; i++) { float f = kTau * (S[i] / link + k / 3.f); V3 t = normalize(C[std::min(i + 1, n - 1)] - C[std::max(i - 1, 0)]), side = cross(t, V3(0, 1, 0)); P.push_back(C[i] + side * (0.92f * thick * std::sin(f) * 1.35f) + V3(0, thick * (1.25f + 0.62f * std::sin(2 * f)), 0)); }
            const int m = int(P.size()); if (m < 5) return; auto at = [&](int i) { return length(C[q0 + i]) / radius; };
            if (light && k == 2) { Strands& Z = l[job]; Z.begin(); for (int i = 0; i < m; i++) Z.add(P[i], thick * 0.62f, at(i), S[q0 + i]); return; }
            for (int f = 0; f < fibres * 3; f++) {
                Rng R(seed, k, f); const int ply = f % 3; float rr = thick * 0.44f * std::sqrt((f / 3 + 0.5f) / fibres), a0 = f * 2.39996f, fr = thick * 0.46f * std::sqrt(0.62f / fibres) * R(0.8f, 1.2f), id = R(), wob = R(0, kTau); V3 U = any_perp(P[1] - P[0]); Strands& Z = w[job]; Z.begin();
                for (int i = 0; i < m; i++) { V3 t = normalize(P[std::min(i + 1, m - 1)] - P[std::max(i - 1, 0)]); U = normalize(U - t * dot(U, t)); V3 V = cross(t, U); float A = kTau * (ply / 3.f + S[q0 + i] * 0.42f), B = a0 - S[q0 + i] * 2.1f, g = 1 + 0.2f * std::sin(S[q0 + i] * 1.7f + wob); Z.add(P[i] + U * (0.50f * thick * std::cos(A) + rr * g * std::cos(B)) + V * (0.50f * thick * std::sin(A) + rr * g * std::sin(B)), fr, id, at(i)); }
            }
            Rng R(seed + 1, job); int c = int(fuzz * (S[q0 + m - 1] - S[q0]) * 26); for (int j = 0; j < c; j++) { int i = 1 + int(R() * (m - 3)); V3 t = normalize(P[i + 1] - P[i - 1]), o = normalize(any_perp(t) * R.n() + cross(t, any_perp(t)) * R.n()); if (o.y < -0.3f) o = -o; V3 p = P[i] + o * thick * 0.92f, d = normalize(o + t * R(-1, 1) + R.dir() * 0.4f), curl = R.dir() * R(0.3f, 1.6f); float len = 0.25f + 0.75f * R() * R(), id = R(); Strands& Z = h[job]; Z.begin(); for (int q = 0; q <= 6; q++) { Z.add(p, 0.0032f * (1 - 0.1f * q), id, at(i)); p += d * (len / 6); d = normalize(d + cross(curl, d) * 0.35f + R.dir() * 0.1f); } }
        });
        if (crown > 0) for (int i = 0; i < runs * 3; i++) for (Strands* z : {&w[i], &l[i], &h[i]}) for (auto& p : z->P) p = hat(p);
        for (int i = 0; i < runs * 3; i++) { W.append(w[i]); L.append(l[i]); H.append(h[i]); }
    }
};
// A darn: threads one way, then threads the other way woven over and under them, over a hole in any surface (given by its distance)
template <class F> void darn(const F& f, V3 c, V3 up, float size, int threads, float thick, uint32_t seed, Strands& W, Strands& H) {
    V3 n = normalize(gradient(f, c, 0.3f)), x = normalize(cross(up, n)), y = cross(n, x); const float gap = size / threads;
    auto on = [&](float u, float v, float lift) { V3 p = c + x * u + y * v; for (int i = 0; i < 12; i++) p -= n * clamp(f(p), -0.2f, 0.2f); return p + n * lift; };
    for (int way = 0; way < 2; way++) for (int k = 0; k < threads; k++) {
        Rng R(seed, way, k); float o = (k - (threads - 1) * 0.5f) * gap + R(-0.10f, 0.10f) * gap, lo = -size * 0.5f - R(0.05f, 0.5f), hi = size * 0.5f + R(0.05f, 0.5f); const int m = threads * 7; std::vector<V3> P;
        for (int i = 0; i <= m; i++) { float s = mix(lo, hi, i / float(m)), over = std::cos(kPi * (s / gap + (threads - 1) * 0.5f + k)) * (way ? -1 : 1), end = std::min(smooth(0, 0.04f, i / float(m)), smooth(1, 0.96f, i / float(m))); float w = 0.05f * gap * std::sin(s * 5 + k); P.push_back(way ? on(s, o + w, mix(-thick, thick * (1.0f + 0.85f * over), end)) : on(o + w, s, mix(-thick, thick * (1.0f + 0.85f * over), end))); }
        for (int g = 0; g < 36; g++) { Rng Q(seed + 5, way * 100 + k, g); float A0 = g * 2.39996f, rr = thick * 0.95f * std::sqrt((g + 0.5f) / 36), id = Q(); V3 U = any_perp(P[1] - P[0]); W.begin(); for (int i = 0; i <= m; i++) { V3 t = normalize(P[std::min(i + 1, m)] - P[std::max(i - 1, 0)]); U = normalize(U - t * dot(U, t)); float A = A0 + i * 0.55f; W.add(P[i] + (U * std::cos(A) + cross(t, U) * std::sin(A)) * rr, thick * 0.125f, id, 0); } }
        for (int j = 0; j < 40; j++) { Rng Q(seed + 6, way * 100 + k, j); int i = 1 + int(Q() * (m - 2)); V3 d = normalize(n + Q.dir() * 0.9f), p = P[i] + d * thick, curl = Q.dir() * 2.f; float L = Q(0.08f, 0.3f), id = Q(); H.begin(); for (int q = 0; q <= 5; q++) { H.add(p, 0.0013f, id, 1); p += d * (L / 5); d = normalize(d + cross(curl, d) * 0.4f); } }
    }
}
}  // namespace h5
