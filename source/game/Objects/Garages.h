#pragma once

#include "../../core/Types.h"
#include "Garage.h" // CGarage (0xF4), CStoredCar (0x40)

// CGarages — original in Control/garages.cpp / garages.h
// (DWARF decl garages.h:282, byte_size 0x01, all-static).
// All 35 ledger CGarages symbols are reimplemented in
// Garages.cpp from the arm64 disassembly of the locked
// target build (0x3D3E0C..0x3DABC8, Save 0x57CE3C,
// Load 0x57D1E8). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - Objects/Garage.cpp reaches these statics through asm
//   labels and declares MessageIDString as char* (a pointer
//   variable at the symbol); DWARF says char[8] and the
//   original uses the address directly, so that declaration
//   must become char[8] when integrating or its inlined
//   triggerMessage helper dereferences the string bytes.
// - Core/Camera.h forward-declares CGarage and owns
//   TheCamera/pToGarageWeAreIn (0x7F0); Garages.cpp reaches
//   TheCamera and pOldToGarageWeAreIn by asm label + offset.
// - HUD/Font.h defines CRGBA/CFont (reversed); included by
//   Garages.cpp only, not here, to avoid CRGBA redefinition
//   for other includers (Radar.h/MenuManager.h copies).

class CEntity;
class CVehicle;
class CObject;
class CAutomobile;
class CVector;

class CGarages {
public:
    static CGarage aGarages[50];                 // 0x9825B8
    static uint32 NumGarages;                   // 0x985560
    static uint32 MessageStartTime;             // 0x985564
    static uint32 MessageEndTime;               // 0x985568
    static char MessageIDString[8];             // 0x98556C
    static int32 MessageNumberInString;         // 0x985574
    static int32 MessageNumberInString2;        // 0x985578
    static bool PlayerInGarage;                 // 0x98557C
    static bool BombsAreFree;                   // 0x98557D
    static bool RespraysAreFree;                // 0x98557E
    static bool NoResprays;                     // 0x98557F
    static int32 CarsCollected;                 // 0x985580
    static int32 BankVansCollected;             // 0x985584
    static int32 PoliceCarsCollected;           // 0x985588
    static uint32 CarTypesCollected[4];         // 0x98558C
    static int32 CrushedCarId;                  // 0x98559C
    static bool bCamShouldBeOutside;            // 0x9855A0
    static uint32 LastTimeHelpMessage;          // 0x9855A4
    static int32 LastGaragePlayerWasIn;         // 0x9855A8
    static bool bDebugDisplayGarages;           // 0x9855AC
    static CStoredCar aCarsInSafeHouse[20][4];  // 0x9855B8

    static void Init();                         // 0x3D3E0C
    static void Shutdown();                     // 0x3D3F1C
    static void Init_AfterRestart();            // 0x3D3F64
    static void Update();                       // 0x3D4134
    static int16 AddOne(float x1, float y1, float z1, float x2,
                        float y2, float x3, float y3, float ceilingZ,
                        uint8 type, uint32 doorType, char* name,
                        uint32 flags);          // 0x3D6E68
    static int16 FindGarageIndex(char* name);   // 0x3D734C
    static void ChangeGarageType(int16 index, uint8 type,
                                 uint32 flags); // 0x3D73C4
    static void PrintMessages();                // 0x3D932C
    static bool IsCarSprayable(CVehicle* vehicle); // 0x3D78DC
    static void TriggerMessage(char* id, int16 number1,
                               uint16 duration,
                               int16 number2);  // 0x3D795C
    static void SetTargetCarForMissionGarage(
        int16 index, CAutomobile* car);         // 0x3D9730
    static bool HasCarBeenDroppedOffYet(int16 index); // 0x3D9794
    static void DeActivateGarage(int16 index);  // 0x3D97B8
    static void ActivateGarage(int16 index);    // 0x3D97DC
    static bool IsGarageOpen(int16 index);      // 0x3D982C
    static bool IsGarageClosed(int16 index);    // 0x3D9860
    static bool HasResprayHappened(int16 index); // 0x3D98CC
    static bool IsThisCarWithinGarageArea(int16 index,
                                          CEntity* entity); // 0x3D98F8
    static bool IsPointInAGarageCameraZone(CVector point); // 0x3DA0E8
    static bool CameraShouldBeOutside();        // 0x3DA22C
    static void GivePlayerDetonator();          // 0x3D7D1C
    static float FindDoorHeightForMI(uint32 modelIndex); // 0x3DA23C
    static void PlayerArrestedOrDied();         // 0x3DA268
    static bool IsModelIndexADoor(int32 modelIndex); // 0x3DAB58
    static void CloseHideOutGaragesBeforeSave(); // 0x3DA4C8
    static int32 CountCarsInHideoutGarage(uint8 type); // 0x3D8674
    static void StopCarFromBlowingUp(CAutomobile* car); // 0x3DA580
    static bool IsPointWithinHideOutGarage(CVector& point); // 0x3DA5DC
    static bool IsPointWithinAnyGarage(CVector& point); // 0x3DA694
    static int32 FindSafeHouseIndexForGarageType(int32 type); // 0x3D8650
    static int32 FindGarageForObject(CObject* object); // 0x3DA730
    static void StoreCarInNearestImpoundingGarage(
        CVehicle* vehicle);                     // 0x3DA860
    static bool Save();                         // 0x57CE3C
    static bool Load();                         // 0x57D1E8
    static void AllRespraysCloseOrOpen(bool close); // 0x3DABC8

    // Declared in DWARF garages.h:337-344 but with NO symbol
    // in the locked build (inlined at every call site,
    // TERAMATI); declared only, deliberately not defined so
    // no extra symbols appear. BELUM TERBUKTI bodies.
    static int32 QueryCarsCollected(int16 index);
    static bool HasImportExportGarageCollectedThisCar(int16 index,
                                                      int32 modelIndex);
    static bool HasThisCarBeenCollected(int16 index, int32 modelIndex);
    static bool HasCarBeenCrushed(int32 carId);
};

VALIDATE_SIZE(CGarages, 0x1);
