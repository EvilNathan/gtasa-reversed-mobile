// CShinyTexts bodies, reversed from the arm64 disassembly
// of the locked target (see ShinyTexts.h). Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// otherwise.
//
// Canonical headers reused: Core/Camera.h (TheCamera,
// CPlaceable m_pMat/m_transform), Mirrors.h
// (RxObjSpace3DVertex + TempVertexBuffer /
// TempBufferRenderIndexList / TempBufferIndicesStored /
// TempBufferVerticesStored declarations). RenderWare
// functions and gpHandManTex are reached through
// asm-labelled externals (pattern from BulletTraces.cpp);
// gpHandManTex is RwTexture* (Renderer/Shadows.cpp) and the
// value passed to RwRenderStateSet(1, ...) is its first
// field, RwTexture::raster (layout in CarFXRenderer.h,
// which cannot be included next to Mirrors.h: competing
// RwRaster definitions).

#include "ShinyTexts.h"

#include "../Core/Camera.h" // TheCamera (canonical)
#include "Mirrors.h"        // RxObjSpace3DVertex, Temp* buffers

#include <cmath>
#include <cstdint>

CShinyText CShinyTexts::aShinyTexts[MAX_NUM_SHINYTEXTS]; // 0xCFB028
int32 CShinyTexts::NumShinyTexts;                        // 0xCFB024

// ---- externals ------------------------------------------------------
void ext_LittleTest() asm("_Z10LittleTestv"); // 0x4E0224

enum RwRenderState : int32;   // values passed numerically
enum RwPrimitiveType : int32; // 3 at the call sites here
int32 ext_RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv"); // 0x27D668
void* ext_RwIm3DTransform(RxObjSpace3DVertex* vertices,
                          uint32 numVertices,
                          RwMatrixTag* matrix, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 ext_RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                       uint16* indices,
                                       int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 ext_RwIm3DEnd() asm("_Z9RwIm3DEndv");

// RwTexture* at 0xCEB208 (Shadows.cpp); only the raster
// pointer at +0x00 is read here.
extern void* gpHandManTex asm("gpHandManTex");

namespace {

void SetState(int32 state, std::uintptr_t value) {
    ext_RwRenderStateSet(static_cast<RwRenderState>(state),
                         reinterpret_cast<void*>(value));
}

// The geometry-buffer flush, inlined at three sites in
// Render and outlined as RenderOutGeometryBuffer (TERAMATI,
// identical instruction sequence): LittleTest first, draw
// only when the transform succeeds, counters zeroed either
// way (vertices first, then indices).
void FlushGeometryBuffer() {
    ext_LittleTest();
    if (ext_RwIm3DTransform(
            TempVertexBuffer,
            static_cast<uint32>(TempBufferVerticesStored),
            nullptr, 1)) {
        ext_RwIm3DRenderIndexedPrimitive(
            static_cast<RwPrimitiveType>(3),
            TempBufferRenderIndexList, TempBufferIndicesStored);
        ext_RwIm3DEnd();
    }
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
}

// fcvtzs + strb semantics: truncate toward zero, NaN -> 0,
// saturate outside int32, keep the low byte.
uint8 TruncByte(float value) {
    if (std::isnan(value))
        return 0;
    if (value >= 2147483648.0f)
        return 0xFF; // INT32_MAX low byte
    if (value <= -2147483649.0f)
        return 0x00; // INT32_MIN low byte
    return static_cast<uint8>(static_cast<int32>(value));
}

} // namespace

// 0x6E41CC. Only the count is cleared; entries stay stale.
void CShinyTexts::Init() {
    NumShinyTexts = 0;
}

// 0x6E7104. No-op (counters untouched) when no indices are
// stored; otherwise the shared flush above.
void CShinyTexts::RenderOutGeometryBuffer() {
    if (TempBufferIndicesStored == 0)
        return;
    FlushGeometryBuffer();
}

// 0x6E7174. Registers one quad if a slot is free and
// Coors1 is within maxDist of the camera. DistToCam is
// written before the range check (quirk: a rejected quad
// still clobbers the next slot's DistToCam). In the outer
// half of the range the colours fade linearly to 0 at
// maxDist; Type is never faded. The fade test is
// !(dist <= half), so a NaN distance (which also passes
// the dist > maxDist rejection) fades the colours to 0.
void CShinyTexts::RegisterOne(CVector coors1, CVector coors2,
                              CVector coors3, CVector coors4,
                              float tex1U, float tex1V,
                              float tex2U, float tex2V,
                              float tex3U, float tex3V,
                              float tex4U, float tex4V,
                              uint8 type, uint8 red, uint8 green,
                              uint8 blue, float maxDist) {
    const int32 num = NumShinyTexts;
    if (num > MAX_NUM_SHINYTEXTS - 1)
        return;
    CShinyText& text = aShinyTexts[num];

    // CPlaceable position, inlined in the original
    // (TERAMATI): m_pMat->t when a matrix is allocated,
    // else the simple transform translation
    // (Core/Placeable.h layout, via Core/Camera.h).
    CVector camPos;
    if (TheCamera.m_pMat)
        camPos = CVector(TheCamera.m_pMat->tx,
                         TheCamera.m_pMat->ty,
                         TheCamera.m_pMat->tz);
    else
        camPos = TheCamera.m_transform.m_translate;

    const float dx = coors1.x - camPos.x;
    const float dy = coors1.y - camPos.y;
    const float dz = coors1.z - camPos.z;
    const float dist =
        std::sqrt(dx * dx + dy * dy + dz * dz);
    text.DistToCam = dist;
    if (dist > maxDist)
        return;

    text.Coors1 = coors1;
    text.Coors2 = coors2;
    text.Coors3 = coors3;
    text.Coors4 = coors4;
    text.Tex1U = tex1U;
    text.Tex1V = tex1V;
    text.Tex2U = tex2U;
    text.Tex2V = tex2V;
    text.Tex3U = tex3U;
    text.Tex3V = tex3V;
    text.Tex4U = tex4U;
    text.Tex4V = tex4V;
    text.Type = type;
    text.Red = red;
    text.Green = green;
    text.Blue = blue;

    const float halfDist = maxDist * 0.5f;
    if (!(dist <= halfDist)) {
        const float factor =
            1.0f - (dist - halfDist) / halfDist;
        text.Red = TruncByte(factor * red);
        text.Green = TruncByte(factor * green);
        text.Blue = TruncByte(factor * blue);
    }

    NumShinyTexts = num + 1;
}

// 0x6E54E8. Draws every HANDMAN quad into the shared temp
// geometry buffer (CShinyText::Render inlined), flushing
// when the buffer nears capacity (indices >= 4033 or
// vertices >= 1985, signed compares, checked before each
// entry -- even skipped ones) or when the handman texture
// pointer changes. WINDOW/NONE entries are skipped.
// Render states: set 20=1, 8=0, 10=2, 11=2 on entry;
// reset 12=0, 8=1, 10=5, 11=6 on exit (state names
// INFERENSI, numbers TERAMATI). NumShinyTexts is zeroed
// before the reset calls. A zero count returns before any
// state change; a negative count still runs the
// set/reset sequence with no drawing.
void CShinyTexts::Render() {
    if (NumShinyTexts == 0)
        return;

    SetState(20, 1);
    SetState(8, 0);
    SetState(10, 2);
    SetState(11, 2);

    // The count is loaded before the counters are zeroed
    // and decides whether the loop runs at all; the loop
    // itself re-reads NumShinyTexts every iteration.
    const int32 numAtEntry = NumShinyTexts;
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;

    if (numAtEntry >= 1) {
        void* currentTex = nullptr;
        // Register mirrors of the counters for the
        // capacity check (the original does not reload
        // them there; TERAMATI).
        int32 regIndices = 0;
        int32 regVertices = 0;

        for (int64 i = 0; i < NumShinyTexts; ++i) {
            if (regIndices != 0 &&
                !(regIndices < 4033 && regVertices < 1985)) {
                FlushGeometryBuffer();
                regIndices = 0;
                regVertices = 0;
            }

            const CShinyText& text = aShinyTexts[i];
            if (text.Type != CShinyText::HANDMAN)
                continue;

            void* tex = gpHandManTex;
            if (tex != currentTex) {
                if (regIndices != 0)
                    FlushGeometryBuffer();
                // RwTexture::raster at +0x00.
                SetState(1, reinterpret_cast<std::uintptr_t>(
                                *static_cast<void**>(tex)));
                currentTex = gpHandManTex;
            }

            const uint32 colour =
                static_cast<uint32>(text.Red) |
                (static_cast<uint32>(text.Green) << 8) |
                (static_cast<uint32>(text.Blue) << 16) |
                0xFF000000u;
            const CVector coors[4] = {text.Coors1, text.Coors2,
                                      text.Coors3, text.Coors4};
            const float texU[4] = {text.Tex1U, text.Tex2U,
                                   text.Tex3U, text.Tex4U};
            const float texV[4] = {text.Tex1V, text.Tex2V,
                                   text.Tex3V, text.Tex4V};

            const int32 vertexBase = TempBufferVerticesStored;
            for (int32 v = 0; v < 4; ++v) {
                RxObjSpace3DVertex& vertex =
                    TempVertexBuffer[vertexBase + v];
                vertex.pos = coors[v];
                // normal (+0x0C) never written (quirk).
                vertex.colour = colour;
                vertex.u = texU[v];
                vertex.v = texV[v];
            }

            const int32 indexBase = TempBufferIndicesStored;
            uint16* indices =
                &TempBufferRenderIndexList[indexBase];
            indices[0] = static_cast<uint16>(vertexBase);
            indices[1] = static_cast<uint16>(vertexBase + 1);
            indices[2] = static_cast<uint16>(vertexBase + 2);
            indices[3] = static_cast<uint16>(vertexBase + 2);
            indices[4] = static_cast<uint16>(vertexBase + 1);
            indices[5] = static_cast<uint16>(vertexBase + 3);

            regIndices = indexBase + 6;
            regVertices = vertexBase + 4;
            TempBufferIndicesStored = regIndices;
            TempBufferVerticesStored = regVertices;
        }

        if (regIndices != 0)
            FlushGeometryBuffer();
    }

    NumShinyTexts = 0;
    SetState(12, 0);
    SetState(8, 1);
    SetState(10, 5);
    SetState(11, 6);
}
