// SpecialFxFree bodies, reversed from the arm64
// disassembly of the locked target (see SpecialFxFree.h).
// Status: reversed, NOT verified on device. TERAMATI
// unless marked otherwise.
//
// Canonical headers reused: MotionBlurStreaks.h
// (CRegisteredMotionBlurStreak), Mirrors.h
// (RxObjSpace3DVertex). RenderWare / visibility externals
// are bound by their original mangled names (asm labels,
// pattern from BulletTraces.cpp / Marker3d.cpp).

#include "SpecialFxFree.h"

// ---- externals (asm-label = original mangled name) -----
void ext_LittleTest() asm("_Z10LittleTestv"); // 0x4E0224
enum RwPrimitiveType : int32; // 3 at the call site here
void* ext_RwIm3DTransform(RxObjSpace3DVertex* vertices,
                          uint32 numVertices, void* matrix,
                          uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 ext_RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                       uint16* indices,
                                       int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 ext_RwIm3DEnd() asm("_Z9RwIm3DEndv");
// CVisibilityPlugins::GetModelInfo (0x6F9C80) returns
// CBaseModelInfo*; CBaseModelInfo::RemoveRef is 0x45B53C.
// Pointer-only here, so void* spellings (same mangling via
// the asm labels).
void* ext_GetModelInfo(void* atomic)
    asm("_ZN18CVisibilityPlugins12GetModelInfoEP8RpAtomic");
void ext_RemoveRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo9RemoveRefEv");
void* ext_RpClumpForAllAtomics(void* clump, void* callback,
                               void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");

namespace {

// bUpdated is copied/tested as raw bytes in the original
// (ldrb/strb, or+and #0xff), so a stored byte other than
// 0/1 is observable (quirk, same as MotionBlurStreaks.cpp).
uint8& updatedByte(CRegisteredMotionBlurStreak& streak,
                   int i) {
    return reinterpret_cast<uint8*>(&streak.bUpdated[i])[0];
}

} // namespace

// 0x6E6724. Both endpoint histories shift one step older,
// bUpdated ages the same way with bUpdated[0] cleared, and
// if neither of the two younger bytes was set the streak
// expires (id = 0) -- after the shift. No id check: a free
// streak is shifted/aged too (quirk; the copy inlined in
// CMotionBlurStreaks::Update guards on id, this one does
// not).
void CRegisteredMotionBlurStreak::Update() {
    aPosition1[2] = aPosition1[1];
    aPosition1[1] = aPosition1[0];
    aPosition2[2] = aPosition2[1];
    aPosition2[1] = aPosition2[0];
    const uint8 wasUpdated0 = updatedByte(*this, 0);
    const uint8 wasUpdated1 = updatedByte(*this, 1);
    updatedByte(*this, 2) = wasUpdated1;
    updatedByte(*this, 1) = wasUpdated0;
    updatedByte(*this, 0) = 0;
    if (!((wasUpdated0 | wasUpdated1) & 0xFF))
        id = 0;
}

// 0x6E6790. Segment i (i = 0, 1) is the quad
// aPosition1[i], aPosition2[i], aPosition1[i+1],
// aPosition2[i+1] in StreakVertices[0..3], drawn only
// while bUpdated[i] and bUpdated[i+1] are both nonzero.
// The fade base starts at 170 and drops by 85 per segment
// whether drawn or not (quirk): the younger vertex pair
// gets alpha trunc(((base + 85) / 3 * colour.a) / 255.0f)
// and the older pair trunc(((base / 3) * colour.a) /
// 255.0f), integer division by 3 first (the umull by
// 0xAAAAAAAB >> 33 in the original), then a float divide
// by 255.0f (.rodata 0x70BE58) truncated toward zero. For
// colour.a = 255 the alphas are 85/56 (segment 0) and
// 56/28 (segment 1). Colour r/g/b are copied verbatim;
// vertex normal/UV are never written (stale, quirk).
// LittleTest runs once per drawn segment before the
// transform; a null transform skips both the primitive
// and RwIm3DEnd (quirk). Primitive type 3 and transform
// flags 1 are TERAMATI values (names INFERENSI).
void CRegisteredMotionBlurStreak::Render() {
    int32 fade = 170;
    for (int i = 0; i < 2; i++) {
        if (updatedByte(*this, i) &&
            updatedByte(*this, i + 1)) {
            const int32 alphaNear = static_cast<int32>(
                static_cast<float>((fade + 85) / 3 *
                                   colour.a) /
                255.0f);
            const int32 alphaFar = static_cast<int32>(
                static_cast<float>(fade / 3 * colour.a) /
                255.0f);
            const uint32 rgb = uint32(colour.r) |
                               (uint32(colour.g) << 8) |
                               (uint32(colour.b) << 16);
            StreakVertices[0].colour =
                rgb | (uint32(alphaNear) << 24);
            StreakVertices[1].colour =
                rgb | (uint32(alphaNear) << 24);
            StreakVertices[2].colour =
                rgb | (uint32(alphaFar) << 24);
            StreakVertices[3].colour =
                rgb | (uint32(alphaFar) << 24);
            StreakVertices[0].pos = aPosition1[i];
            StreakVertices[1].pos = aPosition2[i];
            StreakVertices[2].pos = aPosition1[i + 1];
            StreakVertices[3].pos = aPosition2[i + 1];
            ext_LittleTest();
            if (ext_RwIm3DTransform(StreakVertices, 4,
                                    nullptr, 1)) {
                ext_RwIm3DRenderIndexedPrimitive(
                    static_cast<RwPrimitiveType>(3),
                    StreakIndexList, 12);
                ext_RwIm3DEnd();
            }
        }
        fade -= 85;
    }
}

// 0x6E72D8. No null check on data (quirk); returning the
// atomic keeps RpClumpForAllAtomics walking, so the last
// atomic wins.
RpAtomic* MarkerAtomicCB(RpAtomic* atomic, void* data) {
    *static_cast<RpAtomic**>(data) = atomic;
    return atomic;
}

// 0x6E7930. data is ignored; the model info pointer is
// dereferenced by RemoveRef with no null check (quirk).
RpAtomic* RemoveRefsCB(RpAtomic* atomic, void* /*data*/) {
    ext_RemoveRef(ext_GetModelInfo(atomic));
    return atomic;
}

// 0x6E7958. Tail call in the original; the
// RpClumpForAllAtomics result is discarded.
void RemoveRefsForAtomic(RpClump* clump) {
    ext_RpClumpForAllAtomics(
        clump, reinterpret_cast<void*>(&RemoveRefsCB),
        nullptr);
}
