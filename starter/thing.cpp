// thing.cpp -- the smallest useful version of H5's plug-in: one procedural, `thing_part`, that makes a part by name from its distance function.
// Read this first, then plugin/h5.cpp. Units: centimetres, y up, z to the front.
#include <ai.h>
#include <cstring>
#include <string>
#include <vector>
#include "../plugin/mesh.h"
#include "../plugin/sdf.h"
using namespace h5;

// ---- the shapes. A distance function says how far a point is from the surface: under 0 inside, over 0 outside
static float body(V3 p) {      // a pebble with a porthole sunk into its front, and a shut line round its middle
    const float skin = pebble(p, V3(7, 5, 6), 0.5f); float d = skin;
    d = line(d, skin, p.y + 1.6f, 0.03f, 0.10f, 0.04f);
    if (p.z > 0) d = round_sub(d, slab_round(length(p.x, p.y - 0.6f) - 2.4f, 5.0f - p.z, 0.15f), 0.25f);
    return d;
}
static float ring(V3 p) { return torus_z(p - V3(0, 0.6f, 5.15f), 2.2f, 0.24f); }      // its foot is inside the body: parts overlap a little, never just touch

namespace {
struct Kids { std::vector<AtNode*> n; };
template <class T> AtArray* array(const std::vector<T>& v, uint8_t type) { AtArray* a = AiArrayAllocate(uint32_t(v.size()), 1, type); memcpy(AiArrayMap(a), v.data(), v.size() * sizeof(T)); AiArrayUnmap(a); return a; }
void add_mesh(Kids& K, AtNode* proc, const char* what, const Mesh& m) {
    AtNode* c = AiNode(AiNodeGetUniverse(proc), AtString("polymesh"), AtString((std::string(AiNodeGetName(proc)) + "/" + what).c_str()), proc);
    AiNodeSetArray(c, AtString("vlist"), array(m.P, AI_TYPE_VECTOR)); AiNodeSetArray(c, AtString("nlist"), array(m.N, AI_TYPE_VECTOR));
    AiNodeSetArray(c, AtString("vidxs"), array(m.q, AI_TYPE_UINT)); AiNodeSetArray(c, AtString("nidxs"), array(m.q, AI_TYPE_UINT));
    AiNodeSetArray(c, AtString("nsides"), array(std::vector<uint32_t>(m.q.size() / 4, 4), AI_TYPE_UINT)); AiNodeSetBool(c, AtString("smoothing"), true);
    if (AtArray* s = AiNodeGetArray(proc, AtString("shader"))) if (AiArrayGetNumElements(s)) AiNodeSetArray(c, AtString("shader"), AiArrayCopy(s));      // the material bound in USD
    K.n.push_back(c); AiMsgInfo("[thing] %s: %zu quads", what, m.q.size() / 4);
}
}  // namespace

namespace part_node {      // every node gets a namespace of its own: Arnold's macros define the same names each time
AI_PROCEDURAL_NODE_EXPORT_METHODS(PartMtd);
node_parameters { AiMetaDataSetBool(nentry, AtString(), AtString("parallel_init"), true); AiParameterStr("part", ""); AiParameterFlt("cell", 0.05f); }
procedural_init {
    Kids* K = new Kids; *user_ptr = K; const std::string w = AiNodeGetStr(node, AtString("part")).c_str(); const float h = AiNodeGetFlt(node, AtString("cell"));
    if (w == "body") add_mesh(*K, node, "body", mesh(body, V3(-8, -6, -7), V3(8, 6, 7), h, 1.6f));
    else if (w == "ring") add_mesh(*K, node, "ring", mesh(ring, V3(-3, -3, 4), V3(3, 4, 6), h));
    else AiMsgError("[thing] no part is called %s", w.c_str());
    return 1;
}
procedural_cleanup { delete (Kids*)user_ptr; return 1; }
procedural_num_nodes { return int(((Kids*)user_ptr)->n.size()); }
procedural_get_node { return ((Kids*)user_ptr)->n[i]; }
}  // namespace part_node

node_loader {
    if (i > 0) return false;
    node->methods = part_node::PartMtd; node->output_type = AI_TYPE_NONE; node->name = "thing_part"; node->node_type = AI_NODE_SHAPE_PROCEDURAL; strcpy(node->version, AI_VERSION); return true;
}
