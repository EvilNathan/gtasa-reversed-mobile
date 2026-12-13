#pragma once

#include "../../core/Types.h"

// CRunningScript — reversed from libGTASA.so arm64 disassembly/DWARF
// (locked build, SHA-256 12527bfd...; DWARF Control/script.h:409,
// byte_size 0x130). Status: reversed, NOT verified on device.
// 41 of 68 ledger symbols are implemented in RunningScript.cpp; the
// 27 ProcessCommands<range> opcode handlers (0x3F44C8..0x42878C,
// 167960 bytes) are declared but NOT yet reversed — do not raise
// their ledger status. Field names/offsets are TERAMATI in DWARF.
//
// Coordinator conflict: TheScripts.h currently defines a placeholder
// `struct CRunningScript { char _raw[0x130]; }`; dedupe by including
// this header there and dropping the placeholder. RunningScript.cpp
// likewise declares a minimal CTheScripts (statics it touches) that
// must be deduped against TheScripts.h when both TUs are linked.

class CPed;
class CTask;

class CRunningScript {
public:
    CRunningScript* pNext;              // +0x00
    CRunningScript* pPrevious;          // +0x08
    char ScriptName[8];                 // +0x10
    uint8* BaseAddressOfThisScript;     // +0x18
    uint8* PCPointer;                   // +0x20
    uint8* PCStack[8];                  // +0x28
    uint16 StackDepth;                  // +0x68
    uint16 _pad6A;
    int32 Locals[42];                   // +0x6C (Locals[40]/[41] = timers)
    uint8 bActive;                      // +0x114 (Bool8)
    uint8 CmpFlag;                      // +0x115
    uint8 IsThisAMissionScript;         // +0x116
    uint8 bIsThisAStreamedScript;       // +0x117
    uint8 bIsThisAMiniGameScript;       // +0x118
    int8 ScriptBrainType;               // +0x119
    uint16 _pad11A;
    uint32 ActivateTime;                // +0x11C
    uint16 AndOrState;                  // +0x120
    uint8 NotForLatestExpression;       // +0x122
    uint8 DeatharrestCheckEnabled;      // +0x123
    uint8 DoneDeatharrest;              // +0x124
    uint8 _pad125[3];
    int32 EndOfScriptedCutscenePC;      // +0x128
    uint8 ThisMustBeTheOnlyMissionRunning; // +0x12C
    uint8 _pad12D[3];

    int32* GetPointerToLocalVariable(uint32 index);                    // 0x3F19C8
    int32* GetPointerToLocalArrayElement(uint32 base, uint16 index,
                                         uint8 size);                  // 0x3F19F4
    void ReadArrayInformation(int32 advancePC, uint16* outBase,
                              int32* outIndex);                        // 0x3F1A28
    void ReadTextLabelFromScript(char* out, uint8 length);             // 0x3F1A8C
    bool CanAllowMissionReplay();                                      // 0x3F1F7C
    void CollectParameters(int16 count);                               // 0x3F1FCC
    int32 CollectNextParameterWithoutIncreasingPC();                   // 0x3F2144
    void StoreParameters(int16 count);                                 // 0x3F22D0
    void ReadParametersForNewlyStartedScript(CRunningScript* script);  // 0x3F2440
    uint16 GetIndexOfGlobalVariable();                                 // 0x3F25C4
    int32* GetPointerToScriptVariable(uint8 unused);                   // 0x3F2654
    void Init();                                                       // 0x3F2818
    void AddScriptToList(CRunningScript** list);                       // 0x3F3710
    void ShutdownThisScript();                                         // 0x3F3734
    void RemoveScriptFromList(CRunningScript** list);                  // 0x3F38B4
    bool Process();                                                    // 0x3F3F18
    bool IsPedDead(CPed* ped);                                         // 0x3F418C
    void GivePedScriptedTask(int32 pedHandle, CTask* task,
                             int32 priority);                          // 0x3F41B0
    void UpdatePC(int32 offset);                                       // 0x3F4434
    int8 ProcessOneCommand();                                          // 0x3F445C
    void GetCorrectPedModelIndexForEmergencyServiceType(int32 type,
                                                        int32* model); // 0x3F72B8
    void SetCharCoordinates(CPed* ped, float x, float y, float z,
                            bool teleportGroup, bool addHeight);       // 0x3F7330
    void ScriptTaskPickUpObject(int32 commandId);                      // 0x3F8A3C
    void PlayAnimScriptCommand(int32 commandId);                       // 0x3FF208
    void UpdateCompareFlag(uint8 result);                              // 0x416474
    void LocateCharCommand(int32 commandId);                           // 0x4164DC
    void LocateCharCharCommand(int32 commandId);                       // 0x416C64
    void LocateCharCarCommand(int32 commandId);                        // 0x417054
    void LocateCharObjectCommand(int32 commandId);                     // 0x417418
    void LocateCarCommand(int32 commandId);                            // 0x4177DC
    void LocateObjectCommand(int32 commandId);                         // 0x417B94
    void CharInAngledAreaCheckCommand(int32 commandId);                // 0x417EAC
    void ObjectInAngledAreaCheckCommand(int32 commandId);              // 0x418614
    void FlameInAngledAreaCheckCommand(int32 commandId);               // 0x4189C8
    void CharInAreaCheckCommand(int32 commandId);                      // 0x418DA4
    void CarInAreaCheckCommand(int32 commandId);                       // 0x419184
    void ObjectInAreaCheckCommand(int32 commandId);                    // 0x4194F0
    void DoDeatharrestCheck();                                         // 0x419800
    int16 GetPadState(uint16 pad, uint16 button);                      // 0x4198EC
    bool ThisIsAValidRandomCop(uint32 model, int32 a, int32 b,
                               int32 c, int32 d, int32 e);             // 0x41A6C8
    bool ThisIsAValidRandomPed(uint32 pedType, int32 a, int32 b,
                               int32 c);                               // 0x41A720

    // Declared only — NOT yet reversed (see header note).
    int8 ProcessCommands0To99(int32 commandId);       // 0x3F44C8
    int8 ProcessCommands100To199(int32 commandId);    // 0x3F4E8C
    int8 ProcessCommands200To299(int32 commandId);    // 0x3F62F8
    int8 ProcessCommands300To399(int32 commandId);    // 0x40D7C0
    int8 ProcessCommands400To499(int32 commandId);    // 0x40E7B8
    int8 ProcessCommands500To599(int32 commandId);    // 0x40F46C
    int8 ProcessCommands600To699(int32 commandId);    // 0x4103BC
    int8 ProcessCommands700To799(int32 commandId);    // 0x410A38
    int8 ProcessCommands800To899(int32 commandId);    // 0x411F20
    int8 ProcessCommands900To999(int32 commandId);    // 0x413EF8
    int8 ProcessCommands1000To1099(int32 commandId);  // 0x41A780
    int8 ProcessCommands1100To1199(int32 commandId);  // 0x41B730
    int8 ProcessCommands1200To1299(int32 commandId);  // 0x41CCD0
    int8 ProcessCommands1300To1399(int32 commandId);  // 0x41E2C4
    int8 ProcessCommands1400To1499(int32 commandId);  // 0x41F598
    int8 ProcessCommands1500To1599(int32 commandId);  // 0x421678
    int8 ProcessCommands1600To1699(int32 commandId);  // 0x42627C
    int8 ProcessCommands1700To1799(int32 commandId);  // 0x42878C
    int8 ProcessCommands1800To1899(int32 commandId);  // 0x3F9F0C
    int8 ProcessCommands1900To1999(int32 commandId);  // 0x3FC33C
    int8 ProcessCommands2000To2099(int32 commandId);  // 0x3FFDFC
    int8 ProcessCommands2100To2199(int32 commandId);  // 0x401DC4
    int8 ProcessCommands2200To2299(int32 commandId);  // 0x404AF0
    int8 ProcessCommands2300To2399(int32 commandId);  // 0x4065F0
    int8 ProcessCommands2400To2499(int32 commandId);  // 0x407F7C
    int8 ProcessCommands2500To2599(int32 commandId);  // 0x409FA8
    int8 ProcessCommands2600To2699(int32 commandId);  // 0x40BD74
};

VALIDATE_SIZE(CRunningScript, 0x130);
VALIDATE_OFFSET(CRunningScript, pNext, 0x00);
VALIDATE_OFFSET(CRunningScript, ScriptName, 0x10);
VALIDATE_OFFSET(CRunningScript, BaseAddressOfThisScript, 0x18);
VALIDATE_OFFSET(CRunningScript, PCPointer, 0x20);
VALIDATE_OFFSET(CRunningScript, PCStack, 0x28);
VALIDATE_OFFSET(CRunningScript, StackDepth, 0x68);
VALIDATE_OFFSET(CRunningScript, Locals, 0x6C);
VALIDATE_OFFSET(CRunningScript, bActive, 0x114);
VALIDATE_OFFSET(CRunningScript, CmpFlag, 0x115);
VALIDATE_OFFSET(CRunningScript, ScriptBrainType, 0x119);
VALIDATE_OFFSET(CRunningScript, ActivateTime, 0x11C);
VALIDATE_OFFSET(CRunningScript, AndOrState, 0x120);
VALIDATE_OFFSET(CRunningScript, EndOfScriptedCutscenePC, 0x128);
VALIDATE_OFFSET(CRunningScript, ThisMustBeTheOnlyMissionRunning, 0x12C);
