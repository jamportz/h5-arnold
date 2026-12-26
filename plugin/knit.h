// knit.h -- knitting, stitch by stitch. A surface is a table of rings; rows of loops run round it as one spiral, as on a circular machine; each
// loop hangs from the one below. A yarn is plies twisted together, a ply is fibres twisted together, and some fibres work loose.
#pragma once
#include "iris.h"
#include "vec.h"
namespace h5 {
// A tube-like surface: u goes round it (0 to 1, even in length), v along it in centimetres.
struct Surface {
    int nu = 0, nv = 0; float len = 0; std::vector<V3> p;                  // nv rings of nu points
    std::vector<float> around;                                             // each ring's length round
    V3 raw(int i, int j) const { return p[size_t(clamp(float(j), 0.f, float(nv - 1))) * nu + ((i % nu) + nu) % nu]; }
    // Catmull-Rom both ways, with its two derivatives
    void at(float u, float v, V3& P, V3& du, V3& dv) const {
        float x = fract(u) * nu, y = clamp(v / len, 0.f, 1.f) * (nv - 1); int i = int(x), j = std::min(int(y), nv - 2); float s = x - i, t = y - j, w[4], dw[4], k[4], dk[4];
        auto cr = [](float t, float* w, float* d) { float t2 = t * t, t3 = t2 * t; w[0] = 0.5f * (-t3 + 2 * t2 - t); w[1] = 0.5f * (3 * t3 - 5 * t2 + 2); w[2] = 0.5f * (-3 * t3 + 4 * t2 + t); w[3] = 0.5f * (t3 - t2);
            d[0] = 0.5f * (-3 * t2 + 4 * t - 1); d[1] = 0.5f * (9 * t2 - 10 * t); d[2] = 0.5f * (-9 * t2 + 8 * t + 1); d[3] = 0.5f * (3 * t2 - 2 * t); };
        cr(s, w, dw); cr(t, k, dk); P = du = dv = V3(0, 0, 0);
        for (int b = 0; b < 4; b++) { V3 a(0, 0, 0), d(0, 0, 0); for (int c = 0; c < 4; c++) { V3 q = raw(i + c - 1, j + b - 1); a += q * w[c]; d += q * dw[c]; } P += a * k[b]; du += d * k[b]; dv += a * dk[b]; }
        du = du * float(nu); dv = dv * float((nv - 1) / len);
    }
    // from any function of (angle 0..1, along 0..1): rings are made even round, and along by their mean spacing
    template <class F> static Surface make(const F& f, int nu, int nv) {
        Surface s; s.nu = nu; s.nv = nv; const int over = 6, K = 220; std::vector<float> L(K + 1, 0.f);
        for (int j = 1; j <= K; j++) { float d = 0; for (int i = 0; i < 24; i++) d += length(f(i / 24.f, j / float(K)) - f(i / 24.f, (j - 1) / float(K))) / 24; L[j] = L[j - 1] + d; }
        s.len = L[K]; s.p.resize(size_t(nu) * nv); s.around.resize(nv);
        for (int j = 0; j < nv; j++) {
            float want = s.len * j / (nv - 1); int k = int(std::upper_bound(L.begin(), L.end(), want) - L.begin()) - 1; k = std::min(std::max(k, 0), K - 1); float t = (k + (want - L[k]) / std::max(L[k + 1] - L[k], 1e-6f)) / K;
            std::vector<V3> r(nu * over + 1); std::vector<float> l(nu * over + 1, 0.f); for (int i = 0; i <= nu * over; i++) { r[i] = f(fract(i / float(nu * over)), t); if (i) l[i] = l[i - 1] + length(r[i] - r[i - 1]); }
            s.around[j] = l.back(); int m = 0; for (int i = 0; i < nu; i++) { float w = l.back() * i / nu; while (l[m + 1] < w) m++; s.p[size_t(j) * nu + i] = mix(r[m], r[m + 1], (w - l[m]) / std::max(l[m + 1] - l[m], 1e-7f)); }
        }
        return s;
    }
    float round_at(float v) const { float y = clamp(v / len, 0.f, 1.f) * (nv - 1); int j = std::min(int(y), nv - 2); return mix(around[j], around[j + 1], y - j); }
};

struct Tally { long stitches = 0; double yarn = 0; };                      // what a garment took: loops, and centimetres of yarn

struct Knit {
    Tally* tally = nullptr;
    float stitch = 0.40f, row = 0.30f;      // a stitch's width, and the rise from row to row
    float yarn = 0.105f;                    // the yarn's radius
    int plies = 3, fibres = 12;             // fibres in each ply
    float fuzz = 1;                         // how many hairs work loose (1: about ten a stitch)
    float twist = 1.7f;                     // turns of the plies in a centimetre
    int steps = 14;                         // points along a stitch
    uint32_t seed = 1; int only = 0;        // 1: only the wool and its hairs, 2: only the yarn that carries light
    std::function<float(float, float)> rib;            // (stitch, v) -> 1 a knit stitch, -1 a purl one, between where it turns over
    std::function<bool(V3)> hide;                      // stitches that need not be made
    std::function<float(V3)> glow;                     // 0 to 1: how much of a stitch is of the light-carrying yarn
    std::function<float(V3)> finer;                    // how many times the fibres here (for a close-up)
    std::function<float(float, float)> puff;           // (u, v) -> a push outward, in centimetres: folds, gathers
};

// The yarn's path in one stitch, x across it (0 to 1), y in rows, z out in units of the yarn's diameter: the loop's two legs come to the front,
// its head and its foot lie behind; t: 0 to 1
inline V3 loop_path(float t, float face) {
    float a = kTau * t, x = t - 0.185f * std::sin(2 * a), y = -0.86f * std::cos(a) + 0.06f * std::cos(3 * a), z = -0.62f * std::cos(2 * a) + 0.10f * std::cos(4 * a);
    return {x, y + 0.86f, z * face};
}

// v0 to v1 of the surface (centimetres along it). body: the wool; light: the yarn that carries light; loose hairs go with the wool.
inline void knit(const Surface& s, const Knit& k, float v0, float v1, int wales, Strands& body, Strands& light, Strands& hairs) {
    const int rows = std::max(1, int((v1 - v0) / k.row)), per = k.steps; std::vector<Strands> B(rows), G(rows), H(rows); std::vector<double> yarn(rows, 0.0); std::vector<long> made(rows, 0);
    parallel(rows, [&](int j) {
        // the middle of the yarn along this row, a stitch over at each end so that rows join
        const int n = wales * per + 1; std::vector<V3> C(n), T(n), U(n), W(n), O(n); std::vector<float> gl(n, 0.f), fi(n, 1.f); std::vector<char> off(n, 0);
        for (int q = 0; q < n; q++) {
            int i = q / per; float t = float(q % per) / per; if (q == n - 1) { i = wales - 1; t = 1; }
            Rng R(k.seed, j * 7919 + i, 11); float jx = R(-0.05f, 0.05f), jy = R(-0.05f, 0.05f), f = 1, v;
            const float um = (i + 0.5f) / wales, vm = v0 + (j + um) * k.row;
            if (k.rib) { float a = k.rib(i - 1, vm), b = k.rib(i, vm), c = k.rib(i + 1, vm); f = t < 0.12f ? mix(0.5f * (a + b), b, t / 0.12f) : t > 0.88f ? mix(b, 0.5f * (b + c), (t - 0.88f) / 0.12f) : b; }
            V3 l = loop_path(t, f); float edge = std::sin(kPi * t); float u = (i + l.x + jx * edge) / wales; v = v0 + (j + u + l.y - 0.86f + jy * edge) * k.row;
            V3 P, du, dv; s.at(u, v, P, du, dv); V3 N = normalize(cross(du, dv)); if (k.puff) P += N * k.puff(u, v);
            float lift = k.rib ? 0.55f * k.yarn * f : 0;                       // knit columns stand forward of purl ones
            C[q] = P + N * (l.z * k.yarn * 1.05f + lift); O[q] = N; if (k.hide && k.hide(P)) off[q] = 1; if (k.glow) gl[q] = k.glow(P); if (k.finer) fi[q] = k.finer(P);
        }
        for (int q = 0; q < n; q++) { T[q] = normalize(C[std::min(q + 1, n - 1)] - C[std::max(q - 1, 0)]); }
        U[0] = any_perp(T[0]); for (int q = 1; q < n; q++) U[q] = normalize(U[q - 1] - T[q] * dot(U[q - 1], T[q])); for (int q = 0; q < n; q++) W[q] = cross(T[q], U[q]);
        std::vector<float> S(n, 0.f); for (int q = 1; q < n; q++) S[q] = S[q - 1] + length(C[q] - C[q - 1]);
        { long k_ = 0; double y_ = 0; for (int q = 1; q < n; q++) if (!off[q]) { k_++; y_ += S[q] - S[q - 1]; } made[j] = k_ / per; yarn[j] = y_; }
        // runs: stretches that are made, all of one yarn and one fineness
        for (int a = 0; a < n - 1;) {
            if (off[a]) { a++; continue; }
            bool g = gl[a] > 0.5f; int f = int(std::round(fi[a])); int e = a + 1; while (e < n && !off[e] && (gl[e] > 0.5f) == g && int(std::round(fi[e])) == f) e++;
            int lo = std::max(a - 2, 0), hi = std::min(e + 2, n);
            if (hi - lo >= 4 && k.only != (g ? 1 : 2)) {
                const float R0 = k.yarn, Rp = k.plies > 1 ? R0 * 0.50f : 0, rp = k.plies > 1 ? R0 * 0.52f : R0; const int nf = std::max(1, k.fibres * std::max(1, f)); const float fr = nf == 1 ? rp : rp * std::sqrt(0.62f / nf);
                if (g) {                                                       // light-carrying yarn: one smooth clear cord with a glowing core
                    Strands& Z = G[j]; Z.begin(); for (int q = lo; q < hi; q++) Z.add(C[q], R0 * 0.92f, S[q], gl[std::min(std::max(q, a), e - 1)]);
                } else for (int p = 0; p < k.plies; p++) for (int m = 0; m < nf; m++) {
                    Rng R(k.seed, j * 131 + p, m * 17 + 3); float rr = nf == 1 ? 0 : (rp - fr) * std::sqrt((m + 0.5f) / nf), aa = m * 2.39996f + R(-0.2f, 0.2f), wob = R(0, kTau), id = R(), rf = fr * R(0.82f, 1.2f); Strands& Z = B[j]; Z.begin();
                    for (int q = lo; q < hi; q++) {
                        float A = kTau * (p / float(k.plies) + S[q] * k.twist), Q = aa - kTau * S[q] * k.twist * 1.6f, mig = 1 + 0.22f * std::sin(S[q] * 3.1f + wob);
                        float cx = Rp * std::cos(A) + rr * mig * std::cos(Q), cy = Rp * std::sin(A) + rr * mig * std::sin(Q); Z.add(C[q] + U[q] * cx + W[q] * cy, rf, id, 0);
                    }
                }
                if (!g && k.fuzz > 0) {                                        // hairs that have worked loose: up out of the yarn, then over, no two alike
                    float want = k.fuzz * 10.f * (e - a) / per * (f > 1 ? 1.6f : 1.f); Rng R(k.seed, j * 6151 + a, 77); int c = int(want + R());
                    for (int h = 0; h < c; h++) {
                        int q = a + int(R() * (e - a - 1)); float A = R(0, kTau); V3 o = U[q] * std::cos(A) + W[q] * std::sin(A); if (dot(o, O[q]) < -0.2f) o = -o;
                        float len = 0.07f + 0.30f * R() * R() + (R() < 0.05f ? 0.35f : 0.f), rad = 0.0011f * R(0.8f, 1.5f); V3 at = C[q] + o * (R0 * 0.85f), d = normalize(T[q] * R(-1.2f, 1.2f) + o * R(0.5f, 1.2f) + O[q] * 0.35f), curl = R.dir() * R(0.5f, 2.6f); float id = R(); Strands& Z = H[j]; Z.begin();
                        const int K = 6; for (int m = 0; m <= K; m++) { Z.add(at, rad * (1 - 0.6f * m / K), id, 1); at += d * (len / K); d = normalize(d + cross(curl, d) * (0.42f) + O[q] * R(-0.12f, 0.06f) + R.dir() * 0.10f); }
                    }
                }
            }
            a = e;
        }
    });
    if (k.tally) for (int j = 0; j < rows; j++) { k.tally->stitches += made[j]; k.tally->yarn += yarn[j]; }
    for (int j = 0; j < rows; j++) { body.append(B[j]); light.append(G[j]); hairs.append(H[j]); B[j] = G[j] = H[j] = Strands(); }
}

// ---- lines through points, and tubes round them
struct Path {
    std::vector<V3> p; std::vector<float> r;                               // points and a radius at each
    V3 at(float t) const { V3 a, d; eval(t, a, d); return a; }
    void eval(float t, V3& P, V3& D) const {                               // a curve through them all (centripetal enough for even points)
        int n = int(p.size()); float x = sat(t) * (n - 1); int i = std::min(int(x), n - 2); float s = x - i; auto q = [&](int k) { return k < 0 ? p[0] * 2 - p[1] : k >= n ? p[n - 1] * 2 - p[n - 2] : p[k]; };
        V3 a = q(i - 1), b = q(i), c = q(i + 1), d = q(i + 2); float s2 = s * s, s3 = s2 * s;
        P = (a * (-s3 + 2 * s2 - s) + b * (3 * s3 - 5 * s2 + 2) + c * (-3 * s3 + 4 * s2 + s) + d * (s3 - s2)) * 0.5f; D = (a * (-3 * s2 + 4 * s - 1) + b * (9 * s2 - 10 * s) + c * (-9 * s2 + 8 * s + 1) + d * (3 * s2 - 2 * s)) * 0.5f;
    }
    float rad(float t) const { int n = int(r.size()); if (n == 1) return r[0]; float x = sat(t) * (n - 1); int i = std::min(int(x), n - 2); float s = x - i; auto q = [&](int k) { return r[std::min(std::max(k, 0), n - 1)]; }; float a = q(i - 1), b = q(i), c = q(i + 1), d = q(i + 2), s2 = s * s, s3 = s2 * s; return 0.5f * (a * (-s3 + 2 * s2 - s) + b * (3 * s3 - 5 * s2 + 2) + c * (-3 * s3 + 4 * s2 + s) + d * (s3 - s2)); }
    std::vector<Frame> frames(int n, V3 side) const {                      // frames along it that do not spin; z is along, x starts near `side`
        std::vector<Frame> F(n); V3 P, D; for (int i = 0; i < n; i++) { eval(i / float(n - 1), P, D); F[i].o = P; F[i].z = normalize(D); }
        F[0].x = normalize(side - F[0].z * dot(side, F[0].z)); for (int i = 1; i < n; i++) F[i].x = normalize(F[i - 1].x - F[i].z * dot(F[i - 1].x, F[i].z)); for (auto& f : F) f.y = cross(f.z, f.x); return F;
    }
};
}  // namespace h5
