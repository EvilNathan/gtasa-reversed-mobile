#include "FileLoaderFree.h"

#include <cstdlib>
#include <cstring>

#include "../Animation/RpAnimBlend.h" // RpAtomic (0xA8) / RwFrame
                                      // (0xC8) / RpClump (0x60),
                                      // DWARF layouts, reused

// FileLoaderFree — reimplemented from the arm64 disassembly of
// the locked target build (SHA-256 12527bfd...c6af11),
// functions at 0x4D022C, 0x4D06D0, 0x4D1ED4..0x4D1EF4,
// 0x4D1F64 and 0x4D2674. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Quirks are kept as-is and noted where they look
// like original bugs. PLT callees resolved via .rela.plt GOT
// entries (TERAMATI): strlen/strncpy/strcpy/malloc and the
// three RenderWare calls below (all already reversed in the
// ledger, baclump.cpp).

// RenderWare externals (mangled names TERAMATI). Return values
// of SetFrame/AddAtomic are discarded by the original.
RpAtomic* RpAtomicClone(RpAtomic* atomic); // _Z13RpAtomicCloneP8RpAtomic @ 0x2BA76C
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic,
                           RwFrame* frame); // _Z16RpAtomicSetFrameP8RpAtomicP7RwFrame @ 0x2BA5C8
RpClump* RpClumpAddAtomic(RpClump* clump,
                          RpAtomic* atomic); // _Z16RpClumpAddAtomicP7RpClumpP8RpAtomic @ 0x2BA680

namespace {

// Views over the canonical RpAtomic/RwFrame for the two
// pointers ClumpAtomicCloneAndAttach touches. The canonical
// structs pad these regions out (RpAtomic geometry at 0x30,
// RwFrame modelling at 0x20); offsets here are TERAMATI in the
// disassembly (ldr [atomic,#0x8], ldr [frame,#0xC0]), the
// member names INFERENSI (object.frame / frame child).
struct RpAtomicFrameView {
    uint8 pad00[0x8];
    RwFrame* frame; // 0x08
};
VALIDATE_OFFSET(RpAtomicFrameView, frame, 0x8);

struct RwFrameChildView {
    uint8 pad00[0xC0];
    RwFrame* child; // 0xC0, last field of the 0xC8 RwFrame
};
VALIDATE_SIZE(RwFrameChildView, 0xC8);
VALIDATE_OFFSET(RwFrameChildView, child, 0xC0);

CollisionVector* CollisionVectorFixup(CompressedVector* vectors,
                                      int32 count, float scale) {
    // malloc unconditionally, size sign-extended count*12
    // (smull + PLT malloc, TERAMATI); no null checks.
    CollisionVector* ret = static_cast<CollisionVector*>(
        std::malloc(static_cast<std::size_t>(count) *
                    sizeof(CollisionVector)));
    for (int32 i = 0; i < count; i++) {
        ret[i].x = static_cast<float>(vectors[i].x) * scale;
        ret[i].y = static_cast<float>(vectors[i].y) * scale;
        ret[i].z = static_cast<float>(vectors[i].z) * scale;
    }
    return ret;
}

} // namespace

// 0x4D022C. Branch structure literal from the disassembly:
// "_dam" is tested first (case-sensitive), then "_l0" with
// the (c | 0x20) == 'l' fold; anything else is a plain copy.
// No length check: len < 4 indexes before `name` (quirk).
void GetNameAndDamage(const char* name, char* outName,
                      bool& damaged) {
    const int32 len = static_cast<int32>(std::strlen(name));
    if (name[len - 4] == '_' && name[len - 3] == 'd' &&
        name[len - 2] == 'a' && name[len - 1] == 'm') {
        damaged = true;
        std::strncpy(outName, name,
                     static_cast<std::size_t>(len - 4));
        outName[len - 4] = '\0';
    } else if (name[len - 3] == '_' &&
               (static_cast<uint8>(name[len - 2]) | 0x20) ==
                   'l' &&
               name[len - 1] == '0') {
        damaged = false;
        std::strncpy(outName, name,
                     static_cast<std::size_t>(len - 3));
        outName[len - 3] = '\0';
    } else {
        damaged = false;
        std::strcpy(outName, name);
    }
}

// 0x4D06D0, file-static in the original; asm label keeps the
// _ZL mangling with global binding (see header note). The
// clone gets the child frame of the original's frame, is
// added to the clump passed in `data`, and the ORIGINAL
// atomic is returned (callback convention, TERAMATI).
RpAtomic* ClumpAtomicCloneAndAttach(RpAtomic* atomic, void* data)
    asm("_ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv");
RpAtomic* ClumpAtomicCloneAndAttach(RpAtomic* atomic, void* data) {
    RpAtomic* clone = RpAtomicClone(atomic);
    RwFrame* frame =
        reinterpret_cast<RpAtomicFrameView*>(atomic)->frame;
    RpAtomicSetFrame(
        clone,
        reinterpret_cast<RwFrameChildView*>(frame)->child);
    RpClumpAddAtomic(static_cast<RpClump*>(data), clone);
    return atomic;
}

// 0x4D1ED4..0x4D1EEC: seven empty instantiations (single
// `ret` each, TERAMATI).
template <typename T>
void SwapEndianness(T*) {}
template void SwapEndianness<CColSphere>(CColSphere*);
template void SwapEndianness<CColBox>(CColBox*);
template void SwapEndianness<CColLine>(CColLine*);
template void SwapEndianness<CColTriangle>(CColTriangle*);
template void
SwapEndianness<CSerializedColTriangle>(CSerializedColTriangle*);
template void SwapEndianness<CSerializedColTrianglePlane>(
    CSerializedColTrianglePlane*);
template void SwapEndianness<CColModelSection>(CColModelSection*);

// 0x4D1EF0: empty (single `ret`, TERAMATI).
void SwapModelEndianness(CColModel&) {}

// 0x4D1F64: scale 1/128 (bits 0x3C000000, TERAMATI in both
// the NEON and scalar paths).
CollisionVector* TranslationCollisionVectorFixup(
    CompressedVector* vectors, int32 count) {
    return CollisionVectorFixup(vectors, count, 0.0078125f);
}

// 0x4D2674: scale 1/4096 (bits 0x39800000, TERAMATI).
CollisionVector* NormalCollisionVectorFixup(
    CompressedVector* vectors, int32 count) {
    return CollisionVectorFixup(vectors, count,
                                0.000244140625f);
}
