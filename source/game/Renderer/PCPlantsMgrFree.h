#pragma once

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#include "../../core/Types.h"
#include "../Core/PlaceableFree.h" // TransformPoint (canonical)
#include "../Core/World.h"         // CEntity, CColModel (canonical)
#include "../Maths/Maths.h"        // operator*(CMatrix, CVector)
#pragma GCC diagnostic pop

// PCPlantsMgrFree -- the 3 remaining unmapped game-scope
// ledger symbols of original Pipes/PC_PlantsMgr.cpp:
// __cxx_global_array_dtor (0x232E00, size 4, DWARF decl
// PC_PlantsMgr.cpp:84), __cxx_global_array_dtor.3 (0x232E04,
// size 4, decl :89) and the file-static
// _CalcDistanceSqrToEntity (0x38FE84, size 184, decl :625),
// reimplemented in PCPlantsMgrFree.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348
// bd661da4edc6af11, verified). Status: reversed, NOT
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Parameter names are INFERENSI
// (DWARF carries no formal parameters for these).
//
// Layouts touched (canonical headers, VALIDATE_* there):
// CEntity size 0x60, m_transform +0x08, m_pMat +0x18;
// CColModel size 0x38, m_sphereBound +0x18, its
// m_vecCentre +0x18 and m_fRadius +0x24 within CColModel;
// CVector/RwV3d size 0x0C (x/y/z). No new struct is defined
// here, so no new VALIDATE_* is needed.
//
// Integration conflicts (do not edit those files from here):
// - Renderer/PlantMgr.cpp carries an anonymous-namespace
//   copy of _CalcDistanceSqrToEntity (calcDistanceSqrToEntity)
//   with the same logic; no symbol clash, but the
//   coordinator may dedupe it onto this definition.
// - _CalcDistanceSqrToEntity and the two dtors are local
//   (t) symbols in the original; the former is declared
//   with a global asm label here so tests/other TUs can
//   link it (same pattern as other _ZL definitions in
//   tree), the dtors stay local in the .cpp.

// Squared distance from cameraPos to the entity's bounding
// sphere surface: the sphere centre (CColModel +0x18) is
// taken to world space through *entity->m_pMat when a
// matrix is allocated (centre copied first, TERAMATI),
// otherwise through TransformPoint with entity->m_transform
// and the centre passed by reference in place (no copy,
// TERAMATI). Quirk: the radius is subtracted only when
// dist > radius (fcmp/fcsel gt), so inside or exactly on
// the sphere the plain squared centre distance is returned
// (no clamp to 0), a negative radius inflates the result,
// and NaN dist/radius keeps dist (gt is false unordered).
// GetColModel() runs before m_pMat is read; no null check
// on entity or the returned model (TERAMATI).
float _CalcDistanceSqrToEntity(CEntity* entity,
                               const CVector& cameraPos)
    asm("_ZL24_CalcDistanceSqrToEntityP7CEntityRK7CVector");
