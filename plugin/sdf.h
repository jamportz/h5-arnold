// sdf.h -- the kit: distances to simple solids, ways to join them with a fillet, and ways to work a face (sink a shape, cut a shut line).
#pragma once
#include "vec.h"
namespace h5 {
inline float round_union(float a, float b, float r) { V3 u(std::max(r - a, 0.f), std::max(r - b, 0.f), 0); return std::max(r, std::min(a, b)) - length(u); }
inline float round_inter(float a, float b, float r) { V3 u(std::max(r + a, 0.f), std::max(r + b, 0.f), 0); return std::min(-r, std::max(a, b)) + length(u); }
inline float round_sub(float a, float b, float r) { return round_inter(a, -b, r); }
inline float smin(float a, float b, float k) { float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * h * k * (1.f / 6.f); }      // soft, like flesh
inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }

inline float box(V3 p, V3 b, float r = 0) { V3 q = vabs(p) - b + V3(r); return length(vmax(q, 0.f)) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r; }
inline float rect(float x, float y, float bx, float by, float r) { float a = std::fabs(x) - bx + r, b = std::fabs(y) - by + r; return length(std::max(a, 0.f), std::max(b, 0.f)) + std::min(std::max(a, b), 0.f) - r; }
inline float capsule(V3 p, V3 a, V3 b, float r) { V3 d = b - a, q = p - a; float t = sat(dot(q, d) / dot(d, d)); return length(q - d * t) - r; }
inline float cone(V3 p, V3 a, V3 b, float r1, float r2) {     // a ball at each end and the cone that touches both
    V3 ba = b - a, pa = p - a; float l2 = dot(ba, ba), rr = r1 - r2, a2 = l2 - rr * rr, il2 = 1 / l2, y = dot(pa, ba), z = y - l2;
    V3 xx = pa * l2 - ba * y; float x2 = dot(xx, xx), y2 = y * y * l2, z2 = z * z * l2, k = (rr > 0 ? 1.f : -1.f) * rr * rr * x2;
    if ((z > 0 ? 1.f : -1.f) * a2 * z2 > k) return std::sqrt(x2 + z2) * il2 - r2;
    if ((y > 0 ? 1.f : -1.f) * a2 * y2 < k) return std::sqrt(x2 + y2) * il2 - r1;
    return (std::sqrt(x2 * a2 * il2) + y * rr) * il2 - r1;
}
inline float torus_y(V3 p, float R, float r) { return length(length(p.x, p.z) - R, p.y) - r; }
inline float torus_z(V3 p, float R, float r) { return length(length(p.x, p.y) - R, p.z) - r; }
inline float torus_x(V3 p, float R, float r) { return length(length(p.y, p.z) - R, p.x) - r; }
inline float slab_round(float radial, float axial, float r) { return round_inter(radial, axial, r); }      // a disc: radial = r - R, axial = |h| - H

// Working a face. d: the solid; z: the height over the face; e: a distance in the face, under 0 where the cut is; h: how deep; f, g: the lip's and the foot's rounding.
inline float sink(float d, float z, float e, float h, float f, float g) { return round_union(round_inter(d, -e, f), std::max(std::max(z + h, e), d), std::min(g, h)); }
inline float line(float d, float z, float e, float w, float h, float f) { return sink(d, z, std::fabs(e) - w, h, f, w * 0.6f); }

// Between an ellipsoid and a box with round corners (m = 0 to 1), as a bound of the distance.
inline float pebble(V3 p, V3 ab, float m) {
    V3 u = p / ab, w = u * u; float a = length(u) + 1e-5f, b = std::sqrt(std::sqrt(dot(w, w))) + 1e-5f;
    V3 g = (u / a * (1 - m) + u * w / (b * b * b) * m) / ab;
    return (mix(a, b, m) - 1) / std::max(length(g), 1e-3f);
}
struct Ring { V2 q; int i; };
inline Ring around(float x, float y, float R, int n, float a0 = 0) {      // the nearest of n places on a ring of radius R: p from it, and which
    float t = kTau / n, a = std::atan2(y, x) - a0; int i = int(std::round(a / t)); a -= t * i; float l = length(x, y);
    return {{l * std::cos(a) - R, l * std::sin(a)}, ((i % n) + n) % n};
}
}  // namespace h5
