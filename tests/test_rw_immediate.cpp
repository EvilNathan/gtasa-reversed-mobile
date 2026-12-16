// Host tests for RwImmediate (baimmedi.cpp). No device, no
// game process. RwEngineInstance (already reversed,
// RwTexture.cpp) gets a weak stub; _rwerror/RwErrorSet
// (baerr.cpp, not yet reversed) get strong recording fakes
// with the original mangled names. Device slots are
// recording fakes installed into a local RwGlobals.
#include <cstdio>
#include <cstring>

#include "../source/game/Renderer/RwImmediate.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: already reversed (RwTexture.cpp) -----------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

// ---- strong fakes: not yet reversed (baerr.cpp) ------------------
static int32 g_rwerrorCalls = 0;
static int32 g_rwerrorCode = -1;
int32 _rwerror(int32 code, ...) {
    ++g_rwerrorCalls;
    g_rwerrorCode = code;
    return 0x1234;
}
static int32 g_errorSetCalls = 0;
static RwError g_lastError{-1, -1};
void RwErrorSet(RwError* error) {
    ++g_errorSetCalls;
    g_lastError = *error;
}

// ---- recording device slots ---------------------------------------
static RwBool g_slotResult = 7;
static int32 g_setCalls = 0, g_getCalls = 0, g_lineCalls = 0;
static int32 g_triCalls = 0, g_primCalls = 0, g_idxCalls = 0;
static RwRenderState g_lastState = rwRENDERSTATENARENDERSTATE;
static void* g_lastValue = nullptr;
static RwOpenGLVertex* g_lastVerts = nullptr;
static int32 g_lastInts[4] = {0, 0, 0, 0};
static RwPrimitiveType g_lastPrim = static_cast<RwPrimitiveType>(-1);
static uint16* g_lastIndices = nullptr;

static RwBool FakeSet(RwRenderState state, void* value) {
    ++g_setCalls;
    g_lastState = state;
    g_lastValue = value;
    return g_slotResult;
}
static RwBool FakeGet(RwRenderState state, void* value) {
    ++g_getCalls;
    g_lastState = state;
    g_lastValue = value;
    return g_slotResult;
}
static RwBool FakeLine(RwOpenGLVertex* verts, int32 numVerts,
                       int32 vert1, int32 vert2) {
    ++g_lineCalls;
    g_lastVerts = verts;
    g_lastInts[0] = numVerts;
    g_lastInts[1] = vert1;
    g_lastInts[2] = vert2;
    return g_slotResult;
}
static RwBool FakeTriangle(RwOpenGLVertex* verts, int32 numVerts,
                           int32 vert1, int32 vert2, int32 vert3) {
    ++g_triCalls;
    g_lastVerts = verts;
    g_lastInts[0] = numVerts;
    g_lastInts[1] = vert1;
    g_lastInts[2] = vert2;
    g_lastInts[3] = vert3;
    return g_slotResult;
}
static RwBool FakePrimitive(RwPrimitiveType primType,
                            RwOpenGLVertex* vertices,
                            int32 numVertices) {
    ++g_primCalls;
    g_lastPrim = primType;
    g_lastVerts = vertices;
    g_lastInts[0] = numVertices;
    return g_slotResult;
}
static RwBool FakeIndexed(RwPrimitiveType primType,
                          RwOpenGLVertex* vertices,
                          int32 numVertices, uint16* indices,
                          int32 numIndices) {
    ++g_idxCalls;
    g_lastPrim = primType;
    g_lastVerts = vertices;
    g_lastInts[0] = numVertices;
    g_lastIndices = indices;
    g_lastInts[1] = numIndices;
    return g_slotResult;
}

int main() {
    static RwGlobals globals;
    std::memset(&globals, 0, sizeof(globals));
    RwEngineInstance = &globals;
    RwDevice& dev = globals.dOpenDevice;
    dev.zBufferNear = 0.25f;
    dev.zBufferFar = 0.75f;
    dev.fpRenderStateSet = reinterpret_cast<void*>(&FakeSet);
    dev.fpRenderStateGet = reinterpret_cast<void*>(&FakeGet);
    dev.fpIm2DRenderLine = reinterpret_cast<void*>(&FakeLine);
    dev.fpIm2DRenderTriangle =
        reinterpret_cast<void*>(&FakeTriangle);
    dev.fpIm2DRenderPrimitive =
        reinterpret_cast<void*>(&FakePrimitive);
    dev.fpIm2DRenderIndexedPrimitive =
        reinterpret_cast<void*>(&FakeIndexed);

    // Near/Far read the device fields as-is, no camera needed.
    CHECK(globals.curCamera == nullptr);
    CHECK(RwIm2DGetNearScreenZ() == 0.25f);
    CHECK(RwIm2DGetFarScreenZ() == 0.75f);
    dev.zBufferNear = -1.5f;
    CHECK(RwIm2DGetNearScreenZ() == -1.5f);

    // RwRenderStateSet with no current camera: error path,
    // slot NOT called, returns 0 (quirk vs Get below).
    int32 dummy = 0;
    CHECK(RwRenderStateSet(rwRENDERSTATEZTESTENABLE, &dummy) == 0);
    CHECK(g_setCalls == 0);
    CHECK(g_rwerrorCalls == 1);
    CHECK(g_rwerrorCode == 0x10);
    CHECK(g_errorSetCalls == 1);
    CHECK(g_lastError.pluginID == 0);
    CHECK(g_lastError.errorCode == 0x1234);

    // RwRenderStateGet has no camera check: still dispatches.
    CHECK(RwRenderStateGet(rwRENDERSTATEFOGENABLE, &dummy) ==
          g_slotResult);
    CHECK(g_getCalls == 1);
    CHECK(g_lastState == rwRENDERSTATEFOGENABLE);
    CHECK(g_lastValue == &dummy);

    // With a camera, Set forwards state/value and the slot
    // result verbatim (7, not normalised to 1).
    globals.curCamera = &dummy;
    CHECK(RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nullptr) ==
          g_slotResult);
    CHECK(g_setCalls == 1);
    CHECK(g_lastState == rwRENDERSTATETEXTURERASTER);
    CHECK(g_lastValue == nullptr);
    CHECK(g_rwerrorCalls == 1); // no new error

    // Im2D dispatch: args forwarded unchanged, result as-is,
    // also with no camera (no check in these four).
    globals.curCamera = nullptr;
    static RwOpenGLVertex verts[4];
    static uint16 indices[3] = {2, 0, 1};
    CHECK(RwIm2DRenderLine(verts, 4, 3, -1) == g_slotResult);
    CHECK(g_lineCalls == 1 && g_lastVerts == verts);
    CHECK(g_lastInts[0] == 4 && g_lastInts[1] == 3 &&
          g_lastInts[2] == -1);

    CHECK(RwIm2DRenderTriangle(verts, 4, 0, 1, 2) == g_slotResult);
    CHECK(g_triCalls == 1 && g_lastVerts == verts);
    CHECK(g_lastInts[0] == 4 && g_lastInts[1] == 0 &&
          g_lastInts[2] == 1 && g_lastInts[3] == 2);

    // rwPRIMTYPETRISTRIP == 4 (RwIm3D.h canonical; not
    // includable here, cast the numeric value).
    CHECK(RwIm2DRenderPrimitive(static_cast<RwPrimitiveType>(4),
                                verts, 9) == g_slotResult);
    CHECK(g_primCalls == 1 && g_lastPrim == 4);
    CHECK(g_lastVerts == verts && g_lastInts[0] == 9);

    CHECK(RwIm2DRenderIndexedPrimitive(
              static_cast<RwPrimitiveType>(3), verts, 4, indices,
              3) == g_slotResult);
    CHECK(g_idxCalls == 1 && g_lastPrim == 3);
    CHECK(g_lastVerts == verts && g_lastInts[0] == 4);
    CHECK(g_lastIndices == indices && g_lastInts[1] == 3);

    if (failures == 0)
        std::printf("test_rw_immediate: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
