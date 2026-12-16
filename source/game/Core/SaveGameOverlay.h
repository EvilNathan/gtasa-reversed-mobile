#pragma once

#include "../../core/Types.h"
#include "GenericGameStorage.h" // CGenericGameStorage work buffer
#include "Pools.h"              // CPools Get*Ref/Get*, CPed/CVehicle/CObject
#include "Text.h"               // CText/TheText
#include "../HUD/Messages.h"    // CMessages::PreviousBriefs, CPreviousMessage
#include "../Peds/Population.h" // CPopulation::PedDensityMultiplier
#include "../Scripts/RunningScript.h" // CRunningScript
#include "../Vehicles/CarCtrl.h"      // CCarCtrl density statics

// SaveGameOverlay — the 16 free functions of the original
// SaveLoad/savegame_overlay.cpp that were not yet reversed (ledger
// source_file_dwarf = SaveLoad/savegame_overlay.cpp, status !=
// reversed), reimplemented in SaveGameOverlay.cpp from the arm64
// disassembly of the locked target (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT verified on
// device. Claims are TERAMATI (disassembly/DWARF/relocations of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The fence globals below are declared in savegame_overlay.cpp in
// the original (DWARF decl lines 122-133, TERAMATI) and defined
// in SaveGameOverlay.cpp; no other TU in this repo defines them
// (187 asm-labelled references elsewhere, dedupe at integration).

extern bool UseDataFence;          // 0xC88608, savegame_overlay.cpp:122
extern int32 currentLoadFenceCount;  // 0xC8860C, :125
extern int32 currentSaveFenceCount;  // 0xC88610, :126
extern int16 DataFence;            // 0x88BDBE, :133, init 0x4000

// CRunningScriptSerialize — DWARF Core/Arch64Serialize.h:1356,
// byte_size 0x100 (TERAMATI). fakePtr is a 32-bit placeholder for
// a pointer in the 32-bit save format (same spelling as
// Maths/Matrix.h). Only ScriptName and the tail from StackDepth
// are copied by Copy{From,To}SerializedScript (TERAMATI).
struct CRunningScriptSerialize {
    uint32 pNext;                     // 0x00 fakePtr
    uint32 pPrevious;                 // 0x04 fakePtr
    char ScriptName[8];               // 0x08
    uint32 BaseAddressOfThisScript;   // 0x10 fakePtr
    uint32 PCPointer;                 // 0x14 fakePtr
    uint32 PCStack[8];                // 0x18 fakePtr[8]
    uint16 StackDepth;                // 0x38
    int32 Locals[42];                 // 0x3C (no pad: 0x3A..0x3B gap)
    uint8 bActive;                    // 0xE4 Bool8
    uint8 CmpFlag;                    // 0xE5 Bool8
    uint8 IsThisAMissionScript;       // 0xE6 Bool8
    uint8 bIsThisAStreamedScript;     // 0xE7 Bool8
    uint8 bIsThisAMiniGameScript;     // 0xE8 Bool8
    int8 ScriptBrainType;             // 0xE9
    uint32 ActivateTime;              // 0xEC (0xEA..0xEB gap)
    uint16 AndOrState;                // 0xF0
    uint8 NotForLatestExpression;     // 0xF2 Bool8
    uint8 DeatharrestCheckEnabled;    // 0xF3 Bool8
    uint8 DoneDeatharrest;            // 0xF4 Bool8
    int32 EndOfScriptedCutscenePC;    // 0xF8 (0xF5..0xF7 gap)
    uint8 ThisMustBeTheOnlyMissionRunning; // 0xFC Bool8
    // 0xFD..0xFF tail padding
};
VALIDATE_SIZE(CRunningScriptSerialize, 0x100);
VALIDATE_OFFSET(CRunningScriptSerialize, ScriptName, 0x08);
VALIDATE_OFFSET(CRunningScriptSerialize, PCStack, 0x18);
VALIDATE_OFFSET(CRunningScriptSerialize, StackDepth, 0x38);
VALIDATE_OFFSET(CRunningScriptSerialize, Locals, 0x3C);
VALIDATE_OFFSET(CRunningScriptSerialize, bActive, 0xE4);
VALIDATE_OFFSET(CRunningScriptSerialize, ActivateTime, 0xEC);
VALIDATE_OFFSET(CRunningScriptSerialize, AndOrState, 0xF0);
VALIDATE_OFFSET(CRunningScriptSerialize, EndOfScriptedCutscenePC, 0xF8);
VALIDATE_OFFSET(CRunningScriptSerialize,
                ThisMustBeTheOnlyMissionRunning, 0xFC);

void ResetFenceCount();        // 0x575BA4
void AddDataFence();           // 0x575BC0
void ReadDataFence();          // 0x575C38
void ClassSerializeError(int32 expected, int32 actual); // 0x575C78
int32 GettPoolVehicleRef(CVehicle* vehicle); // 0x575CD8 (sic: Gett)
CVehicle* GetPoolVehicle(int32 ref);         // 0x575CE8
int32 GettPoolPedRef(CPed* ped);             // 0x575CFC (sic: Gett)
CPed* GetPoolPed(int32 ref);                 // 0x575D0C
int32 GettPoolObjRef(CObject* object);       // 0x575D20 (sic: Gett)
CObject* GetPoolObj(int32 ref);              // 0x575D30
void SaveSomeStaticSettings(); // 0x57A940
void LoadSomeStaticSettings(); // 0x57A9BC
void CopyFromSerializedScript(CRunningScript* script,
                              CRunningScriptSerialize& serialized); // 0x57D850
void CopyToSerializedScript(CRunningScript* script,
                            CRunningScriptSerialize& serialized);   // 0x57D86C
void SaveBriefs(); // 0x582370
void LoadBriefs(); // 0x582780
