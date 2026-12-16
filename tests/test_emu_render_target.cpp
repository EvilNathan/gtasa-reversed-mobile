// Host tests for EmuRenderTarget (reversed, not
// device-verified). Build:
//   g++ -std=c++17 -O2 tests/test_emu_render_target.cpp
//       source/game/Renderer/EmuRenderTarget.cpp
// Stubs for already-reversed externals (RQRenderTarget,
// RenderQueue, emu_glBegin/Vertex/TexCoord) are weak, ahead
// of their out-of-line definitions; unreversed externals
// (emu_CustomShader*, emu_glEnd, ResetBlend, OS_*) get
// strong recording fakes. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs (fake textures use a hand-built
// vtable with Select in slot 6, offset 0x30).

#undef NDEBUG
#include "../source/game/Renderer/EmuRenderTarget.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static int Count(const char* sub) {
    int n = 0;
    for (auto& s : g_log)
        if (s.find(sub) != std::string::npos)
            n++;
    return n;
}
static bool Has(const char* sub) { return Count(sub) > 0; }
static std::string Fmt(const char* f, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, f);
    std::vsnprintf(buf, sizeof(buf), f, ap);
    va_end(ap);
    return buf;
}

// ---- fake textures / targets ------------------------------------
struct FakeTex {
    void** vtbl;
    int id;
};
static void FakeSelect(FakeTex* self, uint32 stage) {
    Log(Fmt("texSelect %d stage %u", self->id, stage));
}
static void* g_fakeVtbl[8] = {nullptr, nullptr, nullptr,
                              nullptr, nullptr, nullptr,
                              (void*)&FakeSelect, nullptr};
struct FakeTarget {
    FakeTex* tex; // targetTexture at +0x00
    int id;
    char pad[0x20];
};
static std::map<void*, int> g_targetIds;
static int g_nextTarget = 1, g_nextTex = 1;
static FakeTarget* NewTarget() {
    FakeTarget* t = new FakeTarget();
    t->tex = new FakeTex{g_fakeVtbl, g_nextTex++};
    t->id = g_nextTarget++;
    g_targetIds[t] = t->id;
    return t;
}
static int IdOf(void* p) {
    if (!p)
        return 0;
    auto it = g_targetIds.find(p);
    return it == g_targetIds.end() ? -1 : it->second;
}

// ---- globals ------------------------------------------------------
bool RQCaps[16] asm("RQCaps");
uint32 curEmulatorStateFlags asm("curEmulatorStateFlags");
bool emu_InternalBlendEnabled asm("emu_InternalBlendEnabled");
const char* contrastVShader asm("contrastVShader") = "vContrast";
const char* contrastPShader asm("contrastPShader") = "pContrast";
const char* gradingPShader asm("gradingPShader") = "pGrading";
const char* blurPShader asm("blurPShader") = "pBlur";
const char* shadowResolvePShader asm("shadowResolvePShader") =
    "pShadow";
extern float contrastMult[4];
extern float contrastAdd[4];
// Reversed storage: weak, ahead of the out-of-line definition.
__attribute__((weak)) RenderQueue* renderQueue;
__attribute__((weak)) RQTexture* g_selected[4]
    asm("_ZN9RQTexture8selectedE");

// ---- weak stubs: reversed externals -------------------------------
__attribute__((weak)) void* StubCreate(uint32, uint32, int32,
                                       int32)
    asm("_ZN14RQRenderTarget6CreateEjj17RQTargetColorType"
        "17RQTargetDepthType");
void* StubCreate(uint32 w, uint32 h, int32 color, int32 depth) {
    FakeTarget* t = NewTarget();
    Log(Fmt("create %u %u color %d depth %d -> %d", w, h, color,
            depth, t->id));
    return t;
}
__attribute__((weak)) void* StubCreateShared(uint32, uint32,
                                             int32, void*)
    asm("_ZN14RQRenderTarget6CreateEjj17RQTargetColorTypePS_");
void* StubCreateShared(uint32 w, uint32 h, int32 color,
                       void* shared) {
    FakeTarget* t = NewTarget();
    Log(Fmt("createShared %u %u color %d shared %d -> %d", w, h,
            color, IdOf(shared), t->id));
    return t;
}
__attribute__((weak)) void StubSelect(void*, bool)
    asm("_ZN14RQRenderTarget6SelectEPS_b");
void StubSelect(void* t, bool force) {
    Log(Fmt("select %d force %d", IdOf(t), (int)force));
}
__attribute__((weak)) void StubClear(uint32, float*, float,
                                     int32)
    asm("_ZN14RQRenderTarget5ClearEjPffi");
void StubClear(uint32 flags, float* c, float depth,
               int32 stencil) {
    Log(Fmt("clear %u %.2f %.2f %.2f %.2f depth %.2f stencil %d",
            flags, c[0], c[1], c[2], c[3], depth, stencil));
}
__attribute__((weak)) void StubDelete(void*)
    asm("_ZN14RQRenderTarget6DeleteEPS_");
void StubDelete(void* t) { Log(Fmt("delete %d", IdOf(t))); }
__attribute__((weak)) void StubViewport(int32, int32, uint32,
                                        uint32)
    asm("_ZN14RQRenderTarget8ViewportEiijj");
void StubViewport(int32 x, int32 y, uint32 w, uint32 h) {
    Log(Fmt("viewport %d %d %u %u", x, y, w, h));
}
static int g_process, g_flush;
__attribute__((weak)) bool StubProcess(void*)
    asm("_ZN11RenderQueue7ProcessEv");
bool StubProcess(void*) {
    g_process++;
    return true;
}
__attribute__((weak)) void StubFlush(void*)
    asm("_ZN11RenderQueue5FlushEv");
void StubFlush(void*) { g_flush++; }
__attribute__((weak)) void StubBegin(uint32)
    asm("_Z11emu_glBeginj");
void StubBegin(uint32 mode) { Log(Fmt("begin %u", mode)); }
__attribute__((weak)) void StubVertex(float, float, float)
    asm("_Z14emu_glVertex3ffff");
void StubVertex(float x, float y, float z) {
    Log(Fmt("vertex %.2f %.2f %.2f", x, y, z));
}
__attribute__((weak)) void StubTexCoord(float, float)
    asm("_Z16emu_glTexCoord2fff");
void StubTexCoord(float u, float v) {
    Log(Fmt("texcoord %.2f %.2f", u, v));
}

// ---- strong fakes: unreversed externals ---------------------------
static int g_nextShader = 1;
void* StubShaderCreate(const char*, const char*)
    asm("_Z22emu_CustomShaderCreatePKcS0_");
void* StubShaderCreate(const char* pixel, const char* vertex) {
    int id = g_nextShader++;
    Log(Fmt("shaderCreate %s %s -> %d", pixel, vertex, id));
    return (void*)(uintptr_t)(0x1000 + id);
}
void StubShaderDelete(void*) asm("_Z22emu_CustomShaderDeletePv");
void StubShaderDelete(void* s) {
    Log(Fmt("shaderDelete %d",
            (int)(uintptr_t)s - 0x1000));
}
void StubShaderSet(void*) asm("_Z19emu_CustomShaderSetPv");
void StubShaderSet(void* s) {
    Log(Fmt("shaderSet %d", s ? (int)(uintptr_t)s - 0x1000 : 0));
}
void StubShaderUniform(void*, uint32, int32, float*)
    asm("_Z23emu_CustomShaderUniformPvjiPf");
void StubShaderUniform(void* s, uint32 id, int32 n, float* v) {
    Log(Fmt("uniform shader %d id %u n %d %.2f %.2f %.2f %.2f",
            (int)(uintptr_t)s - 0x1000, id, n, v[0], v[1],
            n > 2 ? v[2] : 0.0f, n > 3 ? v[3] : 0.0f));
}
void StubEnd() asm("_Z9emu_glEndv");
void StubEnd() { Log("end"); }
void StubResetBlend() asm("_Z10ResetBlendv");
void StubResetBlend() { Log("resetBlend"); }
static int g_mutexObtain, g_mutexRelease;
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }
static uint32 g_screenW = 1600, g_screenH = 1200;
uint32 StubScreenW() asm("_Z17OS_ScreenGetWidthv");
uint32 StubScreenW() { return g_screenW; }
uint32 StubScreenH() asm("_Z18OS_ScreenGetHeightv");
uint32 StubScreenH() { return g_screenH; }

// ---- fake render queue ---------------------------------------------
alignas(16) static char g_queue[0x430];
alignas(16) static char g_queueData[0x1000];
static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_queueData, 0, sizeof(g_queueData));
    renderQueue = reinterpret_cast<RenderQueue*>(g_queue);
    renderQueue->queueEnd = g_queueData + sizeof(g_queueData);
    renderQueue->mainPointer = g_queueData;
    renderQueue->mainWorkPointer = g_queueData;
    g_process = g_flush = g_mutexObtain = g_mutexRelease = 0;
}
static int32 QueueWord(int i) {
    int32 v;
    std::memcpy(&v, g_queueData + i * 4, 4);
    return v;
}
static int QueueWords() {
    return (int)(renderQueue->mainWorkPointer - g_queueData) / 4;
}
static void ResetState() {
    g_log.clear();
    ResetQueue();
    NoRenderTarget = false;
    flushedSinceSwap = false;
    usingGrading = false;
    gradeBlur = 0.0f;
    curEmulatorStateFlags = 0;
    emu_InternalBlendEnabled = false;
    RQCaps[12] = false;
    g_selected[0] = nullptr;
}

int main() {
    // Initial state / passthrough viewport / clear mapping.
    ResetState();
    CHECK(!emu_IsAltRenderTarget());
    CHECK(!emu_IsAltDrawing());
    emu_glViewport(1, 2, 3, 4);
    CHECK(Has("viewport 1 2 3 4"));
    emu_glClearColor(0.1f, 0.2f, 0.3f, 0.4f);
    emu_glClearDepth(0.5);
    emu_glClearStencil(7);
    emu_glClear(0x4000 | 0x100 | 0x400);
    CHECK(Has("clear 7 0.10 0.20 0.30 0.40 depth 0.50 "
              "stencil 7"));
    g_log.clear();
    emu_glClear(0x1); // unmapped bit: no call
    emu_glScissor(0, 0, 10, 10);
    CHECK(g_log.empty());
    CHECK(contrastMult[0] == 1.0f && contrastAdd[0] == 0.0f);

    // Quad: vertex before texcoord, z = gradeBlur, bool unused.
    emu_SetAltBlurAmt(0.25f);
    SetTargetCoords(true);
    CHECK(g_log.size() == 8);
    CHECK(g_log[0] == "vertex -1.00 1.00 0.25");
    CHECK(g_log[1] == "texcoord 0.00 1.00");
    CHECK(g_log[6] == "vertex 1.00 -1.00 0.25");
    CHECK(g_log[7] == "texcoord 1.00 0.00");
    emu_SetAltBlurAmt(0.0f);

    // First SetAlt: shaders + hack + back target.
    ResetState();
    RQCaps[12] = true;
    emu_SetAltRenderTarget(800, 600);
    CHECK(Count("shaderCreate") == 4);
    CHECK(Has("shaderCreate pContrast vContrast"));
    CHECK(Has("shaderCreate pShadow vContrast"));
    CHECK(Has("create 32 32 color 1 depth 0"));
    CHECK(Has("create 800 600 color 0 depth 2"));
    CHECK(Has("clear 1 0.00 0.00 0.00 0.00 depth 0.00"));
    CHECK(renderWidth == 800 && renderHeight == 600);
    CHECK(emu_IsAltRenderTarget() && emu_IsAltDrawing());
    int backId = IdOf(backTarget), hackId = IdOf(hackTarget);
    g_log.clear();
    emu_SetAltRenderTarget(800, 600); // same size: no-op
    CHECK(g_log.empty());

    // Scaled viewport; flushed suppresses it entirely.
    emu_glViewport(100, 50, 200, 100);
    CHECK(Has("viewport 50 25 100 50"));
    flushedSinceSwap = true;
    CHECK(!emu_IsAltDrawing());
    g_log.clear();
    emu_glViewport(100, 50, 200, 100);
    CHECK(g_log.empty());
    flushedSinceSwap = false;

    // Flush (contrast path), blend was on, depth-read flag set.
    ResetQueue();
    g_log.clear();
    emu_InternalBlendEnabled = true;
    curEmulatorStateFlags = 0x1000000;
    FakeTex prev{g_fakeVtbl, 99};
    g_selected[0] = reinterpret_cast<RQTexture*>(&prev);
    emu_FlushAltRenderTarget();
    CHECK(Has("select 0 force 1"));
    CHECK(Has("uniform shader 1 id 15 n 3 1.00 1.00 1.00"));
    CHECK(Has("uniform shader 1 id 16 n 3 0.00 0.00 0.00"));
    CHECK(Has("begin 5") && Has("end"));
    CHECK(Has("shaderSet 0"));
    CHECK(Has("texSelect 99 stage 0"));
    CHECK(flushedSinceSwap && emu_InternalBlendEnabled);
    // Queue: [32,0] [34,0] [37,0] [32,1] [34,1]
    CHECK(QueueWords() == 10);
    CHECK(QueueWord(0) == 32 && QueueWord(1) == 0);
    CHECK(QueueWord(2) == 34 && QueueWord(3) == 0);
    CHECK(QueueWord(4) == 37 && QueueWord(5) == 0);
    CHECK(QueueWord(6) == 32 && QueueWord(7) == 1);
    CHECK(QueueWord(8) == 34 && QueueWord(9) == 1);
    CHECK(g_process == 5 && g_flush == 0);
    g_log.clear();
    emu_FlushAltRenderTarget(); // already flushed: no-op
    CHECK(g_log.empty());

    // Swap: flushed -> just clears flag; again -> flushes.
    emu_SwapAltRenderTarget();
    CHECK(!flushedSinceSwap && g_log.empty());
    emu_SwapAltRenderTarget();
    CHECK(!flushedSinceSwap && Count("begin") == 1);

    // Grading flush, then blur shader when gradeBlur != 0.
    float red[4] = {1, 2, 3, 4}, green[4] = {5, 6, 7, 8},
          blue[4] = {9, 10, 11, 12};
    emu_SetAltRTGrading(
        reinterpret_cast<const RQVector&>(red),
        reinterpret_cast<const RQVector&>(green),
        reinterpret_cast<const RQVector&>(blue));
    CHECK(usingGrading);
    g_log.clear();
    emu_FlushAltRenderTarget();
    CHECK(Has("shaderSet 2")); // gradingShader
    CHECK(Has("uniform shader 2 id 20 n 4 1.00 2.00 3.00 4.00"));
    CHECK(Has("uniform shader 2 id 22 n 4 9.00 10.00 11.00 "
              "12.00"));
    flushedSinceSwap = false;
    emu_SetAltBlurAmt(0.5f);
    g_log.clear();
    emu_FlushAltRenderTarget();
    CHECK(Has("shaderSet 3")); // blurShader
    CHECK(Has("vertex -1.00 1.00 0.50"));
    emu_SetAltBlurAmt(0.0f);
    usingGrading = false;
    flushedSinceSwap = false;

    // ClearAlt / BindAlt / texture selects.
    g_log.clear();
    emu_ClearAltRenderTarget(0.2f, 0.4f, 0.6f);
    CHECK(Has(Fmt("select %d force 1", backId).c_str()));
    CHECK(Has("clear 1 0.20 0.40 0.60 1.00 depth 0.00"));
    g_log.clear();
    emu_BindAltRenderTarget(); // caps on: hack clear first
    CHECK(Has(Fmt("select %d force 0", hackId).c_str()));
    CHECK(Has("clear 1 0.00 0.00 0.00 1.00 depth 1.00"));
    RQCaps[12] = false;
    g_log.clear();
    emu_BindAltRenderTarget();
    CHECK(Count("select") == 1 && Count("clear") == 0);
    g_log.clear();
    emu_SetAltTargetTexture();
    CHECK(Count("texSelect") == 1);

    // BindShadow (shared depth) + Resolve.
    ResetQueue();
    g_log.clear();
    emu_BindShadowRenderTarget();
    CHECK(Has(Fmt("createShared 800 600 color 0 shared %d",
                  backId)
                  .c_str()));
    CHECK(Has("clear 1 1.00 1.00 1.00 1.00 depth 0.00"));
    int shadowId = IdOf(shadowTarget);
    g_log.clear();
    emu_SetShadowTargetTexture();
    CHECK(Count("texSelect") == 1);
    ResetQueue();
    g_log.clear();
    emu_InternalBlendEnabled = false;
    curEmulatorStateFlags = 0;
    g_selected[0] = reinterpret_cast<RQTexture*>(&prev);
    emu_ResolveShadowTarget(0.5f);
    CHECK(Has("shaderSet 4")); // shadowResolveShader
    CHECK(Has("uniform shader 4 id 20 n 4 0.50 0.50 0.50 "
              "0.50"));
    CHECK(Has("resetBlend"));
    CHECK(!emu_InternalBlendEnabled);
    // Queue: [32,0] [34,1] [35,4,5] [37,0] [34,0]
    CHECK(QueueWords() == 11);
    CHECK(QueueWord(4) == 35 && QueueWord(5) == 4 &&
          QueueWord(6) == 5);
    CHECK(QueueWord(9) == 34 && QueueWord(10) == 0);
    // NoRenderTarget: hack clear + back select only.
    NoRenderTarget = true;
    RQCaps[12] = true;
    g_log.clear();
    emu_ResolveShadowTarget(1.0f);
    CHECK(Count("begin") == 0 && Count("clear") == 1);
    NoRenderTarget = false;

    // Resize with back+shadow: both deleted, no shader/hack
    // recreation.
    g_log.clear();
    emu_SetAltRenderTarget(640, 480);
    CHECK(Has(Fmt("delete %d", backId).c_str()));
    CHECK(Has(Fmt("delete %d", shadowId).c_str()));
    CHECK(Count("shaderCreate") == 0);
    CHECK(Count("create 32 32") == 0);
    CHECK(Has("create 640 480 color 0 depth 2"));
    CHECK(shadowTarget == nullptr);
    backId = IdOf(backTarget);

    // Zero size with back target: teardown, sizes zeroed.
    emu_BindShadowRenderTarget();
    g_log.clear();
    emu_SetAltRenderTarget(0, 480);
    CHECK(backTarget == nullptr && shadowTarget == nullptr);
    CHECK(renderWidth == 0 && renderHeight == 0);
    CHECK(Count("create") == 0);

    // Back again: contrast exists, hack recreated (leak quirk).
    g_log.clear();
    emu_SetAltRenderTarget(640, 480);
    CHECK(Count("shaderCreate") == 0);
    CHECK(Count("create 32 32") == 1);
    CHECK(IdOf(hackTarget) != hackId);
    hackId = IdOf(hackTarget);
    backId = IdOf(backTarget);

    // Mutex + queue-full flush path on first queued command.
    ResetQueue();
    renderQueue->useMutex = true;
    renderQueue->commandMutex = (void*)(uintptr_t)0x1234;
    renderQueue->queueEnd = g_queueData + 0x100;
    g_log.clear();
    emu_FlushAltRenderTarget();
    CHECK(g_mutexObtain > 0 &&
          g_mutexObtain == g_mutexRelease);
    CHECK(g_flush > 0);
    flushedSinceSwap = false;

    // Drop: flushed, default target, depth clear.
    g_log.clear();
    emu_DropAltRenderTarget();
    CHECK(flushedSinceSwap);
    CHECK(Has("select 0 force 1"));
    CHECK(Has("clear 2 0.00 0.00 0.00 0.00 depth 1.00"));
    flushedSinceSwap = false;

    // Shutdown: targets + 3 shaders deleted (blur leaked).
    emu_BindShadowRenderTarget();
    g_log.clear();
    emu_ShutdownAltRenderTarget();
    CHECK(Has("select 0 force 0"));
    CHECK(Count("delete") == 3);
    CHECK(Count("shaderDelete") == 3);
    CHECK(!Has("shaderDelete 3")); // blurShader id 3
    CHECK(backTarget == nullptr && hackTarget == nullptr &&
          shadowTarget == nullptr);

    // Zero size without back target creates a 0-size target;
    // shaders recreated because contrastShader was nulled.
    g_log.clear();
    emu_SetAltRenderTarget(0, 0);
    CHECK(Count("shaderCreate") == 4);
    CHECK(Has("create 0 0 color 0 depth 2"));
    CHECK(backTarget != nullptr);

    // NoRenderTarget SetAlt: shaders/hack only, no back.
    emu_ShutdownAltRenderTarget();
    renderWidth = renderHeight = 0;
    NoRenderTarget = true;
    g_log.clear();
    emu_SetAltRenderTarget(320, 240);
    CHECK(Count("shaderCreate") == 4);
    CHECK(Count("create 32 32") == 1);
    CHECK(Count("create 320 240") == 0);
    CHECK(backTarget == nullptr && renderWidth == 0);
    CHECK(!emu_IsAltRenderTarget());
    // BindShadow under NoRenderTarget: 16x16 dummy, then
    // existing shadow is just re-selected.
    g_log.clear();
    emu_BindShadowRenderTarget();
    CHECK(Has("create 16 16 color 0 depth 0"));
    g_log.clear();
    emu_BindShadowRenderTarget();
    CHECK(Count("create") == 0 && Count("select") == 1);
    NoRenderTarget = false;
    emu_ShutdownAltRenderTarget();

    std::printf(failures ? "%d FAILURES\n" : "ALL PASS\n",
                failures);
    return failures ? 1 : 0;
}
