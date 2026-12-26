// vec.h -- small vectors and the few functions that modelling wants. Units: centimetres, y up, z to the front.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <atomic>
#include <vector>

namespace h5 {
constexpr float kPi = 3.14159265358979f, kTau = 6.28318530717959f;
struct V2 { float x, y; };
struct V3 {
    float x, y, z;
    V3() : x(0), y(0), z(0) {}
    V3(float a, float b, float c) : x(a), y(b), z(c) {}
    explicit V3(float a) : x(a), y(a), z(a) {}
    float& operator[](int i) { return (&x)[i]; }
    float operator[](int i) const { return (&x)[i]; }
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator*(float s, V3 a) { return a * s; }
inline V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V3 operator/(V3 a, float s) { return a * (1.f / s); }
inline V3 operator/(V3 a, V3 b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }
inline V3& operator+=(V3& a, V3 b) { return a = a + b; }
inline V3& operator-=(V3& a, V3 b) { return a = a - b; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(V3 a) { return std::sqrt(dot(a, a)); }
inline float length(V2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline float length(float a, float b) { return std::sqrt(a * a + b * b); }
inline V3 normalize(V3 a) { float l = length(a); return l > 1e-20f ? a / l : V3(0, 1, 0); }
inline V3 vabs(V3 a) { return {std::fabs(a.x), std::fabs(a.y), std::fabs(a.z)}; }
inline V3 vmax(V3 a, float b) { return {std::max(a.x, b), std::max(a.y, b), std::max(a.z, b)}; }
inline V3 vmin(V3 a, V3 b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
inline V3 vmax(V3 a, V3 b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
inline float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat(float x) { return clamp(x, 0.f, 1.f); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) { float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float fract(float x) { return x - std::floor(x); }
inline float gauss(float x, float w) { x /= w; return std::exp(-x * x); }
inline V3 any_perp(V3 a) { return normalize(std::fabs(a.y) < 0.9f ? cross(a, V3(0, 1, 0)) : cross(a, V3(1, 0, 0))); }
inline V3 turn(V3 v, V3 axis, float a) { float c = std::cos(a), s = std::sin(a); return v * c + cross(axis, v) * s + axis * (dot(axis, v) * (1 - c)); }

// A frame: where its origin is, and its axes.
struct Frame {
    V3 o{0, 0, 0}, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    V3 out(V3 p) const { return o + x * p.x + y * p.y + z * p.z; }
    V3 vec(V3 p) const { return x * p.x + y * p.y + z * p.z; }
    V3 in(V3 p) const { p = p - o; return {dot(p, x), dot(p, y), dot(p, z)}; }
};

// Random numbers that depend only on what they are for: the same scene grows the same way every time, on any number of threads.
inline uint32_t hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
inline uint32_t hash(uint32_t a, uint32_t b) { return hash(a ^ (hash(b) + 0x9e3779b9u + (a << 6) + (a >> 2))); }
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t a, uint32_t b = 0, uint32_t c = 0) : s(hash(hash(a, b), c)) {}
    float operator()() { s = s * 1664525u + 1013904223u; return (hash(s) >> 8) * (1.f / 16777216.f); }
    float operator()(float a, float b) { return a + (b - a) * (*this)(); }
    float n() { float u = std::max((*this)(), 1e-7f); return std::sqrt(-2 * std::log(u)) * std::cos(kTau * (*this)()); }
    V3 dir() { float z = (*this)(-1, 1), a = (*this)(0, kTau), r = std::sqrt(std::max(0.f, 1 - z * z)); return {r * std::cos(a), r * std::sin(a), z}; }
};
inline float noise1(float x, uint32_t seed) {      // smooth, -1 to 1
    int i = int(std::floor(x)); float t = x - i; t = t * t * t * (t * (t * 6 - 15) + 10);
    auto v = [&](int k) { return (hash(uint32_t(k), seed) >> 8) * (2.f / 16777216.f) - 1; };
    return mix(v(i), v(i + 1), t);
}
inline float noise3(V3 p, uint32_t seed = 0) {     // value noise, smooth, -1 to 1
    int i = int(std::floor(p.x)), j = int(std::floor(p.y)), k = int(std::floor(p.z));
    float u = p.x - i, v = p.y - j, w = p.z - k; auto s = [](float t) { return t * t * t * (t * (t * 6 - 15) + 10); }; u = s(u); v = s(v); w = s(w);
    auto h = [&](int a, int b, int c) { return (hash(hash(uint32_t(i + a), uint32_t(j + b)), hash(uint32_t(k + c), seed)) >> 8) * (2.f / 16777216.f) - 1; };
    return mix(mix(mix(h(0, 0, 0), h(1, 0, 0), u), mix(h(0, 1, 0), h(1, 1, 0), u), v), mix(mix(h(0, 0, 1), h(1, 0, 1), u), mix(h(0, 1, 1), h(1, 1, 1), u), v), w);
}

inline void parallel(int n, const std::function<void(int)>& fn) {
    int k = std::max(1u, std::thread::hardware_concurrency()); k = std::min(k, n);
    if (k <= 1) { for (int i = 0; i < n; i++) fn(i); return; }
    std::atomic<int> next{0}; std::vector<std::thread> T;
    for (int t = 0; t < k; t++) T.emplace_back([&] { for (int i; (i = next++) < n;) fn(i); });
    for (auto& t : T) t.join();
}
}  // namespace h5
