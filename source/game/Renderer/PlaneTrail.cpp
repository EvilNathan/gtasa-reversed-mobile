// CPlaneTrail — reimplemented from the arm64 disassembly of
// the locked target (0x6CA5D4..0x6CA8A8). Reversed, NOT
// verified. All offsets/constants TERAMATI unless marked
// otherwise.

#include "PlaneTrail.h"

#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds

#include <algorithm> // std::min (fminnm for non-NaN operands)
#include <cstdint>

// ---- externals (asm-label = original mangled name) ----------------
enum RwRenderState : int32;
enum RwPrimitiveType : int32;
int32 RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");

// RxObjSpace3DVertex (DWARF size 0x24; same layout as
// Renderer/Mirrors.h, redeclared to avoid its header chain).
struct RxObjSpace3DVertex {
    CVector pos;    // 0x00
    CVector normal; // 0x0C, never written here
    uint32 colour;  // 0x18
    float u, v;     // 0x1C, 0x20, never written here
};
VALIDATE_SIZE(RxObjSpace3DVertex, 0x24);
VALIDATE_OFFSET(RxObjSpace3DVertex, pos, 0x0);
VALIDATE_OFFSET(RxObjSpace3DVertex, normal, 0xC);
VALIDATE_OFFSET(RxObjSpace3DVertex, colour, 0x18);
VALIDATE_OFFSET(RxObjSpace3DVertex, u, 0x1C);
VALIDATE_OFFSET(RxObjSpace3DVertex, v, 0x20);

extern RxObjSpace3DVertex TempVertexBuffer[] // 0xCFE6F8
    asm("TempVertexBuffer");
// RwImVertexIndex[32] at 0x88E7E8 (DWARF): 0,1, 1,2, ...,
// 14,15, 15,16 — only the first 2*count-2 are ever read.
extern uint16 TrailIndices[] asm("TrailIndices");

RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
                                    uint32 count, void* matrix,
                                    uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                   uint16* indices, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 RwIm3DEnd() asm("_Z9RwIm3DEndv");

namespace {

// ARM fcvtzs semantics (TERAMATI): truncate toward zero, NaN
// becomes 0, overflow saturates. A plain C++ cast would be
// UB for the out-of-range inputs the original accepts.
int32 Fcvtzs(float value) {
    if (!(value > -2147483648.0f))
        return value < 0.0f ? INT32_MIN : 0; // NaN/-0 land here
    if (value >= 2147483648.0f)
        return INT32_MAX;
    return static_cast<int32>(value);
}

} // namespace

// 0x6CA5D4 — zeroes aTimeWhenAdded only; aPoints left stale.
void CPlaneTrail::Init() {
    for (auto& time : aTimeWhenAdded)
        time = 0;
}

// 0x6CA5E4 — emits one white vertex per live point into
// TempVertexBuffer, fading colour alpha over the last
// 10000 ms of each point's 30000 ms life, then draws the
// polyline segments through TrailIndices. Time is read
// once, before the loop (TERAMATI).
void CPlaneTrail::Render(float alpha) {
    const int32 scaled = Fcvtzs(alpha * 110.0f);
    if (scaled == 0)
        return;

    const uint32 now = CTimer::m_snTimeInMilliseconds;
    int32 count = 0;
    for (int32 i = 0; i < 16; i++) {
        const uint32 added = aTimeWhenAdded[i];
        const uint32 age = now - added; // wraps, as original
        if (age >= 30001u) {
            aTimeWhenAdded[i] = 0; // expired in place
            continue;
        }
        if (added == 0)
            continue;
        // fminnm in the original; operands are never NaN
        // here (age < 30001), so std::min matches.
        const float fade = std::min(
            (30000.0f - static_cast<float>(age)) / 10000.0f,
            1.0f);
        const int32 colourAlpha =
            Fcvtzs(fade * static_cast<float>(scaled));
        RxObjSpace3DVertex& vertex = TempVertexBuffer[count++];
        vertex.colour = 0x00FFFFFFu |
                        (static_cast<uint32>(colourAlpha) << 24);
        vertex.pos = aPoints[i];
    }
    if (count < 2)
        return;

    RwRenderStateSet(static_cast<RwRenderState>(12),
                     reinterpret_cast<void*>(1));
    RwRenderStateSet(static_cast<RwRenderState>(10),
                     reinterpret_cast<void*>(5));
    RwRenderStateSet(static_cast<RwRenderState>(11),
                     reinterpret_cast<void*>(6));
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    if (RwIm3DTransform(TempVertexBuffer,
                        static_cast<uint32>(count), nullptr,
                        0x18)) {
        RwIm3DRenderIndexedPrimitive(
            static_cast<RwPrimitiveType>(1), TrailIndices,
            count * 2 - 2);
        RwIm3DEnd(); // tail call in the original
    }
}

// 0x6CA734 — slot 0 is the newest point. It is replaced in
// place (timestamp untouched) until it is 2001 ms old;
// only then does the whole trail shift one slot older.
void CPlaneTrail::RegisterPoint(CVector point) {
    const uint32 added = aTimeWhenAdded[0];
    if (added != 0 &&
        CTimer::m_snTimeInMilliseconds - added < 2001u) {
        aPoints[0] = point; // time NOT refreshed (quirk)
        return;
    }
    if (added != 0) {
        for (int32 i = 15; i >= 1; i--) {
            aPoints[i] = aPoints[i - 1];
            aTimeWhenAdded[i] = aTimeWhenAdded[i - 1];
        }
    }
    aPoints[0] = point;
    aTimeWhenAdded[0] = CTimer::m_snTimeInMilliseconds;
}
