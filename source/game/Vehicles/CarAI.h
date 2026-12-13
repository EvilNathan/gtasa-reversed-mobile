#pragma once

#include "../../core/Types.h"

// CCarAI — original Control/carai.cpp (DWARF carai.h:31,
// byte_size 1, all-static). All 25 ledger symbols
// (0x3A6BC4..0x3AA9F0) reimplemented in CarAI.cpp from the arm64
// disassembly + DWARF line info of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI in CarAI.cpp.
//
// Integration conflicts (coordinator dedupe): Automobile.h,
// Bike.h and CarCtrl.cpp carry placeholder `class CCarAI`
// declarations with subsets of these methods (same mangled
// names, so they dedupe at link time; including this header
// next to them is a redefinition until the placeholders go).
// Return types are INFERENSI from call sites/disassembly
// (return type is not mangled): float distances, bool
// EntitiesGoHeadOn, int32 speed / int8 mission finders
// (DWARF types TERAMATI for the sampled functions), void rest.

class CVehicle;
class CEntity;
class CVector;

class CCarAI {
public:
    static float FindSwitchDistanceClose(CVehicle* pVehicle); // 0x3A6BC4
    static float FindSwitchDistanceFar(CVehicle* pVehicle);   // 0x3A6BD0
    static bool EntitiesGoHeadOn(CEntity* pEntity1, CEntity* pEntity2); // 0x3A6BF8
    static void BackToCruisingIfNoWantedLevel(CVehicle* pVehicle); // 0x3A6D34
    static void UpdateCarAI(CVehicle* pVehicle);              // 0x3A6DD0
    static int32 FindPoliceCarSpeedForWantedLevel(CVehicle* pVehicle); // 0x3A94E4
    static void TellOccupantsToLeaveCar(CVehicle* pVehicle);  // 0x3A95DC
    static void MellowOutChaseSpeed(CVehicle* pVehicle);      // 0x3A96FC
    static void MellowOutChaseSpeedBoat(CVehicle* pVehicle);  // 0x3A9928
    static int8 FindPoliceBoatMissionForWantedLevel(); // DWARF Int8       // 0x3A9978
    static int8 FindPoliceBikeMissionForWantedLevel(); // Int8 INFERENSI       // 0x3A99CC
    static int8 FindPoliceCarMissionForWantedLevel(); // Int8 INFERENSI        // 0x3A99D4
    static void CarHasReasonToStop(CVehicle* pVehicle);       // 0x3A9A64
    static float GetCarToGoToCoors(CVehicle* pVehicle, CVector* pCoors, int32 DrivingMode, bool bSetSpeed); // 0x3A9A78
    static float GetCarToGoToCoorsStraightLine(CVehicle* pVehicle, CVector* pCoors, int32 DrivingMode, bool bSetSpeed); // 0x3A9B94
    static float GetCarToGoToCoorsAccurate(CVehicle* pVehicle, CVector* pCoors, int32 DrivingMode, bool bSetSpeed); // 0x3A9C80
    static float GetCarToGoToCoorsRacing(CVehicle* pVehicle, CVector* pCoors, int32 DrivingMode, bool bSetSpeed); // 0x3A9D94
    static float GetCarToParkAtCoors(CVehicle* pVehicle, CVector* pCoors); // 0x3A9EB8
    static void AddPoliceCarOccupants(CVehicle* pVehicle, bool bAlwaysCreatePassengers); // 0x3A9F24, arg name INFERENSI
    static void AddAmbulanceOccupants(CVehicle* pVehicle);    // 0x3AA31C
    static void AddFiretruckOccupants(CVehicle* pVehicle);    // 0x3AA444
    static void TellCarToRamOtherCar(CVehicle* pVehicle, CVehicle* pOther);   // 0x3AA56C
    static void TellCarToBlockOtherCar(CVehicle* pVehicle, CVehicle* pOther); // 0x3AA5D8
    static void TellCarToFollowOtherCar(CVehicle* pVehicle, CVehicle* pOther, float FollowDistance); // 0x3AA644
    static void MakeWayForCarWithSiren(CVehicle* pVehicle);   // 0x3AA6C4
};

VALIDATE_SIZE(CCarAI, 0x1);
