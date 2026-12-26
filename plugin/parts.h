// parts.h -- the parts by name, for h5_part (and for the preview). Turned and simple parts take their measures from `size`.
#pragma once
#include <array>
#include "drink.h"
#include "hand.h"
#include "head.h"
#include "inside.h"
#include "shell.h"
#include "tools.h"
namespace h5 {
struct Neck {                             // a line from the collar to the head that bends as the head leans: size = the top's place (3) and its up (3), radius, wall
    V3 top{0, 8, 0}, up{0, 1, 0}; float R = 3.3f, wall = 0.32f;
    V3 at(float t) const { V3 a(0, 0, 0), b = V3(0, 1, 0) * (length(top) * 0.38f), c = top - normalize(up) * (length(top) * 0.38f), d = top; float s = 1 - t; return a * (s * s * s) + b * (3 * s * s * t) + c * (3 * s * t * t) + d * (t * t * t); }
    float near(V3 p) const { float t = sat(p.y / top.y); for (int i = 0; i < 4; i++) { V3 c = at(t), d = (at(std::min(t + 0.01f, 1.f)) - at(std::max(t - 0.01f, 0.f))) / 0.02f; t = clamp(t + dot(p - c, d) / dot(d, d), -0.1f, 1.1f); } return t; }
    float sleeve(V3 p) const {            // clear, in five soft folds
        float t = near(p), u = sat(t), L = length(top); V3 c = at(u); float r = length(p - c), w = std::cos(kTau * 5 * u), RR = R + 0.13f * w + 0.35f * (std::pow(1 - u, 6.f) + std::pow(u, 6.f)); float e = (std::fabs(t - 0.5f) - 0.5f) * L;
        return round_inter(std::fabs(r - RR) - wall * 0.5f, e, 0.06f) * 0.85f;
    }
    float spine(V3 p) const {             // rounded discs, like a stack of pebbles, on a rod
        float t = near(p), u = sat(t); V3 c = at(u); V3 T = normalize(at(std::min(u + 0.01f, 1.f)) - at(std::max(u - 0.01f, 0.f))); float d = std::max(length(p - c) - 0.42f, (std::fabs(t - 0.5f) - 0.5f) * length(top)); const int n = 7;
        for (int i = 0; i < n; i++) { float ti = (i + 0.5f) / n; V3 o = at(ti), q = p - o; T = normalize(at(ti + 0.01f) - at(ti - 0.01f)); float h = dot(q, T), r = length(q - T * h); d = std::min(d, round_inter(r - (1.18f - 0.10f * std::fabs(h) * 6), std::fabs(h) - 0.36f, 0.24f)); } return d * 0.9f;
    }
};

struct Foot {                             // 0 on the floor under the ankle, y up, z to the toe; the sock's line runs through these (the scene's script uses the same ones)
    static float sock(V3 p) { float d = cone(p, V3(0, 7.6f, -0.5f), V3(0, 4.55f, 0.9f), 4.25f, 4.10f); d = smin(d, cone(p, V3(0, 4.55f, 0.9f), V3(0.1f, 3.80f, 6.0f), 4.10f, 3.95f), 0.8f); return smin(d, cone(p, V3(0.1f, 3.80f, 6.0f), V3(0.25f, 3.55f, 10.4f), 3.95f, 3.70f), 0.8f); }
    static float sole(V3 p) {
        float in = sock(p), rim = 2.05f + 5.6f * smooth(7.8f, 13.0f, p.z) + 1.3f * smooth(-1.6f, -4.2f, p.z) + 0.05f * std::cos(p.z * 2.2f); if (in > 2) return in - 0.6f;
        float d = round_inter(round_inter(in - 0.42f, -(p.y + 0.42f), 0.35f), p.y - rim, 0.22f); d = round_inter(d, -(in + 0.10f), 0.05f);                                   // a shallow cup round the sock, flat below
        d = line(d, in - 0.42f, p.y - rim + 0.55f, 0.030f, 0.05f, 0.03f); if (p.y < 0.2f) { float x = p.x / 0.95f, z = p.z / 0.95f; float fx = (x - std::round(x)) * 0.95f, fz = (z - std::round(z)) * 0.95f; d = smin(d, std::max(length(V3(fx, p.y + 0.42f, fz)) - 0.26f, in - 0.12f), 0.12f); } return d;      // and little feet of its own
    }
};

struct Arm {                              // in the hand's frame: the elbow is at y = -26, or it is cut shorter, at y = -end
    static thread_local float end;
    static float along(V3 p) { return sat((-p.y - 1.f) / 25.f); }
    static float round_(V3 p, float grow) { float t = along(p), a = mix(2.42f, 3.75f, std::pow(t, 0.7f)) + grow, b = mix(1.95f, 3.45f, std::pow(t, 0.6f)) + grow; return pebble(V3(p.x, 0, p.z), V3(a, 1, b), 0.12f); }
    static float flesh(const Hand& G, V3 p, bool prints) {
        float out = std::max(round_(p, 0), std::max(p.y - 0.4f, -end - p.y)); float d = smin(G.flesh(p, prints), out, 1.5f); d = round_inter(d, -end - p.y, 0.15f);
        float in = std::max(round_(p, -0.62f), p.y + 1.9f); return round_sub(d, smax(in, p.y + 2.3f, 1.4f), 0.10f);      // hollow, for what is in it
    }
    static float bones(V3 p) {
        float d = 1e9f; for (int s = -1; s <= 1; s += 2) { float x = s * 0.92f; float m = cone(p, V3(x * 1.05f, -26.5f, -0.35f), V3(x * 0.95f, -2.2f, -0.25f), s > 0 ? 0.50f : 0.44f, s > 0 ? 0.40f : 0.46f); m = smin(m, length(p - V3(x * 0.95f, -1.55f, -0.22f)) - 0.66f, 0.7f); d = std::min(d, m); }
        for (int i = 0; i < 6 && 4.6f + 3.9f * i < end; i++) d = smin(d, round_inter(length(p.x, p.z + 0.3f) - 1.62f, std::fabs(p.y + 4.6f + 3.9f * i) - 0.17f, 0.07f), 0.10f);      // rungs that hold the two apart, and the muscles off them
        return round_inter(d, -end - 0.6f - p.y, 0.1f);
    }
    static float window(V3 p) { return pebble(p - V3(0, -12.4f, 3.6f), V3(3.05f, 8.6f, 3.5f), 0.35f); }
};
inline thread_local float Arm::end = 26.f;

inline void mirror(Mesh& m) { for (auto& p : m.P) p.x = -p.x; for (auto& n : m.N) n.x = -n.x; for (size_t i = 0; i + 3 < m.q.size(); i += 4) std::swap(m.q[i + 1], m.q[i + 3]); }      // the other hand

inline bool make_part(const std::string& w, float h, std::array<float, 4> face, const std::vector<float>& fingers, const std::vector<float>& s, Mesh& out) {
    Head H; H.upper = face[0]; H.lower = face[1]; H.slant = face[2]; H.pupil = face[3]; Hand G; for (size_t i = 0; i < std::min<size_t>(16, fingers.size()); i++) G.a[i] = fingers[i]; G.solve();
    const V3 a(-19.5f, -14.5f, -16.5f), b(19.5f, 15.8f, 17), e(5.5f), ha(-6.5f, -2.5f, -5.5f), hb(9.5f, 19, 10.5f); auto S = [&](size_t i, float d) { return i < s.size() ? s[i] : d; };
#define H5_PART(NAME, F, LO, HI) if (w == NAME) { out = mesh([&](V3 p) { return F; }, LO, HI, h); return true; }
    H5_PART("head.shell", H.shell(p), a, b) H5_PART("head.gasket", H.gasket(p), a, b) H5_PART("head.lids", H.lids(p), a, b) H5_PART("head.loop", H.loop(p), a, b)
    H5_PART("eye.bezel", H.bezel(p), -e, e) H5_PART("eye.barrel", H.barrel(p), -e, e) H5_PART("eye.halo", H.halo(p), -e, e) H5_PART("head.dot", (p.z < 0 ? 5.f : H.dot(p)), a, b)
    if (w.rfind("drink.", 0) == 0) {      // a glass of iced water: drink.h
        Drink D; const V3 lo(-4, -0.1f, -4), hi(4, 14, 4); const std::string n = w.substr(6); if (n == "air") { out = D.air(); return true; } if (n == "drops") { out = D.drops(); return true; } if (n == "glass") out = mesh([&](V3 p) { return D.glass(p); }, lo, hi, h); else if (n == "water") out = mesh([&](V3 p) { return D.water(p); }, lo, hi, h); else if (n == "ice") out = mesh([&](V3 p) { return D.ice(p); }, V3(-3.6f, 3.4f, -3.6f), V3(3.6f, 13, 3.6f), h, 1.3f); else if (n == "straw") out = mesh([&](V3 p) { return D.straw(p); }, V3(-2.2f, 1, -2), V3(2.8f, 19, 0), h); else if (n == "lemon") out = mesh([&](V3 p) { return D.lemon(p); }, V3(-0.4f, 7.2f, 0.6f), V3(3.2f, 11, 3.2f), h, 1.2f); return !out.q.empty();
    }
    if (w == "tool.collar") { const float R = S(0, 2.6f), L = S(1, 3), r1 = S(2, 1.6f), o = std::max(R, r1) + 0.1f; out = mesh([&](V3 p) { return Tools::collar(p, R, L, r1); }, V3(-o, -0.1f, -o), V3(o, L + 0.1f, o), h); return true; } H5_PART("tool.jaw.s", Tools::jaw(p, 's'), V3(-6.2f, 1.2f, -2.6f), V3(6.2f, 15.6f, 2.6f)) H5_PART("tool.jaw.r", Tools::jaw(p, 'r'), V3(-5.2f, 4.6f, -2.3f), V3(5.2f, 15, 2.3f)) H5_PART("tool.trowel", Tools::trowel(p), V3(-3.6f, 1.6f, -1.6f), V3(3.6f, 18.2f, 1.2f))      // other hands: tools.h
    if (w.rfind("in.", 0) == 0) {         // what is inside him: inside.h. The last letter of a name picks one of a part's materials
        const std::string n = w.substr(3); const char k = w.back(); auto is = [&](const char* a) { return n.rfind(a, 0) == 0; }; auto go = [&](const std::function<float(V3)>& f, V3 lo, V3 hi, float lip = 1.f) { out = mesh(f, lo, hi, h, lip); return !out.q.empty(); };
        if (is("click.")) { const float R = S(0, 3); return go([&](V3 p) { return Inside::click(p, R, k); }, V3(-1.06f * R, -0.03f * R, -1.06f * R), V3(1.06f * R, 0.70f * R, 1.06f * R)); } if (is("socket.")) { const float R = S(0, 3); return go([&](V3 p) { return Inside::socket(p, R, k); }, V3(-1.06f * R, -0.03f * R, -1.06f * R), V3(1.06f * R, 0.46f * R, 1.06f * R)); }
        if (is("gear")) { const float R = S(0, 2), H2 = S(2, 0.4f), in = S(3, 0.5f), m = 2 * R / S(1, 20); const bool ring = S(6, 0) > 0.5f; const float o = (ring ? in : R + m) + 0.1f; return go([&](V3 p) { return Inside::gear(p, R, int(S(1, 20)), H2, in, S(4, 0), S(5, 0), ring); }, V3(-o, -H2 - 0.1f, -o), V3(o, H2 + 0.1f, o), 1.3f); }
        if (is("planet")) { const float R = S(0, 1), H2 = S(2, 0.4f), o = R * (1 + 2 / S(1, 16)) + 0.05f; return go([&](V3 p) { return Inside::planet(p, R, int(S(1, 16)), H2); }, V3(-o, -H2 - 0.05f, -o), V3(o, H2 + 0.05f, o), 1.3f); } if (is("carrier")) { const float o = S(0, 2) + S(1, 0.5f) + 0.1f, H2 = S(2, 0.2f); return go([&](V3 p) { return Inside::carrier(p, S(0, 2), S(1, 0.5f), H2); }, V3(-o, -H2 - 0.05f, -o), V3(o, H2 + 0.05f, o), 1.3f); }
        if (is("coils") || is("iron") || is("rotor") || is("magnets")) { const float R = S(0, 3), H2 = S(1, 0.8f), o = R * 1.32f + 0.1f; const int c = int(S(2, 24)); const char a = n[0]; return go([&](V3 p) { return a == 'c' ? Inside::coils(p, R, H2, c) : a == 'i' ? Inside::iron(p, R, H2, c) : Inside::rotor(p, R, H2, c, a == 'm'); }, V3(-o, -H2 - 0.1f, -o), V3(o, H2 + 0.1f, o), 1.3f); }
        if (is("hub.")) { const float R = S(0, 4), H2 = S(1, 4); return go([&](V3 p) { return Inside::hub(p, R, H2, k); }, V3(-R - 0.1f, -H2 - 0.1f, -R - 0.1f), V3(R + 0.1f, H2 + 0.1f, R + 0.1f), 1.3f); }
        if (is("bearing.")) { const float R = S(0, 3); return go([&](V3 p) { return Inside::bearing(p, R, k); }, V3(-R - 0.05f, -0.2f * R, -R - 0.05f), V3(R + 0.05f, 0.2f * R, R + 0.05f)); }
        if (is("limb.")) { const float L = S(0, 30), r0 = S(1, 6), r1 = S(2, 5), be = S(3, 0), m = std::max(r0, r1) * 1.25f + std::fabs(be) + 0.5f, sd = S(6, 1); return go([&](V3 p) { return Inside::limb_half(p, L, r0, r1, be, S(4, 4), S(5, 4), sd, k); }, V3(sd > 0 ? -0.2f : -m, -0.6f, -m), V3(sd > 0 ? m : 0.2f, L + 0.6f, m), 1.5f); }
        if (is("bone")) { const float L = S(0, 20), R = S(1, 1.8f); return go([&](V3 p) { return Inside::bone(p, L, R); }, V3(-R - 0.1f, -0.1f, -R - 0.1f), V3(R + 0.1f, L + 0.1f, R + 0.1f), 1.5f); }
        if (is("ribs") || is("case.")) { Suit Z; Z.trunk.clear(); Z.trunk_y.clear(); Z.square = S(0, 2.35f); float mx = 0, mz = 0; for (size_t i = 4; i + 3 < s.size(); i += 4) { Z.trunk_y.push_back(s[i]); Z.trunk.push_back({s[i + 1], s[i + 2], s[i + 3]}); mx = std::max(mx, s[i + 1]); mz = std::max(mz, s[i + 2] + std::fabs(s[i + 3])); } if (Z.trunk.size() < 2) return false; V3 lo(-mx - 1.6f, Z.trunk_y.front() - 1.2f, -mz - 1.6f), hi(mx + 1.6f, Z.trunk_y.back() + 1.2f, mz + 1.6f);
            if (n[0] == 'r') { Inside::Ribs B(Z, S(1, 0), S(2, 0), S(3, 1)); return go([&](V3 p) { return B(p); }, lo, hi, 1.8f); } const bool f = n[5] == 'f'; return go([&](V3 p) { return Inside::case_half(p, Z, S(1, 0), S(2, 0), S(3, 1), f, k); }, lo, hi, 1.7f); }      // in.case.front.s, in.case.back.o ...
        if (is("vertebra.")) return go([&](V3 p) { return Inside::vertebra(p, k); }, V3(-3.6f, -1.2f, -3.4f), V3(3.6f, 1.2f, 2.4f)); if (is("fins.")) { V3 b(S(0, 5), S(1, 6), S(2, 2)); return go([&](V3 p) { return Inside::fins(p, b, S(3, 0.3f), k); }, -b - V3(0.1f, 0.6f, 0.1f + 0.2f * b.z), b + V3(0.1f, 0.6f, 0.1f + 0.2f * b.z)); }
        if (is("pack.")) { V3 b(S(0, 5), S(1, 7), S(2, 1.8f)); return go([&](V3 p) { return Inside::pack(p, b, k); }, -b - V3(0.3f), b + V3(2.6f, 0.3f, 0.5f)); } if (is("chip.")) { V3 b(S(0, 6), S(1, 4), S(2, 2.6f)); return go([&](V3 p) { return Inside::chip(p, b, k); }, -b - V3(1.1f, 4.2f, 0.6f), b + V3(1.1f, 1.7f, 0.6f)); }
        if (is("board.")) { const float W = S(0, 2.8f), H2 = S(1, 14); return go([&](V3 p) { return Inside::board(p, W, H2, k); }, V3(-W - 0.1f, -H2 - 0.1f, -0.2f), V3(W + 0.1f, H2 + 0.1f, 0.75f)); } if (is("marks")) { const float R = S(0, 3); return go([&](V3 p) { return Inside::marks(p, R, int(S(1, 180))); }, V3(-R, -0.05f, -R), V3(R, 0.05f, R)); }
        if (is("bubbles")) { V3 lo(1e9f), hi(-1e9f); for (size_t i = 0; i + 3 < s.size(); i += 4) { V3 c(s[i], s[i + 1], s[i + 2]); lo = vmin(lo, c - V3(s[i + 3] + h)); hi = vmax(hi, c + V3(s[i + 3] + h)); } return s.size() > 3 && go([&](V3 p) { return Inside::bubbles(p, s); }, lo, hi); }
        if (is("skull.")) { const bool f = n[6] == 'f'; return go([&](V3 p) { return Inside::skull_half(H, p, f, k); }, a, b, 1.6f); } if (is("ear.")) return go([&](V3 p) { return n == "ear.ring" ? H.ear_ring(p) : n == "ear.cloth" ? H.ear_cloth(p) : H.ear_glow(p); }, V3(14, a.y, a.z), b); if (is("speaker.")) return go([&](V3 p) { return Inside::speaker(p, k - '0'); }, V3(-2.4f, -3.9f, -3.9f), V3(1.2f, 3.9f, 3.9f), 1.5f);
        if (is("mount")) { const float R = S(1, 2.6f), H2 = S(2, 0.5f); return go([&](V3 p) { return Inside::mount(p, S(0, 2.1f), R, H2); }, V3(-R - 0.05f, -R - 0.05f, -H2 - 0.05f), V3(R + 0.05f, R + 0.05f, H2 + 0.05f)); } if (is("blades")) { const float R = S(0, 2.5f); return go([&](V3 p) { return Inside::blades(p, R, S(1, 1), int(S(2, 12))); }, V3(-R, -R, -0.3f), V3(R, R, 0.3f), 1.2f); } if (is("iris")) { const float R = S(0, 2.5f) + 0.45f; return go([&](V3 p) { return Inside::iris_ring(p, S(0, 2.5f)); }, V3(-R, -R, -0.4f), V3(R, R, 0.4f)); }
        if (is("liquid.")) { const float R = S(0, 2.2f), o = 1.25f * R; return go([&](V3 p) { return Inside::liquid(p, R, k); }, V3(-o, -o, -0.6f * R), V3(o, o, 0.6f * R)); } if (is("sensor.")) return go([&](V3 p) { return Inside::sensor(p, k); }, V3(-1.7f, -1.7f, -0.3f), V3(1.7f, 1.7f, 0.3f)); if (is("cup.")) return go([&](V3 p) { return Inside::cup(p, k); }, V3(-6.9f, -6.9f, -6.6f), V3(6.9f, 6.9f, 0.2f), 1.4f); if (is("lid")) return go([&](V3 p) { return Inside::half_ball(p, S(0, 1)); }, V3(-5.8f, S(0, 1) > 0 ? 0.2f : -5.8f, -5.8f), V3(5.8f, S(0, 1) > 0 ? 5.8f : -0.2f, 5.8f));
        if (is("lens")) { const float R = S(3, 2), t = 0.5f * S(2, 0.5f) + 0.55f * R; return go([&](V3 p) { return Inside::lens(p, S(0, 0.2f), S(1, 0.2f), S(2, 0.5f), R, S(4, 0.03f)); }, V3(-R - 0.05f, -R - 0.05f, -t), V3(R + 0.05f, R + 0.05f, t)); } return false;
    }
    if (w == "shell.limb") { float L = S(0, 30), r0 = S(1, 6), r1 = S(2, 5), be = S(3, 0), j0 = S(4, 4), j1 = S(5, 4), m = std::max(r0, r1) * 1.25f + std::fabs(be) + 0.5f; out = mesh([&](V3 p) { return Shells::limb(p, L, r0, r1, be, j0, j1); }, V3(-m, -0.6f, -m), V3(m, L + 0.6f, m), h, 1.3f); return true; }      // its length, a radius at each end, the calf, and the two joints' radii
    if (w == "joint.core" || w == "joint.face" || w == "joint.cap") { float Rr = S(0, 4), W = S(1, 4); const char k = w[6]; const bool cp = w == "joint.cap"; out = mesh([&](V3 p) { return cp ? Shells::cap(p, Rr, W) : k == 'c' ? Shells::core(p, Rr, W) : Shells::face(p, Rr, W); }, V3(-W - 0.8f, -Rr - 0.4f, -Rr - 0.4f), V3(W + 0.8f, Rr + 0.4f, Rr + 0.4f), h, 1.4f); return true; }
    H5_PART("shoe.upper", Shells::shoe(p), V3(-6.5f, 0.5f, -7.5f), V3(6.5f, 11.5f, 18.5f)) H5_PART("shoe.tread", Shells::tread(p), V3(-6.8f, -0.5f, -8), V3(6.8f, 2.6f, 18.5f)) H5_PART("shoe.boot", Shells::boot(p), V3(-8.2f, -0.5f, -8.5f), V3(8.2f, 34.5f, 20.5f)) H5_PART("loupe.barrel", Shells::loupe(p), V3(-4.6f, -4.6f, -2), V3(4.6f, 4.6f, 2)) H5_PART("loupe.glass", Shells::loupe_glass(p), V3(-4, -4, -1.6f), V3(4, 4, 1.6f))
    if (w.rfind("trunk.", 0) == 0) {      // cut to a trunk: size = squareness, the shoulders' or hips' height, where their sockets start, a socket's radius, then height, half-width, half-depth and middle of each row
        Suit Z; Z.trunk.clear(); Z.trunk_y.clear(); Z.square = S(0, 2.35f); float mx = 0, mz = 0; for (size_t i = 4; i + 3 < s.size(); i += 4) { Z.trunk_y.push_back(s[i]); Z.trunk.push_back({s[i + 1], s[i + 2], s[i + 3]}); mx = std::max(mx, s[i + 1]); mz = std::max(mz, s[i + 2] + std::fabs(s[i + 3])); } if (Z.trunk.size() < 2) return false;
        const char c = w[6], d = w[7]; const float hy = S(1, 0), hx = S(2, 0), hr = S(3, 1); V3 lo(-mx - 1.6f, Z.trunk_y.front() - 0.6f, -mz - 1.6f), hi(mx + 1.6f, Z.trunk_y.back() + 0.6f, mz + 1.6f);
        out = mesh([&](V3 p) { return c == 'c' ? Shells::chest(p, Z, hy, hx, hr) : c == 'p' ? Shells::pelvis(p, Z, hy, hx, hr) : c == 'w' ? Shells::waist(p, Z) : Shells::harness(p, Z, hy, d == 'a' ? 0 : 1); }, lo, hi, h, 1.5f); return true; }      // trunk.chest, trunk.pelvis, trunk.waist, trunk.harness, trunk.hstrap
    if (w == "rod") { V3 A(S(0, 0), S(1, 0), S(2, 0)), B(S(3, 0), S(4, 1), S(5, 0)); float r = S(6, 0.2f); out = mesh([&](V3 p) { return capsule(p, A, B, r); }, vmin(A, B) - V3(r + 0.2f), vmax(A, B) + V3(r + 0.2f), h); return true; }
    if (w == "apron") { Suit Z; Z.trunk.clear(); Z.trunk_y.clear(); Z.square = S(0, 2.35f); for (size_t i = 1; i + 3 < s.size(); i += 4) { Z.trunk_y.push_back(s[i]); Z.trunk.push_back({s[i + 1], s[i + 2], s[i + 3]}); } out = mesh([&](V3 p) { return Shells::apron(p, Z); }, V3(-22, 40, -20), V3(22, 140, 20), h, 1.6f); return true; }      // it is cut to the trunk under it: squareness, then height, half-width, half-depth and middle of each row
    H5_PART("ear.ring", H.ear_ring(p), a, b) H5_PART("ear.cloth", H.ear_cloth(p), a, b) H5_PART("ear.glow", H.ear_glow(p), a, b)
    H5_PART("eye.white", H.white(p), -e, e) H5_PART("eye.crystal", H.crystal(p), -e, e) H5_PART("eye.limbus", H.limbus(p), -e, e) H5_PART("eye.well", H.well(p), -e, e) H5_PART("eye.lens", H.lens(p), -e, e)
    H5_PART("hand.flesh", G.flesh(p, h < 0.03f), ha, hb) H5_PART("hand.bones", G.bones(p), ha, hb) H5_PART("hand.pins", G.pins(p), ha, hb) H5_PART("hand.nails", G.nails(p), ha, hb)
    if (w == "neck.sleeve" || w == "neck.spine") { Neck N; N.top = {S(0, 0), S(1, 8), S(2, 0)}; N.up = {S(3, 0), S(4, 1), S(5, 0)}; N.R = S(6, 3.3f); N.wall = S(7, 0.32f); V3 lo = vmin(V3(0, 0, 0), N.top) - V3(4.6f, 0.6f, 4.6f), hi = vmax(V3(0, 0, 0), N.top) + V3(4.6f, 0.6f, 4.6f); if (w == "neck.sleeve") out = mesh([&](V3 p) { return N.sleeve(p); }, lo, hi, h); else out = mesh([&](V3 p) { return N.spine(p); }, lo, hi, h); return true; }
    const float fore = S(0, 26); H5_PART("arm.flesh", (Arm::end = fore, Arm::flesh(G, p, h < 0.03f)), V3(-6.5f, -fore - 0.5f, -5.5f), hb) H5_PART("arm.bones", (Arm::end = fore, Arm::bones(p)), V3(-2.2f, -fore - 1.2f, -2.5f), V3(2.2f, -0.5f, 2)) H5_PART("arm.window", Arm::window(p), V3(-3.6f, -21.6f, -0.4f), V3(3.6f, -3.4f, 7.6f))
    H5_PART("foot.sole", Foot::sole(p), V3(-5.5f, -1, -6), V3(5.5f, 8, 16))
    // turned on a lathe, y the axis
    if (w == "turn.disc") { float R = S(0, 1), H2 = S(1, 0.5f), r = S(2, 0.1f); out = mesh([&](V3 p) { return round_inter(length(p.x, p.z) - R, std::fabs(p.y) - H2, r); }, V3(-R - h, -H2 - h, -R - h), V3(R + h, H2 + h, R + h), h); return true; }                              // radius, half its height, rounding
    if (w == "turn.ring") { float R = S(0, 1), W = S(1, 0.1f), H2 = S(2, 0.1f), r = S(3, 0.04f); out = mesh([&](V3 p) { return round_inter(std::fabs(length(p.x, p.z) - R) - W, std::fabs(p.y) - H2, r); }, V3(-R - W - h, -H2 - h, -R - W - h), V3(R + W + h, H2 + h, R + W + h), h); return true; }      // middle radius, half its wall, half its height, rounding
    if (w == "ball") { float R = S(0, 4); out = mesh([&](V3 p) { return length(p) - R; }, V3(-R - h), V3(R + h), h); return true; }
    if (w == "turn.hoof") { float R = S(0, 4), H2 = S(1, 7); out = mesh([&](V3 p) { float r = length(p.x, p.z), y = p.y - H2 * 0.5f, d = round_inter(r - R * (1 - 0.20f * smooth(0, H2, p.y)), std::fabs(y) - H2 * 0.5f, 1.1f); for (int i = 0; i < 3; i++) d = std::max(d, -(length(r - R * 1.0f, p.y - 0.9f - 0.75f * i) - 0.16f)); return d; }, V3(-R - 0.3f, -0.3f, -R - 0.3f), V3(R + 0.3f, H2 + 0.3f, R + 0.3f), h); return true; }      // a rubber foot with three grooves: radius, height
    if (w == "turn.box") { V3 b(S(0, 1), S(1, 1), S(2, 1)); float r = S(3, 0.2f); out = mesh([&](V3 p) { return box(p, b, r); }, -b - V3(0.3f), b + V3(0.3f), h); return true; }
    if (w == "turn.bag") { V3 b(S(0, 5), S(1, 9), S(2, 12)); float r = S(3, 3); out = mesh([&](V3 p) { float d = box(p, b, r) - 0.35f * std::exp(-(p.y * p.y + p.z * p.z * 0.6f) * 0.03f); float f = std::fabs(std::fabs(p.z) - b.z * 0.52f); return d + 0.10f * gauss(f, 0.10f) + 0.05f * noise3(p * 0.35f, 5); }, -b - V3(0.8f), b + V3(0.8f), h); return true; }      // a soft bag, seamed: half its sides, rounding
    if (w == "turn.strap") { float R = S(0, 13), W = S(1, 1.4f), bx = S(2, 17), by = S(3, -3), hx = S(4, 5), hy = S(5, 9.6f); out = mesh([&](V3 p) { float a = std::fabs(length(p.x, p.y) - R) - 0.12f, c = std::fabs(rect(std::fabs(p.x) - bx, p.y - by, hx + 0.38f, hy + 0.42f, 3.3f)) - 0.12f; return round_inter(std::min(a, c), std::fabs(p.z) - W, 0.06f); }, V3(-bx - hx - 1, by - hy - 1, -W - 0.3f), V3(bx + hx + 1, R + 1, W + 0.3f), h); return true; }      // round the barrel and round a bag on each side
    if (w == "pad.sleeve") {              // a quilted sleeve: radius at each end, length, pillows round and along, how plump, and how much flatter front to back
        float R0 = S(0, 7), R1 = S(1, 6), Ln = S(2, 14), nu = S(3, 9), nv = S(4, 5), bul = S(5, 0.9f), fl = S(6, 1); out = mesh([&](V3 p) { V3 q(p.x, p.y, p.z / fl); float r = length(q.x, q.z), t = p.y / Ln + 0.5f, R = mix(R0, R1, sat(t)), v = t * nv, j = std::floor(clamp(v, 0.f, nv - 0.001f)), fv = 2 * (v - j) - 1, u = std::atan2(q.x, q.z) / kTau * nu + (int(j) & 1 ? 0.5f : 0.f), fu = 2 * (u - std::floor(u)) - 1; fv = clamp(fv, -1, 1); float puff = std::pow(std::max(0.f, (1 - fu * fu) * (1 - fv * fv)), 0.42f); float d = round_inter(r - (R + 0.22f + bul * puff), std::fabs(p.y) - Ln * 0.5f, 0.35f); return round_sub(d, r - (R - 0.35f), 0.05f) * 0.55f; }, V3(-R0 - bul - 1, -Ln * 0.5f - 0.5f, -R0 - bul - 1), V3(R0 + bul + 1, Ln * 0.5f + 0.5f, R0 + bul + 1), h, 1.4f); return true; }
    if (w == "turn.ferrule") {            // where a muscle ends: a turned cup with two grooves and an eye. radius, half its height
        float R = S(0, 0.5f), H2 = S(1, 0.5f); out = mesh([&](V3 p) { float r = length(p.x, p.z), d = round_inter(r - R * (1 - 0.18f * smooth(0, 1, p.y / H2)), std::fabs(p.y) - H2, 0.12f * R); d = std::max(d, -(length(r - R * 1.02f, p.y - 0.2f * H2) - 0.07f * R)); d = std::max(d, -(length(r - R * 1.02f, p.y + 0.15f * H2) - 0.07f * R)); return d; }, V3(-R - h, -H2 - h, -R - h), V3(R + h, H2 + h, R + h), h); return true; }
#undef H5_PART
    return false;
}
}  // namespace h5
