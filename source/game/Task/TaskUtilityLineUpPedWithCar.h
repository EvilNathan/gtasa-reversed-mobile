#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CTaskUtilityLineUpPedWithCar — original in
// Task/TaskCarUtils.cpp (DWARF decl Task/TaskCarUtils.h:136,
// size 0x1C, members :158-162). All 7 ledger rows (ctor C1/C2,
// dtor D1/D2, ProcessPed, GetPositionToOpenCarDoor,
// GetLocalPositionToOpenCarDoor) reimplemented in
// TaskUtilityLineUpPedWithCar.cpp from the arm64 disassembly at
// 0x619B28..0x61AEBC of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Not a CTask: no vptr, no base class (TERAMATI). Other tasks
// own it by pointer and delete it through the trivial dtor.
// Quirks kept as read (TERAMATI, see .cpp):
// - ProcessPed always returns false.
// - The vehicle matrix is dereferenced (zz at +0x28) before
//   any null check, so a matrix-less vehicle crashes there
//   even though later code handles a null matrix.
// - Anim 363 can never reach the SetRotateZ(pi) fix-up inside
//   the 359..362 slerp branch (dead code in the original).
// - GetGroup's return value is discarded at every call site.
// - In the non-bike path the second GetLocalPositionToOpenCarDoor
//   (blend 1.0) supplies the output x/y, but the blend-time
//   interpolation still starts from the first call's x/y.
// - The upside-down +1 z adjustment and FindZCoorForPed only
//   feed m_fGroundZCoord; the output z is blended separately.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): many Task TUs forward-declare this
// class and reach the ctor/dtor/ProcessPed through asm labels
// (TaskSimpleCarDrive.cpp, TaskComplexEnterCar.cpp,
// TaskComplexLeaveCar.cpp, TaskComplexShuffleSeats.cpp,
// TaskComplexCarSlowBeDraggedOut.cpp, TaskSimpleCarAlign.cpp,
// TaskSimpleCarOpenDoorFromOutside.cpp, ...). Replace those
// with this header at dedupe. CPed/CVehicle/
// CAnimBlendAssociation are forward-declared here; the .cpp
// reaches their fields by raw offset (each offset noted).

class CPed;
class CVehicle;
class CAnimBlendAssociation;

class CTaskUtilityLineUpPedWithCar {
public:
    CVector m_vInitialBlendVector; // 0x00
    float m_fGroundZCoord;         // 0x0C
    int32 m_iBlendTime;            // 0x10
    int32 m_nZFlag;                // 0x14
    int32 m_iTargetDoor;           // 0x18

    // m_fGroundZCoord starts at -999.99f; m_iBlendTime is
    // CTimer::m_snTimeInMilliseconds + blendTime (TERAMATI).
    // Arg names INFERENSI from the members they initialise.
    CTaskUtilityLineUpPedWithCar(const CVector& initialBlendVector,
                                 int32 blendTime, int32 zFlag,
                                 int32 targetDoor); // 0x619B28
    ~CTaskUtilityLineUpPedWithCar();                // 0x619B60

    // Lines the ped up with the car door; always false.
    bool ProcessPed(CPed* ped, CVehicle* vehicle,
                    CAnimBlendAssociation* anim); // 0x619B64
    // World-space door position for the given anim blend.
    CVector GetPositionToOpenCarDoor(
        CVehicle* vehicle, float blend,
        CAnimBlendAssociation* anim); // 0x61AA50
    // Vehicle-local door position; bike base type 9 (except
    // door 18) goes through CBike correction and back into
    // local space (TERAMATI).
    CVector GetLocalPositionToOpenCarDoor(
        CVehicle* vehicle, float blend,
        CAnimBlendAssociation* anim); // 0x61AB08
};
VALIDATE_SIZE(CTaskUtilityLineUpPedWithCar, 0x1C);
VALIDATE_OFFSET(CTaskUtilityLineUpPedWithCar,
                m_vInitialBlendVector, 0x0);
VALIDATE_OFFSET(CTaskUtilityLineUpPedWithCar, m_fGroundZCoord,
                0xC);
VALIDATE_OFFSET(CTaskUtilityLineUpPedWithCar, m_iBlendTime,
                0x10);
VALIDATE_OFFSET(CTaskUtilityLineUpPedWithCar, m_nZFlag, 0x14);
VALIDATE_OFFSET(CTaskUtilityLineUpPedWithCar, m_iTargetDoor,
                0x18);
