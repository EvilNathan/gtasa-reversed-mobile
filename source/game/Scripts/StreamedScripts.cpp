#include "StreamedScripts.h"

#include <cstring>
#include <strings.h>

#include "RunningScript.h"

// CStreamedScripts — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...), 0x3FF6F0..0x3FFB48.
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly) unless marked INFERENSI / BELUM TERBUKTI.
// Quirks are kept as-is and noted where they look like original bugs.
//
// External classes owned by other workers / not yet reversed are
// declared minimally below with their original mangled names (same
// convention as RunningScript.cpp). Coordinator dedupe: minimal
// CTheScripts vs TheScripts.h (blocked by its placeholder
// CRunningScript), minimal CStreaming vs Core/Streaming.h, and
// RwStreamRead vs Animation/AnimManager.h's declaration.

struct RwStream;
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length); // 0x28091C

class CTheScripts {
public:
    static uint8 ScriptSpace[]; // 0x9A2038
    static bool CheckStreamedScriptVersion(RwStream* stream, char* name);
    static CRunningScript* StartNewScript(uint8* ip);
};

class CStreaming {
public:
    static void RequestModel(int32 model, int32 flags);
    static void LoadAllRequestedModels(bool bPriorityOnly);
    static void SetMissionDoesntRequireModel(int32 model);
};

// Unmangled global (0xC885F5); byte-sized, tested for != 0 (TERAMATI).
extern uint8 ext_IsMissionSave asm("IsMissionSave");

// Model-id base for streamed scripts (TERAMATI: index + 0x6676 in
// StartNewStreamedScript; INFERENSI: SCM block in CStreaming).
static constexpr int32 kStreamedScriptModelBase = 0x6676;

// 0x3FF6F0
void CStreamedScripts::Initialise() {
    for (auto& script : ScriptStructures) {
        script.pStreamedScriptMemory = nullptr;
        script.NumberOfUsers = 0;
        script.IndexUsedByScriptFile = -1;
        script.Filename[0] = '\0'; // quirk: rest of Filename not cleared
        script.SizeInBytes = 0;
    }
    SizeOfLargestStreamedScript = 0;
    NumberOfStreamedScripts = 0;
}

// 0x3FF728 — quirk: only NumberOfUsers is reset, memory pointers and
// filenames survive a re-initialise.
void CStreamedScripts::ReInitialise() {
    for (auto& script : ScriptStructures)
        script.NumberOfUsers = 0;
}

// 0x3FF740 — quirk: no bounds check against the 82 slots and strcpy
// into the 20-byte Filename; returns the index just registered.
int32 CStreamedScripts::RegisterScript(const char* filename) {
    std::strcpy(ScriptStructures[NumberOfStreamedScripts].Filename, filename);
    return NumberOfStreamedScripts++;
}

// 0x3FF784 / 0x3FF7E0 — the two bodies are byte-identical in the
// target (TERAMATI): case-insensitive compare, -1 when not found.
// Whatever distinguished Quiet on PC (assert) is compiled out here.
int32 CStreamedScripts::FindStreamedScriptQuiet(const char* filename) {
    for (int32 i = 0; i < NumberOfStreamedScripts; ++i) {
        if (strcasecmp(ScriptStructures[i].Filename, filename) == 0)
            return i;
    }
    return -1;
}

int32 CStreamedScripts::FindStreamedScript(const char* filename) {
    for (int32 i = 0; i < NumberOfStreamedScripts; ++i) {
        if (strcasecmp(ScriptStructures[i].Filename, filename) == 0)
            return i;
    }
    return -1;
}

// 0x3FF83C — walks the main script header in ScriptSpace: three
// unaligned int32 hops at +3 (TERAMATI; INFERENSI: skipping the
// globals/models/missions sections of main.scm), then at the landed
// base: SizeOfLargestStreamedScript at +8 and 28-byte records at
// +0x10 (char name[20], int32 unused at +0x14, int32 size at +0x18).
// Each record is matched by name against the registered scripts and
// stamps IndexUsedByScriptFile/SizeInBytes. Quirk: a record whose
// name is not registered indexes ScriptStructures[-1] and writes
// before this object — kept as-is (BELUM TERBUKTI whether the data
// can actually contain such a record).
void CStreamedScripts::ReadStreamedScriptData() {
    uint8* base = CTheScripts::ScriptSpace;
    for (int32 hop = 0; hop < 3; ++hop) {
        int32 offset;
        std::memcpy(&offset, base + 3, sizeof(offset)); // unaligned +3
        base += offset;
    }
    std::memcpy(&SizeOfLargestStreamedScript, base + 8,
                sizeof(SizeOfLargestStreamedScript));

    struct ScriptFileRecord {
        char name[20];
        int32 _unused14;
        int32 sizeInBytes;
    };
    static_assert(sizeof(ScriptFileRecord) == 28, "record stride");
    const auto* records =
        reinterpret_cast<const ScriptFileRecord*>(base + 0x10);

    for (int32 i = 0; i < NumberOfStreamedScripts; ++i) {
        // Original copies the 20 name bytes to the stack first
        // (TERAMATI); a full 20-char name has no NUL in the copy.
        char name[20];
        std::memcpy(name, records[i].name, sizeof(name));
        const int32 index = FindStreamedScriptQuiet(name);
        ScriptStructures[index].IndexUsedByScriptFile = static_cast<int16>(i);
        ScriptStructures[index].SizeInBytes = records[i].sizeInBytes;
    }
}

// 0x3FF95C — scans all 82 slots (not just the registered ones),
// returns -1 when no slot carries this script-file index.
int16 CStreamedScripts::GetProperIndexFromIndexUsedByScript(int16 index) {
    for (int16 i = 0; i < 82; ++i) {
        if (ScriptStructures[i].IndexUsedByScriptFile == index)
            return i;
    }
    return -1;
}

// 0x3FF998 — "UnKown" is the literal in the target (sic, TERAMATI
// at 0x741BF8). Memory is stored before the read; read result and
// allocation failure are not checked (quirks).
bool CStreamedScripts::LoadStreamedScript(RwStream* stream, int32 index) {
    if (!CTheScripts::CheckStreamedScriptVersion(
            stream, const_cast<char*>("UnKown")))
        return false;
    auto& script = ScriptStructures[index];
    script.pStreamedScriptMemory = new uint8[script.SizeInBytes];
    RwStreamRead(stream, script.pStreamedScriptMemory,
                 static_cast<uint32>(script.SizeInBytes));
    return true;
}

// 0x3FFA10 — on a mission save (IsMissionSave) a missing script is
// requested through CStreaming and loaded synchronously first.
// SetMissionDoesntRequireModel runs whenever the script starts,
// even if it was already in memory (TERAMATI).
CRunningScript* CStreamedScripts::StartNewStreamedScript(int32 index) {
    auto& script = ScriptStructures[index];
    if (!script.pStreamedScriptMemory && ext_IsMissionSave) {
        CStreaming::RequestModel(index + kStreamedScriptModelBase, 12);
        CStreaming::LoadAllRequestedModels(false);
    }
    if (!script.pStreamedScriptMemory)
        return nullptr;
    CRunningScript* running =
        CTheScripts::StartNewScript(script.pStreamedScriptMemory);
    running->BaseAddressOfThisScript = script.pStreamedScriptMemory;
    running->bIsThisAStreamedScript = 1;
    ++script.NumberOfUsers;
    CStreaming::SetMissionDoesntRequireModel(index + kStreamedScriptModelBase);
    return running;
}

// 0x3FFACC — NumberOfUsers is not touched (quirk).
void CStreamedScripts::RemoveStreamedScriptFromMemory(int32 index) {
    auto& script = ScriptStructures[index];
    if (script.pStreamedScriptMemory)
        delete[] script.pStreamedScriptMemory;
    script.pStreamedScriptMemory = nullptr;
}

// 0x3FFAFC — no bounds check (quirk).
const char* CStreamedScripts::GetStreamedScriptFilename(uint16 index) {
    return ScriptStructures[index].Filename;
}

// 0x3FFB10 — scans all 82 slots; quirk: returns 82 (not -1) when no
// slot starts at this address.
int32 CStreamedScripts::GetStreamedScriptWithThisStartAddress(uint8* address) {
    for (uint16 i = 0; i < 82; ++i) {
        if (ScriptStructures[i].pStreamedScriptMemory == address)
            return i;
    }
    return 82;
}
