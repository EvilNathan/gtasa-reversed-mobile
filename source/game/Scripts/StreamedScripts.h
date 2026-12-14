#pragma once

#include "../../core/Types.h"

// CStreamedScripts — reversed from libGTASA.so arm64 disassembly/DWARF
// (locked build, SHA-256 12527bfd...; DWARF Control/script.h:913-962,
// byte_size 0xCD8; bodies in Control/script11.cpp, 0x3FF6F0..0x3FFB48,
// 12 ledger symbols). Status: reversed, NOT verified on device.
// Member names/types/offsets TERAMATI in DWARF + disassembly.
// The single instance is CTheScripts::StreamedScripts (0x9F6DC0,
// 3288 bytes = 0xCD8, TERAMATI in TheScripts.h).
//
// Coordinator dedupe: TheScripts.cpp and RunningScript.cpp each declare
// a minimal local CStreamedScripts (subset of methods below); replace
// those with this header. TheScripts.h's placeholder CRunningScript
// (char[0x130]) still blocks including TheScripts.h + RunningScript.h
// together — StreamedScripts.cpp therefore declares CTheScripts
// minimally, same convention as RunningScript.cpp.

class CRunningScript;
struct RwStream;

// DWARF script.h:913, byte_size 0x28. Lines 917/919/921/923 in the
// original are blank/comment (no members between the ones below).
struct streamed_script_struct {
    uint8* pStreamedScriptMemory;   // +0x00
    uint8 NumberOfUsers;            // +0x08
    uint8 _pad9;
    int16 IndexUsedByScriptFile;    // +0x0A (-1 until ReadStreamedScriptData)
    char Filename[20];              // +0x0C
    int32 SizeInBytes;              // +0x20
    int32 _pad24;
};
VALIDATE_SIZE(streamed_script_struct, 0x28);
VALIDATE_OFFSET(streamed_script_struct, pStreamedScriptMemory, 0x00);
VALIDATE_OFFSET(streamed_script_struct, NumberOfUsers, 0x08);
VALIDATE_OFFSET(streamed_script_struct, IndexUsedByScriptFile, 0x0A);
VALIDATE_OFFSET(streamed_script_struct, Filename, 0x0C);
VALIDATE_OFFSET(streamed_script_struct, SizeInBytes, 0x20);

class CStreamedScripts {
public:
    streamed_script_struct ScriptStructures[82]; // +0x000
    uint32 SizeOfLargestStreamedScript;          // +0xCD0
    uint16 NumberOfStreamedScripts;              // +0xCD4
    uint16 _padCD6;

    // Inline in the original (DWARF-declared, no ledger symbol;
    // TERAMATI inlined at call sites, e.g. RunningScript.cpp's
    // NumberOfUsers decrement via raw offset +8).
    uint16 GetNumberOfStreamedScripts() { return NumberOfStreamedScripts; }
    uint8 GetNumUsersOfStreamedScript(int32 index) {
        return ScriptStructures[index].NumberOfUsers;
    }
    void SetNumUsersOfStreamedScript(int32 index, uint8 numUsers) {
        ScriptStructures[index].NumberOfUsers = numUsers;
    }
    uint8* GetPointerToStreamedScriptMemory(int32 index) {
        return ScriptStructures[index].pStreamedScriptMemory;
    }

    void Initialise();                                  // 0x3FF6F0
    void ReInitialise();                                // 0x3FF728
    int32 RegisterScript(const char* filename);         // 0x3FF740
    void ReadStreamedScriptData();                      // 0x3FF83C
    int16 GetProperIndexFromIndexUsedByScript(int16 index); // 0x3FF95C
    int32 FindStreamedScriptQuiet(const char* filename);    // 0x3FF784
    int32 FindStreamedScript(const char* filename);         // 0x3FF7E0
    bool LoadStreamedScript(RwStream* stream, int32 index); // 0x3FF998
    CRunningScript* StartNewStreamedScript(int32 index);    // 0x3FFA10
    void RemoveStreamedScriptFromMemory(int32 index);       // 0x3FFACC
    const char* GetStreamedScriptFilename(uint16 index);    // 0x3FFAFC
    int32 GetStreamedScriptWithThisStartAddress(uint8* address); // 0x3FFB10
};
VALIDATE_SIZE(CStreamedScripts, 0xCD8);
VALIDATE_OFFSET(CStreamedScripts, ScriptStructures, 0x000);
VALIDATE_OFFSET(CStreamedScripts, SizeOfLargestStreamedScript, 0xCD0);
VALIDATE_OFFSET(CStreamedScripts, NumberOfStreamedScripts, 0xCD4);
