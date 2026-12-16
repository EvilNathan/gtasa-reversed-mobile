#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

class CVehicle;

// CStuckCarCheck + stuck_car_data — original in Control/script.cpp
// (DWARF decl Control/script.h:353 / :369). All 9 ledger symbols
// reimplemented in StuckCarCheck.cpp from the arm64 disassembly at
// 0x3F0950..0x3F19C8 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked otherwise.
//
// One instance lives inside CTheScripts::StuckCars (0x240 bytes);
// Scripts/TheScripts.cpp and Vehicles/CarCtrl.cpp still carry
// placeholder `class CStuckCarCheck` declarations, and
// TheScripts.h declares StuckCars as uint8[576] — dedupe those
// when integrating this header there. Cars/ResetArrayElement/
// AttemptToWarpVehicle are private in the original (no DWARF
// accessibility attribute before Init's public); they are public
// here for tests, layout/mangling unaffected.

struct stuck_car_data {
    int32 CarID;                    // 0x00, pool handle, -1 = empty
    CVector LastPos;                // 0x04
    int32 LastChecked;              // 0x10, CTimer ms (signed store)
    float StuckRadius;              // 0x14
    int32 CheckTime;                // 0x18, ms between checks
    uint8 bStuck;                   // 0x1C, Bool8
    uint8 bWarpCar;                 // 0x1D, Bool8
    uint8 bWarpIfStuckFlag;         // 0x1E, Bool8
    uint8 bWarpIfUpsideDownFlag;    // 0x1F, Bool8
    uint8 bWarpIfInWaterFlag;       // 0x20, Bool8
    int8 NumberOfNodesToCheck;      // 0x21, <0 = AutoPilot nodes
    uint8 m_pad22[2];               // 0x22, never written (TERAMATI)
};

VALIDATE_SIZE(stuck_car_data, 0x24);
VALIDATE_OFFSET(stuck_car_data, CarID, 0x00);
VALIDATE_OFFSET(stuck_car_data, LastPos, 0x04);
VALIDATE_OFFSET(stuck_car_data, LastChecked, 0x10);
VALIDATE_OFFSET(stuck_car_data, StuckRadius, 0x14);
VALIDATE_OFFSET(stuck_car_data, CheckTime, 0x18);
VALIDATE_OFFSET(stuck_car_data, bStuck, 0x1C);
VALIDATE_OFFSET(stuck_car_data, bWarpCar, 0x1D);
VALIDATE_OFFSET(stuck_car_data, bWarpIfStuckFlag, 0x1E);
VALIDATE_OFFSET(stuck_car_data, bWarpIfUpsideDownFlag, 0x1F);
VALIDATE_OFFSET(stuck_car_data, bWarpIfInWaterFlag, 0x20);
VALIDATE_OFFSET(stuck_car_data, NumberOfNodesToCheck, 0x21);

class CStuckCarCheck {
public:
    stuck_car_data Cars[16];        // 0x00

    void ResetArrayElement(uint16 index);   // 0x3F0EBC, no bounds check
    // Warp only when the target sphere is off-camera and no
    // mission entity intersects the +-4 cube around warpPos.
    // heading is in degrees.
    bool AttemptToWarpVehicle(CVehicle* vehicle, CVector& warpPos,
                              float heading); // 0x3F0EF4

    void Init();                    // 0x3F0950
    void Process();                 // 0x3F0FF4
    // Parameter names INFERENSI from the fields they fill.
    // No duplicate check: adding the same car twice takes two
    // slots (TERAMATI).
    void AddCarToCheck(int32 carId, float stuckRadius,
                       uint32 checkTime, uint8 warpCar,
                       uint8 warpIfStuck, uint8 warpIfUpsideDown,
                       uint8 warpIfInWater,
                       int8 numberOfNodesToCheck); // 0x3F1470
    void RemoveCarFromCheck(int32 carId);   // 0x3F164C, all matches
    uint8 HasCarBeenStuckForAWhile(int32 carId); // 0x3F169C, Bool8, first match
    void ClearStuckFlagForCar(int32 carId); // 0x3F17F8, all matches
    uint8 IsCarInStuckCarArray(int32 carId); // 0x3F18FC, Bool8
};

VALIDATE_SIZE(CStuckCarCheck, 0x240);
VALIDATE_OFFSET(CStuckCarCheck, Cars, 0x00);
