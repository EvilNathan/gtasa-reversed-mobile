#pragma once

#include "../../core/Types.h"

// CPedPlacement — original Peds/pedplacement.cpp, decl
// Peds/pedplacement.h:26 (DWARF, byte_size 0x01: static-only,
// no instance members). All 4 ledger rows reimplemented in
// PedPlacement.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - Peds/Population.cpp carries a placeholder CPedPlacement
//   with only IsPositionClearForPed; merge it into this
//   header at dedupe.
// - Peds/Ped.cpp declares FindZCoorForPed as returning void
//   (EXT placeholder); the body returns bool in w0
//   (TERAMATI), as declared here.
// - Task/TaskSimpleGetUp.cpp declares IsPositionClearOfCars
//   (CPed const*) as returning void*; the body returns the
//   blocking CEntity* or nullptr (TERAMATI), as here.
// - Peds/PedGroupPlacer.cpp reaches IsPositionClearForPed
//   through an asm-label EXT; it can include this header
//   after dedupe.

class CVector;
class CEntity;
class CPed;

class CPedPlacement {
public:
    // 0x5BFAD4. radius == -1.0f exactly becomes 0.75f;
    // maxEntities == -1 becomes 2 (any other value, incl. 0,
    // is passed through truncated to int16). The three uint8
    // flags forward (as != 0) to FindObjectsKindaColliding's
    // vehicles/peds/objects slots (names INFERENSI from that
    // forwarding); buildings and dummies are always false.
    // Returns count == 0.
    static bool IsPositionClearForPed(const CVector& pos,
                                      float radius,
                                      int32 maxEntities,
                                      CEntity** entities,
                                      uint8 checkVehicles,
                                      uint8 checkPeds,
                                      uint8 checkObjects);
    // 0x5BFB50. Returns the vehicle entity whose collision
    // sphere (radius 0.25) covers pos, else nullptr
    // (CWorld::TestSphereAgainstWorld, vehicles only).
    static CEntity* IsPositionClearOfCars(const CVector* pos);
    // 0x5BFB7C. Same sphere test at the ped's position; a hit
    // on a non-big car (m_vehicleType == 0 and !bIsBig) is
    // returned as-is, otherwise the ped/vehicle col models
    // must actually collide or nullptr is returned.
    static CEntity* IsPositionClearOfCars(const CPed* ped);
    // 0x5BFC3C. Two vertical probes (at pos xy and pos xy +
    // 0.1 diagonal) from z + 0.5 down to z - 100; on a hit
    // above -99 the higher hit z + 1.0 is written back to
    // pos->z and true returned, else pos is untouched.
    static bool FindZCoorForPed(CVector* pos);
};

VALIDATE_SIZE(CPedPlacement, 0x1);
