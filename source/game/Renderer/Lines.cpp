// CLines bodies, reversed from the arm64 disassembly of
// the locked target (see Lines.h). Status: reversed, NOT
// yet verified on device. TERAMATI unless marked otherwise.
//
// External reach: RxObjSpace3DVertex / RwOpenGLVertex /
// TempVertexBuffer come from Renderer/Mirrors.h (canonical
// 0x24 / 0x1C layouts, same pattern as Renderer/
// ShinyTexts.cpp). The RenderWare entry points are reached
// through asm-labelled declarations; their identities are
// TERAMATI from the .rela.plt jump slots of the PLT stubs
// the three bodies call.

#include "Lines.h"

#include "Mirrors.h" // RxObjSpace3DVertex, RwOpenGLVertex, TempVertexBuffer

#include <cmath>
#include <cstdint>

enum RwRenderState : int32;
enum RwPrimitiveType : int32;
struct RwMatrixTag;

void LittleTest() asm("_Z10LittleTestv");
RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
                                    uint32 numVertices,
                                    RwMatrixTag* matrix, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 RwIm3DRenderLine(int32 vert1, int32 vert2)
    asm("_Z16RwIm3DRenderLineii");
int32 RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                   uint16* indices, int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 RwIm3DEnd() asm("_Z9RwIm3DEndv");
int32 RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 RwIm2DRenderLine_BUGFIX(RwOpenGLVertex* vertices, int32 numVertices,
                              int32 vert1, int32 vert2)
    asm("_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii");

// File globals of the original TU. v is 0x48 bytes at
// 0xCE3E68 (2 vertices), LinesVertexBuffer 0x38 bytes at
// 0xCE3EB0 (2 vertices, Lines.cpp:200), LIndices 0x2A
// bytes at 0x88EB42 holding uint16 0..20 (TERAMATI .data
// contents; the odd address is the original packing).
RxObjSpace3DVertex v[2];
RwOpenGLVertex LinesVertexBuffer[2];
static uint16 LIndices[21] = {0,  1,  2,  3,  4,  5,  6,
                              7,  8,  9,  10, 11, 12, 13,
                              14, 15, 16, 17, 18, 19, 20};

namespace {

// rev w, w (TERAMATI in RenderLineNoClipping).
uint32 ByteSwap(uint32 c) {
    return ((c & 0x000000FFu) << 24) | ((c & 0x0000FF00u) << 8) |
           ((c & 0x00FF0000u) >> 8) | ((c & 0xFF000000u) >> 24);
}

// fcvtzs saturation (TERAMATI instruction choice).
int32 TruncSat(float value) {
    if (value >= 2147483648.0f)
        return INT32_MAX;
    if (value <= -2147483649.0f)
        return INT32_MIN;
    return static_cast<int32>(value); // NaN: UB here, 0 on arm64
}

// fcvtzu saturation (TERAMATI in the colour interpolation):
// NaN and negatives become 0, overflow clamps to UINT32_MAX;
// only the low byte is packed afterwards.
uint32 TruncSatU(float value) {
    if (!(value > 0.0f))
        return 0;
    if (value >= 4294967296.0f)
        return UINT32_MAX;
    return static_cast<uint32>(value);
}

// Per-byte colour interpolation packed byte-reversed:
// result byte (3-k) is the interpolated byte k of the
// inputs, so t=0 gives ByteSwap(colour1) and t=1 gives
// ByteSwap(colour2) (TERAMATI ubfx/bfi packing).
uint32 InterpolateColour(uint32 colour1, uint32 colour2, float t) {
    uint32 result = 0;
    for (int32 k = 0; k < 4; k++) {
        const int32 start =
            static_cast<int32>((colour1 >> (8 * k)) & 0xFFu);
        const int32 delta =
            static_cast<int32>((colour2 >> (8 * k)) & 0xFFu) - start;
        const uint32 byte = TruncSatU(std::fma(
            t, static_cast<float>(delta), static_cast<float>(start)));
        result |= (byte & 0xFFu) << (24 - 8 * k);
    }
    return result;
}

void SetState(int32 state, std::uintptr_t value) {
    RwRenderStateSet(static_cast<RwRenderState>(state),
                     reinterpret_cast<void*>(value));
}

} // namespace

// 0x6D2A10. Only pos + colour of the two v vertices are
// written; normal/uv keep stale contents (TERAMATI).
void CLines::RenderLineNoClipping(float x1, float y1, float z1,
                                  float x2, float y2, float z2,
                                  uint32 colour1, uint32 colour2) {
    v[0].colour = ByteSwap(colour1);
    v[1].colour = ByteSwap(colour2);
    v[0].pos = CVector(x1, y1, z1);
    v[1].pos = CVector(x2, y2, z2);

    LittleTest();
    if (RwIm3DTransform(v, 2, nullptr, 0)) {
        RwIm3DRenderLine(0, 1);
        RwIm3DEnd();
    }
}

// 0x6D2A84. Segment count from the line length, capped at
// 7; vertices go to TempVertexBuffer as independent
// segment pairs drawn with primitive type 1 and the
// identity LIndices table (TERAMATI). The original loop
// compares (segments & 0xFFFF) against the running index;
// with the cap segments is at most 7, so the mask is
// unreachable and a plain bound is equivalent.
void CLines::RenderLineWithClipping(float x1, float y1, float z1,
                                    float x2, float y2, float z2,
                                    uint32 colour1, uint32 colour2) {
    const float dx = x1 - x2;
    const float dy = y1 - y2;
    const float dz = z1 - z2;
    const float dist =
        std::sqrt(std::fma(dz, dz, std::fma(dx, dx, dy * dy)));
    // fminnm(dist / 2.5f + 1.0f, 7.0f): a NaN distance
    // drops out and yields 7 segments (TERAMATI quirk).
    const float scaled = dist / 2.5f + 1.0f;
    const int32 segments = TruncSat(scaled < 7.0f ? scaled : 7.0f);

    if (segments >= 1) {
        const float deltaX = x2 - x1;
        const float deltaY = y2 - y1;
        const float deltaZ = z2 - z1;
        const float denom = static_cast<float>(segments);
        for (int32 i = 0; i < segments; i++) {
            // sxth on the start index (TERAMATI); i <= 6 here.
            const float t0 =
                static_cast<float>(static_cast<int16>(i)) / denom;
            const float t1 = static_cast<float>(i + 1) / denom;
            RxObjSpace3DVertex& a = TempVertexBuffer[i * 2];
            RxObjSpace3DVertex& b = TempVertexBuffer[i * 2 + 1];
            a.pos = CVector(std::fma(deltaX, t0, x1),
                            std::fma(deltaY, t0, y1),
                            std::fma(deltaZ, t0, z1));
            b.pos = CVector(std::fma(deltaX, t1, x1),
                            std::fma(deltaY, t1, y1),
                            std::fma(deltaZ, t1, z1));
            a.colour = InterpolateColour(colour1, colour2, t0);
            b.colour = InterpolateColour(colour1, colour2, t1);
        }
    }

    // Tail runs unconditionally, even for segments < 1
    // (TERAMATI structure; unreachable for finite inputs).
    LittleTest();
    if (RwIm3DTransform(TempVertexBuffer,
                        static_cast<uint32>(segments * 2), nullptr,
                        0)) {
        RwIm3DRenderIndexedPrimitive(
            static_cast<RwPrimitiveType>(1), LIndices, segments * 2);
        RwIm3DEnd();
    }
}

// 0x6D2C48. Render-state numbers/values TERAMATI (names
// per Renderer/BrightLights.cpp: 12 vertexAlpha, 8 zWrite,
// 10 blendSrc, 11 blendDst, 1 texture; 6 and 9 left
// numeric). Only x/y and the colour bytes of the two
// LinesVertexBuffer vertices are written; z/rhw/s/t keep
// stale contents (TERAMATI).
void CLines::ImmediateLine2D(int32 x1, int32 y1, int32 x2, int32 y2,
                             uint8 r1, uint8 g1, uint8 b1, uint8 a1,
                             uint8 r2, uint8 g2, uint8 b2, uint8 a2) {
    SetState(8, 1);
    SetState(6, 0);
    SetState(12, 1);
    SetState(10, 5);
    SetState(11, 6);
    SetState(9, 2);
    SetState(1, 0);

    RwOpenGLVertex& a = LinesVertexBuffer[0];
    RwOpenGLVertex& b = LinesVertexBuffer[1];
    a.x = static_cast<float>(x1);
    a.y = static_cast<float>(y1);
    b.x = static_cast<float>(x2);
    b.y = static_cast<float>(y2);
    uint8* colourA = reinterpret_cast<uint8*>(&a.colour);
    uint8* colourB = reinterpret_cast<uint8*>(&b.colour);
    colourA[0] = r1;
    colourA[1] = g1;
    colourA[2] = b1;
    colourA[3] = a1;
    colourB[0] = r2;
    colourB[1] = g2;
    colourB[2] = b2;
    colourB[3] = a2;

    RwIm2DRenderLine_BUGFIX(LinesVertexBuffer, 2, 0, 1);

    // Asymmetric restore (TERAMATI quirk): 12 -> 0 and
    // 6 -> 1, then 8 is set to 1 again; 10/11/9/1 are not
    // restored.
    SetState(12, 0);
    SetState(6, 1);
    SetState(8, 1);
}
