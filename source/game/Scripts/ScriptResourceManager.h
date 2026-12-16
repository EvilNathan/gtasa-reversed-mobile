#pragma once

#include "../../core/Types.h"
#include "RunningScript.h" // CRunningScript (canonical)

// CScriptResourceManager — reversed from libGTASA.so arm64
// disassembly/DWARF (locked build, SHA-256 12527bfd...; DWARF
// Control/script.h:888, byte_size 0x708). Status: reversed, NOT
// verified on device. 6/6 ledger symbols implemented in
// ScriptResourceManager.cpp (0x3FF5AC..0x3FF6F0, 0x57D4F0..0x57D850).
// Offsets/sizes/counts are TERAMATI; field names are INFERENSI from
// the PC gta-reversed reference (DWARF children not recovered).
//
// Coordinator conflicts to dedupe:
//  - TheScripts.h:169 declares the instance as
//    `static uint8 ScriptResourceManager[1800]` and TheScripts.cpp:68
//    a local minimal CScriptResourceManager (Initialise/Save/Load);
//    replace both with this header (instance type change only).
//  - Core/Pools.cpp and Animation/CutsceneMgr.cpp reach
//    AddToResourceManager/HasResourceBeenRequested via asm labels.

class CScriptResourceManager {
public:
    // 24 bytes, 75 entries (TERAMATI: stride 0x18, loop bound 0x4B,
    // total 0x708). Padding bytes are never written by any function.
    struct tScriptResource {
        int32 m_nModelId;               // +0x00, -1 when free
        uint32 _pad04;
        CRunningScript* m_pRunningScript; // +0x08
        uint16 m_nType;                 // +0x10, 0 = free slot
        uint8 _pad12[6];
    };

    tScriptResource m_resources[75];    // +0x00

    void Initialise();                  // 0x3FF5AC
    void AddToResourceManager(int32 modelId, uint32 type,
                              CRunningScript* script);   // 0x3FF5D4
    bool RemoveFromResourceManager(int32 modelId, uint32 type,
                                   CRunningScript* script); // 0x3FF63C
    bool HasResourceBeenRequested(int32 modelId,
                                  uint32 type);          // 0x3FF6B0
    void Save();                        // 0x57D4F0
    void Load();                        // 0x57D6D0
};

VALIDATE_SIZE(CScriptResourceManager::tScriptResource, 0x18);
VALIDATE_OFFSET(CScriptResourceManager::tScriptResource, m_nModelId, 0x00);
VALIDATE_OFFSET(CScriptResourceManager::tScriptResource, m_pRunningScript, 0x08);
VALIDATE_OFFSET(CScriptResourceManager::tScriptResource, m_nType, 0x10);
VALIDATE_SIZE(CScriptResourceManager, 0x708);
VALIDATE_OFFSET(CScriptResourceManager, m_resources, 0x00);
