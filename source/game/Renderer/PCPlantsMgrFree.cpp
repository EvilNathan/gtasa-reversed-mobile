// PCPlantsMgrFree -- reimplemented from the arm64
// disassembly of the locked target (0x232E00, 0x232E04,
// 0x38FE84). Reversed, NOT verified on device.

#include "PCPlantsMgrFree.h"

#include <cmath>

// 0x232E00 / 0x232E04 (decl PC_PlantsMgr.cpp:84 / :89).
// Compiler-generated array dtors for this TU's static
// arrays; both are a bare ret (element dtors are empty,
// argument ignored). _GLOBAL__sub_I_PC_PlantsMgr.cpp
// (0x232E08, library scope, not part of this batch)
// registers both with __cxa_atexit(dtor, nullptr,
// __dso_handle) and constructs CPlantMgr::m_AmbientColor
// as CRGBA(255, 255, 255, 255) (TERAMATI relocations).
// Which arrays the dtors belong to is BELUM TERBUKTI; the
// observable behaviour is empty. `used` keeps the local
// symbols, as in the original.
__attribute__((used)) static void CxxGlobalArrayDtor()
    asm("__cxx_global_array_dtor.PCPlantsMgrFree");
static void CxxGlobalArrayDtor() {}
__attribute__((used)) static void CxxGlobalArrayDtor3()
    asm("__cxx_global_array_dtor.3.PCPlantsMgrFree");
static void CxxGlobalArrayDtor3() {}

// 0x38FE84, size 184, decl PC_PlantsMgr.cpp:625. Call
// order TERAMATI: CEntity::GetColModel (PLT 0x224040),
// then operator*(CMatrix, CVector) (PLT 0x2272A0) on the
// matrix path or TransformPoint(RwV3d&, CSimpleTransform,
// RwV3d) (PLT 0x223900) on the simple-transform path;
// fsqrt, fcmp/fcsel gt for the radius subtraction.
float _CalcDistanceSqrToEntity(CEntity* entity,
                               const CVector& cameraPos) {
    CColModel& colModel = entity->GetColModel();
    CVector worldCentre;
    if (entity->m_pMat) {
        // Centre copied to the stack before the call
        // (TERAMATI: ldr/str pair at 0x38FEB4..0x38FEC8).
        CVector centre = colModel.m_sphereBound.m_vecCentre;
        worldCentre = *entity->m_pMat * centre;
    } else {
        // Centre passed in place as RwV3d (same x/y/z
        // layout, pointer is CColModel +0x18, TERAMATI).
        RwV3d out;
        TransformPoint(
            out, entity->m_transform,
            reinterpret_cast<const RwV3d&>(
                colModel.m_sphereBound.m_vecCentre));
        worldCentre = CVector(out.x, out.y, out.z);
    }
    float dx = cameraPos.x - worldCentre.x;
    float dy = cameraPos.y - worldCentre.y;
    float dz = cameraPos.z - worldCentre.z;
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    float radius = colModel.m_sphereBound.m_fRadius;
    if (dist > radius)
        dist -= radius;
    return dist * dist;
}
