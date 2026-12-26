// suit.h -- the knitted suit: a trunk, two arms and two legs, each a tube of stitches; a rolled collar and cuffs in rib; a cord linked over every seam.
// Every garment comes from this code: only the numbers differ.
#pragma once
#include "knit.h"
#include "mesh.h"
namespace h5 {
struct Suit {
    std::vector<V3> trunk;                  // rows from the hem up: half its width, half its depth, how far forward its middle is ...
    std::vector<float> trunk_y;             // ... and the height of each
    float square = 2.35f;                   // 2 is an ellipse; more is squarer
    std::vector<Path> limbs;                // arms and legs: points and radii; the first points are inside the trunk
    std::vector<int> limb_cuff;             // 1: ends in a rolled cuff
    std::vector<V2> bend;                   // for each limb, where along it (0 to 1) the joint's ridges are, and how wide
    float hem = 0;                          // how much of the trunk's lower edge is in rib
    std::vector<V3> collar;                 // its section: radius across, height, radius front to back
    float gauge = 0.40f, row = 0.30f, yarn = 0.105f; int plies = 3, fibres = 12, steps = 14; float fuzz = 1; uint32_t seed = 1;
    V3 glow{0, 0, 0}; float glow_r = 0, glow_w = 0.42f;      // the ring of light-carrying yarn
    V3 focus{0, 0, 0}; float focus_r = 0; int focus_x = 6;   // near here the yarn is spun of that many more fibres
    float folds = 1; int only = 0; mutable Tally tally; bool do_trunk = true, do_limbs = true, do_collar = true; std::function<bool(V3)> hide;

    static float spline(const std::vector<float>& y, const std::function<float(int)>& v, float x) {      // through every row, smooth (monotone where they are)
        int n = int(y.size()), i = 0; while (i < n - 2 && x > y[i + 1]) i++; float h = y[i + 1] - y[i], t = clamp((x - y[i]) / h, 0, 1);
        auto m = [&](int k) { if (k == 0 || k == n - 1) return k ? (v(k) - v(k - 1)) / (y[k] - y[k - 1]) : (v(1) - v(0)) / (y[1] - y[0]); float a = (v(k) - v(k - 1)) / (y[k] - y[k - 1]), b = (v(k + 1) - v(k)) / (y[k + 1] - y[k]); return a * b <= 0 ? 0.f : 2 * a * b / (a + b); };
        float t2 = t * t, t3 = t2 * t; return v(i) * (2 * t3 - 3 * t2 + 1) + m(i) * h * (t3 - 2 * t2 + t) + v(i + 1) * (-2 * t3 + 3 * t2) + m(i + 1) * h * (t3 - t2);
    }
    V3 section(float y) const { return {spline(trunk_y, [&](int i) { return trunk[i].x; }, y), spline(trunk_y, [&](int i) { return trunk[i].y; }, y), spline(trunk_y, [&](int i) { return trunk[i].z; }, y)}; }
    float inside(V3 p) const {              // under 0 inside the trunk, about in centimetres
        if (p.y < trunk_y.front() || p.y > trunk_y.back()) return 1; V3 s = section(p.y); float l = std::pow(std::pow(std::fabs(p.x) / s.x, square) + std::pow(std::fabs(p.z - s.z) / s.y, square), 1 / square); return (l - 1) * std::min(s.x, s.y);
    }
    Surface trunk_surface() const {
        return Surface::make([&](float u, float t) { float y = mix(trunk_y.front(), trunk_y.back(), t), A = kTau * u, c = std::cos(A), s = std::sin(A); V3 k = section(y); float e = 2 / square;
            return V3(k.x * (s < 0 ? -1 : 1) * std::pow(std::fabs(s), e), y, k.z + k.y * (c < 0 ? -1 : 1) * std::pow(std::fabs(c), e)); }, 192, 96);
    }
    Surface limb_surface(const Path& p) const {
        auto F = p.frames(160, V3(1, 0, 0.2f)); return Surface::make([&, F](float u, float t) { float x = sat(t) * 159; int i = std::min(int(x), 158); float s = x - i, A = kTau * u, r = p.rad(t); V3 o = mix(F[i].o, F[i + 1].o, s), X = mix(F[i].x, F[i + 1].x, s), Y = mix(F[i].y, F[i + 1].y, s); return o + (X * std::cos(A) + Y * std::sin(A)) * r; }, 96, 128);
    }
    Knit base(uint32_t sd) const {
        Knit k; k.stitch = gauge; k.row = row; k.yarn = yarn; k.plies = plies; k.fibres = fibres; k.fuzz = fuzz; k.steps = steps; k.seed = seed * 101 + sd; k.hide = hide; k.only = only; k.tally = &tally;
        if (glow_r > 0) k.glow = [this](V3 p) { float d = length(p - glow); return std::fabs(d - glow_r) < glow_w * 0.5f ? 1.f : 0.f; };
        if (focus_r > 0) k.finer = [this](V3 p) { return length(p - focus) < focus_r ? float(focus_x) : 1.f; };
        return k;
    }
    // everything: wool, light-carrying yarn, loose hairs, and the linked seams (wool too)
    void build(Strands& W, Strands& L, Strands& H) const {
        Surface T = trunk_surface();
        if (do_trunk) {
            Knit k = base(1); k.puff = [this](float u, float v) { float a = kTau * u; return folds * (0.10f * std::sin(3 * a + 1.3f * std::sin(v * 0.21f)) * smooth(22, 6, v) * smooth(0, 5, v) + 0.05f * noise3(V3(std::cos(a) * 2.2f, v * 0.16f, std::sin(a) * 2.2f), 9)); };
            auto under = hide; k.hide = [this, under](V3 p) { if (under && under(p)) return true; if (do_limbs) for (auto& l : limbs) { float t = 0, m = 1e9f; for (int i = 0; i <= 24; i++) { float d = length(l.at(i / 24.f) - p) - l.rad(i / 24.f); if (d < m) { m = d; t = i; } } if (m < -0.9f && t > 0.5f) return true; } return false; };
            if (hem > 0) { const float hm = hem; k.rib = [hm](float s, float v) { int m = ((int(s) % 4) + 4) % 4; return v > hm || m < 2 ? 1.f : -1.f; }; }
            // rounds of decreases: fewer stitches where the body narrows
            float v = 0; int wales = int(std::round(T.round_at(T.len * 0.3f) / gauge));
            while (v < T.len - row) { float want = T.round_at(v + 2) / gauge; int w = int(std::round(std::max(want, 24.f))); if (v > 1) w = std::min(w, wales); else for (float e = 0; e < T.len * 0.5f && T.round_at(e) / (T.round_at(e * 0.5f) / gauge) < 1.36f * gauge; e += row) w = std::max(w, int(T.round_at(e) / (1.36f * gauge))); float e = v; while (e < T.len - row && T.round_at(e) / w > 0.70f * gauge && T.round_at(e) / w < 1.40f * gauge) e += row; if (e < v + 3 * row) e = v + 3 * row; e = std::min(e, T.len); wales = w; h5::knit(T, k, v, e, w, W, L, H); v += std::max(1, int((e - v) / row)) * row; }
        }
        if (do_limbs) for (size_t i = 0; i < limbs.size(); i++) {
            const Path& p = limbs[i]; Surface S = limb_surface(p); Knit k = base(uint32_t(10 + i)); auto under = hide; k.hide = [this, under](V3 q) { return (under && under(q)) || inside(q) < -0.55f; };
            float ra = 0; for (int q = 0; q <= 20; q++) ra = std::max(ra, p.rad(0.2f + 0.6f * q / 20)); int w = std::max(16, int(std::round(kTau * ra * 0.93f / gauge))); V2 b = i < bend.size() ? bend[i] : V2{0.5f, 0};
            k.puff = [this, i, b](float u, float v) { float a = kTau * u; return folds * (0.07f * std::sin(v * 1.9f + 1.7f * std::sin(a + i) + 0.8f * std::sin(2 * a)) * (b.y > 0 ? 0.6f : 1.f) + 0.05f * noise3(V3(std::cos(a), v * 0.3f, std::sin(a) + 3 * i), 21)); };
            if (b.y > 0) { float len = S.len; k.rib = [b, len](float, float v) { float t = std::fabs(v / len - b.x) / b.y; if (t > 1) return 1.f; return std::sin(v * kTau / 1.20f) > 0 ? 1.f : -1.f; }; }
            float end = S.len - (i < limb_cuff.size() && limb_cuff[i] ? 1.6f : 0.f); h5::knit(S, k, 0, end, w, W, L, H);
            if (i < limb_cuff.size() && limb_cuff[i]) {                    // a cuff in rib that turns back on itself
                float r = p.rad(1); auto F = p.frames(80, V3(1, 0, 0.2f)); auto f1 = F[79]; V3 e = f1.o; float back = 2.6f / S.len; V3 o0 = p.at(1 - back);
                Surface C = Surface::make([&](float u, float t) { float A = kTau * u, q = t * 5; float along, rr; if (q < 2) { along = mix(-2.5f, 0.55f, q / 2); rr = r + mix(0.10f, 0.30f, smooth(0, 0.5f, q / 2)); } else if (q < 3) { float g = (q - 2) * kPi; along = 0.55f + 0.17f * std::sin(g); rr = r + 0.30f - 0.17f * (1 - std::cos(g)); } else { along = mix(0.55f, -1.4f, (q - 3) / 2); rr = r - 0.04f; }
                    V3 dir = normalize(e - o0); return e + dir * along + (f1.x * std::cos(A) + f1.y * std::sin(A)) * rr; }, 96, 48);
                Knit c = base(uint32_t(50 + i)); c.rib = [](float s, float) { int m = ((int(s) % 4) + 4) % 4; return m < 2 ? 1.f : -1.f; }; c.stitch = gauge * 0.8f; int cw = int(std::round(kTau * (r + 0.3f) / (gauge * 0.80f) / 4)) * 4; c.hide = hide; h5::knit(C, c, 0, C.len, cw, W, L, H);
            }
            // the seam: a cord linked over the line where the limb leaves the trunk
            std::vector<V3> Q, O; const int m = 220; for (int q = 0; q < m; q++) { float u = q / float(m), v = S.len * 0.02f; V3 P, du, dv; bool found = false; for (; v < S.len * 0.7f; v += 0.05f) { S.at(u, v, P, du, dv); if (inside(P) > 0) { found = true; break; } } if (!found) { Q.clear(); break; } Q.push_back(P); O.push_back(normalize(cross(du, dv) * (1 / std::max(length(cross(du, dv)), 1e-6f)) + normalize(V3(P.x, 0, P.z)) * 0.9f)); }
            if (Q.size() == size_t(m) && only != 2) { for (int it = 0; it < 6; it++) { auto R = Q; for (int q = 0; q < m; q++) Q[q] = (R[(q + m - 1) % m] + R[q] * 2 + R[(q + 1) % m]) * 0.25f; } cord(Q, O, 0.20f, W, H, uint32_t(70 + i)); }
        }
        if (do_collar && collar.size() > 1) {
            Path c; for (auto& q : collar) c.p.push_back(q); c.r = {1};
            Surface C = Surface::make([&](float u, float t) { V3 q = c.at(t); float A = kTau * u; return V3(q.x * std::sin(A), q.y, section(trunk_y.back()).z + q.z * std::cos(A)); }, 128, 64);
            Knit k = base(90); k.rib = [](float s, float) { int m = ((int(s) % 4) + 4) % 4; return m < 2 ? 1.f : -1.f; }; int w = int(std::round(C.round_at(C.len * 0.35f) / (gauge * 0.80f) / 4)) * 4; h5::knit(C, k, 0, C.len, w, W, L, H);
        }
    }
    // the same garment as smooth sheets (for a viewport, a line drawing, or a program without this plug-in)
    static Mesh sheet(const Surface& S, float lift, int nu = 144, float step = 0.5f, const std::function<float(V3)>& cut = nullptr) {
        Mesh m; const int nv = std::max(4, int(S.len / step)); for (int j = 0; j <= nv; j++) for (int i = 0; i < nu; i++) { V3 P, a, b; S.at(i / float(nu), S.len * j / nv, P, a, b); V3 N = normalize(cross(a, b)); m.P.push_back(P + N * lift); m.N.push_back(N); }
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { uint32_t q[4] = {uint32_t(j * nu + i), uint32_t(j * nu + (i + 1) % nu), uint32_t((j + 1) * nu + (i + 1) % nu), uint32_t((j + 1) * nu + i)}; if (cut && cut(m.P[q[0]]) < 0 && cut(m.P[q[2]]) < 0) continue; m.q.insert(m.q.end(), q, q + 4); }
        return m;
    }
    Mesh sheets(float lift = 0.08f) const {
        Mesh m; if (do_trunk) m.add(sheet(trunk_surface(), lift)); if (do_limbs) for (auto& l : limbs) m.add(sheet(limb_surface(l), lift, 96, 0.4f, [this](V3 p) { return inside(p) + 0.1f; }));
        if (do_collar && collar.size() > 1) { Path c; for (auto& q : collar) c.p.push_back(q); m.add(sheet(Surface::make([&](float u, float t) { V3 q = c.at(t); float A = kTau * u; return V3(q.x * std::sin(A), q.y, section(trunk_y.back()).z + q.z * std::cos(A)); }, 128, 64), 0.02f, 128, 0.15f)); } return m;
    }
    // a linked cord: two strands that cross over and over, like a chain stitch
    void cord(const std::vector<V3>& Q, const std::vector<V3>& O, float rad, Strands& W, Strands& H, uint32_t sd) const {
        const int m = int(Q.size()); std::vector<float> S(m + 1, 0.f); for (int i = 0; i < m; i++) S[i + 1] = S[i] + length(Q[(i + 1) % m] - Q[i]); float len = S[m]; int links = int(std::round(len / 0.42f)), n = links * 12;
        auto at = [&](const std::vector<V3>& A, float s) { s = std::fmod(s + len, len); int i = int(std::upper_bound(S.begin(), S.end(), s) - S.begin()) - 1; i = std::min(std::max(i, 0), m - 1); return mix(A[i], A[(i + 1) % m], (s - S[i]) / std::max(S[i + 1] - S[i], 1e-6f)); };
        for (int side = 0; side < 2; side++) {
            std::vector<V3> C(n + 1); for (int i = 0; i <= n; i++) { float s = len * i / n, a = kTau * i / 12.f * 0.5f + kPi * side; V3 o = normalize(at(O, s)), t = normalize(at(Q, s + 0.05f) - at(Q, s - 0.05f)), b = cross(t, o); C[i] = at(Q, s) + o * (0.13f + 0.085f * std::cos(2 * a)) + b * (rad * 0.80f * std::sin(a)); }
            for (int f = 0; f < plies * fibres; f++) { Rng R(sd, side, f); float aa = f * 2.39996f, rr = yarn * 0.92f * std::sqrt((f + 0.5f) / (plies * fibres)), fr = yarn * std::sqrt(0.62f / (plies * fibres)) * R(0.85f, 1.2f), id = R(); W.begin(); V3 U = any_perp(C[1] - C[0]);
                for (int i = 0; i <= n; i++) { V3 t = normalize(C[std::min(i + 1, n)] - C[std::max(i - 1, 0)]); U = normalize(U - t * dot(U, t)); V3 V = cross(t, U); float a = aa + S[0] + len * i / n * kTau * twistd; W.add(C[i] + (U * std::cos(a) + V * std::sin(a)) * rr, fr, id, 0); } }
            int hairs = int(fuzz * links * 7); for (int h = 0; h < hairs; h++) { Rng R(sd + 9, side, h); int i = 1 + int(R() * (n - 2)); V3 o = normalize(at(O, len * i / n)), t = normalize(C[i + 1] - C[i - 1]), d = normalize(o * R(0.3f, 1) + t * R(-1, 1) + R.dir() * 0.4f), p = C[i] + d * yarn * 0.8f, curl = R.dir() * R(0.5f, 2.6f); float L = 0.08f + 0.26f * R(), id = R(); H.begin(); for (int k = 0; k <= 6; k++) { H.add(p, 0.0012f * (1 - 0.1f * k), id, 1); p += d * (L / 6); d = normalize(d + cross(curl, d) * 0.42f + R.dir() * 0.1f); } }
        }
    }
    static constexpr float twistd = 1.1f;
};

// H5's own numbers: a soft pear, 42 cm from hem to collar
inline Suit h5_suit() {
    Suit s; s.trunk_y = {41.0f, 42.2f, 44.5f, 48.0f, 53.0f, 59.0f, 65.0f, 70.5f, 75.5f, 79.0f, 81.5f, 83.5f};
    s.trunk = {{6.0f, 5.4f, 0.0f}, {9.4f, 8.2f, 0.1f}, {12.6f, 10.9f, 0.3f}, {14.3f, 12.4f, 0.5f}, {14.9f, 12.9f, 0.7f}, {14.4f, 12.4f, 0.7f}, {13.3f, 11.4f, 0.5f}, {12.2f, 10.3f, 0.3f}, {10.7f, 9.0f, 0.1f}, {8.7f, 7.6f, 0.0f}, {6.9f, 6.5f, 0.0f}, {5.7f, 5.7f, 0.0f}};
    s.collar = {{7.5f, 80.6f, 6.9f}, {6.75f, 81.9f, 6.45f}, {6.25f, 83.3f, 6.1f}, {5.95f, 84.7f, 5.85f}, {5.62f, 85.45f, 5.55f}, {5.22f, 85.2f, 5.18f}, {5.05f, 84.2f, 5.05f}, {5.0f, 82.4f, 5.0f}};
    return s;
}
}  // namespace h5
