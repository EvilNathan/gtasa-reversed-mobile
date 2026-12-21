// Host tests for MiscEmuFree (reversed, not
// device-verified). Already-reversed externals are stubbed
// weak up front so the real out-of-line definitions win
// when linked; base globals and the unreversed OS mutex
// are strong here. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/MiscEmuFree.h"

#include "../source/game/Renderer/EmuRenderTarget.h"
#include "../source/game/Renderer/RenderQueue.h"
#include "../source/game/Renderer/RpSkin.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- event log (call order) ---------------------------------------
static char g_events[256];
static void Event(const char* name) {
    std::strcat(g_events, name);
    std::strcat(g_events, ";");
}

// ---- reversed externals (weak recording stubs) --------------------
static int g_process, g_flush, g_flushAlt, g_endInternal;
static int g_assignShader;
static bool g_assignArg, g_altDrawing;
__attribute__((weak)) bool RenderQueue::Process() {
    g_process++;
    Event("process");
    return true;
}
__attribute__((weak)) void RenderQueue::Flush() {
    g_flush++;
    Event("flush");
}
__attribute__((weak)) bool emu_IsAltDrawing() {
    return g_altDrawing;
}
__attribute__((weak)) void emu_FlushAltRenderTarget() {
    g_flushAlt++;
    Event("flushAlt");
}
__attribute__((weak)) void emu_ShutdownAltRenderTarget() {
    Event("shutdownAlt");
}
__attribute__((weak)) void StubEndInternal()
    asm("_Z17emu_glEndInternalv");
__attribute__((weak)) void StubEndInternal() {
    g_endInternal++;
    Event("endInternal");
}
__attribute__((weak)) void StubAssignShader(bool)
    asm("_ZN9EmuShader12AssignShaderEb");
__attribute__((weak)) void StubAssignShader(bool force) {
    g_assignShader++;
    g_assignArg = force;
    Event("assign");
}
__attribute__((weak)) void StubShutdownShaders()
    asm("_Z19emu_ShutdownShadersv");
__attribute__((weak)) void StubShutdownShaders() {
    Event("shutdownShaders");
}
__attribute__((weak)) void StubShutdownImm()
    asm("_Z15emu_ShutdownImmv");
__attribute__((weak)) void StubShutdownImm() {
    Event("shutdownImm");
}

// ---- unreversed externals (strong) ---------------------------------
static int g_mutexObtain, g_mutexRelease;
static void* g_mutexArg;
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void* m) {
    g_mutexObtain++;
    g_mutexArg = m;
}
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }

// ---- base globals (strong) -----------------------------------------
RenderQueue* renderQueue;
uint32 g_curShaderStateFlags asm("curShaderStateFlags");
uint32 g_curEmulatorStateFlags asm("curEmulatorStateFlags");
EmuLight* g_assignedLights[3][8] asm("AssignedLights");
alignas(16) char g_imm[0x80] asm("Imm");
SkinGlobals _rpSkinGlobals asm("_rpSkinGlobals");

// ---- fake RenderQueue ----------------------------------------------
alignas(16) static char g_queue[sizeof(RenderQueue)];
alignas(16) static char g_queueData[0x1000];

static RenderQueue* Queue() {
    return reinterpret_cast<RenderQueue*>(g_queue);
}
static void ResetQueue(bool multiThread, bool useMutex) {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_queueData, 0xA5, sizeof(g_queueData));
    RenderQueue* q = Queue();
    q->multiThread = multiThread;
    q->useMutex = useMutex;
    q->commandMutex = reinterpret_cast<void*>(0x1234);
    q->queueStart = g_queueData;
    q->queueEnd = g_queueData + sizeof(g_queueData);
    q->mainPointer = g_queueData;
    q->mainWorkPointer = g_queueData;
    renderQueue = q;
    g_process = g_flush = g_flushAlt = 0;
    g_mutexObtain = g_mutexRelease = 0;
    g_events[0] = '\0';
}

// Imm array field pokes: base 0x00 vertex, 0x20 texCoord,
// 0x40 normal, 0x60 color; used +0x0C, count +0x10,
// stride +0x14, format +0x18.
static void SetArray(int base, int32 used, uint32 count,
                     int32 stride, int32 format) {
    std::memcpy(g_imm + base + 0x0C, &used, 4);
    std::memcpy(g_imm + base + 0x10, &count, 4);
    std::memcpy(g_imm + base + 0x14, &stride, 4);
    std::memcpy(g_imm + base + 0x18, &format, 4);
}
static void ResetImm() {
    std::memset(g_imm, 0, sizeof(g_imm));
    g_curShaderStateFlags = 0xFFFFFFFFu;
    g_curEmulatorStateFlags = 0xFFFFFFFFu;
    g_assignShader = g_endInternal = 0;
    g_events[0] = '\0';
}

int main() {
    // ---- emu_glGetError: always 0 ----
    CHECK(emu_glGetError() == 0);
    CHECK(emu_glGetError() == 0);

    // ---- emu_Shutdown: order Shaders, Alt, Imm ----
    g_events[0] = '\0';
    emu_Shutdown();
    CHECK(std::strcmp(g_events,
                      "shutdownShaders;shutdownAlt;"
                      "shutdownImm;") == 0);

    // ---- SetLightToTypeIndex ----
    {
        alignas(16) static char light[0x6C];
        EmuLight* lp = reinterpret_cast<EmuLight*>(light);
        auto setFields = [&](float w, float cutoff) {
            std::memset(light, 0, sizeof(light));
            std::memcpy(light + 0x40, &w, 4);
            std::memcpy(light + 0x58, &cutoff, 4);
            std::memset(g_assignedLights, 0,
                        sizeof(g_assignedLights));
        };
        setFields(0.0f, 10.0f); // directional despite cutoff
        SetLightToTypeIndex(lp, 3);
        CHECK(g_assignedLights[0][3] == lp);
        CHECK(g_assignedLights[1][3] == nullptr);
        CHECK(g_assignedLights[2][3] == nullptr);
        setFields(1.0f, 179.9f); // spot
        SetLightToTypeIndex(lp, 0);
        CHECK(g_assignedLights[2][0] == lp);
        setFields(1.0f, 180.0f); // point at exactly 180
        SetLightToTypeIndex(lp, 7);
        CHECK(g_assignedLights[1][7] == lp);
        setFields(1.0f, NAN); // NaN cutoff -> spot
        // (cutoff >= 180 is false for NaN; device A/B
        // gl2_light_getters 2026-12-21, MiscEmuFree.cpp)
        SetLightToTypeIndex(lp, 1);
        CHECK(g_assignedLights[2][1] == lp);
        CHECK(g_assignedLights[1][1] == nullptr);
        setFields(NAN, 10.0f); // NaN w -> not directional
        SetLightToTypeIndex(lp, 2);
        CHECK(g_assignedLights[2][2] == lp);
        CHECK(g_assignedLights[0][2] == nullptr);
    }

    // ---- RpSkinGetOpenGLPipeline: pipelines[type - 1] ----
    {
        std::memset(&_rpSkinGlobals, 0, sizeof(_rpSkinGlobals));
        RxPipeline* p[4] = {
            reinterpret_cast<RxPipeline*>(0x1000),
            reinterpret_cast<RxPipeline*>(0x2000),
            reinterpret_cast<RxPipeline*>(0x3000),
            reinterpret_cast<RxPipeline*>(0x4000)};
        for (int i = 0; i < 4; i++)
            _rpSkinGlobals.platform.pipelines[i] = p[i];
        CHECK(RpSkinGetOpenGLPipeline(rpSKINTYPEGENERIC) ==
              p[0]);
        CHECK(RpSkinGetOpenGLPipeline(rpSKINTYPEMATFX) == p[1]);
        CHECK(RpSkinGetOpenGLPipeline(rpSKINTYPETOON) == p[2]);
        CHECK(RpSkinGetOpenGLPipeline((RpSkinType)4) == p[3]);
        // type 0 reads the module fields at +0x30 (quirk).
        _rpSkinGlobals.module.globalsOffset = 0x11223344;
        _rpSkinGlobals.module.numInstances = 0x55667788;
        uintptr_t expect = (uintptr_t)0x55667788u << 32 |
                           0x11223344u;
        CHECK((uintptr_t)RpSkinGetOpenGLPipeline(
                  rpNASKINTYPE) == expect);
    }

    // ---- emu_glEnd: all arrays present ----
    ResetImm();
    SetArray(0x20, 16, 4, 16, 3); // texCoord num 1 count4 fmt3
    SetArray(0x60, 4, 4, 4, 2);   // color num 1
    SetArray(0x40, 3, 3, 3, 2);   // normal num 1 fmt UByte
    emu_glEnd();
    // 0x40000|0x20000 set, 0x200000 cleared, 0x400000 set,
    // 0x180 cleared, rest preserved.
    CHECK(g_curShaderStateFlags ==
          (0xFFFFFFFFu & ~0x200180u));
    CHECK(g_curEmulatorStateFlags == 0xFFFFFFFFu);
    CHECK(g_assignShader == 1 && g_assignArg);
    CHECK(g_endInternal == 1);
    CHECK(std::strcmp(g_events, "assign;endInternal;") == 0);

    // texCoord count != 4, format 0; no color; normal
    // format != 2 but present.
    ResetImm();
    g_curShaderStateFlags = 0;
    g_curEmulatorStateFlags = 0x800000;
    SetArray(0x20, 8, 2, 8, 0);
    SetArray(0x40, 12, 3, 12, 0);
    emu_glEnd();
    CHECK(g_curShaderStateFlags == 0x200000u);
    CHECK(g_curEmulatorStateFlags == 0);
    CHECK(g_assignArg); // normal present, format ignored

    // No texCoord: 0x40000 cleared, 0x20000 survives
    // (quirk). No normal (stride 0): AssignShader(false),
    // 0x400180 cleared.
    ResetImm();
    g_curShaderStateFlags = 0xFFFFFFFFu;
    emu_glEnd();
    CHECK(g_curShaderStateFlags ==
          ((0xFFFFFFFFu & ~0x440180u) | 0x200000u));
    CHECK((g_curShaderStateFlags & 0x20000u) != 0);
    CHECK(!g_assignArg);
    CHECK(g_curEmulatorStateFlags ==
          (0xFFFFFFFFu & ~0x800000u));

    // GetNum edges: used < stride, negative used, and
    // used/stride truncating to >= 1.
    ResetImm();
    g_curShaderStateFlags = 0;
    SetArray(0x20, 15, 4, 16, 3); // num 0
    SetArray(0x60, -4, 4, 4, 2);  // num -1
    SetArray(0x40, 5, 3, 3, 2);   // num 1
    emu_glEnd();
    CHECK((g_curShaderStateFlags & 0x60000u) == 0);
    CHECK((g_curShaderStateFlags & 0x200000u) != 0);
    CHECK((g_curShaderStateFlags & 0x400000u) != 0);
    CHECK(g_assignArg);

    // ---- emu_glReadPixels ----
    {
        static char pixels[64];
        ResetQueue(false, false);
        g_altDrawing = false;
        emu_glReadPixels(1, 2, 3, 4, 0x1908, 0x1401, pixels);
        RenderQueue* q = Queue();
        CHECK(g_flushAlt == 0);
        CHECK(g_flush == 2); // initial + final
        CHECK(g_process == 1);
        CHECK(std::strcmp(g_events,
                          "flush;process;flush;") == 0);
        CHECK(q->curQueueingCommand == rqReadPixels);
        CHECK(q->mainPointer == g_queueData + 28);
        CHECK(q->mainWorkPointer == g_queueData + 28);
        uint32 opcode;
        int32 vals[4];
        void* ptr;
        std::memcpy(&opcode, g_queueData, 4);
        std::memcpy(vals, g_queueData + 4, 16);
        std::memcpy(&ptr, g_queueData + 20, 8);
        CHECK(opcode == 45);
        CHECK(vals[0] == 1 && vals[1] == 2 && vals[2] == 3 &&
              vals[3] == 4);
        CHECK(ptr == pixels);
        // format/type dropped: other values, same bytes.
        ResetQueue(false, false);
        emu_glReadPixels(1, 2, 3, 4, 0, 0xFFFFFFFFu, pixels);
        std::memcpy(&opcode, g_queueData, 4);
        std::memcpy(vals, g_queueData + 4, 16);
        CHECK(opcode == 45 && vals[0] == 1 && vals[3] == 4);
        CHECK(Queue()->mainPointer == g_queueData + 28);
    }
    // Alt drawing: flushAlt first. MultiThread: no Process.
    // useMutex: obtain/release around the commit.
    {
        ResetQueue(true, true);
        g_altDrawing = true;
        emu_glReadPixels(-1, -2, 0, 0, 0, 0, nullptr);
        CHECK(g_flushAlt == 1);
        CHECK(g_process == 0);
        CHECK(g_flush == 2);
        CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
        CHECK(g_mutexArg == reinterpret_cast<void*>(0x1234));
        CHECK(std::strcmp(g_events,
                          "flushAlt;flush;flush;") == 0);
        int32 vals[4];
        std::memcpy(vals, g_queueData + 4, 16);
        CHECK(vals[0] == -1 && vals[1] == -2);
    }
    // Near queueEnd: ApplyQueued flushes too (3 total).
    {
        ResetQueue(false, false);
        g_altDrawing = false;
        RenderQueue* q = Queue();
        q->mainPointer = q->queueEnd - 0x100;
        q->mainWorkPointer = q->mainPointer;
        emu_glReadPixels(0, 0, 1, 1, 0, 0, nullptr);
        CHECK(g_flush == 3);
        CHECK(g_process == 1);
    }

    if (failures == 0)
        std::printf("test_misc_emu_free: all pass\n");
    return failures != 0;
}
