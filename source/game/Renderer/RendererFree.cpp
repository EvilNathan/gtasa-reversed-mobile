#include "RendererFree.h"

#include "../Core/Entity.h" // CEntity::m_pRwObject (+0x20)
#include "RxOpenGLMeshInstanceData.h" // vertexBufferRef (+0x28)

#include <cmath>
#include <cstddef>
#include <cstring>

// Bodies from the arm64 disassembly at 0x4F50C0, 0x4F5104,
// 0x4F5DFC and 0x4F5E14 of the locked target (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Externals (PLT/GOT relocations TERAMATI):
// GetFirstAtomic(RpClump*) 0x6F5070 (Renderer/Handy.cpp,
// GOT 0x840C88) and emu_ArraysGetID(u_native) 0x250610
// (Renderer/ImplArrays.cpp, GOT 0x849440), declared here
// with asm labels because Handy.h/ImplArrays.h cannot be
// included next to Entity.h/RwVector.h (duplicate RwV3d /
// u_native definitions; dedupe at integration).

struct RpClump; // Peds/ClothesBuilder.h layout, incomplete here

void* ext_GetFirstAtomic(RpClump* clump)
    asm("_Z14GetFirstAtomicP7RpClump");
unsigned long long ext_emu_ArraysGetID(unsigned long long arrays)
    asm("_Z15emu_ArraysGetIDy");

// repEntry+0x5C == RwResEntry (0x30) + RxOpenGLResEntryHeader
// (0x04) + first mesh's vertexBufferRef (+0x28).
static_assert(0x30 + 0x04 +
                      offsetof(RxOpenGLMeshInstanceData,
                               vertexBufferRef) ==
                  0x5C,
              "first-mesh vertexBufferRef offset");

namespace {

template <typename T>
T& At(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

} // namespace

// 0x4F50C0
unsigned long long GetBufferID(CEntity* entity) {
    void* rwObject = entity->m_pRwObject; // +0x20, no null
                                          // check on entity
    if (!rwObject)
        return 0;
    void* atomic = rwObject;
    // RwObject::type (+0x00) == 1 is an atomic (INFERENSI:
    // rpATOMIC); anything else is treated as a clump. The
    // GetFirstAtomic result is NOT null-checked (quirk).
    if (At<uint8>(rwObject, 0x00) != 1)
        atomic = ext_GetFirstAtomic(
            reinterpret_cast<RpClump*>(rwObject));
    void* geometry = At<void*>(atomic, 0x30); // RpAtomic::
                                              // geometry
    if (!geometry)
        return 0;
    void* repEntry = At<void*>(geometry, 0x98); // RpGeometry::
                                                // repEntry
    if (!repEntry)
        return 0;
    // First mesh's vertexBufferRef at repEntry+0x5C,
    // unaligned (ldur); mesh count is not checked (quirk).
    unsigned long long vertexBufferRef;
    std::memcpy(&vertexBufferRef,
                reinterpret_cast<char*>(repEntry) + 0x5C,
                sizeof(vertexBufferRef));
    return ext_emu_ArraysGetID(vertexBufferRef);
}

// 0x4F5104
int sortLODs(const void* a, const void* b) {
    // Elements are CEntity* (qsort element size 8 at the
    // Core/Renderer.cpp call site); a is resolved before b.
    const unsigned long long idA =
        GetBufferID(*reinterpret_cast<CEntity* const*>(a));
    const unsigned long long idB =
        GetBufferID(*reinterpret_cast<CEntity* const*>(b));
    // cmp + cset lo + csinv ls, literally: -2 / -1 / 0,
    // never positive (quirk), unsigned comparison.
    // TERAMATI r17 A/B: equal ids return 0 in the original
    // (orig=0 rev=-1), so the equal arm is 0, not -1.
    if (idA < idB)
        return -2;
    if (idA == idB)
        return 0;
    return 0;
}

// 0x4F5DFC
float CalcNewDelta(RwV2d* a, RwV2d* b) {
    // Vector subtract b - a, then dx / dy; no zero guard,
    // so dy == 0 yields inf/NaN as in the original.
    return (b->x - a->x) / (b->y - a->y);
}

// 0x4F5E14
void LimitFrustumVector(CVector& vec, const CVector& base,
                        float limit) {
    // All fields are loaded before any store, so vec
    // aliasing base still computes (and yields NaN from
    // t = x/0, fma(inf, 0, base) — quirk kept).
    const float baseX = base.x;
    const float baseY = base.y;
    const float baseZ = base.z;
    const float dx = vec.x - baseX;
    const float dy = vec.y - baseY;
    const float dz = vec.z - baseZ;
    const float t = (limit - baseZ) / dz;
    // fmadd operand order as in the original; z is
    // recomputed, not stored as limit.
    vec.x = std::fma(t, dx, baseX);
    vec.y = std::fma(t, dy, baseY);
    vec.z = std::fma(dz, t, baseZ);
}
