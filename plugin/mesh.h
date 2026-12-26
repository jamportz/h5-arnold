// mesh.h -- a distance function to quads. The box is searched coarse to fine, so only cells near the surface are ever looked at; each
// cell the surface crosses gets one vertex, moved onto the surface; its normal is the distance's gradient, so shading is as smooth as the function.
#pragma once
#include <unordered_map>
#include "vec.h"
namespace h5 {
struct Mesh {
    std::vector<V3> P, N;
    std::vector<uint32_t> q;      // four a face
    void add(const Mesh& m) { uint32_t o = P.size(); P.insert(P.end(), m.P.begin(), m.P.end()); N.insert(N.end(), m.N.begin(), m.N.end()); for (auto i : m.q) q.push_back(i + o); }
};

template <class F> V3 gradient(const F& f, V3 p, float e) {      // four samples, at the corners of a tetrahedron
    const V3 a(1, -1, -1), b(-1, -1, 1), c(-1, 1, -1), d(1, 1, 1);
    return (a * f(p + a * e) + b * f(p + b * e) + c * f(p + c * e) + d * f(p + d * e)) / (4 * e);
}

constexpr int kB = 8;               // cells along a brick's side
template <class F> Mesh mesh(const F& f, V3 lo, V3 hi, float h, float lipschitz = 1.f, float fine = 0.12f) {
    const float bs = kB * h; const V3 span = hi - lo;
    const int nx = std::max(1, int(std::ceil(span.x / bs))), ny = std::max(1, int(std::ceil(span.y / bs))), nz = std::max(1, int(std::ceil(span.z / bs)));
    lo = (lo + hi) * 0.5f - V3(float(nx), float(ny), float(nz)) * (0.5f * bs) + V3(0.1373f, 0.0791f, 0.1127f) * h;      // shifted by an odd part of a cell: a grid point exactly on a surface is on neither side, and leaves a gap
    // coarse to fine: which bricks may hold surface
    struct Box { int x, y, z, s; }; int top = 1; while (top < std::max(nx, std::max(ny, nz))) top *= 2;
    std::vector<Box> live{{0, 0, 0, top}};
    while (!live.empty() && live[0].s > 1) {
        std::vector<char> keep(live.size() * 8, 0); std::vector<Box> kids(live.size() * 8);
        parallel(int((live.size() + 63) / 64), [&](int c) {
            for (size_t i = size_t(c) * 64; i < std::min(live.size(), size_t(c + 1) * 64); i++) for (int k = 0; k < 8; k++) {
                int s = live[i].s / 2; Box b{live[i].x + (k & 1) * s, live[i].y + (k >> 1 & 1) * s, live[i].z + (k >> 2) * s, s}; kids[i * 8 + k] = b;
                if (b.x >= nx || b.y >= ny || b.z >= nz) continue;
                V3 m = lo + V3(b.x + s * 0.5f, b.y + s * 0.5f, b.z + s * 0.5f) * bs;
                keep[i * 8 + k] = std::fabs(f(m)) <= lipschitz * (0.8661f * s * bs + h);
            }
        });
        std::vector<Box> next; for (size_t i = 0; i < kids.size(); i++) if (keep[i]) next.push_back(kids[i]); live.swap(next);
    }
    const size_t n = live.size(); std::unordered_map<uint64_t, uint32_t> where; where.reserve(n * 2);
    auto key = [&](int x, int y, int z) { return uint64_t(x) | uint64_t(y) << 21 | uint64_t(z) << 42; };
    for (size_t i = 0; i < n; i++) where[key(live[i].x, live[i].y, live[i].z)] = uint32_t(i);
    struct Brick { std::vector<V3> P, N; int32_t at[kB * kB * kB]; uint8_t in[(kB + 1) * (kB + 1) * (kB + 1)]; uint32_t base = 0; };
    std::vector<Brick> br(n);
    parallel(int((n + 15) / 16), [&](int c) {
        for (size_t b = size_t(c) * 16; b < std::min(n, size_t(c + 1) * 16); b++) {
            Brick& k = br[b]; float v[(kB + 1) * (kB + 1) * (kB + 1)]; auto I = [](int x, int y, int z) { return x + (kB + 1) * (y + (kB + 1) * z); };
            auto at = [&](int x, int y, int z) { return lo + V3(live[b].x * kB + x, live[b].y * kB + y, live[b].z * kB + z) * h; };      // counted from the grid's start, so that bricks which share a corner agree on it
            for (int z = 0; z <= kB; z++) for (int y = 0; y <= kB; y++) for (int x = 0; x <= kB; x++) { float d = f(at(x, y, z)); v[I(x, y, z)] = d; k.in[I(x, y, z)] = d < 0; }
            for (int z = 0, m = 0; z < kB; z++) for (int y = 0; y < kB; y++) for (int x = 0; x < kB; x++, m++) {
                k.at[m] = -1; int s = 0; for (int e = 0; e < 8; e++) s += k.in[I(x + (e & 1), y + (e >> 1 & 1), z + (e >> 2))];
                if (s == 0 || s == 8) continue;
                V3 sum(0, 0, 0); int c2 = 0;
                static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
                for (auto& e : E) {
                    V3 p(e[0] & 1, e[0] >> 1 & 1, e[0] >> 2), q(e[1] & 1, e[1] >> 1 & 1, e[1] >> 2);
                    float a = v[I(x + int(p.x), y + int(p.y), z + int(p.z))], g = v[I(x + int(q.x), y + int(q.y), z + int(q.z))];
                    if ((a < 0) != (g < 0)) { sum += mix(p, q, a / (a - g)); c2++; }
                }
                const V3 cell = at(x, y, z); V3 p = cell + sum * (h / c2), g;
                for (int it = 0; it < 4; it++) {
                    float d = f(p); g = gradient(f, p, h * 0.2f); float g2 = dot(g, g); if (g2 < 1e-6f) break;
                    V3 st = g * (-d / g2); float l = length(st); if (l > 0.5f * h) st = st * (0.5f * h / l); p += st;
                    p = vmax(vmin(p, cell + V3(1.35f * h)), cell - V3(0.35f * h)); if (l < 1e-3f * h) break;
                }
                g = gradient(f, p, std::max(h * fine, 2e-4f));
                k.at[m] = int32_t(k.P.size()); k.P.push_back(p); k.N.push_back(normalize(g));
            }
        }
    });
    uint32_t total = 0; for (auto& k : br) { k.base = total; total += uint32_t(k.P.size()); }
    Mesh out; out.P.resize(total); out.N.resize(total);
    auto cellv = [&](size_t b, int x, int y, int z) -> int64_t {      // the vertex of a cell, which may be in the brick before
        const Box& L = live[b]; int bx = L.x, by = L.y, bz = L.z; if (x < 0) { bx--; x += kB; } if (y < 0) { by--; y += kB; } if (z < 0) { bz--; z += kB; }
        size_t t = b; if (bx != L.x || by != L.y || bz != L.z) { if (bx < 0 || by < 0 || bz < 0) return -1; auto it = where.find(key(bx, by, bz)); if (it == where.end()) return -1; t = it->second; }
        int32_t a = br[t].at[x + kB * (y + kB * z)]; return a < 0 ? -1 : int64_t(br[t].base) + a;
    };
    const int chunks = int((n + 63) / 64); std::vector<std::vector<uint32_t>> Q(chunks);
    parallel(chunks, [&](int c) {
        for (size_t b = size_t(c) * 64; b < std::min(n, size_t(c + 1) * 64); b++) {
            Brick& k = br[b]; std::copy(k.P.begin(), k.P.end(), out.P.begin() + k.base); std::copy(k.N.begin(), k.N.end(), out.N.begin() + k.base);
            auto I = [](int x, int y, int z) { return x + (kB + 1) * (y + (kB + 1) * z); };
            for (int z = 0; z < kB; z++) for (int y = 0; y < kB; y++) for (int x = 0; x < kB; x++) for (int ax = 0; ax < 3; ax++) {
                bool a = k.in[I(x, y, z)], g = k.in[I(x + (ax == 0), y + (ax == 1), z + (ax == 2))]; if (a == g) continue;
                int64_t w[4];
                if (ax == 0) { w[0] = cellv(b, x, y - 1, z - 1); w[1] = cellv(b, x, y, z - 1); w[2] = cellv(b, x, y, z); w[3] = cellv(b, x, y - 1, z); }
                else if (ax == 1) { w[0] = cellv(b, x - 1, y, z - 1); w[1] = cellv(b, x - 1, y, z); w[2] = cellv(b, x, y, z); w[3] = cellv(b, x, y, z - 1); }
                else { w[0] = cellv(b, x - 1, y - 1, z); w[1] = cellv(b, x, y - 1, z); w[2] = cellv(b, x, y, z); w[3] = cellv(b, x - 1, y, z); }
                if (w[0] < 0 || w[1] < 0 || w[2] < 0 || w[3] < 0) continue;
                if (a) for (int i = 0; i < 4; i++) Q[c].push_back(uint32_t(w[i])); else for (int i = 3; i >= 0; i--) Q[c].push_back(uint32_t(w[i]));
            }
        }
    });
    size_t nq = 0; for (auto& q : Q) nq += q.size(); out.q.reserve(nq); for (auto& q : Q) out.q.insert(out.q.end(), q.begin(), q.end());
    return out;
}
}  // namespace h5
