#pragma once

#include "../../core/Types.h"

// CDarkel — kill-frenzy ("rampage") state machine. Original in
// Control/darkel.cpp (DWARF decl darkel.h:28, class size 0x01:
// every member and method is static). All 19 ledger CDarkel rows
// are reimplemented in Darkel.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...,
// 0x3C85E8..0x3C9D1C). Status: reversed, NOT yet verified on
// device (verified only after Farhan's real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. Quirks of the
// original are kept and noted in Darkel.cpp.
//
// Status values (TERAMATI from the branches): 0 = idle,
// 1 = frenzy running, 2 = passed, 3 = failed, 4 = coop frenzy
// running. ModelToKill sentinels: -1 = any ped, -2 = any
// vehicle, -3 = vehicle with m_vehicleType == 9.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - eWeaponType is only forward-declared here; the full enum
//   lives in Weapons/Weapon.h (and a copy in Peds/Ped.h).
// - Darkel.cpp reaches CPed/CVehicle/CWidget fields by raw
//   offset and every external through asm-labelled declarations,
//   so no other repo header is included there.

class CPed;
class CVehicle;

enum eWeaponType : int32;

using GxtChar = uint16; // DWARF typedef, same alias as Font.h

class CDarkel {
public:
    static uint16 Status;                          // 0x981280
    static eWeaponType WeaponType;                 // 0x981284
    static int32 ModelToKill;                      // 0x981288
    static int32 ModelToKill2;                     // 0x98128C
    static int32 ModelToKill3;                     // 0x981290
    static int32 ModelToKill4;                     // 0x981294
    static int32 KillsNeeded;                      // 0x981298
    static int32 TimeLimit;                        // 0x98129C
    static int32 PreviousTime;                     // 0x9812A0
    static uint32 TimeOfFrenzyStart;               // 0x9812A4
    static eWeaponType InterruptedWeaponTypeSelected; // 0x9812A8
    static eWeaponType InterruptedWeaponType;      // 0x9812AC
    static int32 AmmoInterruptedWeapon;            // 0x9812B0
    static GxtChar* pStartMessage;                 // 0x9812B8
    static int16 RegisteredKills[800][2];          // 0x9812C0
    static bool bStandardSoundAndMessages;         // 0x981F40
    static bool bNeedHeadShot;                     // 0x981F41
    static bool bProperKillFrenzy;                 // 0x981F42

    static void Init();                            // 0x3C85E8
    static void Update();                          // 0x3C85F8
    static void DealWithWeaponChangeAtEndOfFrenzy(); // 0x3C87C4
    static void DrawMessages();                    // 0x3C8A24
    static uint16 ReadStatus();                    // 0x3C8F18
    static bool FrenzyOnGoing();                   // 0x3C8F28
    static void ResetOnPlayerDeath();              // 0x3C8F4C
    static void FailKillFrenzy();                  // 0x3C8FCC
    static void RegisterKillByPlayer(const CPed* ped,
                                     eWeaponType weapon,
                                     bool headShot,
                                     int32 player); // 0x3C908C
    static bool CheckDamagedWeaponType(int32 damaged,
                                       int32 weaponType); // 0x3C93FC
    static bool ThisPedShouldBeKilledForFrenzy(
        const CPed* ped);                          // 0x3C9450
    static void RegisterKillNotByPlayer(const CPed* ped,
                                        eWeaponType weapon); // 0x3C94E4
    static void RegisterCarBlownUpByPlayer(CVehicle* vehicle,
                                           int32 player); // 0x3C95C8
    static bool ThisVehicleShouldBeKilledForFrenzy(
        const CVehicle* vehicle);                  // 0x3C9770
    static void StartFrenzy(eWeaponType weapon, int32 timeLimit,
                            uint16 killsNeeded, int32 model,
                            GxtChar* startMessage, int32 model2,
                            int32 model3, int32 model4,
                            bool standardSoundAndMessages,
                            bool needHeadShot);    // 0x3C9824
    static void ResetModelsKilledByPlayer(int32 player); // 0x3C9BEC
    static int16 QueryModelsKilledByPlayer(int32 model,
                                           int32 player); // 0x3C9C18
    static int32 FindTotalPedsKilledByPlayer(int32 player); // 0x3C9C2C
    static uint8 CalcFade(uint32 time, uint32 start,
                          uint32 end);             // 0x3C9CBC
};

VALIDATE_SIZE(CDarkel, 0x1);
