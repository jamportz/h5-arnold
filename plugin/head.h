// head.h -- H5's head and eyes. Head parts are in the head's frame (its middle at 0), eye parts in an eye's (0 the ball's middle, z the way it looks).
#pragma once
#include "mesh.h"
#include "sdf.h"
namespace h5 {
struct Head {
    // --- measures an artist may want to change
    V3 ab{16.7f, 13.5f, 14.2f};           // half its width, height and depth
    V3 eye{7.45f, -1.45f, 9.55f};         // where the eyes sit (the left one)
    float ball = 5.35f;                   // an eyeball's radius (the parts of an eye are drawn at 5 and scaled to it)
    float upper = 47, lower = 24;         // the lids: degrees above and below the middle that their edges stand open
    float slant = 4;                      // the upper lids lean toward the nose (worried, under 0: cross)
    float pupil = 1.35f;                  // the pupil's radius

    float skull(V3 p) const {             // the family's shape: wide, and fuller at the cheeks than at the crown
        float k = smooth(8.5f, -8.5f, p.y);
        return 0.92f * pebble(p / V3(0.950f + 0.075f * k, 1, 0.965f + 0.050f * k), ab, 0.46f);
    }
    float eyeball(V3 p) const { return length(V3(std::fabs(p.x), p.y, p.z) - eye); }

    float shell(V3 p) const {
        float s = skull(p), d = s; if (d > 1.6f) return d;
        if (p.z > 0) d = round_sub(d, eyeball(p) - (ball + 0.60f), 0.34f);                                    // sockets, with a soft lip
        float ex = std::fabs(p.x), er = length(p.y + 1.0f, p.z + 1.9f);
        if (ex > 9) d = sink(d, s, er - 4.62f, 0.55f, 0.16f, 0.10f);                                          // room for the ears
        d = round_sub(d, std::max(length(p.x, p.z + 0.4f) - 4.7f, p.y + 10.2f), 0.55f);                       // and for the neck
        d = line(d, s, p.y + 7.7f + 0.150f * p.z, 0.030f, 0.12f, 0.05f);           // his jaw is a piece of its own
        d = line(d, s, p.z + 1.9f - 0.10f * p.y, 0.030f, 0.12f, 0.05f);                                       // and so is his face
        if (p.z > 0) d = sink(d, s, length(p.x, p.y - 6.1f) - 0.27f, 0.10f, 0.04f, 0.03f);                    // a little eye in his forehead
        return round_sub(d, box(p - V3(0, 13.5f, -1.2f), V3(1.36f, 0.9f, 0.66f), 0.12f), 0.05f);              // the loop goes in here
    }
    float gasket(V3 p) const {            // soft rubber between shell and lids: nothing gets in, and no gap to catch a finger
        float l = eyeball(p); if (p.z < 0) return 5; return round_inter(std::fabs(l - (ball + 0.545f)) - 0.075f, std::fabs(skull(p) + 0.40f) - 0.30f, 0.075f);
    }
    static float lid(V3 p, float R, float a) {        // the part of a thin ball over a plane through its axis; its edge is thick and round
        float h = p.y * std::cos(a) - p.z * std::sin(a), l = length(p), t = 0.105f + 0.05f * gauss(h - 0.12f, 0.22f);
        float qx = std::fabs(l - (R + 0.045f + t)) - t, qy = -h, r = 0.10f; qx += r; qy += r;
        return length(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r;
    }
    float lids(V3 p) const {
        p = V3(std::fabs(p.x), p.y, p.z) - eye; if (length(p) > ball + 1.2f) return length(p) - ball - 0.5f;
        float t = slant * kPi / 180; V3 q(std::cos(t) * p.x - std::sin(t) * p.y, std::sin(t) * p.x + std::cos(t) * p.y, p.z);
        const float g = kPi / 180; V3 b(p.x, -p.y, p.z); const float fold = std::max(upper, 6.f) + 20;      // the upper lid is two: the one that moves, and the fold it slides under
        return std::min(std::min(lid(q, ball, upper * g), lid(b, ball, lower * g)), lid(q, ball + 0.215f, fold * g));
    }
    float ear_ring(V3 p) const {          // a slim ring, all but flush
        p = V3(std::fabs(p.x) - 17.05f, p.y + 1.0f, p.z + 1.9f); float r = length(p.y, p.z), d = round_inter(r - 4.42f, std::fabs(p.x) - 0.52f, 0.24f);
        return d > 1 ? d : sink(d, p.x - 0.52f, r - 3.62f, 0.42f, 0.12f, 0.08f);
    }
    float ear_glow(V3 p) const { p = V3(std::fabs(p.x) - 17.05f, p.y + 1.0f, p.z + 1.9f); return length(length(p.y, p.z) - 3.56f, p.x - 0.17f) - 0.065f; }
    float ear_cloth(V3 p) const {         // woven cloth over the speaker: a real over and under, 0.9 mm across
        p = V3(std::fabs(p.x) - 17.05f, p.y + 1.0f, p.z + 1.9f); float r = length(p.y, p.z); if (r > 4 || std::fabs(p.x) > 0.8f) return std::max(r - 3.5f, std::fabs(p.x) - 0.3f);
        const float w = 0.090f; float a = p.y / w, b = p.z / w, top = 0.26f - 0.012f * r * r; auto th = [&](float u, float v) {
            float i = std::round(u), f = (u - i) * w; return length(f, p.x - top - 0.018f * std::cos(kPi * (v + i))) - 0.036f; };
        return std::max(std::min(std::min(th(a, b), th(b, a + 1)), p.x - top + 0.05f), r - 3.5f) * 0.8f;
    }
    float loop(V3 p) const {              // the orange loop, as on every H since the first. The weave is in the tape itself
        p = p - V3(0, 13.75f, -1.2f); float d = p.y > 0 ? std::fabs(length(p.x, p.y) - 1.24f) - 0.055f : std::max(std::fabs(std::fabs(p.x) - 1.24f) - 0.055f, -p.y - 0.9f);
        float along = p.y > 0 ? std::atan2(p.x, p.y) * 1.24f : (p.x > 0 ? 1 : -1) * (1.948f - p.y), wv = std::sin(along * 62.f) * std::cos(p.z * 48.f);
        float q = std::fabs(p.z) - 0.60f, r = 0.035f; return (length(std::max(d + r, 0.f), std::max(q + r, 0.f)) + std::min(std::max(d, q) + r, 0.f) - r - 0.008f * wv) * 0.85f;
    }

    // --- an eye. From the front: a solid crystal front, a thread of light round it, the iris (fibres: iris.h), and a coated lens in a dark well
    float white(V3 p) const { float r = length(p.x, p.y), s = length(p) - 5; return p.z < 0 ? s : round_sub(s, std::max(r - 3.44f, 0.9f - p.z), 0.05f); }
    float crystal(V3 p) const { float r = length(p.x, p.y), l = length(p); return round_inter(round_inter(std::max(l - 4.988f, 4.80f - l), r - 3.41f, 0.04f), 2.0f - p.z, 0.04f); }      // a dome, 2 mm thick: there is air behind it
    float limbus(V3 p) const { return length(length(p.x, p.y) - 3.365f, p.z - 3.50f) - 0.062f; }
    float well(V3 p) const {              // the bore is ridged, so that it throws no light back
        float r = length(p.x, p.y), R = 3.33f + 0.05f * std::fabs(fract(p.z / 0.12f) - 0.5f);
        return std::max(std::max(std::min(R - r, p.z - 1.55f), r - 3.41f), std::max(p.z - 3.42f, 1.0f - p.z)) * 0.8f;
    }
    // the grown-up eye: a bezel of polished metal, cut in steps, round a black barrel
    float bezel(V3 p) const {             // polished: a broad round ring, and a narrow one inside it with a fine knurl
        const float r = length(p.x, p.y), a = std::atan2(p.y, p.x); float big = (length((r - 2.985f) / 0.425f, (p.z - 2.86f) / 0.50f) - 1) * 0.42f, small = (length((r - 2.385f) / 0.175f, (p.z - 2.74f) / 0.22f) - 1) * 0.17f + 0.010f * (0.5f + 0.5f * std::cos(96 * a));
        return smin(std::min(big, small), std::max(std::fabs(r - 2.80f) - 0.60f, std::fabs(p.z - 2.15f) - 0.65f), 0.04f) * 0.75f;
    }
    float barrel(V3 p) const { float r = length(p.x, p.y), R = 2.19f + 0.05f * std::fabs(fract(p.z / 0.12f) - 0.5f); return std::max(std::max(std::min(R - r, p.z - 1.35f), r - 2.30f), std::max(p.z - 2.62f, 0.9f - p.z)) * 0.8f; }
    float halo(V3 p) const { return length(length(p.x, p.y) - 2.175f, p.z - 2.70f) - 0.062f; }
    float dot(V3 p) const { return length(p - V3(0, 6.1f, 0)) > 20 ? 5.f : std::max(length(p.x, p.y - 6.1f) - 0.25f, std::fabs(skull(p) + 0.10f) - 0.05f); }
    float lens(V3 p) const { return round_inter(std::max(length(p + V3(0, 0, 0.36f)) - 2.75f, 1.72f - p.z), length(p.x, p.y) - (pupil + 0.32f), 0.05f); }
};
}  // namespace h5
