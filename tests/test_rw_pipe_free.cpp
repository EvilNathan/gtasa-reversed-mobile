// Host tests for RwPipeFree (bapipe.cpp). No device, no game
// process. _rxPipelineOpen/_rxPipelineClose and
// _rxPipelineGlobalsOffset are reversed/defined in P2Core.cpp
// in the full build, so this standalone test provides them
// weak (standard stub) with controllable results and call
// counters; nothing else is stubbed.
#undef NDEBUG
#include "../source/game/Renderer/RwPipeFree.h"

#include <cstdio>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere (P2Core.cpp) -------
__attribute__((weak)) int32 _rxPipelineGlobalsOffset = -777;
static RwBool g_openResult = 1;
static RwBool g_closeResult = 1;
static int g_openCalls = 0;
static int g_closeCalls = 0;
static int32 g_offsetAtOpenCall = 0;

__attribute__((weak)) RwBool _rxPipelineOpen() {
    ++g_openCalls;
    g_offsetAtOpenCall = _rxPipelineGlobalsOffset;
    return g_openResult;
}
__attribute__((weak)) RwBool _rxPipelineClose() {
    ++g_closeCalls;
    return g_closeResult;
}

int main() {
    int dummy = 0;

    // ---- Open success: stores offset first, returns object -----
    g_openResult = 1;
    CHECK(_rwRenderPipelineOpen(&dummy, 0x180, 0x98) == &dummy);
    CHECK(_rxPipelineGlobalsOffset == 0x180);
    CHECK(g_openCalls == 1);
    // Offset was already stored when _rxPipelineOpen ran.
    CHECK(g_offsetAtOpenCall == 0x180);

    // ---- Open failure: nullptr, offset still written (quirk) ---
    g_openResult = 0;
    CHECK(_rwRenderPipelineOpen(&dummy, 0x240, 0x98) == nullptr);
    CHECK(_rxPipelineGlobalsOffset == 0x240);
    CHECK(g_offsetAtOpenCall == 0x240);
    CHECK(g_openCalls == 2);

    // ---- Any nonzero open result is success, negative too ------
    g_openResult = -1;
    CHECK(_rwRenderPipelineOpen(&dummy, -16, -12345) == &dummy);
    CHECK(_rxPipelineGlobalsOffset == -16);

    // ---- Null object returned verbatim on success; size ignored -
    g_openResult = 1;
    CHECK(_rwRenderPipelineOpen(nullptr, 0x40, 0) == nullptr);
    CHECK(_rxPipelineGlobalsOffset == 0x40);
    // ... and failure is still nullptr (indistinguishable).
    g_openResult = 0;
    CHECK(_rwRenderPipelineOpen(nullptr, 0x48, 999) == nullptr);
    CHECK(_rxPipelineGlobalsOffset == 0x48);

    // ---- Close: always object, result/offset/size ignored ------
    g_closeResult = 1;
    CHECK(_rwRenderPipelineClose(&dummy, 0x48, 0x98) == &dummy);
    CHECK(g_closeCalls == 1);
    // _rxPipelineGlobalsOffset is NOT cleared (quirk).
    CHECK(_rxPipelineGlobalsOffset == 0x48);
    g_closeResult = 0;
    CHECK(_rwRenderPipelineClose(&dummy, -1, -1) == &dummy);
    CHECK(g_closeCalls == 2);
    CHECK(_rxPipelineGlobalsOffset == 0x48);
    CHECK(_rwRenderPipelineClose(nullptr, 0, 0) == nullptr);
    CHECK(g_closeCalls == 3);

    // ---- Attach: constant TRUE, no pipeline calls --------------
    const int openBefore = g_openCalls;
    const int closeBefore = g_closeCalls;
    CHECK(_rwPipeAttach() == 1);
    CHECK(_rwPipeAttach() == 1);
    CHECK(g_openCalls == openBefore && g_closeCalls == closeBefore);
    CHECK(_rxPipelineGlobalsOffset == 0x48);

    // ---- InitForCamera: empty stub, null and non-null ----------
    _rwPipeInitForCamera(nullptr);
    _rwPipeInitForCamera(
        reinterpret_cast<const RwCamera*>(&dummy));
    CHECK(dummy == 0);
    CHECK(g_openCalls == openBefore && g_closeCalls == closeBefore);
    CHECK(_rxPipelineGlobalsOffset == 0x48);

    if (failures == 0)
        std::printf("test_rw_pipe_free: all checks passed\n");
    return failures ? 1 : 0;
}
