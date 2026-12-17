// Host tests for EmuRenderState (reversed, not
// device-verified). Build: g++ -std=c++17 -O2
//   tests/test_emu_render_state.cpp
//   source/game/Renderer/EmuRenderState.cpp
// Unreversed externals are stubbed strong here (several
// also have weak inert stubs in collision_stubs.cpp).
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/EmuRenderState.h"
#include "../source/game/Renderer/RenderQueue.h"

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

// ---- globals (strong) ---------------------------------------------
uint32 curShaderStateFlags asm("curShaderStateFlags");
uint32 curEmulatorStateFlags asm("curEmulatorStateFlags");
uint8 emu_InternalBlendEnabled asm("emu_InternalBlendEnabled");
RenderQueue* renderQueue asm("renderQueue");

// ---- fake queue -----------------------------------------------------
alignas(8) static char g_queueStorage[sizeof(RenderQueue)];
static char g_queueBuffer[0x1000];
static int g_process, g_flush, g_obtain, g_release;
static void* g_mutexArg;
static RenderQueue* Q() {
    return reinterpret_cast<RenderQueue*>(g_queueStorage);
}
bool StubProcess(void*) asm("_ZN11RenderQueue7ProcessEv");
bool StubProcess(void*) {
    g_process++;
    return true;
}
void StubFlush(void*) asm("_ZN11RenderQueue5FlushEv");
void StubFlush(void*) { g_flush++; }
void StubObtain(void* m) asm("_Z14OS_MutexObtainPv");
void StubObtain(void* m) {
    g_obtain++;
    g_mutexArg = m;
}
void StubRelease(void* m) asm("_Z15OS_MutexReleasePv");
void StubRelease(void* m) {
    g_release++;
    g_mutexArg = m;
}

// ---- fake lights / matrices -----------------------------------------
static uint8 g_lights[8][2]; // active, dirty
static int g_getLightCalls;
static uint32 g_getLightIndex;
uint8* StubGetLight(uint32 i) asm("_Z8GetLightj");
uint8* StubGetLight(uint32 i) {
    g_getLightCalls++;
    g_getLightIndex = i;
    return g_lights[i & 7];
}
static float g_object[16], g_view[16], g_projection[16];
static int g_objectCalls, g_viewCalls, g_projectionCalls;
float* StubObject() asm("_Z22GetCurrentObjectMatrixv");
float* StubObject() {
    g_objectCalls++;
    return g_object;
}
float* StubView() asm("_Z20GetCurrentViewMatrixv");
float* StubView() {
    g_viewCalls++;
    return g_view;
}
float* StubProjection() asm("_Z26GetCurrentProjectionMatrixv");
float* StubProjection() {
    g_projectionCalls++;
    return g_projection;
}

static void ResetState() {
    curShaderStateFlags = 0;
    curEmulatorStateFlags = 0;
    emu_InternalBlendEnabled = 0;
    std::memset(g_lights, 0, sizeof(g_lights));
    std::memset(g_queueStorage, 0, sizeof(g_queueStorage));
    std::memset(g_queueBuffer, 0xAB, sizeof(g_queueBuffer));
    renderQueue = Q();
    Q()->queueStart = g_queueBuffer;
    Q()->queueEnd = g_queueBuffer + sizeof(g_queueBuffer);
    Q()->mainPointer = g_queueBuffer;
    Q()->mainWorkPointer = g_queueBuffer;
    Q()->commandMutex = (void*)0x1234;
    g_process = g_flush = g_obtain = g_release = 0;
    g_getLightCalls = 0;
    g_objectCalls = g_viewCalls = g_projectionCalls = 0;
    for (int i = 0; i < 16; i++) {
        g_object[i] = 100.0f + i;
        g_view[i] = 200.0f + i;
        g_projection[i] = 300.0f + i;
    }
}
static int32 Word(int i) {
    return *reinterpret_cast<int32*>(g_queueBuffer + i * 4);
}

int main() {
    // ---- flag-only caps -------------------------------------------
    ResetState();
    emu_glEnable(0xB50); // LIGHTING
    CHECK(curShaderStateFlags == 0x2);
    CHECK(curEmulatorStateFlags == 0x10000000);
    CHECK(emu_glIsEnabled(0xB50) == 1);
    emu_glEnable(0xB57); // COLOR_MATERIAL
    CHECK(curEmulatorStateFlags == 0x18000000);
    CHECK(emu_glIsEnabled(0xB57) == 1);
    emu_glEnable(0xBC0); // ALPHA_TEST
    CHECK(curShaderStateFlags == 0x3);
    CHECK(emu_glIsEnabled(0xBC0) == 1);
    emu_glEnable(0xDE1); // TEXTURE_2D
    CHECK(curShaderStateFlags == 0x23);
    CHECK(emu_glIsEnabled(0xDE1) == 0); // quirk: unhandled
    CHECK(Q()->mainWorkPointer == g_queueBuffer); // no queueing

    emu_glDisable(0xB50); // dirty bit stays set (quirk)
    CHECK(curShaderStateFlags == 0x21);
    CHECK(curEmulatorStateFlags == 0x18000000);
    CHECK(emu_glIsEnabled(0xB50) == 0);
    emu_glDisable(0xB57);
    CHECK(curEmulatorStateFlags == 0x10000000);
    emu_glDisable(0xBC0);
    emu_glDisable(0xDE1);
    CHECK(curShaderStateFlags == 0);
    CHECK(curEmulatorStateFlags == 0x10000000);

    // Unknown caps: ignored, IsEnabled 0, no GetLight call.
    ResetState();
    const uint32 unknown[] = {0,      0xB51,     0xBE1, 0xBE3,
                              0x4008, 0x80004000, 0xFFFFFFFF};
    for (uint32 cap : unknown) {
        emu_glEnable(cap);
        emu_glDisable(cap);
        CHECK(emu_glIsEnabled(cap) == 0);
    }
    CHECK(curShaderStateFlags == 0);
    CHECK(curEmulatorStateFlags == 0);
    CHECK(g_getLightCalls == 0);
    CHECK(Q()->mainWorkPointer == g_queueBuffer);

    // ---- lights -----------------------------------------------------
    ResetState();
    emu_glEnable(0x4003); // LIGHT3, was off: dirty + active
    CHECK(g_getLightIndex == 3);
    CHECK(g_lights[3][0] == 1 && g_lights[3][1] == 1);
    CHECK(curEmulatorStateFlags == 0x10000000);
    CHECK(emu_glIsEnabled(0x4003) == 1);
    g_lights[3][1] = 0;
    emu_glEnable(0x4003); // already exactly 1: not dirtied
    CHECK(g_lights[3][1] == 0);
    g_lights[3][0] = 2; // raw byte: counts as not-enabled
    CHECK(emu_glIsEnabled(0x4003) == 2); // returned raw
    emu_glEnable(0x4003);
    CHECK(g_lights[3][0] == 1 && g_lights[3][1] == 1);
    g_lights[3][1] = 0;
    emu_glDisable(0x4003);
    CHECK(g_lights[3][0] == 0 && g_lights[3][1] == 1);
    g_lights[3][1] = 0;
    curEmulatorStateFlags = 0;
    emu_glDisable(0x4003); // already off: no dirty, bit28 set
    CHECK(g_lights[3][1] == 0);
    CHECK(curEmulatorStateFlags == 0x10000000);
    emu_glEnable(0x4000);
    emu_glEnable(0x4007);
    CHECK(g_lights[0][0] == 1 && g_lights[7][0] == 1);

    // ---- DEPTH_TEST: queued unconditionally -------------------------
    ResetState();
    emu_glEnable(0xB71);
    CHECK(Word(0) == rqEnableDepthRead && Word(1) == 1);
    CHECK(Q()->curQueueingCommand == rqEnableDepthRead);
    CHECK(Q()->mainPointer == g_queueBuffer + 8);
    CHECK(Q()->mainWorkPointer == g_queueBuffer + 8);
    CHECK(g_process == 1 && g_flush == 0);
    CHECK(g_obtain == 0 && g_release == 0); // useMutex false
    CHECK(curEmulatorStateFlags == 0x01000000);
    CHECK(emu_glIsEnabled(0xB71) == 1);
    emu_glEnable(0xB71); // again: queued again
    CHECK(Word(2) == rqEnableDepthRead && Word(3) == 1);
    CHECK(g_process == 2);
    emu_glDisable(0xB71);
    CHECK(Word(4) == rqEnableDepthRead && Word(5) == 0);
    CHECK(curEmulatorStateFlags == 0);
    CHECK(emu_glIsEnabled(0xB71) == 0);
    emu_glDisable(0xB71); // queued even when already off
    CHECK(Word(6) == rqEnableDepthRead && Word(7) == 0);
    CHECK(g_process == 4);

    // Mutex + multiThread + flush tail.
    ResetState();
    Q()->useMutex = true;
    Q()->multiThread = true; // Process skipped
    Q()->queueEnd = g_queueBuffer + 0x407; // +0x400 passes end
    emu_glEnable(0xB71);
    CHECK(g_obtain == 1 && g_release == 1);
    CHECK(g_mutexArg == (void*)0x1234);
    CHECK(g_process == 0);
    CHECK(g_flush == 1);
    CHECK(Q()->mainPointer == g_queueBuffer + 8);

    // ---- BLEND: queued only on transition ---------------------------
    ResetState();
    emu_glEnable(0xBE2);
    CHECK(Word(0) == rqEnableBlend && Word(1) == 1);
    CHECK(emu_InternalBlendEnabled == 1);
    CHECK(curEmulatorStateFlags == 0x04000000);
    CHECK(emu_glIsEnabled(0xBE2) == 1);
    CHECK(g_process == 1);
    emu_glEnable(0xBE2); // no transition: no queue
    CHECK(Q()->mainWorkPointer == g_queueBuffer + 8);
    CHECK(g_process == 1);
    emu_glDisable(0xBE2);
    CHECK(Word(2) == rqEnableBlend && Word(3) == 0);
    CHECK(emu_InternalBlendEnabled == 0);
    CHECK(curEmulatorStateFlags == 0);
    emu_glDisable(0xBE2); // no transition: no queue
    CHECK(Q()->mainWorkPointer == g_queueBuffer + 16);
    emu_InternalBlendEnabled = 2; // raw byte
    CHECK(emu_glIsEnabled(0xBE2) == 2);
    emu_glEnable(0xBE2); // nonzero: no queue, byte left as 2
    CHECK(emu_InternalBlendEnabled == 2);
    CHECK(Q()->mainWorkPointer == g_queueBuffer + 16);
    CHECK(curEmulatorStateFlags == 0x04000000);
    emu_glDisable(0xBE2); // transition: queued, byte cleared
    CHECK(Word(4) == rqEnableBlend && Word(5) == 0);
    CHECK(emu_InternalBlendEnabled == 0);
    CHECK(curEmulatorStateFlags == 0);

    // ---- GetFloatv ----------------------------------------------------
    ResetState();
    float out[16];
    for (int i = 0; i < 16; i++)
        out[i] = -1.0f;
    emu_glGetFloatv(0xBA6, out); // MODELVIEW -> object
    CHECK(std::memcmp(out, g_object, sizeof(out)) == 0);
    emu_glGetFloatv(0xBA7, out); // PROJECTION
    CHECK(std::memcmp(out, g_projection, sizeof(out)) == 0);
    emu_glGetFloatv(0xBA8, out); // TEXTURE -> view (quirk)
    CHECK(std::memcmp(out, g_view, sizeof(out)) == 0);
    CHECK(g_objectCalls == 1 && g_projectionCalls == 1);
    CHECK(g_viewCalls == 1);
    for (int i = 0; i < 16; i++)
        out[i] = -1.0f;
    emu_glGetFloatv(0xBA9, out); // unknown: untouched
    emu_glGetFloatv(0, out);
    for (int i = 0; i < 16; i++)
        CHECK(out[i] == -1.0f);
    CHECK(g_objectCalls == 1 && g_projectionCalls == 1);
    CHECK(g_viewCalls == 1);

    if (failures == 0)
        std::printf("test_emu_render_state: all checks passed\n");
    return failures != 0;
}
