// Host tests for RenderBuffer (reversed, not device-verified).
// The RwIm3D* RenderWare externals are not reversed and only
// weak-inert-stubbed in tests/collision_stubs.cpp, so the
// recording stubs here are strong out-of-line definitions.

#include "../source/game/Renderer/RenderBuffer.h"

#include <cstdio>
#include <cstring>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- shared temp buffers (unmangled globals, full capacity) ----
extern "C" {
char TempVertexBuffer[0x800 * 0x24]; // RxObjSpace3DVertex[0x800]
uint16 TempBufferRenderIndexList[0x1000];
int32 TempBufferIndicesStored;
int32 TempBufferVerticesStored;
}

// ---- stub state --------------------------------------------------------
static char g_order[64]; // 'T' transform, 'R' render, 'E' end
static int g_orderLen;
static void* g_transformVertices;
static uint32 g_transformCount;
static void* g_transformMatrix;
static uint32 g_transformFlags;
static bool g_transformOk = true;
static int32 g_transformIndexBump; // applied during transform
static int32 g_renderType;
static uint16* g_renderIndices;
static uint16 g_renderIndexValues[3];
static int32 g_renderCount;
static int g_endCalls;

static void resetState() {
    std::memset(TempVertexBuffer, 0, sizeof(TempVertexBuffer));
    std::memset(TempBufferRenderIndexList, 0,
                sizeof(TempBufferRenderIndexList));
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
    RenderBuffer::IndicesToBeStored = 0;
    RenderBuffer::VerticesToBeStored = 0;
    g_orderLen = 0;
    g_order[0] = '\0';
    g_transformVertices = nullptr;
    g_transformCount = 0;
    g_transformMatrix = reinterpret_cast<void*>(1);
    g_transformFlags = 0;
    g_transformOk = true;
    g_transformIndexBump = 0;
    g_renderType = -1;
    g_renderIndices = nullptr;
    g_renderCount = -1;
    g_endCalls = 0;
}

// ---- strong recording stubs --------------------------------------------
void* stub_transform(void* vertices, uint32 numVertices, void* matrix,
                     uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_transform(void* vertices, uint32 numVertices, void* matrix,
                     uint32 flags) {
    g_order[g_orderLen++] = 'T';
    g_order[g_orderLen] = '\0';
    g_transformVertices = vertices;
    g_transformCount = numVertices;
    g_transformMatrix = matrix;
    g_transformFlags = flags;
    TempBufferIndicesStored += g_transformIndexBump;
    return g_transformOk ? vertices : nullptr;
}

int32 stub_render(int32 type, uint16* indices, int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 stub_render(int32 type, uint16* indices, int32 numIndices) {
    g_order[g_orderLen++] = 'R';
    g_order[g_orderLen] = '\0';
    g_renderType = type;
    g_renderIndices = indices;
    g_renderCount = numIndices;
    for (int i = 0; i < 3; i++)
        g_renderIndexValues[i] = indices[i];
    return 1;
}

int32 stub_end() asm("_Z9RwIm3DEndv");
int32 stub_end() {
    g_order[g_orderLen++] = 'E';
    g_order[g_orderLen] = '\0';
    g_endCalls++;
    return 1;
}

int main() {
    // ClearRenderBuffer: Temp counters only.
    resetState();
    TempBufferIndicesStored = 123;
    TempBufferVerticesStored = 45;
    RenderBuffer::IndicesToBeStored = 6;
    RenderBuffer::VerticesToBeStored = 7;
    RenderBuffer::ClearRenderBuffer();
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);
    CHECK(RenderBuffer::IndicesToBeStored == 6);
    CHECK(RenderBuffer::VerticesToBeStored == 7);
    CHECK(g_orderLen == 0);

    // RenderStuffInBuffer, normal path.
    resetState();
    TempBufferIndicesStored = 6;
    TempBufferVerticesStored = 4;
    RenderBuffer::IndicesToBeStored = 9;
    RenderBuffer::VerticesToBeStored = 9;
    RenderBuffer::RenderStuffInBuffer();
    CHECK(std::strcmp(g_order, "TRE") == 0);
    CHECK(g_transformVertices == TempVertexBuffer);
    CHECK(g_transformCount == 4);
    CHECK(g_transformMatrix == nullptr);
    CHECK(g_transformFlags == 1);
    CHECK(g_renderType == 3);
    CHECK(g_renderIndices == TempBufferRenderIndexList);
    CHECK(g_renderCount == 6);
    CHECK(g_endCalls == 1);
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);
    CHECK(RenderBuffer::IndicesToBeStored == 9); // untouched
    CHECK(RenderBuffer::VerticesToBeStored == 9);

    // Index count is read after the transform (original order).
    resetState();
    TempBufferIndicesStored = 6;
    TempBufferVerticesStored = 4;
    g_transformIndexBump = 3;
    RenderBuffer::RenderStuffInBuffer();
    CHECK(g_renderCount == 9);
    CHECK(TempBufferIndicesStored == 0);

    // Empty buffer: degenerate {0,0,0} triangle over 1 stale
    // vertex (quirk), local index array, not the shared list.
    resetState();
    TempBufferRenderIndexList[0] = 77;
    RenderBuffer::RenderStuffInBuffer();
    CHECK(std::strcmp(g_order, "TRE") == 0);
    CHECK(g_transformCount == 1);
    CHECK(g_transformFlags == 1);
    CHECK(g_renderType == 3);
    CHECK(g_renderIndices != TempBufferRenderIndexList);
    CHECK(g_renderCount == 3);
    CHECK(g_renderIndexValues[0] == 0);
    CHECK(g_renderIndexValues[1] == 0);
    CHECK(g_renderIndexValues[2] == 0);
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);

    // Transform failure: nothing drawn, counters still zeroed,
    // in both the normal and the empty branch.
    resetState();
    TempBufferIndicesStored = 6;
    TempBufferVerticesStored = 4;
    g_transformOk = false;
    RenderBuffer::RenderStuffInBuffer();
    CHECK(std::strcmp(g_order, "T") == 0);
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);
    resetState();
    g_transformOk = false;
    RenderBuffer::RenderStuffInBuffer();
    CHECK(std::strcmp(g_order, "T") == 0);
    CHECK(g_transformCount == 1);

    // Negative vertex count is nonzero: passed through as a
    // huge uint32 (quirk).
    resetState();
    TempBufferIndicesStored = 5;
    TempBufferVerticesStored = -1;
    RenderBuffer::RenderStuffInBuffer();
    CHECK(g_transformCount == 0xFFFFFFFFu);
    CHECK(g_renderCount == 5);
    CHECK(TempBufferVerticesStored == 0);

    // StartStoring below both thresholds: no flush, pointers at
    // the fill level (0x24 vertex stride), sizes remembered,
    // Temp counters unchanged.
    resetState();
    TempBufferIndicesStored = 0xFF0;
    TempBufferVerticesStored = 0x7F0;
    uint16* indices = nullptr;
    RxObjSpace3DVertex* vertices = nullptr;
    RenderBuffer::StartStoring(0xF, 0xF, &indices, &vertices);
    CHECK(g_orderLen == 0);
    CHECK(indices == TempBufferRenderIndexList + 0xFF0);
    CHECK(reinterpret_cast<char*>(vertices) ==
          TempVertexBuffer + 0x7F0 * 0x24);
    CHECK(RenderBuffer::IndicesToBeStored == 0xF);
    CHECK(RenderBuffer::VerticesToBeStored == 0xF);
    CHECK(TempBufferIndicesStored == 0xFF0);
    CHECK(TempBufferVerticesStored == 0x7F0);

    // Reaching exactly 0x1000 indices flushes first (>=, quirk).
    resetState();
    TempBufferIndicesStored = 0xFF0;
    TempBufferVerticesStored = 0x7F0;
    RenderBuffer::StartStoring(0x10, 0xF, &indices, &vertices);
    CHECK(std::strcmp(g_order, "TRE") == 0);
    CHECK(g_transformCount == 0x7F0);
    CHECK(g_renderCount == 0xFF0);
    CHECK(indices == TempBufferRenderIndexList);
    CHECK(reinterpret_cast<char*>(vertices) == TempVertexBuffer);
    CHECK(RenderBuffer::IndicesToBeStored == 0x10);
    CHECK(RenderBuffer::VerticesToBeStored == 0xF);

    // Reaching exactly 0x800 vertices flushes too (and clears
    // the index fill level along with it).
    resetState();
    TempBufferIndicesStored = 12;
    TempBufferVerticesStored = 0x7F0;
    RenderBuffer::StartStoring(3, 0x10, &indices, &vertices);
    CHECK(std::strcmp(g_order, "TRE") == 0);
    CHECK(g_renderCount == 12);
    CHECK(indices == TempBufferRenderIndexList);
    CHECK(reinterpret_cast<char*>(vertices) == TempVertexBuffer);

    // Oversized request: flushes, then flushes AGAIN on the
    // vertex check (empty degenerate draw), still unclamped.
    resetState();
    TempBufferIndicesStored = 4000;
    TempBufferVerticesStored = 100;
    RenderBuffer::StartStoring(200, 3000, &indices, &vertices);
    CHECK(std::strcmp(g_order, "TRETRE") == 0);
    CHECK(g_transformCount == 1); // second flush was empty
    CHECK(indices == TempBufferRenderIndexList);
    CHECK(reinterpret_cast<char*>(vertices) == TempVertexBuffer);
    CHECK(RenderBuffer::IndicesToBeStored == 200);
    CHECK(RenderBuffer::VerticesToBeStored == 3000);

    // Negative request: no flush, remembered as-is; the paired
    // StopStoring then shrinks both counters (quirk).
    resetState();
    TempBufferIndicesStored = 10;
    TempBufferVerticesStored = 5;
    RenderBuffer::StartStoring(-3, -2, &indices, &vertices);
    CHECK(g_orderLen == 0);
    CHECK(indices == TempBufferRenderIndexList + 10);
    CHECK(reinterpret_cast<char*>(vertices) ==
          TempVertexBuffer + 5 * 0x24);
    TempBufferRenderIndexList[10] = 42;
    RenderBuffer::StopStoring();
    CHECK(TempBufferRenderIndexList[10] == 42); // no offsetting
    CHECK(TempBufferIndicesStored == 7);
    CHECK(TempBufferVerticesStored == 3);
    CHECK(RenderBuffer::IndicesToBeStored == -3); // not reset
    CHECK(RenderBuffer::VerticesToBeStored == -2);

    // StopStoring: indices offset by the vertex base, earlier
    // indices untouched, counters advanced, sizes kept.
    resetState();
    TempBufferIndicesStored = 4;
    TempBufferVerticesStored = 100;
    RenderBuffer::IndicesToBeStored = 3;
    RenderBuffer::VerticesToBeStored = 7;
    TempBufferRenderIndexList[3] = 55;
    TempBufferRenderIndexList[4] = 0;
    TempBufferRenderIndexList[5] = 1;
    TempBufferRenderIndexList[6] = 2;
    TempBufferRenderIndexList[7] = 66;
    RenderBuffer::StopStoring();
    CHECK(TempBufferRenderIndexList[3] == 55);
    CHECK(TempBufferRenderIndexList[4] == 100);
    CHECK(TempBufferRenderIndexList[5] == 101);
    CHECK(TempBufferRenderIndexList[6] == 102);
    CHECK(TempBufferRenderIndexList[7] == 66);
    CHECK(TempBufferIndicesStored == 7);
    CHECK(TempBufferVerticesStored == 107);
    CHECK(RenderBuffer::IndicesToBeStored == 3);
    CHECK(RenderBuffer::VerticesToBeStored == 7);

    // Offset truncation to uint16, and a run longer than the
    // original's 16-wide NEON blocks.
    resetState();
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0x20;
    RenderBuffer::IndicesToBeStored = 40;
    RenderBuffer::VerticesToBeStored = 1;
    for (int i = 0; i < 40; i++)
        TempBufferRenderIndexList[i] = static_cast<uint16>(0xFFF0 + i);
    RenderBuffer::StopStoring();
    for (int i = 0; i < 40; i++)
        CHECK(TempBufferRenderIndexList[i] ==
              static_cast<uint16>(0xFFF0 + i + 0x20));
    CHECK(TempBufferIndicesStored == 40);
    CHECK(TempBufferVerticesStored == 0x21);

    // Zero indices to store: vertex counter still advances.
    resetState();
    TempBufferIndicesStored = 8;
    TempBufferVerticesStored = 9;
    RenderBuffer::IndicesToBeStored = 0;
    RenderBuffer::VerticesToBeStored = 4;
    RenderBuffer::StopStoring();
    CHECK(TempBufferIndicesStored == 8);
    CHECK(TempBufferVerticesStored == 13);

    // Full Start/Stop round trip appends after existing data.
    resetState();
    TempBufferIndicesStored = 3;
    TempBufferVerticesStored = 2;
    RenderBuffer::StartStoring(3, 3, &indices, &vertices);
    indices[0] = 0;
    indices[1] = 1;
    indices[2] = 2;
    RenderBuffer::StopStoring();
    CHECK(TempBufferRenderIndexList[3] == 2);
    CHECK(TempBufferRenderIndexList[4] == 3);
    CHECK(TempBufferRenderIndexList[5] == 4);
    CHECK(TempBufferIndicesStored == 6);
    CHECK(TempBufferVerticesStored == 5);

    if (failures == 0)
        std::printf("test_render_buffer: all checks passed\n");
    return failures != 0;
}
