#pragma once

#include "../../core/Types.h"

// CRemote — original in Control/remote.cpp (DWARF decl
// Control/remote.h:25, byte_size 0x01: static-only, no
// members, TERAMATI). All 3 ledger symbols (0x3EC8B4,
// 0x3ECAB0, 0x3ECBB0) are reimplemented in Remote.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Automobile.h carries a placeholder CRemote
//   (TakeRemoteControlledCarFromPlayer only, also in
//   Core/PlayerInfo.cpp), so Automobile.h/Heli.h/Plane.h
//   cannot be included with this header; Remote.cpp uses
//   the canonical Vehicle.h/PlayerInfo.h/ModelInfo.h/
//   MissionCleanup.h/Timer.h and calls the
//   CHeli/CPlane/CAutomobile ctors by asm label on
//   CVehicle::operator new allocations of the TERAMATI
//   sizes (their VALIDATE_SIZE pins match).
// - Core/World.h carries a partial CPlayerInfo conflicting
//   with PlayerInfo.h, Core/Camera.h conflicts with a
//   CCamera placeholder in the Vehicle.h include chain,
//   and Core/Pools.h conflicts with Collision/ColModel.h's
//   minimal CPools (pulled in by Vehicle.h); CWorld::Add,
//   FindGroundZFor3DCoord, Players/PlayerInFocus,
//   TheCamera + CCamera methods and
//   CPools::ms_pVehiclePool are therefore reached by asm
//   label (signatures from the canonical headers).
//   CTheScripts::MissionCleanUp is declared uint8[604] in
//   Scripts/TheScripts.h; here it is aliased as the
//   canonical CMissionCleanup (604 == 0x25C).

class CVehicle;

class CRemote {
public:
    // Parameter names INFERENSI from use (x/y/z/heading/
    // modelId); types and order TERAMATI (mangling fffft).
    static void GivePlayerRemoteControlledCar(float x, float y,
                                              float z,
                                              float heading,
                                              uint16 modelId);
    // 0x3EC8B4
    static void TakeRemoteControlledCarFromPlayer(bool explode);
    // 0x3ECAB0; parameter name INFERENSI
    static void TakeRemoteControlOfCar(CVehicle* vehicle);
    // 0x3ECBB0
};

VALIDATE_SIZE(CRemote, 0x1);
