#pragma once

#include "../../core/Types.h"
#include "Vector.h"  // CVector

// CGameLogic — Control/gamelogic.cpp in the original (DWARF
// gamelogic.h:28, byte_size 1, all-static). All 29 ledger symbols
// reimplemented in GameLogic.cpp from the arm64 disassembly at
// 0x3CCF54..0x3CFB38 and 0x57EFFC..0x57F1F8 (Save/Load) of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global.
//
// NOTE (integration/dedupe, coordinator): placeholder
// `class CGameLogic` declarations live in GangWars.cpp,
// Entity.cpp, CarCtrl.cpp, Population.cpp, Vehicle.cpp,
// AEPedSpeechAudioEntity.cpp (GameState uint8 there, matching
// DWARF), Automobile.h/Bike.h (GameState/SkipState int32 there;
// GameState is UInt8 per DWARF, SkipState Int32) and
// AERadioTrackManager.cpp. Camera.cpp/Cam.cpp/Garages.cpp/
// PlayerPed.cpp/Train.cpp/Wanted.cpp reach members through
// asm-labelled aliases; Stats.cpp's alias has a wrong length
// prefix (_ZN10CGameLogic16IsCoopGameGoingOnEv, 16 for 17).
// This header supersedes all of them.

class CPed;
class CPlayerPed;
class CVehicle;
class CWeapon;  // Weapons/Weapon.h, size 0x20

class CGameLogic {
public:
    // DWARF gamelogic.h:32 (TERAMATI values). GameState itself is
    // UInt8, not this enum type.
    enum {
        GAMESTATE_PLAYING = 0,
        GAMESTATE_DEATH = 1,
        GAMESTATE_ARREST = 2,
        GAMESTATE_FAILEDMISSION = 3,
        GAMESTATE_PASSEDMISSION = 4,
    };

    static uint8 ActivePlayers;                  // 0x982110
    static uint8 GameState;                      // 0x982111
    static uint32 TimeOfLastEvent;               // 0x982114
    static bool bScriptCoopGameGoingOn;          // 0x982118
    static CVector SkipDestination;              // 0x98211C
    static float SkipDestinationOrientation;     // 0x982128
    static int32 SkipState;                      // 0x98212C
    static uint32 SkipTimer;                     // 0x982130
    static CVehicle* SkipVehicle;                // 0x982138
    static bool SkipToBeFinishedByScript;        // 0x982140
    // .data initial values TERAMATI: all three true.
    static bool bPenaltyForDeathApplies;         // 0x85F82C, =true
    static bool bPenaltyForArrestApplies;        // 0x85F82D, =true
    static int32 NumAfterDeathStartPoints;       // 0x982144
    static CVector AfterDeathStartPoints[16];    // 0x982148
    static float AfterDeathStartPointOrientations[16];  // 0x982208
    static CVector ShortCutDropOffForMission;    // 0x982248
    static float ShortCutDropOffOrientationForMission;  // 0x982254
    static bool MissionDropOffReadyToBeUsed;     // 0x982258
    static bool bLimitPlayerDistance;            // 0x85F82E, =true
    static float MaxPlayerDistance;              // 0x85F830, =20.0f
    static bool bPlayersCannotTargetEachother;   // 0x982259
    static bool bPlayersCanBeInSeparateCars;     // 0x98225A
    static CVector vec2PlayerStartLocation;      // 0x98225C
    static float f2PlayerStartHeading;           // 0x982268
    static uint32 n2PlayerPedInFocus;            // 0x85F834, =2
    static uint32 nPrintFocusHelpTimer;          // 0x98226C
    static uint32 nPrintFocusHelpCounter;        // 0x982270
    static CWeapon SavedWeaponSlots[13];         // 0x982278

    static void InitAtStartOfGame();             // 0x3CCF54
    static void ResetStuffUponResurrection();    // 0x3CCFBC
    static void PassTime(uint32 time);           // 0x3CD124
    static void RestorePlayerStuffDuringResurrection(
        CPlayerPed* ped, CVector pos, float headingDeg);  // 0x3CD21C
    static void SortOutStreamingAndMemory(const CVector& pos,
                                          float angle);   // 0x3CD5B0
    static void Update();                        // 0x3CD630
    static void SetPlayerWantedLevelForForbiddenTerritories(
        bool arg);                               // 0x3CE724
    static bool IsCoopGameGoingOn();             // 0x3CE920
    static void UpdateSkip();                    // 0x3CE948
    static void RestorePedsWeapons(CPed* ped);   // 0x3CED28
    static void Remove2ndPlayerIfPresent();       // 0x3CEDE4
    static void StopPlayerMovingFromDirection(int32 player,
                                              CVector dir);  // 0x3CEE64
    static void ForceDeathRestart();             // 0x3CEF10
    static bool IsPlayerAllowedToGoInThisDirection(
        CPlayerPed* ped, CVector dir, float arg);  // 0x3CEF9C
    static bool IsPlayerUse2PlayerControls(CPlayerPed* ped);  // 0x3CF138
    static bool IsScriptCoopGameGoingOn();       // 0x3CF190
    // Return type bool per DWARF gamelogic.h:112; body is just
    // `return true` (TERAMATI 0x3CF1A0).
    static bool Disable2ndControllerForDebug();  // 0x3CF1A0
    static void ClearSkip(bool arg);             // 0x3CF1A8
    static void SetUpSkip(CVector dest, float orientation, bool arg,
                          CVehicle* vehicle,
                          bool finishByScript);  // 0x3CF228
    static bool SkipCanBeActivated();            // 0x3CF348
    // Side effect TERAMATI: SkipState 5 is consumed (set to 0)
    // when this returns true.
    static bool IsSkipWaitingForScriptToFadeIn();  // 0x3CF474
    static bool IsPointWithinLineArea(CVector* points, int32 num,
                                      CVector point);  // 0x3CF49C
    static float CalcDistanceToForbiddenTrainCrossing(
        CVector pos, CVector dir, bool arg, CVector* out);  // 0x3CF564
    static int32 FindCityClosestToPoint(CVector point);  // 0x3CF750
    static bool LaRiotsActiveHere();             // 0x3CF7C4
    static void DoWeaponStuffAtStartOf2PlayerGame(bool arg);  // 0x3CF8D0
    static void StorePedsWeapons(CPed* ped);     // 0x3CFA5C
    static bool Save();                          // 0x57EFFC
    static bool Load();                          // 0x57F130

    // Declared in DWARF gamelogic.h:104/124 but no symbol in the
    // target (inlined everywhere, TERAMATI symtab); bodies are
    // BELUM TERBUKTI, so they are declared only, not defined.
    static float FindNearestLegalDirection(CPlayerPed* ped, float arg);
    static void PlayerFailedCriticalMission();
};
VALIDATE_SIZE(CGameLogic, 0x1);
