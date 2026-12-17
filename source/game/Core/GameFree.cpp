#include "GameFree.h"

#include "../Collision/ColModel.h"      // CColModel/CCollisionData
#include "../Core/Entity.h"             // CEntity
#include "../Core/MemoryMgr.h"          // CMemoryMgr::MoveMemory
#include "../ModelInfo/BaseModelInfo.h" // CBase/CAtomicModelInfo

// GameFree — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...c6af11), functions at
// 0x4D673C..0x4D6AF4. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Quirks are kept as-is and noted in GameFree.h.
//
// Canonical headers are reused for CColModel/CCollisionData,
// CEntity and CBase/CAtomicModelInfo. RpGeometry/RpAtomic keep
// minimal local views: the canonical layouts live in
// Peds/ClothesBuilder.h, which cannot be included next to
// BaseModelInfo.h (both define RwV3d — TERAMATI by trial
// compile). CModelInfo is declared minimally for
// ms_modelInfoPtrs (ModelInfo/ModelInfo.h pulls in the vehicle/
// ped model headers); the symbol is the original either way.
// Dedupe is the coordinator's.

namespace {

// RpGeometry view (bageomet.h:145, size 0xA8; canonical copy in
// Peds/ClothesBuilder.h). Only the fields MoveGeometryMemory
// rebases are named.
struct RpGeometryView {
    uint8 pad00[0x38];
    void* triangles;    // 0x38
    void* preLitLum;    // 0x40
    void* texCoords[8]; // 0x48
    uint8 pad88[0xA0 - 0x88];
    void* morphTarget;  // 0xA0, RpMorphTarget*
};
VALIDATE_SIZE(RpGeometryView, 0xA8);
VALIDATE_OFFSET(RpGeometryView, triangles, 0x38);
VALIDATE_OFFSET(RpGeometryView, preLitLum, 0x40);
VALIDATE_OFFSET(RpGeometryView, texCoords, 0x48);
VALIDATE_OFFSET(RpGeometryView, morphTarget, 0xA0);

// RpMorphTarget view (size 0x28); only parentGeom is written.
struct RpMorphTargetView {
    RpGeometry* parentGeom; // 0x00
    uint8 pad08[0x28 - 0x08];
};
VALIDATE_SIZE(RpMorphTargetView, 0x28);
VALIDATE_OFFSET(RpMorphTargetView, parentGeom, 0x0);

// RpAtomic view (size 0xA8); only geometry is touched.
struct RpAtomicView {
    uint8 pad00[0x30];
    RpGeometry* geometry; // 0x30
    uint8 pad38[0xA8 - 0x38];
};
VALIDATE_SIZE(RpAtomicView, 0xA8);
VALIDATE_OFFSET(RpAtomicView, geometry, 0x30);

// The original rebases with `add x9, x9, w8, sxtw`: the delta
// is truncated to 32 bits and sign-extended before adding.
template <typename T>
void Rebase(T*& ptr, int32 delta) {
    if (ptr != nullptr)
        ptr = reinterpret_cast<T*>(
            reinterpret_cast<uintptr_t>(ptr) +
            static_cast<uintptr_t>(static_cast<int64>(delta)));
}

int32 Delta32(const void* moved, const void* original) {
    return static_cast<int32>(reinterpret_cast<uintptr_t>(moved) -
                              reinterpret_cast<uintptr_t>(original));
}

} // namespace

// Original file static (Game.cpp:2142, 0xBC2470), defined under
// its original symbol so the coordinator can drop Game.cpp's
// anonymous-namespace copy and share this one. Non-static here
// (same practice as Cam.cpp's file statics) so that sharing and
// the host test can reach it; binding differs from the original
// local symbol, the name does not.
int32 gNumMemMoved asm("_ZL12gNumMemMoved") = 0;

// CModelInfo::ms_modelInfoPtrs (0xB666E0); see header note.
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};

// 0x4D673C
bool MoveMem(void** ptr) {
    if (*ptr == nullptr)
        return false;
    ++gNumMemMoved;
    void* moved = CMemoryMgr::MoveMemory(*ptr);
    if (moved == *ptr)
        return false;
    *ptr = moved;
    return true;
}

// 0x4D6790
bool MoveColModelMemory(CColModel& model, bool stopAfterFirstMove) {
    CCollisionData* data = model.m_pColData;
    if (data == nullptr)
        return false;
    if (model.m_useSingleAlloc) {
        // Bare MoveMemory: no gNumMemMoved++ on this path.
        CCollisionData* moved = static_cast<CCollisionData*>(
            CMemoryMgr::MoveMemory(data));
        if (moved != data) {
            model.m_pColData = moved;
            const int32 delta = Delta32(moved, data);
            Rebase(moved->m_pSphereArray, delta);
            Rebase(moved->m_pBoxArray, delta);
            Rebase(moved->m_pLineArray, delta);
            Rebase(moved->m_pTriCompressedVectorArray, delta);
            Rebase(moved->m_pTriangleArray, delta);
            if (moved->m_pTrianglePlaneArray != nullptr) {
                // CLink<CCollisionData*> item lives at +0x00.
                *reinterpret_cast<CCollisionData**>(
                    moved->GetLinkPtr()) = moved;
            }
            data = moved;
            if (stopAfterFirstMove)
                return true;
        }
    } else {
        // Order TERAMATI: spheres, lines/disks, boxes, triangle
        // vertices, triangles.
        if (MoveMem(reinterpret_cast<void**>(
                &data->m_pSphereArray)) &&
            stopAfterFirstMove)
            return true;
        if (MoveMem(reinterpret_cast<void**>(
                &data->m_pLineArray)) &&
            stopAfterFirstMove)
            return true;
        if (MoveMem(reinterpret_cast<void**>(&data->m_pBoxArray)) &&
            stopAfterFirstMove)
            return true;
        if (MoveMem(reinterpret_cast<void**>(
                &data->m_pTriCompressedVectorArray)) &&
            stopAfterFirstMove)
            return true;
        if (MoveMem(reinterpret_cast<void**>(
                &data->m_pTriangleArray)) &&
            stopAfterFirstMove)
            return true;
    }
    return MoveMem(reinterpret_cast<void**>(
               &data->m_pTrianglePlaneArray)) &&
           stopAfterFirstMove;
}

// 0x4D6990
RpGeometry* MoveGeometryMemory(RpGeometry* geometry) {
    // Bare MoveMemory: no null check, no gNumMemMoved++.
    RpGeometry* moved = static_cast<RpGeometry*>(
        CMemoryMgr::MoveMemory(geometry));
    if (moved == geometry)
        return nullptr;
    const int32 delta = Delta32(moved, geometry);
    RpGeometryView* view =
        reinterpret_cast<RpGeometryView*>(moved);
    Rebase(view->triangles, delta);
    Rebase(view->preLitLum, delta);
    Rebase(view->texCoords[0], delta);
    Rebase(view->texCoords[1], delta);
    // texCoords[2..7] deliberately not rebased (original).
    reinterpret_cast<RpMorphTargetView*>(view->morphTarget)
        ->parentGeom = moved;
    return moved;
}

// 0x4D6A08
bool TidyUpModelInfo2(CEntity* entity, bool stopAfterFirstMove) {
    CBaseModelInfo* modelInfo =
        CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex];
    CAtomicModelInfo* atomicInfo =
        modelInfo->AsAtomicModelInfoPtr();
    if (atomicInfo == nullptr)
        return false;
    if (atomicInfo->m_numRefs > 1)
        return false;
    RpAtomicView* modelAtomic = reinterpret_cast<RpAtomicView*>(
        atomicInfo->m_pRwObject);
    RpAtomicView* entityAtomic = reinterpret_cast<RpAtomicView*>(
        entity->m_pRwObject);
    RpGeometry* moved =
        MoveGeometryMemory(modelAtomic->geometry);
    if (moved == nullptr)
        return false;
    if (entityAtomic->geometry != modelAtomic->geometry) {
        modelAtomic->geometry = moved;
    } else {
        entityAtomic->geometry = moved;
        modelAtomic->geometry = moved;
    }
    return stopAfterFirstMove;
}
