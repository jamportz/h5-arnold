// wool.h -- knitting at its true fineness. The pattern is a chart of strips (ropes, plaits, honeycomb, diamonds, moss), and where a rope crosses, its
// stitches cross: the loops still hang from one another, row to row. A yarn is spun as yarn is: three plies, hundreds of fibres in each, every fibre
// a few centimetres long with two ends of its own. Nothing is a texture, and nothing is left out where no one will look.
#pragma once
#include "suit.h"
namespace h5 {
struct Place { float x, z, face; };       // where a column of stitches is at some height: across (in stitches), out (in yarn radii), and 1 for knit, -1 for purl

struct Chart {                            // half a round, from the middle of the front to the middle of the back; the other half is its mirror image
    struct Strip { char kind; int wide, x0; }; std::vector<Strip> s; int half = 0;
    Chart() {}
    Chart(const std::string& t, int want) {      // "h16-2r6m*": a letter and how many stitches; * takes what is left
        int star = -1; for (size_t i = 0; i < t.size();) { char k = t[i++]; if (t[i] == '*') { star = int(s.size()); s.push_back({k, 0, 0}); i++; } else { int n = 0; while (i < t.size() && isdigit(t[i])) n = n * 10 + (t[i++] - '0'); s.push_back({k, n, 0}); } }
        int sum = 0; for (auto& q : s) sum += q.wide; if (star >= 0) s[star].wide = std::max(0, want - sum); for (auto& q : s) { q.x0 = half; half += q.wide; }
    }
    const Strip& find(int m) const { for (auto& q : s) if (m < q.x0 + q.wide) return q; return s.back(); }
    static Place at(const Strip& q, int w, float r, int j) {      // w: which column of the strip; r: the height in rows; j: the row it is knitted in
        const float over = 2.0f;         // a crossing: one strand rides over the other by the thickness of the cloth
        switch (q.kind) {
        case 'k': return {float(w), 0, 1}; case 'm': return {float(w), 0.1f, ((w + j) & 1) ? 1.f : -1.f}; case 'b': return {float(w), 0, (w % 4) < 2 ? 1.f : -1.f};
        case 'r': { const int s = w / 3, k = w % 3 - 1; const float f = kPi * (r / 8 + s), c = std::cos(f); return {2.5f - 1.5f * c * (1.2f - 0.2f * c * c) + k, 1.3f + over * std::sin(f) - 0.45f * k * k, 1}; }      // a rope: two strands of three, crossed every eighth row
        case 'p': { const int s = w / 3, k = w % 3 - 1; const float f = kTau * (r / 24 + s / 3.f); return {4 + 3.05f * std::sin(f) + k, 1.4f + over * std::sin(2 * f) - 0.45f * k * k, 1}; }                                   // a plait of three
        case 'h': { const int cell = w / 8, s = (w % 8) / 2; const bool top = s == 1 || s == 2; const float k = (w & 1) - 0.5f, m = 1 - std::cos(kTau * r / 8), dir = (s & 1) ? -1.f : 1.f; return {cell * 8 + 2 * s + 0.5f + dir * m + k, top ? 1.75f - 0.3f * k * k : -0.70f, 1}; }      // honeycomb: of four strands of two, the middle pair always rides in front, and goes from one neighbour to the other and back
        case 'd': {                       // a diamond, 14 wide: two strands of two that go out, come back and cross, over a ground that is moss inside and purl outside
            const float f = kPi * r / 26, S = std::asin(0.93f * std::sin(f)) / 1.195f, A = 6.5f + 5.4f * S, B = 6.5f - 5.4f * S, way = std::cos(f) > 0 ? 1.f : -1.f, near = gauss(A - 6.5f, 1.5f); if (w < 4) { const bool a = w < 2; const float k = (w & 1) - 0.5f; return {(a ? A : B) + k, 1.35f + over * 0.9f * near * (a ? way : -way), 1}; }
            const int g = w - 4; const float cl = std::min(A, B), cr = std::max(A, B) - 2, sl = smooth(-0.9f, 0.9f, g + 0.5f - cl - 0.5f), sr = smooth(-0.9f, 0.9f, g + 0.5f - cr - 0.5f), hid = std::max(4 * sl * (1 - sl), 4 * sr * (1 - sr)); const bool in = sl > 0.5f && sr < 0.5f; return {g + 2 * sl + 2 * sr, -1.6f * hid + (in ? 0.15f : -0.1f), in ? (((g + j) & 1) ? 1.f : -1.f) : -1.f};
        }
        default: return {float(w), -0.25f, -1};      // purl
        }
    }
};

struct Row { std::vector<V3> C, T, U, W, O; std::vector<float> S; std::vector<char> off; uint32_t id; };      // the middle of the yarn along one round, with its frames and its length so far

struct Spun {                             // how the yarn is spun
    float yarn = 0.088f, twist = 1.7f, staple = 4.6f, thick = 0.0012f, crimp = 1; int plies = 3, fibres = 170; uint32_t seed = 1; float nep = 0;      // yarn: its radius; twist: turns in a centimetre; staple: a fibre's length; thick: a fibre's radius; nep: flecks in a metre
    template <class F> void pieces(const Row& w, int a, int b, int slot, const F& f) const {      // the fibres that lie end to end in one place of the yarn's section, between points a and b
        Rng R(seed, w.id * 1009 + slot, 5); const float L0 = w.S[a], L1 = w.S[b]; float s = L0 - staple * R(); int q = a; while (s < L1) {
            const float l = staple * R(0.72f, 1.28f), s0 = std::max(s, L0), s1 = std::min(s + l, L1); const uint32_t id = hash(R.s, uint32_t(slot)); if (s1 - s0 > 0.12f) { while (q < b && w.S[q + 1] <= s0) q++; int e = q; while (e < b && w.S[e] < s1) e++; if (e - q >= 2) f(q, e, id, s >= L0, s + l <= L1); } s += l * 0.985f; } }
    void count(const Row& w, int a, int b, size_t& nc, size_t& np) const { for (int k = 0; k < plies * fibres; k++) pieces(w, a, b, k, [&](int q, int e, uint32_t, bool, bool) { nc++; np += size_t(e - q + 3); }); }
    // writes the fibres of points a to b: points (one more beyond each end, as Catmull-Rom wants), how many in each, a radius and a number for its colour
    void spin(const Row& w, int a, int b, V3* P, uint32_t* n, float* rad, float* tint) const {
        const float Rp = plies > 1 ? yarn * 0.50f : 0, rp = plies > 1 ? yarn * 0.52f : yarn; const int F = fibres; for (int k = 0; k < plies * F; k++) { const int p = k / F, m = k % F; const float r0 = std::sqrt((m + 0.5f) / F), aa = m * 2.39996f, one = F > 1 ? 1.f : 0.f;
            pieces(w, a, b, k, [&](int q, int e, uint32_t id, bool head, bool tail) {
                Rng R(id, 9); const float wob = R(0, kTau), lam = R(1.5f, 3.6f), w1 = kTau / R(0.24f, 0.44f), w2 = kTau / R(0.24f, 0.44f), p1 = R(0, kTau), p2 = R(0, kTau), am = crimp * thick * R(1.2f, 4.2f), tw = twist * R(1.45f, 1.75f), f0 = R() < 0.42f ? R(0.4f, 1.f) : R(0.f, 0.3f), f1 = R() < 0.42f ? R(0.4f, 1.f) : R(0.f, 0.3f), le = R(0.35f, 0.95f), fa = R(0, kTau), da = R(-1.6f, 1.6f); *rad++ = thick * R(0.80f, 1.25f); *tint++ = R(); const int c = e - q + 1; *n++ = uint32_t(c + 2); V3* o = P + 1;
                for (int i = q; i <= e; i++) {
                    const float s = w.S[i], A = kTau * (p / float(plies) + s * twist), Q = aa - kTau * s * tw, mig = one * clamp(r0 + 0.26f * std::sin(kTau * s / lam + wob), 0.02f, 1.10f) * rp; float x = Rp * std::cos(A) + mig * std::cos(Q) + am * std::sin(w1 * s + p1), y = Rp * std::sin(A) + mig * std::sin(Q) + am * std::sin(w2 * s + p2); V3 c_ = w.C[i];
                    float u = 0; if (head) u = std::max(u, f0 * sat(1 - (s - w.S[q]) / le)); if (tail) u = std::max(u, f1 * sat(1 - (w.S[e] - s) / le)); if (u > 0) { const float t = u * u * (3 - 2 * u) * (0.07f + 0.17f * std::max(f0, f1)), B = fa + da * u; x += t * std::cos(B); y += t * std::sin(B); c_ += w.O[i] * (0.35f * t); }      // an end works loose
                    *o++ = c_ + w.U[i] * x + w.W[i] * y;
                }
                P[0] = P[1] * 2 - P[2]; P[c + 1] = P[c] * 2 - P[c - 1]; P += c + 2;
            });
        }
    }
    // flecks: little knots of odd wool, as in tweed
    void neps(const Row& w, Strands& out) const {
        const float every = 100 / std::max(nep, 1e-3f), L = w.S.back(); Rng R(seed + 3, w.id, 21); for (float s = every * R(); s < L; s += every * R(0.4f, 1.6f)) { int q = int(std::upper_bound(w.S.begin(), w.S.end(), s) - w.S.begin()); if (q < 3 || q > int(w.S.size()) - 4 || w.off[q]) continue; const float col = 1 + std::floor(R() * 4), size = R(0.7f, 1.15f); const V3 c = w.C[q] + w.O[q] * (0.55f * yarn);
            for (int f = 0, all = std::max(60, plies * fibres); f < all; f++) { const V3 ax = normalize(w.T[q] + R.dir() * 0.9f), a = any_perp(ax), b = cross(ax, a); const float r = yarn * size * std::cbrt(R()) * 0.9f, ph = R(0, kTau), l = yarn * size * R(1.2f, 2.6f), tn = R(0.6f, 2.2f) * kPi, id = col + 0.98f * R(); out.begin(); for (int i = 0; i <= 12; i++) { const float t = i / 12.f - 0.5f, B = ph + tn * t; out.add(c + ax * (l * t * 1.6f) + (a * std::cos(B) + b * std::sin(B)) * (r * (1 - 1.6f * t * t)), thick, id, id); } } }
    }
};

struct Piece {                            // one tube of a garment
    Surface S; Chart chart; float v0 = 0, v1 = 0, row = 0.25f, yarn = 0.088f, u0 = 0, rib_to = 0; int steps = 20; uint32_t seed = 1; bool yoke = false; float gauge = 0.33f; std::function<bool(V3)> hide; std::function<float(float, float)> puff;
    float all(float v) const { return yoke ? std::min(2.f * chart.half, S.round_at(clamp(v, 0, S.len)) / gauge) : 2.f * chart.half; }      // stitches in the round at a height: above the arms a jumper is decreased, along four lines
    std::vector<Row> rows(Tally* tally) const {
        const int nr = std::max(1, int((v1 - v0) / row)), H = chart.half; std::vector<Row> out(nr); std::vector<long> made(nr, 0); std::vector<double> len(nr, 0);
        parallel(nr, [&](int j) {
            struct At { float y, z, f; }; auto pos = [&](int i, float r) { const int m = i >= 0 ? i : -1 - i; const auto& q = chart.find(m); const float v = v0 + r * row; Place a = Chart::at(q, m - q.x0, r - rib_to / row, j); if (v < v0 + rib_to) { a = {float(m - q.x0), 0, ((m % 4) < 2) ? 1.f : -1.f}; } const float t = smooth(0, 3, r - rib_to / row); a.z *= t; const float X = q.x0 + mix(float(m - q.x0), a.x, t) + 0.5f, N = all(v); float y = X < 0.5f * H ? X : 0.5f * N - (H - X); if (yoke && std::min(X, H - X) > 0.25f * N - 0.25f) y = -1e9f; return At{y < -1e8f ? y : i >= 0 ? y : -y, a.z, a.face}; };
            std::vector<std::pair<float, int>> o; for (int i = -H; i < H; i++) { At a = pos(i, j + 0.5f); if (a.y > -1e8f) o.push_back({a.y, i}); } std::sort(o.begin(), o.end()); const int nw = int(o.size()), n = nw * steps + 1; Row& R = out[j]; R.id = seed * 4096 + j; if (nw < 8) return; const float N = all(v0 + (j + 0.5f) * row);
            R.C.resize(n); R.O.resize(n); R.off.assign(n, 0); auto fix = [&](At a, int i) { return a.y < -1e8f ? At{pos(i, j + 0.5f).y, a.z, a.f} : a; };
            for (int k = 0; k < nw; k++) {
                const int i = o[k].second, ip = o[(k + nw - 1) % nw].second, in = o[(k + 1) % nw].second; const float r0 = j - 0.86f; const At a0 = fix(pos(i, r0), i); At pp = fix(pos(ip, r0), ip), nn = fix(pos(in, r0), in); if (k == 0) pp.y -= N; if (k == nw - 1) nn.y += N; Rng G(seed, j * 7919 + i + 4000, 11); const float jx = G(-0.05f, 0.05f), jy = G(-0.05f, 0.05f), face = pos(i, j + 0.5f).f, fp = pos(ip, j + 0.5f).f, fn = pos(in, j + 0.5f).f;
                for (int q = 0; q < steps + (k == nw - 1 ? 1 : 0); q++) {
                    const float t = float(q) / steps, f = t < 0.12f ? mix(0.5f * (fp + face), face, t / 0.12f) : t > 0.88f ? mix(face, 0.5f * (face + fn), (t - 0.88f) / 0.12f) : face; const V3 l = loop_path(t, f); const float e = std::sin(kPi * t), r = j + l.y - 0.86f + jy * e; const At a = fix(pos(i, r), i); const float s0 = 0.5f * (1 - smooth(0, 0.32f, t)), s1 = 0.5f * smooth(0.68f, 1, t);
                    const float y = a.y + l.x - 0.5f + jx * e + (pp.y + 1 - a0.y) * s0 + (nn.y - 1 - a0.y) * s1, z = a.z + (pp.z - a0.z) * s0 + (nn.z - a0.z) * s1, v = v0 + (r + 0.5f + y / N) * row; V3 P, du, dv; S.at(y / all(v) + u0 + 1, v, P, du, dv); const V3 O = normalize(cross(du, dv)); if (puff) P += O * puff(fract(y / N + 1), v); const int at = k * steps + q; R.C[at] = P + O * (yarn * (1.05f * l.z + z + 0.55f * f)); R.O[at] = O; if (hide && hide(P)) R.off[at] = 1;
                }
            }
            for (int it = 0; it < 2; it++) { auto c = R.C; for (int q = 1; q < n - 1; q++) R.C[q] = c[q] * 0.5f + (c[q - 1] + c[q + 1]) * 0.25f; }
            R.T.resize(n); R.U.resize(n); R.W.resize(n); R.S.assign(n, 0.f); for (int q = 0; q < n; q++) R.T[q] = normalize(R.C[std::min(q + 1, n - 1)] - R.C[std::max(q - 1, 0)]); R.U[0] = any_perp(R.T[0]); for (int q = 1; q < n; q++) { R.U[q] = normalize(R.U[q - 1] - R.T[q] * dot(R.U[q - 1], R.T[q])); R.S[q] = R.S[q - 1] + length(R.C[q] - R.C[q - 1]); if (!R.off[q]) { made[j]++; len[j] += R.S[q] - R.S[q - 1]; } } for (int q = 0; q < n; q++) R.W[q] = cross(R.T[q], R.U[q]); made[j] /= steps;
        });
        if (tally) for (int j = 0; j < nr; j++) { tally->stitches += made[j]; tally->yarn += len[j]; } return out;
    }
};
}  // namespace h5
