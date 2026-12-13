#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CCarEnterExit — original in Task/TaskCarUtils.cpp (DWARF decl
// Task/TaskCarUtils.h:11, size 0x01: all-static utility class, no
// instances). All 34 ledger symbols reimplemented in
// TaskCarUtils.cpp from the arm64 disassembly at
// 0x617490..0x61B278 of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Door ids TERAMATI throughout: 8/9/10/11 are the four car doors
// (10 = driver door on a normal car), 18 is the extra door used
// by GetNearestCarDoor / GetPositionToOpenCarDoor. The recurring
// "alternate" condition (m_baseVehicleType == 9, or handling
// mFlags & 0x200) switches door/seat mapping; what vehicle kind
// that names in the original is BELUM TERBUKTI here, so the .cpp
// keeps the raw condition. Return types are not in the mangled
// names; bool/int32/CPed*/CVector below are INFERENSI from the
// return registers and use, same ABI either way.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Vehicle.h and Peds/Ped.h cannot be included
//   together (both carry a CPhysical stand-in and eWeaponType),
//   so CPed/CVehicle/CTask are only forward-declared here and
//   TaskCarUtils.cpp reaches their fields by raw offset (each
//   offset noted, names cross-checked against those headers).
//   Virtual calls go through the vtable slots TERAMATI in the
//   disassembly (door queries +0x120..+0x138, GetRideAnimData
//   +0x180, GetHeightAboveRoad +0x1B0).
// - Vehicles/Vehicle.cpp and several tests reach
//   ComputeTargetDoorToEnterAsPassenger / SetPedInCarDirect /
//   GetPositionToOpenCarDoor / SetAnimOffsetForEnterOrExitVehicle
//   / GetNearestCarDoor through asm labels / weak stubs; switch
//   them to this header and drop the stubs at dedupe.
// - Externals whose classes are not reversed yet (event/task
//   ctors, CPedGroups, CVehicleAnimGroup, ...) are reached via
//   asm labels in the .cpp with the original mangled names.

class CPed;
class CVehicle;
class CTask;

class CCarEnterExit {
public:
    // Statics (addresses/values TERAMATI from nm + section
    // contents of the locked build; the five speeds are in
    // .rodata, ms_fPlayerMinQuitTime in .data, the rest .bss).
    static const float ms_fSmallTurnAmount;              // 0x7604E4, 0.01
    static const float ms_fMinSpeedPlayerCanStepOutCar;  // 0x7604E8, 0.24
    static const float ms_fMinSpeedPlayerCanJumpOutCar;  // 0x7604EC, 0.4
    static const float ms_fMaxSpeed_CanDragPedOut;       // 0x7604F0, 0.1
    static const float ms_fMaxSpeed_PlayerCanDragPedOut; // 0x7604F4, 0.2
    static float ms_fPlayerMinQuitTime;                  // 0x88CDD4, 500
    static CVector ms_vecPedGetUpAnimOffset;             // 0xC9EC20
    static CVector ms_vecPedQuickDraggedOutCarAnimOffset; // 0xC9EC2C
    static bool ms_bPedOffsetsCalculated;                // 0xC9EC38
    static CVector ms_vecPedBedLAnimOffset;              // 0xC9EC3C
    static CVector ms_vecPedBedRAnimOffset;              // 0xC9EC48
    static CVector ms_vecPedDeskAnimOffset;              // 0xC9EC54
    static CVector ms_vecPedChairAnimOffset;             // 0xC9EC60

    // The three bools gate, in order (INFERENSI from use):
    // seat already occupied, door already being got in through,
    // and IsRoomForPedToLeaveCar. outDoor/outPos are written
    // even when false is returned (quirk, see .cpp).
    static bool GetNearestCarPassengerDoor(const CPed& ped,
                                           const CVehicle& vehicle,
                                           CVector& outPos,
                                           int32& outDoor, bool a,
                                           bool b, bool c); // 0x617490
    static bool IsRoomForPedToLeaveCar(const CVehicle& vehicle,
                                       int32 door,
                                       CVector* offset); // 0x6179D4
    static CVector GetPositionToOpenCarDoor(const CVehicle& vehicle,
                                            int32 door); // 0x617E20
    static bool GetNearestCarDoor(const CPed& ped,
                                  const CVehicle& vehicle,
                                  CVector& outPos,
                                  int32& outDoor); // 0x6181EC
    static bool IsPathToDoorBlockedByVehicleCollisionModel(
        const CPed& ped, CVehicle& vehicle,
        const CVector& doorPos); // 0x618704
    // Bool arg enables the alternate (baseType 9 / mFlags 0x200)
    // flag tables; without it the normal tables are always used.
    static int32 ComputeDoorFlag(const CVehicle& vehicle, int32 door,
                                 bool checkAlternate); // 0x61887C
    static int32 ComputeOppositeDoorFlag(const CVehicle& vehicle,
                                         int32 door,
                                         bool checkAlternate); // 0x6188D8
    static bool IsDriverDoorFlag(const CVehicle& vehicle, uint8 flag,
                                 bool checkAlternate); // 0x618934
    static bool IsCarDoorInUse(const CVehicle& vehicle, int32 door1,
                               int32 door2); // 0x618970
    static bool IsCarDoorReady(const CVehicle& vehicle,
                               int32 door); // 0x618A44
    static bool CarHasDoorToOpen(const CVehicle& vehicle,
                                 int32 door); // 0x618A94
    static bool CarHasDoorToClose(const CVehicle& vehicle,
                                  int32 door); // 0x618AE8
    // Door arg is ignored in the original (quirk, see .cpp).
    static bool CarHasOpenableDoor(const CVehicle& vehicle, int32 door,
                                   const CPed& ped); // 0x618B3C
    static bool CarHasPartiallyOpenDoor(const CVehicle& vehicle,
                                        int32 door); // 0x618B5C
    static bool IsVehicleHealthy(const CVehicle& vehicle); // 0x618BC8
    static bool IsPedHealthy(const CPed& ped);             // 0x618BDC
    // Always returns false in this build (quirk, see .cpp).
    static bool IsCarQuickJackPossible(const CVehicle& vehicle,
                                       int32 door,
                                       const CPed& ped); // 0x618BEC
    static bool IsCarSlowJackRequired(const CVehicle& vehicle,
                                      int32 door,
                                      const CPed& ped); // 0x618C5C
    static CPed* ComputeQuickJackedPed(const CVehicle& vehicle,
                                       int32 door); // 0x618D20
    static CPed* ComputeSlowJackedPed(const CVehicle& vehicle,
                                      int32 door); // 0x618D48
    static bool IsVehicleStealable(const CVehicle& vehicle,
                                   const CPed& ped); // 0x618E04
    static bool IsClearToDriveAway(const CVehicle& vehicle); // 0x618FE0
    static int32 ComputeTargetDoorToExit(const CVehicle& vehicle,
                                         const CPed& ped); // 0x6190B4
    static int32 ComputeTargetDoorToEnterAsPassenger(
        const CVehicle& vehicle, int32 passengerIndex); // 0x619140
    static int32 ComputePassengerIndexFromCarDoor(
        const CVehicle& vehicle, int32 door); // 0x6191A8
    // startTime is a CTimer millisecond stamp (INFERENSI).
    static bool IsPlayerToQuitCarEnter(const CPed& ped,
                                       const CVehicle& vehicle,
                                       int32 startTime,
                                       CTask* task); // 0x6191F8
    static void MakeUndraggedPassengerPedsLeaveCar(
        const CVehicle& vehicle, const CPed* draggedPed,
        const CPed* enteringPed); // 0x6194C4
    static void MakeUndraggedDriverPedLeaveCar(
        const CVehicle& vehicle, const CPed& ped); // 0x6195F4
    static void RemoveCarSitAnim(const CPed& ped);   // 0x619650
    static void RemoveGetInAnims(const CPed& ped);   // 0x6196B0
    static void AddInCarAnim(const CVehicle& vehicle, CPed* ped,
                             bool a); // 0x6196F8
    static void SetAnimOffsetForEnterOrExitVehicle(); // 0x6197F4
    static void QuitEnteringCar(CPed* ped, CVehicle* vehicle,
                                int32 door, bool a); // 0x61AEC0
    static bool SetPedInCarDirect(CPed* ped, CVehicle* vehicle,
                                  int32 door, bool asDriver); // 0x61B044
};

VALIDATE_SIZE(CCarEnterExit, 0x1);
