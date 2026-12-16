// CPedPlacement reimplementation from the arm64 disassembly
// of the locked target build. Status: reversed, NOT verified
// on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Already-reversed externals reached via asm labels with the
// original mangled names: CWorld::{FindObjectsKindaColliding
// 0x50DD40, TestSphereAgainstWorld 0x50FC18,
// ProcessVerticalLine 0x50A700}, CCollision::ProcessColModels
// 0x39F854, and CModelInfo::ms_modelInfoPtrs 0xB666E0
// (col model pointer at modelInfo+0x30). Canonical headers
// supply CVector/CEntity/CColPoint layouts; CPed/CVehicle
// headers are not included (their stand-in CPhysical copies
// conflict), so the few ped/vehicle fields are read at their
// TERAMATI offsets: matrix +0x18 (pos at matrix+0x30, else
// inline pos +0x8, via CEntity::GetPosition), model index
// int16 +0x32 (CEntity::m_nModelIndex), vehicle flags byte
// +0x569 bit 2 (CVehicleFlags bIsBig, name INFERENSI from
// Vehicles/Vehicle.h), m_vehicleType int32 +0x738.
//
// Quirks kept:
// - IsPositionClearForPed: only radius == -1.0f exactly is
//   replaced (0.75f) and only maxEntities == -1 (becomes 2);
//   the count local is int16 and the return is count == 0,
//   so a negative count also reads "not clear". Buildings
//   and dummies are never checked.
// - IsPositionClearOfCars(CPed): a sphere hit is returned
//   WITHOUT the col-model test when the vehicle is a plain
//   car (m_vehicleType == 0) that is not big; the precise
//   test runs only for other vehicle types or big vehicles,
//   and then a zero ProcessColModels result clears the hit.
//   The ped matrix pointer is passed as-is (nullptr if the
//   ped has no matrix allocated — no AllocateMatrix call).
// - FindZCoorForPed: second probe is offset +0.1f in BOTH x
//   and y; a missed probe contributes -100.0f to the max; the
//   result must be strictly > -99.0f (NaN also fails) before
//   pos->z = hitZ + 1.0f. Probe start z is pos->z + 0.5f but
//   the line end is pos->z - 100.0f (absolute, not relative
//   to the start). Buildings/vehicles/dummies checked, peds
//   and objects not.

#include "PedPlacement.h"

#include "../Collision/ColPrimitives.h" // CColPoint
#include "../Core/Entity.h"             // CEntity, CMatrix
#include "../Core/Vector.h"             // CVector

#include <cmath>
#include <cstddef>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

class CColModel;
class CStoredCollPoly;

EXT(void, ext_FindObjectsKindaColliding,
    "_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPs"
    "sPP7CEntitybbbbb",
    (const CVector&, float, bool, int16*, int16, CEntity**,
     bool, bool, bool, bool, bool));
EXT(CEntity*, ext_TestSphereAgainstWorld,
    "_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntity"
    "bbbbbb",
    (CVector, float, CEntity*, bool, bool, bool, bool, bool,
     bool));
EXT(bool, ext_ProcessVerticalLine,
    "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
    "RP7CEntitybbbbbbP15CStoredCollPoly",
    (const CVector&, float, CColPoint&, CEntity*&, bool, bool,
     bool, bool, bool, bool, CStoredCollPoly*));
EXT(int32, ext_ProcessColModels,
    "_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModel"
    "S2_S4_P9CColPointS6_Pfb",
    (const CMatrix&, CColModel&, const CMatrix&, CColModel&,
     CColPoint*, CColPoint*, float*, bool));
extern void* ext_msModelInfoPtrs[]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");

namespace {

// aTempPedColPts in the original (file-local, 0xC8C354,
// 0x580 bytes = 32 CColPoints, TERAMATI from nm size).
CColPoint aTempPedColPts[32];

CColModel& colModelOf(const CEntity* entity) {
    void* modelInfo = ext_msModelInfoPtrs[entity->m_nModelIndex];
    return *static_cast<CColModel*>(
        *reinterpret_cast<void**>(
            static_cast<char*>(modelInfo) + 0x30));
}

} // namespace

bool CPedPlacement::IsPositionClearForPed(const CVector& pos,
                                          float radius,
                                          int32 maxEntities,
                                          CEntity** entities,
                                          uint8 checkVehicles,
                                          uint8 checkPeds,
                                          uint8 checkObjects) {
    if (radius == -1.0f)
        radius = 0.75f;
    int16 count = 0;
    ext_FindObjectsKindaColliding(
        pos, radius, true, &count,
        static_cast<int16>(maxEntities == -1 ? 2 : maxEntities),
        entities, false, checkVehicles != 0, checkPeds != 0,
        checkObjects != 0, false);
    return count == 0;
}

CEntity* CPedPlacement::IsPositionClearOfCars(
    const CVector* pos) {
    return ext_TestSphereAgainstWorld(*pos, 0.25f, nullptr,
                                      false, true, false, false,
                                      false, false);
}

CEntity* CPedPlacement::IsPositionClearOfCars(const CPed* ped) {
    const CEntity* pedEntity =
        reinterpret_cast<const CEntity*>(ped);
    CEntity* hit = ext_TestSphereAgainstWorld(
        pedEntity->GetPosition(), 0.25f, nullptr, false, true,
        false, false, false, false);
    if (!hit)
        return nullptr;
    const char* vehicle = reinterpret_cast<const char*>(hit);
    const int32 vehicleType =
        *reinterpret_cast<const int32*>(vehicle + 0x738);
    const bool isBig = (vehicle[0x569] & 0x04) != 0;
    if (vehicleType == 0 && !isBig)
        return hit;
    const int32 collisions = ext_ProcessColModels(
        *pedEntity->m_pMat, colModelOf(pedEntity), *hit->m_pMat,
        colModelOf(hit), aTempPedColPts, nullptr, nullptr,
        false);
    return collisions != 0 ? hit : nullptr;
}

bool CPedPlacement::FindZCoorForPed(CVector* pos) {
    CVector probe(pos->x, pos->y, pos->z + 0.5f);
    CColPoint colPoint;
    CEntity* entity = nullptr;
    const bool hit1 = ext_ProcessVerticalLine(
        probe, pos->z - 100.0f, colPoint, entity, true, true,
        false, false, true, false, nullptr);
    const float z1 = hit1 ? colPoint.m_vecPosition.z : -100.0f;
    probe.x += 0.1f;
    probe.y += 0.1f;
    const bool hit2 = ext_ProcessVerticalLine(
        probe, pos->z - 100.0f, colPoint, entity, true, true,
        false, false, true, false, nullptr);
    const float z2 = hit2 ? colPoint.m_vecPosition.z : -100.0f;
    const float z = std::fmax(z1, z2); // fmaxnm in original
    if (z > -99.0f) {
        pos->z = z + 1.0f;
        return true;
    }
    return false;
}
