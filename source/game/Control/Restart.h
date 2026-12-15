#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CRestart — Control/restart.cpp in the original (DWARF decl
// Control/restart.h:20, byte_size 1, all-static; Save/Load in
// SaveLoad/savegame_overlay.cpp). All 11 ledger symbols
// reimplemented in Restart.cpp from the arm64 disassembly at
// 0x3ECD00..0x3ED354 and 0x57F5A8..0x57FAFC of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI unless marked otherwise.
//
// NOTE (integration): GameLogic.cpp still carries a placeholder
// `class CRestart` plus asm-labelled bFadeInAfterNextDeath/Arrest
// declared as bool (DWARF type is Bool8 = uint8; same symbol/size),
// and GenericGameStorage.cpp declares Save/Load as void EXT
// (original returns bool, value ignored there). Including this
// header next to those placeholders needs dedupe.

class CRestart {
public:
    // DWARF restart.h:23-49 (TERAMATI types/order); addresses are
    // the original globals (libGTASA+offset).
    static CVector HospitalRestartPoints[10];       // 0x99A3FC
    static float HospitalRestartHeadings[10];       // 0x99A474
    static int32 HospitalRestartWhenToUse[10];      // 0x99A49C
    static CVector PoliceRestartPoints[10];         // 0x99A4C4
    static float PoliceRestartHeadings[10];         // 0x99A53C
    static int32 PoliceRestartWhenToUse[10];        // 0x99A564
    static uint16 NumberOfHospitalRestarts;         // 0x99A58C
    static uint16 NumberOfPoliceRestarts;           // 0x99A58E
    static uint8 bOverrideRestart;                  // 0x99A590, Bool8
    static CVector OverridePosition;                // 0x99A594
    static float OverrideHeading;                   // 0x99A5A0
    static uint8 bFadeInAfterNextDeath;             // 0x99A5A4, Bool8
    static uint8 bFadeInAfterNextArrest;            // 0x99A5A5, Bool8
    static CVector ExtraHospitalRestartCoors;       // 0x99A5A8
    static float ExtraHospitalRestartRadius;        // 0x99A5B4
    static float ExtraHospitalRestartHeading;       // 0x99A5B8
    static CVector ExtraPoliceStationRestartCoors;  // 0x99A5BC
    static float ExtraPoliceStationRestartRadius;   // 0x99A5C8
    static float ExtraPoliceStationRestartHeading;  // 0x99A5CC
    static bool bOverrideRespawnBasePointForMission;    // 0x99A5D0
    static CVector OverrideRespawnBasePointForMission;  // 0x99A5D4

    static void Initialise();                       // 0x3ECD00
    // No bounds check in the original: adding an 11th point writes
    // past the 10-entry arrays (TERAMATI).
    static void AddHospitalRestartPoint(const CVector& pos, float heading,
                                        int32 whenToUse);   // 0x3ECDE0
    static void AddPoliceRestartPoint(const CVector& pos, float heading,
                                      int32 whenToUse);     // 0x3ECE38
    static void FindClosestHospitalRestartPoint(CVector pos, CVector* out,
                                                float* heading); // 0x3ECE90
    static void FindClosestPoliceRestartPoint(CVector pos, CVector* out,
                                              float* heading);   // 0x3ED0B4
    static void OverrideNextRestart(const CVector& pos,
                                    float heading);         // 0x3ED2D8
    static void CancelOverrideRestart();            // 0x3ED310
    static void SetRespawnPointForDurationOfMission(CVector pos); // 0x3ED320
    static void ClearRespawnPointForDurationOfMission();          // 0x3ED344
    static bool Save();                             // 0x57F5A8
    static bool Load();                             // 0x57F930
};

VALIDATE_SIZE(CRestart, 0x1);
