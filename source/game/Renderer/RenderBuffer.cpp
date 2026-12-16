// RenderBuffer — reimplemented from the arm64 disassembly of
// the locked target (0x6DF5CC..0x6E0514). Reversed, NOT
// verified. All offsets/constants TERAMATI unless marked
// otherwise (see RenderBuffer.h for quirks/conflicts).

#include "RenderBuffer.h"

#include "Mirrors.h" // RxObjSpace3DVertex (canonical, 0x24)

int32 RenderBuffer::IndicesToBeStored;  // 0xCF7910
int32 RenderBuffer::VerticesToBeStored; // 0xCF7914

// Shared temp buffers (unmangled globals; asm labels because
// Mirrors.h declares them with C++ linkage — see header).
extern RxObjSpace3DVertex ext_tempVertexBuffer[]
    asm("TempVertexBuffer"); // 0xCFE6F8
extern uint16 ext_tempIndexList[]
    asm("TempBufferRenderIndexList"); // 0xD1E6F8
extern int32 ext_tempIndicesStored
    asm("TempBufferIndicesStored"); // 0xD206F8
extern int32 ext_tempVerticesStored
    asm("TempBufferVerticesStored"); // 0xD206FC

// RenderWare externals (not reversed; signatures as in
// Mirrors.cpp). Primitive type 3 at every call site here
// (rwPRIMTYPETRILIST INFERENSI).
enum RwPrimitiveType : int32;
void* RwIm3DTransform(RxObjSpace3DVertex* vertices,
                      uint32 numVertices, RwMatrixTag* matrix,
                      uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                   uint16* indices, int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 RwIm3DEnd() asm("_Z9RwIm3DEndv");

// 0x6DF5CC: zero both Temp counters; *ToBeStored untouched.
void RenderBuffer::ClearRenderBuffer() {
    ext_tempIndicesStored = 0;
    ext_tempVerticesStored = 0;
}

// 0x6DFBBC: draw the stored indexed triangles, then zero both
// Temp counters unconditionally. Empty buffer still transforms
// 1 stale vertex and draws local indices {0,0,0} (quirk). The
// index count is read after RwIm3DTransform, as in the original.
void RenderBuffer::RenderStuffInBuffer() {
    if (ext_tempVerticesStored != 0) {
        if (RwIm3DTransform(ext_tempVertexBuffer,
                            static_cast<uint32>(
                                ext_tempVerticesStored),
                            nullptr, 1)) {
            RwIm3DRenderIndexedPrimitive(
                static_cast<RwPrimitiveType>(3), ext_tempIndexList,
                ext_tempIndicesStored);
            RwIm3DEnd();
        }
    } else if (RwIm3DTransform(ext_tempVertexBuffer, 1, nullptr,
                               1)) {
        uint16 indices[3] = {0, 0, 0};
        RwIm3DRenderIndexedPrimitive(
            static_cast<RwPrimitiveType>(3), indices, 3);
        RwIm3DEnd();
    }
    ext_tempVerticesStored = 0;
    ext_tempIndicesStored = 0;
}

// 0x6E0370: flush first if the request would reach capacity
// (>= 0x1000 indices / >= 0x800 vertices, signed compares),
// indices checked before vertices with counters re-read after
// a flush; then hand out pointers at the current fill level
// and remember the request sizes. No clamping (quirk).
void RenderBuffer::StartStoring(int32 numIndices,
                                int32 numVertices,
                                uint16** ppIndices,
                                RxObjSpace3DVertex** ppVertices) {
    if (ext_tempIndicesStored + numIndices >= 0x1000)
        RenderStuffInBuffer();
    if (ext_tempVerticesStored + numVertices >= 0x800)
        RenderStuffInBuffer();
    *ppIndices = &ext_tempIndexList[ext_tempIndicesStored];
    *ppVertices = &ext_tempVertexBuffer[ext_tempVerticesStored];
    IndicesToBeStored = numIndices;
    VerticesToBeStored = numVertices;
}

// 0x6E0428: offset the just-stored indices by the vertex base
// (uint16 truncation; NEON loop in the original, same result),
// then advance both Temp counters by the remembered sizes —
// even when IndicesToBeStored <= 0, and without resetting
// *ToBeStored (quirks).
void RenderBuffer::StopStoring() {
    const int32 baseIndex = ext_tempIndicesStored;
    const int32 numIndices = IndicesToBeStored;
    const int32 baseVertex = ext_tempVerticesStored;
    for (int64 i = 0; i < numIndices; i++) {
        uint16& index = ext_tempIndexList[baseIndex + i];
        index = static_cast<uint16>(index + baseVertex);
    }
    ext_tempIndicesStored = baseIndex + numIndices;
    ext_tempVerticesStored = baseVertex + VerticesToBeStored;
}
