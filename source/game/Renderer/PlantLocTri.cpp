// CPlantLocTri::Add / ::Release — reimplemented from the arm64
// disassembly of the locked target (Release 0x390888, Add
// 0x390994). Reversed, NOT verified on device. All offsets and
// constants TERAMATI unless marked otherwise.

#include "PlantLocTri.h"

#include <cmath>
#include <cstdlib>

#include "../Maths/Maths.h" // CrossProduct (0x538EC4)
#include "PlantMgr.h"       // CPlantMgr list heads (canonical)

// Layout-only view of CPlantSurfProp (PlantSurfPropMgr.h:85,
// size 0x7C, canonical in Renderer/PlantSurfPropMgr.h, which
// cannot be included here — see PlantLocTri.h). Only the fields
// Add/Release read: m_nPlantSlotID at 0x00 and each plant
// data's m_fDensity at 0x04 + i*0x28 + 0x1C.
struct PlantDataView {
    uint8 m_pad[0x1C];
    float m_fDensity; // 0x1C
    uint8 m_pad2[0x8];
};
VALIDATE_SIZE(PlantDataView, 0x28);
VALIDATE_OFFSET(PlantDataView, m_fDensity, 0x1C);

struct SurfPropView {
    uint16 m_nPlantSlotID; // 0x00
    uint8 m_pad[0x2];
    PlantDataView m_PlantData[3]; // 0x04
};
VALIDATE_SIZE(SurfPropView, 0x7C);
VALIDATE_OFFSET(SurfPropView, m_nPlantSlotID, 0x0);
VALIDATE_OFFSET(SurfPropView, m_PlantData, 0x4);

namespace {

// Unlink tri from its list. assumedHead is only written when
// tri has no predecessor — the original overwrites that head
// pointer without checking it points at tri (quirk TERAMATI).
void unlinkTri(CPlantLocTri* tri, CPlantLocTri** assumedHead) {
    CPlantLocTri* next = tri->m_pNextTri;
    CPlantLocTri* prev = tri->m_pPrevTri;
    if (prev) {
        if (next)
            next->m_pPrevTri = prev;
        prev->m_pNextTri = next;
    } else {
        *assumedHead = next;
        if (next)
            next->m_pPrevTri = nullptr;
    }
}

void pushTri(CPlantLocTri* tri, CPlantLocTri** head) {
    tri->m_pNextTri = *head;
    tri->m_pPrevTri = nullptr;
    *head = tri;
    if (tri->m_pNextTri)
        tri->m_pNextTri->m_pPrevTri = tri;
}

// fcvtzs: truncate toward zero, saturating on overflow and
// mapping NaN to 0 (TERAMATI instruction choice).
int32 truncToInt32(float value) {
    if (!(value == value))
        return 0;
    if (value >= 2147483648.0f)
        return INT32_MAX;
    if (value < -2147483648.0f)
        return INT32_MIN;
    return static_cast<int32>(value);
}

} // namespace

// CPlantSurfPropMgr::GetSurfProperties (0x6C0880, reversed in
// PlantSurfPropMgr.cpp); nullptr for surfaceType > 177 or an
// unallocated slot.
SurfPropView* ext_getSurfProperties(uint16 surfaceType)
    asm("_ZN17CPlantSurfPropMgr17GetSurfPropertiesEt");

void PlantLocTriRelease(CPlantLocTri* tri) {
    tri->m_nMaxNumPlants[2] = 0;
    tri->m_nMaxNumPlants[0] = 0;
    tri->m_nMaxNumPlants[1] = 0;
    if (tri->m_createdObjects)
        g_procObjMan.ProcessTriangleRemoved(tri);
    // The flag byte is re-read after ProcessTriangleRemoved.
    if (!tri->m_createsPlants && tri->m_createsObjects) {
        // Objects-only triangles live on close list 3 and are
        // marked 0xFE; no surface-property lookup (TERAMATI).
        unlinkTri(tri, tri->m_pPrevTri
                           ? nullptr
                           : &CPlantMgr::m_CloseLocTriListHead[3]);
        pushTri(tri, &CPlantMgr::m_UnusedLocTriListHead);
        tri->m_nSurfaceType = 0xFE;
    } else {
        SurfPropView* prop = ext_getSurfProperties(tri->m_nSurfaceType);
        // prop is dereferenced only for a head triangle; a null
        // prop with a predecessor is harmless (quirk TERAMATI).
        unlinkTri(tri, tri->m_pPrevTri
                           ? nullptr
                           : &CPlantMgr::m_CloseLocTriListHead
                                 [prop->m_nPlantSlotID]);
        pushTri(tri, &CPlantMgr::m_UnusedLocTriListHead);
        tri->m_nSurfaceType = 0xFF;
    }
    tri->m_createsPlants = 0;
    tri->m_createsObjects = 0;
    tri->m_createdObjects = 0;
    // m_pad, m_nLighting, vertices, centre, radius and seeds
    // are left untouched (TERAMATI).
}

CPlantLocTri* PlantLocTriAdd(CPlantLocTri* tri, const RwV3d& v1,
                             const RwV3d& v2, const RwV3d& v3,
                             uint8 surfaceType, uint8 lighting,
                             bool8 createsPlants, bool8 createsObjects) {
    tri->m_V1 = CVector(v1.x, v1.y, v1.z);
    tri->m_V2 = CVector(v2.x, v2.y, v2.z);
    tri->m_V3 = CVector(v3.x, v3.y, v3.z);
    // Only bit 0 of each flag survives; m_createdObjects is
    // cleared and m_pad preserved (TERAMATI).
    uint8 bits = static_cast<uint8>((createsPlants & 1) |
                                    ((createsObjects & 1) << 1));
    tri->m_createsPlants = bits & 1;
    tri->m_createsObjects = (bits >> 1) & 1;
    tri->m_createdObjects = 0;
    tri->m_nLighting = lighting;
    tri->m_nSurfaceType = surfaceType;

    const float third = 0.3333333432674408f; // .rodata 0x73E79C
    tri->m_Center = CVector(((v1.x + v2.x) + v3.x) * third,
                            ((v1.y + v2.y) + v3.y) * third,
                            ((v1.z + v2.z) + v3.z) * third);
    float dx = tri->m_Center.x - tri->m_V1.x;
    float dy = tri->m_Center.y - tri->m_V1.y;
    float dz = tri->m_Center.z - tri->m_V1.z;
    tri->m_SphereRadius =
        std::sqrt(dx * dx + dy * dy + dz * dz) * 1.75f;

    if (bits == 2) {
        // Objects-only: no surface properties, close list 3,
        // seeds/counts left stale (TERAMATI).
        unlinkTri(tri, &CPlantMgr::m_UnusedLocTriListHead);
        pushTri(tri, &CPlantMgr::m_CloseLocTriListHead[3]);
        return tri;
    }

    SurfPropView* prop = ext_getSurfProperties(surfaceType);
    if (!prop)
        return nullptr; // tri stays in the unused list, mutated

    CVector edge1(tri->m_V2.x - tri->m_V1.x, tri->m_V2.y - tri->m_V1.y,
                  tri->m_V2.z - tri->m_V1.z);
    CVector edge2(tri->m_V3.x - tri->m_V1.x, tri->m_V3.y - tri->m_V1.y,
                  tri->m_V3.z - tri->m_V1.z);
    CVector cross = CrossProduct(edge1, edge2);
    float area = std::sqrt(cross.y * cross.y + cross.x * cross.x +
                           cross.z * cross.z) *
                 0.5f;

    int32 counts[3];
    for (int32 i = 0; i < 3; i++)
        counts[i] = truncToInt32(prop->m_PlantData[i].m_fDensity * area);
    // 32-bit wrapping sum, as in the original cmn (TERAMATI).
    uint32 total = static_cast<uint32>(counts[0]) +
                   static_cast<uint32>(counts[1]) +
                   static_cast<uint32>(counts[2]);
    if (total == 0) {
        if (!tri->m_createsObjects)
            return nullptr; // still unused, seeds/counts stale
        // Plants+objects with no plants: demote to objects-only.
        tri->m_createsPlants = 0;
        unlinkTri(tri, &CPlantMgr::m_UnusedLocTriListHead);
        pushTri(tri, &CPlantMgr::m_CloseLocTriListHead[3]);
        return tri;
    }

    for (int32 i = 0; i < 3; i++)
        tri->m_Seed[i] =
            static_cast<float>(std::rand()) * 4.656612873077393e-10f;
    for (int32 i = 0; i < 3; i++)
        tri->m_nMaxNumPlants[i] = static_cast<uint16>(counts[i]);

    uint16 slot = prop->m_nPlantSlotID;
    unlinkTri(tri, &CPlantMgr::m_UnusedLocTriListHead);
    // Slot id indexes the 4 close lists unchecked (TERAMATI).
    pushTri(tri, &CPlantMgr::m_CloseLocTriListHead[slot]);
    return tri;
}
