// Host tests for RxOpenGLMeshInstanceData::DrawStored
// (reversed, NOT verified on device). The externals it uses
// are stubbed weak here, ahead of the out-of-line definition
// under test, so the real definitions win when linked:
// skipBlendRender / skipNonblendRender /
// emu_InternalBlendEnabled and the two emu draw functions.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RxOpenGLMeshInstanceData.h"

#include <cstdio>

// ---- weak stubs for the externals -------------------------------

__attribute__((weak)) bool skipBlendRender;
__attribute__((weak)) bool skipNonblendRender;
__attribute__((weak)) bool emu_InternalBlendEnabled;

static int storedCalls;
static unsigned long long storedRef;
static unsigned int storedPrim;
static int separateCalls;
static unsigned long long sepIndexRef, sepVertexRef;
static unsigned int sepPrim, sepOffset, sepCount;

__attribute__((weak)) void emu_ArraysDrawStored(
    unsigned long long arrayRef, unsigned int primType) {
    storedCalls++;
    storedRef = arrayRef;
    storedPrim = primType;
}

__attribute__((weak)) void emu_ArraysDrawStoredSeparate(
    unsigned long long indexRef, unsigned long long vertexRef,
    unsigned int primType, unsigned int indexOffset,
    unsigned int numIndices) {
    separateCalls++;
    sepIndexRef = indexRef;
    sepVertexRef = vertexRef;
    sepPrim = primType;
    sepOffset = indexOffset;
    sepCount = numIndices;
}

// ---- helpers ------------------------------------------------------

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static RxOpenGLMeshInstanceData Make() {
    RxOpenGLMeshInstanceData m{};
    m.primType = 4;
    m.emuArrayRef = 0x1111;
    m.vertexBufferRef = 0x2222;
    m.indexBufferRef = 0x3333;
    m.indexOffset = 7;
    m.numIndices = 99;
    return m;
}

static void Reset(bool skipBlend, bool skipNonblend, bool blend) {
    skipBlendRender = skipBlend;
    skipNonblendRender = skipNonblend;
    emu_InternalBlendEnabled = blend;
    storedCalls = separateCalls = 0;
    storedRef = sepIndexRef = sepVertexRef = 0;
    storedPrim = sepPrim = sepOffset = sepCount = 0;
}

int main() {
    // Gate truth table (TERAMATI): draw unless
    // (skipBlend && blend) || (skipNonblend && !blend).
    for (int i = 0; i < 8; i++) {
        const bool sb = i & 1, sn = i & 2, bl = i & 4;
        Reset(sb, sn, bl);
        Make().DrawStored();
        const bool expectDraw = !((sb && bl) || (sn && !bl));
        CHECK((storedCalls + separateCalls == 1) == expectDraw);
    }

    // Both refs set: separate draw, index ref first.
    Reset(false, false, false);
    Make().DrawStored();
    CHECK(separateCalls == 1 && storedCalls == 0);
    CHECK(sepIndexRef == 0x3333 && sepVertexRef == 0x2222);
    CHECK(sepPrim == 4 && sepOffset == 7 && sepCount == 99);

    // No index buffer: plain draw of the vertex buffer ref.
    Reset(false, false, true);
    {
        auto m = Make();
        m.indexBufferRef = 0;
        m.DrawStored();
    }
    CHECK(storedCalls == 1 && separateCalls == 0);
    CHECK(storedRef == 0x2222 && storedPrim == 4);

    // No vertex buffer: plain draw of emuArrayRef, even when
    // indexBufferRef is set (it is never consulted).
    Reset(false, false, false);
    {
        auto m = Make();
        m.vertexBufferRef = 0;
        m.DrawStored();
    }
    CHECK(storedCalls == 1 && separateCalls == 0);
    CHECK(storedRef == 0x1111 && storedPrim == 4);

    // All refs zero: still calls through with a zero ref.
    Reset(false, false, false);
    {
        auto m = Make();
        m.emuArrayRef = m.vertexBufferRef = m.indexBufferRef = 0;
        m.primType = 0;
        m.DrawStored();
    }
    CHECK(storedCalls == 1 && storedRef == 0 && storedPrim == 0);

    if (failures == 0)
        std::printf("test_rx_opengl_mesh_instance_data: OK\n");
    return failures ? 1 : 0;
}
