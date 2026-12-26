// h5.cpp -- H5 as an Arnold plug-in. Each node below is a procedural: a handful of named numbers in the scene file, and the geometry they
// stand for is made when the picture is. So a scene stays a few kilobytes of text that a person can read, compare and change.
#include <ai.h>
#include <cstring>
#include <map>
#include "dandelion.h"
#include "hand.h"
#include "head.h"
#include "iris.h"
#include "muscle.h"
#include "parts.h"
#include "rug.h"
#include "suit.h"
#include "wool.h"
using namespace h5;

namespace {
struct Kids { std::vector<AtNode*> n; };
// For a viewport, or a scene saved with its procedurals opened: the same code, coarser, into a universe that is given
thread_local AtUniverse* t_view = nullptr;
struct View { View(AtUniverse* u) { t_view = u; } ~View() { t_view = nullptr; } };
AtArray* vec_array(const V3* p, size_t n) { AtArray* a = AiArrayAllocate(uint32_t(n), 1, AI_TYPE_VECTOR); memcpy(AiArrayMap(a), p, n * sizeof(V3)); AiArrayUnmap(a); return a; }
AtArray* flt_array(const float* p, size_t n) { AtArray* a = AiArrayAllocate(uint32_t(n), 1, AI_TYPE_FLOAT); memcpy(AiArrayMap(a), p, n * sizeof(float)); AiArrayUnmap(a); return a; }
AtArray* uint_array(const uint32_t* p, size_t n) { AtArray* a = AiArrayAllocate(uint32_t(n), 1, AI_TYPE_UINT); memcpy(AiArrayMap(a), p, n * sizeof(uint32_t)); AiArrayUnmap(a); return a; }
AtNode* child(AtNode* proc, const char* type, const char* what) {
    const AtString name((std::string(AiNodeGetName(proc)) + "/" + what).c_str()); if (t_view) return AiNode(t_view, AtString(type), name);
    AtNode* c = AiNode(AiNodeGetUniverse(proc), AtString(type), name, proc);
    if (AtArray* s = AiNodeGetArray(proc, AtString("shader"))) if (AiArrayGetNumElements(s)) AiNodeSetArray(c, AtString("shader"), AiArrayCopy(s));
    if (AtArray* t = AiNodeGetArray(proc, AtString("trace_sets"))) if (AiArrayGetNumElements(t)) AiNodeSetArray(c, AtString("trace_sets"), AiArrayCopy(t));
    AiNodeSetUInt(c, AtString("id"), AiNodeEntryGetNameAtString(AiNodeGetNodeEntry(proc)).hash() ^ AtString(AiNodeGetName(proc)).hash());
    return c;
}
void add_mesh(Kids& K, AtNode* proc, const char* what, const Mesh& m) {
    if (m.q.empty()) { AiMsgWarning("[h5] %s: nothing to make for %s", AiNodeGetName(proc), what); return; }
    AtNode* c = child(proc, "polymesh", what); std::vector<uint32_t> four(m.q.size() / 4, 4);
    AiNodeSetArray(c, AtString("vlist"), vec_array(m.P.data(), m.P.size())); AiNodeSetArray(c, AtString("nlist"), vec_array(m.N.data(), m.N.size()));
    AiNodeSetArray(c, AtString("vidxs"), uint_array(m.q.data(), m.q.size())); AiNodeSetArray(c, AtString("nidxs"), uint_array(m.q.data(), m.q.size())); AiNodeSetArray(c, AtString("nsides"), uint_array(four.data(), four.size()));
    AiNodeSetBool(c, AtString("smoothing"), true); K.n.push_back(c);
}
void add_strands(Kids& K, AtNode* proc, const char* what, const Strands& s, const char* mode, bool level = false) {      // level: the second number is a brightness, point by point
    if (s.n.empty()) return; const size_t nc = s.n.size(); std::vector<uint32_t> num; std::vector<V3> P; std::vector<float> r, along, tint, lum; num.reserve(nc); tint.reserve(nc); P.reserve(s.P.size() + 2 * nc); r.reserve(s.P.size()); along.reserve(s.P.size());
    size_t at = 0; for (uint32_t n : s.n) {                    // a point beyond each end, so that the curve goes all the way
        if (n >= 2) { const V3* p = &s.P[at]; P.push_back(p[0] * 2 - p[1]); P.insert(P.end(), p, p + n); P.push_back(p[n - 1] * 2 - p[n - 2]); num.push_back(n + 2); r.insert(r.end(), &s.r[at], &s.r[at] + n); along.insert(along.end(), &s.a[at], &s.a[at] + n); if (level) lum.insert(lum.end(), &s.b[at], &s.b[at] + n); tint.push_back(level ? Rng(uint32_t(at), 77)() : s.b[at + n / 2]); }
        at += n;
    }
    AtNode* c = child(proc, "curves", what); AiNodeSetStr(c, AtString("basis"), AtString("catmull-rom")); AiNodeSetStr(c, AtString("mode"), AtString(mode));
    AiNodeSetArray(c, AtString("num_points"), uint_array(num.data(), num.size())); AiNodeSetArray(c, AtString("points"), vec_array(P.data(), P.size())); AiNodeSetArray(c, AtString("radius"), flt_array(r.data(), r.size()));
    AiNodeDeclare(c, AtString("tint"), "uniform FLOAT"); AiNodeSetArray(c, AtString("tint"), flt_array(tint.data(), tint.size())); AiNodeDeclare(c, AtString("along"), "varying FLOAT"); AiNodeSetArray(c, AtString("along"), flt_array(along.data(), along.size()));
    if (level) { AiNodeDeclare(c, AtString("level"), "varying FLOAT"); AiNodeSetArray(c, AtString("level"), flt_array(lum.data(), lum.size())); }
    K.n.push_back(c); AiMsgInfo("[h5] %s: %zu strands, %zu points", (std::string(AiNodeGetName(proc)) + "/" + what).c_str(), num.size(), P.size());
}
std::vector<V3> points(AtNode* n, const char* p) { std::vector<V3> v; if (AtArray* a = AiNodeGetArray(n, AtString(p))) for (uint32_t i = 0; i < AiArrayGetNumElements(a); i++) { AtVector q = AiArrayGetVec(a, i); v.push_back({q.x, q.y, q.z}); } return v; }
std::vector<float> floats(AtNode* n, const char* p) { std::vector<float> v; if (AtArray* a = AiNodeGetArray(n, AtString(p))) for (uint32_t i = 0; i < AiArrayGetNumElements(a); i++) v.push_back(AiArrayGetFlt(a, i)); return v; }
V3 vec(AtNode* n, const char* p) { AtVector v = AiNodeGetVec(n, AtString(p)); return {v.x, v.y, v.z}; }
float flt(AtNode* n, const char* p) { return AiNodeGetFlt(n, AtString(p)); }
int num(AtNode* n, const char* p) { return AiNodeGetInt(n, AtString(p)); }
int only(AtNode* n, const char* a, const char* b, const char* c = "") { AtString o = AiNodeGetStr(n, AtString("only")); return o == AtString(a) ? 1 : o == AtString(b) ? 2 : (*c && o == AtString(c)) ? 3 : 0; }      // which of a garment's or a plant's materials to make (0: all)
}  // namespace

#define KIDS_METHODS \
    procedural_cleanup { delete (Kids*)user_ptr; return 1; } \
    procedural_viewport { View v(universe); void* k = nullptr; if (mode == AI_PROC_BOXES) mode = AI_PROC_POLYGONS; ProceduralInit(const_cast<AtNode*>(node), &k); delete (Kids*)k; return AI_SUCCESS; } \
    procedural_num_nodes { return int(((Kids*)user_ptr)->n.size()); } \
    procedural_get_node { return ((Kids*)user_ptr)->n[i]; }

// ---- h5_part: one solid part, by name (head.shell, eye.crystal, hand.flesh ...), as a mesh of cells `cell` cm across
namespace part_node {
AI_PROCEDURAL_NODE_EXPORT_METHODS(PartMtd);
node_parameters { AiMetaDataSetBool(nentry, AtString(), AtString("parallel_init"), true);
    AiParameterStr("part", ""); AiParameterFlt("cell", 0.1f); AiParameterBool("mirror", false); AiParameterFlt("air", 0);      // air: the step for marching through it, if it is a body of air with a volume shader
    AiParameterFlt("lid_upper", 47); AiParameterFlt("lid_lower", 24); AiParameterFlt("lid_slant", 4); AiParameterFlt("pupil", 1.35f);
    AiParameterArray("fingers", AiArray(0, 1, AI_TYPE_FLOAT));      // a hand's joints, in degrees: hand.h says which
    AiParameterArray("size", AiArray(0, 1, AI_TYPE_FLOAT));         // a turned part's or a room's measures: parts.h says which
}
procedural_init {
    Kids* K = new Kids; *user_ptr = K; const std::string w = AiNodeGetStr(node, AtString("part")).c_str(); const float h = flt(node, "cell") * (t_view ? 3 : 1);
    Mesh m; if (!make_part(w, h, {flt(node, "lid_upper"), flt(node, "lid_lower"), flt(node, "lid_slant"), flt(node, "pupil")}, floats(node, "fingers"), floats(node, "size"), m)) AiMsgError("[h5] no part is called %s", w.c_str());
    else { if (AiNodeGetBool(node, AtString("mirror"))) mirror(m); add_mesh(*K, node, w.c_str(), m); if (flt(node, "air") > 0 && !K->n.empty()) AiNodeSetFlt(K->n.back(), AtString("step_size"), flt(node, "air")); AiMsgInfo("[h5] %s: %zu quads", w.c_str(), m.q.size() / 4); }
    return 1;
}
KIDS_METHODS
}

// ---- h5_suit: a knitted garment for a trunk and four limbs. With no numbers for the trunk it is H5's own
namespace suit_node {
AI_PROCEDURAL_NODE_EXPORT_METHODS(SuitMtd);
node_parameters { AiMetaDataSetBool(nentry, AtString(), AtString("parallel_init"), true);
    AiParameterArray("arm_l", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("arm_r", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("leg_l", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("leg_r", AiArray(0, 1, AI_TYPE_VECTOR));
    AiParameterArray("arm2_l", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("arm2_r", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("leg2_l", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("leg2_r", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("barrel", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("barrel_radius", AiArray(0, 1, AI_TYPE_FLOAT));
    AiParameterArray("arm_radius", AiArray(0, 1, AI_TYPE_FLOAT)); AiParameterArray("leg_radius", AiArray(0, 1, AI_TYPE_FLOAT)); AiParameterArray("trunk", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("trunk_y", AiArray(0, 1, AI_TYPE_FLOAT)); AiParameterFlt("square", 2.35f); AiParameterArray("collar", AiArray(0, 1, AI_TYPE_VECTOR));
    AiParameterFlt("stitch", 0.40f); AiParameterFlt("row", 0.30f); AiParameterFlt("yarn", 0.105f); AiParameterInt("plies", 3); AiParameterInt("fibres", 12); AiParameterFlt("fuzz", 1); AiParameterFlt("folds", 1); AiParameterInt("steps", 14); AiParameterInt("seed", 1);
    AiParameterVec("glow_at", 0, 0, 0); AiParameterFlt("glow_radius", 0); AiParameterFlt("glow_width", 0.42f); AiParameterStr("only", "");      // only: "wool", or "light" for just the yarn that carries light, so that each can be a prim with a material of its own
    AiParameterVec("focus_at", 0, 0, 0); AiParameterFlt("focus_radius", 0); AiParameterInt("focus_fibres", 6); AiParameterBool("cuffs", true); AiParameterBool("ridges", true); AiParameterFlt("hem", 0); AiParameterFlt("elbow", 0.5f); AiParameterFlt("knee", 0.5f); AiParameterBool("body", true); AiParameterBool("neck", true);
    AiParameterVec("keep_min", 0, 0, 0); AiParameterVec("keep_max", 0, 0, 0);      // only stitches in this box, if it is one (what a close-up sees)
    AiParameterStr("mode", "thick"); AiParameterFlt("lining", 0.20f);      // a cloth this far under the stitches, so that nothing shows between them (0: none)
}
procedural_init {
    Kids* K = new Kids; *user_ptr = K; Suit s = h5_suit(); auto t = points(node, "trunk"); if (!t.empty()) { s.trunk = t; s.trunk_y = floats(node, "trunk_y"); s.square = flt(node, "square"); } auto c = points(node, "collar"); if (!c.empty()) s.collar = c;
    s.gauge = flt(node, "stitch"); s.row = flt(node, "row"); s.yarn = flt(node, "yarn"); s.plies = num(node, "plies"); s.fibres = num(node, "fibres"); s.fuzz = flt(node, "fuzz"); s.folds = flt(node, "folds"); s.steps = num(node, "steps"); s.seed = num(node, "seed");
    s.glow = vec(node, "glow_at"); s.glow_r = flt(node, "glow_radius"); s.glow_w = flt(node, "glow_width"); s.focus = vec(node, "focus_at"); s.focus_r = flt(node, "focus_radius"); s.focus_x = num(node, "focus_fibres"); s.do_trunk = AiNodeGetBool(node, AtString("body")); s.do_collar = AiNodeGetBool(node, AtString("neck")); s.hem = flt(node, "hem"); s.only = only(node, "wool", "light");
    const bool cuffs = AiNodeGetBool(node, AtString("cuffs")), ridges = AiNodeGetBool(node, AtString("ridges")); auto ar = floats(node, "arm_radius"), lr = floats(node, "leg_radius"); if (ar.empty()) ar = {4.4f, 4.3f, 3.9f, 3.5f, 3.1f}; if (lr.empty()) lr = {6.2f, 6.0f, 5.2f, 4.7f, 4.2f};
    for (const char* l : {"barrel", "arm_l", "arm_r", "leg_l", "leg_r", "arm2_l", "arm2_r", "leg2_l", "leg2_r"}) { auto p = points(node, l); if (p.size() < 2) continue; Path q; q.p = p; const bool barrel = l[0] == 'b'; q.r = barrel ? floats(node, "barrel_radius") : l[0] == 'a' ? ar : lr; if (q.r.empty()) q.r = {5}; s.limbs.push_back(q); s.limb_cuff.push_back(cuffs && !barrel); s.bend.push_back({flt(node, l[0] == 'a' ? "elbow" : "knee"), ridges && !barrel ? 0.11f : 0.f}); }
    V3 a = vec(node, "keep_min"), b = vec(node, "keep_max"); if (length(b - a) > 1e-3f) s.hide = [a, b](V3 p) { return p.x < a.x || p.y < a.y || p.z < a.z || p.x > b.x || p.y > b.y || p.z > b.z; };
    const char* mode = AiNodeGetStr(node, AtString("mode")).c_str(); if (t_view || !strcmp(mode, "surface")) { if (only(node, "wool", "light") != 2) add_mesh(*K, node, "sheets", s.sheets()); return 1; }
    Strands W, L, H; s.build(W, L, H); if (s.only != 2) AiMsgInfo("[h5] %s: %ld stitches, %.0f m of yarn", AiNodeGetName(node), s.tally.stitches, s.tally.yarn / 100);
    if (s.only != 2 && flt(node, "lining") > 0) { s.do_collar = false; add_mesh(*K, node, "lining", s.sheets(-flt(node, "lining"))); }
    add_strands(*K, node, "wool", W, mode); add_strands(*K, node, "light", L, "thick"); add_strands(*K, node, "hairs", H, "ribbon"); return 1;
}
KIDS_METHODS
}

// ---- h5_wool: a jumper knitted to a chart, with every fibre of its yarn. The shapes are h5_suit's; the stitches and the spinning are wool.h's. The arrays are
// filled in place, a few rounds at a time, so that a thousand million segments need no more memory than Arnold itself wants for them
namespace wool_node {
AI_PROCEDURAL_NODE_EXPORT_METHODS(WoolMtd);
node_parameters { AiMetaDataSetBool(nentry, AtString(), AtString("parallel_init"), true);
    AiParameterArray("arm_l", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("arm_r", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("arm_radius", AiArray(0, 1, AI_TYPE_FLOAT)); AiParameterArray("trunk", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("trunk_y", AiArray(0, 1, AI_TYPE_FLOAT)); AiParameterFlt("square", 2.35f); AiParameterArray("collar", AiArray(0, 1, AI_TYPE_VECTOR));
    AiParameterStr("body", "h16-2r6-2d14-2r6-2p9-2m*-2p9-2r6-2d14-2r6-2h16"); AiParameterStr("sleeve", "r6-2d14-2r6-2m*"); AiParameterFlt("hem", 4); AiParameterFlt("cuff", 2.6f);      // the charts: wool.h says which letter is which
    AiParameterFlt("stitch", 0.33f); AiParameterFlt("row", 0.25f); AiParameterFlt("yarn", 0.088f); AiParameterFlt("twist", 1.7f); AiParameterInt("plies", 3); AiParameterInt("fibres", 170); AiParameterFlt("staple", 4.6f); AiParameterFlt("fibre", 0.0012f); AiParameterFlt("crimp", 1); AiParameterFlt("neps", 0); AiParameterInt("steps", 20); AiParameterFlt("folds", 1); AiParameterInt("seed", 1);
    AiParameterVec("keep_min", 0, 0, 0); AiParameterVec("keep_max", 0, 0, 0); AiParameterStr("mode", "thick"); AiParameterFlt("lining", 0.27f); AiParameterBool("body_on", true); AiParameterBool("arms_on", true); AiParameterVec("focus_at", 0, 0, 0); AiParameterFlt("focus_radius", 0);      // near here a fibre knows how far along it a point is, for the scales on it
}
procedural_init {
    Kids* K = new Kids; *user_ptr = K; Suit s = h5_suit(); auto t = points(node, "trunk"); if (!t.empty()) { s.trunk = t; s.trunk_y = floats(node, "trunk_y"); s.square = flt(node, "square"); } auto c = points(node, "collar"); if (!c.empty()) s.collar = c; auto ar = floats(node, "arm_radius"); if (ar.empty()) ar = {5, 5, 5, 4.6f, 4.4f}; const bool body = AiNodeGetBool(node, AtString("body_on")), arms = AiNodeGetBool(node, AtString("arms_on"));
    if (arms) for (const char* l : {"arm_l", "arm_r"}) { auto p = points(node, l); if (p.size() < 2) continue; Path q; q.p = p; q.r = ar; s.limbs.push_back(q); s.limb_cuff.push_back(0); s.bend.push_back({0.5f, 0.f}); }
    s.do_trunk = s.do_collar = body; if (t_view || AiNodeGetStr(node, AtString("mode")) == AtString("surface")) { add_mesh(*K, node, "sheets", s.sheets()); return 1; }
    const float g = flt(node, "stitch"), folds = flt(node, "folds"); const uint32_t seed = uint32_t(num(node, "seed")); V3 a = vec(node, "keep_min"), b = vec(node, "keep_max"); const bool boxed = length(b - a) > 1e-3f; auto away = [a, b, boxed](V3 p) { return boxed && (p.x < a.x || p.y < a.y || p.z < a.z || p.x > b.x || p.y > b.y || p.z > b.z); };
    std::vector<Piece> P; auto piece = [&](const Surface& S, const std::string& chart, int half, float v1, uint32_t id) { Piece q; q.S = S; q.chart = Chart(chart, half); q.v1 = v1; q.row = flt(node, "row"); q.yarn = flt(node, "yarn"); q.steps = num(node, "steps"); q.gauge = g; q.seed = seed * 64 + id; q.hide = away; P.push_back(q); return &P.back(); };
    if (body) { Surface S = s.trunk_surface(); const int half = 2 * int(std::round(S.round_at(S.len * 0.45f) / g / 4)); auto* q = piece(S, AiNodeGetStr(node, AtString("body")).c_str(), half, S.len, 1); q->rib_to = flt(node, "hem"); q->yoke = true;
        q->puff = [folds](float u, float v) { const float a = kTau * u; return folds * (0.10f * std::sin(3 * a + 1.3f * std::sin(v * 0.21f)) * smooth(22, 6, v) * smooth(0, 5, v) + 0.05f * noise3(V3(std::cos(a) * 2.2f, v * 0.16f, std::sin(a) * 2.2f), 9)); };
        q->hide = [&s, away](V3 p) { if (away(p)) return true; for (auto& l : s.limbs) { float t = 0, m = 1e9f; for (int i = 0; i <= 24; i++) { float d = length(l.at(i / 24.f) - p) - l.rad(i / 24.f); if (d < m) { m = d; t = float(i); } } if (m < -1.1f && t > 0.5f) return true; } return false; }; }
    for (size_t i = 0; i < s.limbs.size(); i++) { Surface S = s.limb_surface(s.limbs[i]); auto* q = piece(S, AiNodeGetStr(node, AtString("sleeve")).c_str(), int(std::round(S.round_at(S.len * 0.55f) / g / 2)), S.len, 10 + uint32_t(i)); q->u0 = s.limbs[i].p.back().x > 0 ? 0.03f : 0.47f; const float len = S.len; q->puff = [folds, i, len](float u, float v) { const float a = kTau * u; return folds * ((0.16f * std::sin(v * 1.25f + 1.4f * std::sin(a + i)) * gauss(v - 0.60f * len, 5.5f)) + 0.06f * noise3(V3(std::cos(a), v * 0.3f, std::sin(a) + 3 * i), 21)); }; q->hide = [&s, away](V3 p) { return away(p) || s.inside(p) < -0.55f; };
        const float r = s.limbs[i].rad(1), long_ = flt(node, "cuff"); auto F = s.limbs[i].frames(80, V3(1, 0, 0.2f)); const Frame f1 = F[79]; const V3 e = f1.o, dir = f1.z;      // a cuff in rib that turns back on itself
        Surface C = Surface::make([=](float u, float t) { const float A = kTau * u, q = t * 5; float along, rr; if (q < 2) { along = mix(-long_, 0.55f, q / 2); rr = r + mix(0.16f, 0.36f, smooth(0, 0.5f, q / 2)); } else if (q < 3) { const float h = (q - 2) * kPi; along = 0.55f + 0.17f * std::sin(h); rr = r + 0.36f - 0.20f * (1 - std::cos(h)); } else { along = mix(0.55f, -1.4f, (q - 3) / 2); rr = r - 0.04f; } return e + dir * along + (f1.x * std::cos(A) + f1.y * std::sin(A)) * rr; }, 96, 48); piece(C, "b*", 2 * int(std::round(kTau * (r + 0.3f) / (g * 0.86f) / 4)), C.len, 20 + uint32_t(i)); }
    if (body && s.collar.size() > 1) { Path c; for (auto& q : s.collar) c.p.push_back(q); c.r = {1}; const float z0 = s.section(s.trunk_y.back()).z; Surface C = Surface::make([=](float u, float t) { V3 q = c.at(t); float A = kTau * u; return V3(q.x * std::sin(A), q.y, z0 + q.z * std::cos(A)); }, 128, 64); piece(C, "b*", 2 * int(std::round(C.round_at(C.len * 0.35f) / (g * 0.86f) / 4)), C.len, 90); }
    Spun Y; Y.yarn = flt(node, "yarn"); Y.twist = flt(node, "twist"); Y.plies = num(node, "plies"); Y.fibres = num(node, "fibres"); Y.staple = flt(node, "staple"); Y.thick = flt(node, "fibre"); Y.crimp = flt(node, "crimp"); Y.nep = flt(node, "neps"); Y.seed = seed;
    Tally tally; size_t fibres = 0, segs = 0; int made = 0; Strands N, W, H; const AtString mode = AiNodeGetStr(node, AtString("mode")); const V3 fc = vec(node, "focus_at"); const float fr = flt(node, "focus_radius");
    struct Run { const Row* r; int a, b; size_t nc, np; }; auto cloth = [&](std::vector<Row>& R) {      // every run of stitches that is not hidden, a bundle of them to a node
        std::vector<Run> runs; for (auto& r : R) { const int n = int(r.off.size()); for (int q = 0; q < n - 1;) { if (r.off[q]) { q++; continue; } int e = q; while (e < n - 1 && !r.off[e + 1] && e - q < 1400) e++; if (e - q > 6) runs.push_back({&r, q, e, 0, 0}); q = e > q && e < n - 1 && !r.off[e + 1] ? e : e + 1; } }
        parallel(int(runs.size()), [&](int i) { Y.count(*runs[i].r, runs[i].a, runs[i].b, runs[i].nc, runs[i].np); });
        for (size_t i = 0; i < runs.size();) { size_t e = i, nc = 0, np = 0; std::vector<size_t> c0, p0; while (e < runs.size() && (e == i || np + runs[e].np < 3000000)) { c0.push_back(nc); p0.push_back(np); nc += runs[e].nc; np += runs[e].np; e++; } if (!nc) { i = e; continue; }
            AtArray *aP = AiArrayAllocate(uint32_t(np), 1, AI_TYPE_VECTOR), *aN = AiArrayAllocate(uint32_t(nc), 1, AI_TYPE_UINT), *aR = AiArrayAllocate(uint32_t(nc), 1, AI_TYPE_FLOAT), *aT = AiArrayAllocate(uint32_t(nc), 1, AI_TYPE_FLOAT); V3* mP = (V3*)AiArrayMap(aP); uint32_t* mN = (uint32_t*)AiArrayMap(aN); float *mR = (float*)AiArrayMap(aR), *mT = (float*)AiArrayMap(aT);
            parallel(int(e - i), [&](int k) { const Run& r = runs[i + k]; Y.spin(*r.r, r.a, r.b, mP + p0[k], mN + c0[k], mR + c0[k], mT + c0[k]); });             AtNode* k = child(node, "curves", ("wool_" + std::to_string(made++)).c_str()); AiNodeSetStr(k, AtString("basis"), AtString("catmull-rom")); AiNodeSetStr(k, AtString("mode"), mode); AiNodeSetArray(k, AtString("num_points"), aN); AiNodeSetArray(k, AtString("points"), aP); AiNodeSetArray(k, AtString("radius"), aR); AiNodeDeclare(k, AtString("tint"), "uniform FLOAT"); AiNodeSetArray(k, AtString("tint"), aT); K->n.push_back(k); bool close = false; if (fr > 0) for (size_t q = i; q < e && !close; q++) for (int z = runs[q].a; z <= runs[q].b; z++) if (length(runs[q].r->C[z] - fc) < fr) { close = true; break; }
            if (close) { std::vector<float> al; al.reserve(np); for (size_t c_ = 0, q = 0; c_ < nc; c_++) { float l = 0; const uint32_t m = mN[c_] - 2; for (uint32_t z = 0; z < m; z++) { if (z) l += length(mP[q + 1 + z] - mP[q + z]); al.push_back(l); } q += m + 2; } AiNodeDeclare(k, AtString("along"), "varying FLOAT"); AiNodeSetArray(k, AtString("along"), flt_array(al.data(), al.size())); }
            AiArrayUnmap(aP); AiArrayUnmap(aN); AiArrayUnmap(aR); AiArrayUnmap(aT); fibres += nc; segs += np - 3 * nc; i = e; }
        if (Y.nep > 0) for (auto& r : R) if (r.S.size() > 8) Y.neps(r, N); };
    for (auto& p : P) { const int all = std::max(1, int((p.v1 - p.v0) / p.row)); auto R = p.rows(&tally); cloth(R); (void)all; }
    if (N.n.size()) add_strands(*K, node, "neps", N, "thick");
    s.gauge = g; s.yarn = flt(node, "yarn"); s.plies = Y.plies; s.fibres = Y.fibres; s.fuzz = 1; for (size_t i = 0; i < s.limbs.size() && body; i++) { Surface S = s.limb_surface(s.limbs[i]); std::vector<V3> Q, O; const int m = 220; for (int q = 0; q < m; q++) { float u = q / float(m), v = S.len * 0.02f; V3 X, du, dv; bool found = false; for (; v < S.len * 0.7f; v += 0.05f) { S.at(u, v, X, du, dv); if (s.inside(X) > 0) { found = true; break; } } if (!found) { Q.clear(); break; } const V3 o = normalize(cross(du, dv)); Q.push_back(X); O.push_back(normalize(o + normalize(V3(X.x, 0, X.z)) * 0.9f)); }      // the seam where a sleeve is sewn on
        if (Q.size() == size_t(m) && !away(Q[0])) { for (int it = 0; it < 6; it++) { auto R = Q; for (int q = 0; q < m; q++) Q[q] = (R[(q + m - 1) % m] + R[q] * 2 + R[(q + 1) % m]) * 0.25f; } for (int q = 0; q < m; q++) Q[q] += O[q] * 0.10f; s.cord(Q, O, 0.22f, W, H, uint32_t(70 + i)); } }
    W.b = W.a; H.b = H.a; add_strands(*K, node, "seams", W, "thick"); add_strands(*K, node, "hairs", H, "ribbon"); if (flt(node, "lining") > 0) { s.do_collar = false; add_mesh(*K, node, "lining", s.sheets(-flt(node, "lining"))); }
    AiMsgInfo("[h5] %s: %ld stitches, %.0f m of yarn, %zu fibres, %zu segments in %d nodes", AiNodeGetName(node), tally.stitches, tally.yarn / 100, fibres, segs, made); return 1;
}
KIDS_METHODS
}

// ---- h5_iris: the muscle that opens an eye's pupil
namespace iris_node {
AI_PROCEDURAL_NODE_EXPORT_METHODS(IrisMtd);
node_parameters { AiMetaDataSetBool(nentry, AtString(), AtString("parallel_init"), true); AiParameterFlt("pupil", 1.35f); AiParameterFlt("rim", 3.27f); AiParameterInt("strands", 420); AiParameterInt("seed", 5); }
procedural_init { Kids* K = new Kids; *user_ptr = K; add_strands(*K, node, "strands", iris(flt(node, "pupil"), flt(node, "rim"), num(node, "strands"), num(node, "seed")), "thick"); return 1; }
KIDS_METHODS
}

// ---- h5_muscle: braided muscles, tendons and cables along lines. counts says how many of `points` belong to each
namespace muscle_node {
AI_PROCEDURAL_NODE_EXPORT_METHODS(MuscleMtd);
node_parameters { AiMetaDataSetBool(nentry, AtString(), AtString("parallel_init"), true);
    AiParameterStr("kind", "braid"); AiParameterArray("points", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("counts", AiArray(0, 1, AI_TYPE_INT)); AiParameterArray("radius", AiArray(0, 1, AI_TYPE_FLOAT));      // one radius for each
    AiParameterInt("carriers", 12); AiParameterInt("fibres", 7); AiParameterFlt("angle", 32); AiParameterFlt("fill", 0.92f); AiParameterFlt("neck", 0.42f); AiParameterFlt("belly", 0.5f); AiParameterFlt("twist", 0.3f); AiParameterInt("seed", 1); AiParameterFlt("detail", 1); AiParameterStr("mode", "thick");
}
procedural_init {
    Kids* K = new Kids; *user_ptr = K; auto P = points(node, "points"); auto R = floats(node, "radius"); std::vector<int> C; if (AtArray* a = AiNodeGetArray(node, AtString("counts"))) for (uint32_t i = 0; i < AiArrayGetNumElements(a); i++) C.push_back(AiArrayGetInt(a, i)); if (C.empty()) C.push_back(int(P.size()));
    const bool braid = !strcmp(AiNodeGetStr(node, AtString("kind")).c_str(), "braid"); Strands S; size_t at = 0; for (size_t i = 0; i < C.size() && at + C[i] <= P.size(); i++) {
        Path p; p.p.assign(P.begin() + at, P.begin() + at + C[i]); p.r = {R.empty() ? 0.5f : R[std::min(i, R.size() - 1)]}; at += C[i];
        if (braid) { Muscle m; m.carriers = num(node, "carriers"); m.per = num(node, "fibres"); m.angle = flt(node, "angle"); m.fill = flt(node, "fill"); m.neck = flt(node, "neck"); m.belly = flt(node, "belly"); m.seed = num(node, "seed") + uint32_t(i) * 97; m.detail = flt(node, "detail"); m.braid(p, S); }
        else if (!strcmp(AiNodeGetStr(node, AtString("kind")).c_str(), "tuft")) Tools::tuft(p.p[0], p.r[0], p.p.size() > 1 ? p.p[1].x : 2 * p.r[0], p.p.size() > 1 ? p.p[1].y : 5, num(node, "fibres"), flt(node, "fill"), num(node, "seed"), S);      // a brush: points are its foot, then (how wide it opens, how long it is, 0); fill is a hair's radius
        else Muscle::bundle(p, num(node, "fibres"), flt(node, "twist"), num(node, "seed") + uint32_t(i) * 97, S, flt(node, "detail"));
    }
    add_strands(*K, node, braid ? "braid" : "bundle", S, AiNodeGetStr(node, AtString("mode")).c_str()); return 1;
}
KIDS_METHODS
}

// ---- h5_dandelion: a clock on its stem, some of its seeds gone and drifting. `only` makes just its fluff, seeds or stem
namespace dandelion_node {
AI_PROCEDURAL_NODE_EXPORT_METHODS(DandelionMtd);
node_parameters { AiMetaDataSetBool(nentry, AtString(), AtString("parallel_init"), true);
    AiParameterArray("stem", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterFlt("stem_radius", 0.17f); AiParameterInt("seeds", 170); AiParameterInt("hairs", 96); AiParameterInt("seed", 3); AiParameterVec("bare", 0, 0, 0); AiParameterFlt("gone", 0);
    AiParameterArray("loose", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("loose_axis", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterStr("only", "");      // only: "fluff", "seeds" or "stem"
}
procedural_init {
    Kids* K = new Kids; *user_ptr = K; Clock c; c.seeds = num(node, "seeds"); c.hairs = num(node, "hairs"); c.seed = num(node, "seed"); c.bare = vec(node, "bare"); c.gone = flt(node, "gone"); Strands F, N, G; auto st = points(node, "stem"); if (st.size() < 2) st = {{0, -20, 0}, {0, 0, 0}};
    Path p; p.p = st; V3 o, d; p.eval(1, o, d); c.head(o, normalize(d), F, N, G); const float r = flt(node, "stem_radius"); 
    auto L = points(node, "loose"), A = points(node, "loose_axis"); for (size_t i = 0; i < L.size(); i++) c.one(L[i], normalize(i < A.size() ? A[i] : V3(0, 1, 0)), 5000 + uint32_t(i), F, N);
    const int w = only(node, "fluff", "seeds", "stem"); if (!w || w == 1) add_strands(*K, node, "fluff", F, "ribbon"); if (!w || w == 3) { Mesh t; const int nu = 28, nv = 220; Path q; q.p = st; auto F = q.frames(nv + 1, V3(1, 0, 0.3f));      // the stem is a mesh, so that light can scatter in it
        for (int j = 0; j <= nv; j++) for (int i = 0; i < nu; i++) { float a = kTau * i / nu, u = j / float(nv), rr = r * mix(1.12f, 0.92f, u) * (1 + 0.6f * smooth(0.965f, 1, u)) * (1 + 0.035f * std::cos(7 * a)); V3 o = F[j].x * std::cos(a) + F[j].y * std::sin(a); t.P.push_back(F[j].o + o * rr); t.N.push_back(normalize(o - (F[j].y * std::cos(a) - F[j].x * std::sin(a)) * (-0.245f * std::sin(7 * a)))); }
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { uint32_t f[4] = {uint32_t(j * nu + i), uint32_t(j * nu + (i + 1) % nu), uint32_t((j + 1) * nu + (i + 1) % nu), uint32_t((j + 1) * nu + i)}; t.q.insert(t.q.end(), f, f + 4); }
        uint32_t c0 = uint32_t(t.P.size()); t.P.push_back(F[0].o); t.N.push_back(-F[0].z); for (int i = 0; i < nu; i++) { uint32_t f[4] = {c0, uint32_t((i + 1) % nu), uint32_t(i), c0}; t.q.insert(t.q.end(), f, f + 3); t.q.push_back(uint32_t(i)); } add_mesh(*K, node, "stem", t); add_strands(*K, node, "leaves", G, "thick"); } if (w && w != 2) return 1; add_strands(*K, node, "seeds", N, "thick");
    Mesh m = mesh([&](V3 q) { V3 v = q - o; float l = length(v); return l - 0.40f + 0.012f * std::sin(v.x * 38) * std::sin(v.y * 38) * std::sin(v.z * 38); }, o - V3(0.5f), o + V3(0.5f), 0.02f); add_mesh(*K, node, "head", m); return 1;
}
KIDS_METHODS
}

// ---- h5_many: more of the same. Whole robots, part by part, as instances of ones that already stand in the scene: `of` is where each of those is in the scene
// (a path) and `stands` where it stands; then for each new one which it is like, where it goes, and how far it is turned (degrees)
namespace many_node {
AI_PROCEDURAL_NODE_EXPORT_METHODS(ManyMtd);
node_parameters { AiParameterArray("of", AiArray(0, 1, AI_TYPE_STRING)); AiParameterArray("stands", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("parts", AiArray(0, 1, AI_TYPE_STRING)); AiParameterArray("like", AiArray(0, 1, AI_TYPE_INT)); AiParameterArray("at", AiArray(0, 1, AI_TYPE_VECTOR)); AiParameterArray("turned", AiArray(0, 1, AI_TYPE_FLOAT)); }
procedural_init {
    Kids* K = new Kids; *user_ptr = K; AtUniverse* U = AiNodeGetUniverse(node); auto strings = [&](const char* p) { std::vector<std::string> v; AtArray* a = AiNodeGetArray(node, AtString(p)); for (uint32_t i = 0; i < AiArrayGetNumElements(a); i++) v.push_back(AiArrayGetStr(a, i).c_str()); return v; }; auto of = strings("of"), parts = strings("parts"); auto st = points(node, "stands"), at = points(node, "at"); auto tn = floats(node, "turned"); AtArray* like = AiNodeGetArray(node, AtString("like")); size_t missing = 0;
    std::vector<std::vector<AtNode*>> src(of.size()); std::vector<std::vector<AtMatrix>> mx(of.size()); for (size_t i = 0; i < of.size(); i++) for (auto& p : parts) { AtNode* n = AiNodeLookUpByName(U, AtString((of[i] + "/" + p).c_str())); if (!n) { missing++; continue; } src[i].push_back(n); mx[i].push_back(AiNodeGetMatrix(n, AtString("matrix"))); }
    for (size_t k = 0; k < at.size(); k++) { const int w = AiArrayGetInt(like, uint32_t(k)); const float a = (k < tn.size() ? tn[k] : 0) * kPi / 180, c = std::cos(a), s = std::sin(a); const V3 o = st[w], t = at[k];
        for (size_t p = 0; p < src[w].size(); p++) { AtMatrix M = mx[w][p]; for (int r = 0; r < 4; r++) { const float h = M[r][3], x = M[r][0] - h * o.x, y = M[r][1] - h * o.y, z = M[r][2] - h * o.z; M[r][0] = c * x + s * z + h * t.x; M[r][1] = y + h * t.y; M[r][2] = -s * x + c * z + h * t.z; }
            AtNode* g = AiNode(U, AtString("ginstance"), AtString((std::string(AiNodeGetName(node)) + "/" + std::to_string(k) + "_" + std::to_string(p)).c_str()), node); AiNodeSetPtr(g, AtString("node"), src[w][p]); AiNodeSetBool(g, AtString("inherit_xform"), false); AiNodeSetMatrix(g, AtString("matrix"), M); AiNodeSetUInt(g, AtString("id"), uint32_t(k * 71 + p)); K->n.push_back(g); } }
    AiMsgInfo("[h5] %s: %zu more, %zu instances, %zu parts not found", AiNodeGetName(node), at.size(), K->n.size(), missing); return 1;
}
KIDS_METHODS
}

// ---- h5_rug: a braided rug, wound from the middle out; one strand of its three can carry light
namespace rug_node {
AI_PROCEDURAL_NODE_EXPORT_METHODS(RugMtd);
node_parameters { AiMetaDataSetBool(nentry, AtString(), AtString("parallel_init"), true); AiParameterFlt("radius", 62); AiParameterFlt("pitch", 2.35f); AiParameterFlt("thickness", 0.46f); AiParameterInt("fibres", 22); AiParameterFlt("fuzz", 1); AiParameterBool("light", true); AiParameterStr("only", ""); AiParameterInt("seed", 4); AiParameterFlt("crown", 0); AiParameterFlt("tall", 0); }
procedural_init { Kids* K = new Kids; *user_ptr = K; Rug r; r.radius = flt(node, "radius"); r.pitch = flt(node, "pitch"); r.thick = flt(node, "thickness"); r.fibres = num(node, "fibres"); r.fuzz = flt(node, "fuzz"); r.light = AiNodeGetBool(node, AtString("light")); r.seed = num(node, "seed"); r.crown = flt(node, "crown"); r.tall = flt(node, "tall"); Strands W, L, H; r.build(W, L, H); const int w = only(node, "wool", "light"); if (w != 2) { add_strands(*K, node, "wool", W, "thick"); add_strands(*K, node, "hairs", H, "ribbon"); } if (w != 1) add_strands(*K, node, "light", L, "thick"); return 1; }
KIDS_METHODS
}

node_loader {
    static const struct { const char* name; const AtNodeMethods* m; int type, out; } T[] = {{"h5_part", part_node::PartMtd, AI_NODE_SHAPE_PROCEDURAL, AI_TYPE_NONE}, {"h5_suit", suit_node::SuitMtd, AI_NODE_SHAPE_PROCEDURAL, AI_TYPE_NONE}, {"h5_many", many_node::ManyMtd, AI_NODE_SHAPE_PROCEDURAL, AI_TYPE_NONE}, {"h5_wool", wool_node::WoolMtd, AI_NODE_SHAPE_PROCEDURAL, AI_TYPE_NONE}, {"h5_iris", iris_node::IrisMtd, AI_NODE_SHAPE_PROCEDURAL, AI_TYPE_NONE}, {"h5_muscle", muscle_node::MuscleMtd, AI_NODE_SHAPE_PROCEDURAL, AI_TYPE_NONE},
        {"h5_dandelion", dandelion_node::DandelionMtd, AI_NODE_SHAPE_PROCEDURAL, AI_TYPE_NONE}, {"h5_rug", rug_node::RugMtd, AI_NODE_SHAPE_PROCEDURAL, AI_TYPE_NONE}};
    if (i >= int(sizeof(T) / sizeof(T[0]))) return false;
    node->methods = T[i].m; node->output_type = T[i].out; node->name = T[i].name; node->node_type = T[i].type; strcpy(node->version, AI_VERSION); return true;
}
