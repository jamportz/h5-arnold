// views.cpp -- many pictures from one load of a scene. A shot written with usdkit's also() has more render products, product_1, product_2 ..., each with a camera
// named to match; this gives each its camera and renders them all in one go, so that geometry which takes minutes to make is made once.
// views SCENE.usda LOG [name.parameter=value ...]
#include <ai.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
int main(int argc, char** argv) {
    AiBegin(AI_SESSION_BATCH); AiMsgSetLogFileName(argv[2]); AiLoadPlugins((std::string(getenv("ARNOLD_ROOT")) + "/plugins").c_str()); AiLoadPlugins(getenv("H5_PLUGIN")); AtUniverse* U = AiUniverse(); AiMsgSetLogFileFlags(U, AI_LOG_ALL); AiMsgSetConsoleFlags(U, AI_LOG_WARNINGS | AI_LOG_ERRORS);
    if (!AiSceneLoad(U, argv[1], nullptr)) { fprintf(stderr, "could not load %s\n", argv[1]); return 2; } AtNode* O = AiUniverseGetOptions(U); AtArray* a = AiNodeGetArray(O, AtString("outputs")); const uint32_t n = AiArrayGetNumElements(a); AtArray* b = AiArrayAllocate(n, 1, AI_TYPE_STRING); int cameras = 0;
    for (uint32_t i = 0; i < n; i++) { std::string s = AiArrayGetStr(a, i).c_str(), cam = "/camera"; const size_t at = s.find("/Render/product_"); if (at != std::string::npos) { size_t e = s.find_first_of(" /", at + 16); cam += "_" + s.substr(at + 16, e == std::string::npos ? e : e - at - 16); } if (!AiNodeLookUpByName(U, AtString(cam.c_str()))) { fprintf(stderr, "no camera %s for: %s\n", cam.c_str(), s.c_str()); return 3; } s = cam + " " + s; printf("%s\n", s.c_str()); AiArraySetStr(b, i, AtString(s.c_str())); cameras++; } AiNodeSetArray(O, AtString("outputs"), b);
    for (int i = 3; i < argc; i++) { std::string s = argv[i]; const size_t d = s.find('.'), e = s.find('='); AtNode* k = s.substr(0, d) == "options" ? O : AiNodeLookUpByName(U, AtString(s.substr(0, d).c_str())); if (!k) continue; const AtString w(s.substr(d + 1, e - d - 1).c_str()); const AtParamEntry* q = AiNodeEntryLookUpParameter(AiNodeGetNodeEntry(k), w); if (q && AiParamGetType(q) == AI_TYPE_STRING) AiNodeSetStr(k, w, AtString(s.c_str() + e + 1)); else AiNodeSetInt(k, w, atoi(s.c_str() + e + 1)); }
    fflush(stdout); AtRenderSession* R = AiRenderSession(U, AI_SESSION_BATCH); const AtRenderErrorCode e = AiRender(R); printf("ended with %d\n", int(e)); AiRenderSessionDestroy(R); AiUniverseDestroy(U); AiEnd(); return e == AI_SUCCESS ? 0 : 1;
}
