// Host tests for CStreamedScripts (reversed, not verified on device).
// Externals already reversed in the repo (CTheScripts, CStreaming)
// get weak stubs; RwStreamRead and IsMissionSave are not reversed
// yet and have weak inert stubs in collision_stubs.cpp, so their
// stubs here are strong.
#include <cstdio>
#include <cstring>

#include "../source/game/Scripts/RunningScript.h"
#include "../source/game/Scripts/StreamedScripts.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- minimal external declarations (mirror StreamedScripts.cpp) ----
struct RwStream;
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length);

class CTheScripts {
public:
    static uint8 ScriptSpace[339000];
    static bool CheckStreamedScriptVersion(RwStream* stream, char* name);
    static CRunningScript* StartNewScript(uint8* ip);
};
class CStreaming {
public:
    static void RequestModel(int32 model, int32 flags);
    static void LoadAllRequestedModels(bool bPriorityOnly);
    static void SetMissionDoesntRequireModel(int32 model);
};
uint8 g_isMissionSave asm("IsMissionSave");

// ---- recording stub state -------------------------------------------
static bool g_versionOk = true;
static char g_versionName[32] = {};
static CRunningScript g_runningScript;
static uint8* g_startedAt = nullptr;
static int32 g_requestedModel = -1;
static int32 g_requestedFlags = -1;
static int g_loadAllCalls = 0;
static bool g_loadAllPriority = true;
static int32 g_doesntRequireModel = -1;
static uint32 g_readLength = 0;
static CStreamedScripts* g_streamTarget = nullptr; // filled by LoadAll

__attribute__((weak)) uint8 CTheScripts::ScriptSpace[339000];

__attribute__((weak)) bool CTheScripts::CheckStreamedScriptVersion(RwStream*,
                                                                    char* name) {
    std::strncpy(g_versionName, name, sizeof(g_versionName) - 1);
    return g_versionOk;
}
__attribute__((weak)) CRunningScript* CTheScripts::StartNewScript(uint8* ip) {
    g_startedAt = ip;
    return &g_runningScript;
}
__attribute__((weak)) void CStreaming::RequestModel(int32 model, int32 flags) {
    g_requestedModel = model;
    g_requestedFlags = flags;
}
__attribute__((weak)) void CStreaming::LoadAllRequestedModels(bool priority) {
    ++g_loadAllCalls;
    g_loadAllPriority = priority;
    if (g_streamTarget && g_requestedModel >= 0x6676) {
        auto& s = g_streamTarget
                      ->ScriptStructures[g_requestedModel - 0x6676];
        s.pStreamedScriptMemory = new uint8[s.SizeInBytes];
    }
}
__attribute__((weak)) void CStreaming::SetMissionDoesntRequireModel(int32 m) {
    g_doesntRequireModel = m;
}
// Strong: not reversed yet (weak inert stub in collision_stubs.cpp).
uint32 RwStreamRead(RwStream*, void* data, uint32 length) {
    g_readLength = length;
    std::memset(data, 0xAB, length);
    return length;
}

int main() {
    static CStreamedScripts scripts;
    // Dirty state Initialise must mostly clear.
    scripts.ScriptStructures[3].Filename[1] = 'x';
    scripts.ScriptStructures[3].NumberOfUsers = 7;
    scripts.NumberOfStreamedScripts = 55;
    scripts.SizeOfLargestStreamedScript = 999;
    scripts.Initialise();
    CHECK(scripts.NumberOfStreamedScripts == 0);
    CHECK(scripts.SizeOfLargestStreamedScript == 0);
    CHECK(scripts.GetNumberOfStreamedScripts() == 0);
    for (int32 i = 0; i < 82; ++i) {
        const auto& s = scripts.ScriptStructures[i];
        CHECK(s.pStreamedScriptMemory == nullptr);
        CHECK(s.NumberOfUsers == 0);
        CHECK(s.IndexUsedByScriptFile == -1);
        CHECK(s.Filename[0] == '\0');
        CHECK(s.SizeInBytes == 0);
    }
    CHECK(scripts.ScriptStructures[3].Filename[1] == 'x'); // quirk kept

    // Register + find (case-insensitive, both variants).
    CHECK(scripts.RegisterScript("main") == 0);
    CHECK(scripts.RegisterScript("Barber") == 1);
    CHECK(scripts.RegisterScript("gym") == 2);
    CHECK(scripts.NumberOfStreamedScripts == 3);
    CHECK(scripts.FindStreamedScript("BARBER") == 1);
    CHECK(scripts.FindStreamedScriptQuiet("gym") == 2);
    CHECK(scripts.FindStreamedScript("nope") == -1);
    CHECK(scripts.FindStreamedScriptQuiet("nope") == -1);
    CHECK(std::strcmp(scripts.GetStreamedScriptFilename(1), "Barber") == 0);

    // ReadStreamedScriptData: build a fake main.scm header chain.
    // Three unaligned +3 hops, then largest at +8, records at +0x10.
    uint8* space = CTheScripts::ScriptSpace;
    std::memset(space, 0, 4096);
    auto put32 = [](uint8* at, int32 v) { std::memcpy(at, &v, 4); };
    put32(space + 3, 100);        // hop 1 -> +100
    put32(space + 100 + 3, 100);  // hop 2 -> +200
    put32(space + 200 + 3, 100);  // hop 3 -> +300
    uint8* base = space + 300;
    put32(base + 8, 4242); // SizeOfLargestStreamedScript
    struct Rec { char name[20]; int32 unused; int32 size; };
    Rec recs[3] = {};
    std::strcpy(recs[0].name, "GYM");    recs[0].size = 300;
    std::strcpy(recs[1].name, "main");   recs[1].size = 100;
    std::strcpy(recs[2].name, "barber"); recs[2].size = 200;
    std::memcpy(base + 0x10, recs, sizeof(recs));
    scripts.ReadStreamedScriptData();
    CHECK(scripts.SizeOfLargestStreamedScript == 4242);
    CHECK(scripts.ScriptStructures[2].IndexUsedByScriptFile == 0);
    CHECK(scripts.ScriptStructures[2].SizeInBytes == 300);
    CHECK(scripts.ScriptStructures[0].IndexUsedByScriptFile == 1);
    CHECK(scripts.ScriptStructures[0].SizeInBytes == 100);
    CHECK(scripts.ScriptStructures[1].IndexUsedByScriptFile == 2);
    CHECK(scripts.ScriptStructures[1].SizeInBytes == 200);
    CHECK(scripts.GetProperIndexFromIndexUsedByScript(0) == 2);
    CHECK(scripts.GetProperIndexFromIndexUsedByScript(2) == 1);
    CHECK(scripts.GetProperIndexFromIndexUsedByScript(77) == -1);
    CHECK(scripts.GetProperIndexFromIndexUsedByScript(-1) == 3); // unregistered slot

    // LoadStreamedScript: version gate, allocation, read.
    g_versionOk = false;
    CHECK(!scripts.LoadStreamedScript(nullptr, 0));
    CHECK(std::strcmp(g_versionName, "UnKown") == 0); // sic
    CHECK(scripts.ScriptStructures[0].pStreamedScriptMemory == nullptr);
    g_versionOk = true;
    CHECK(scripts.LoadStreamedScript(nullptr, 0));
    CHECK(g_readLength == 100);
    uint8* mem0 = scripts.GetPointerToStreamedScriptMemory(0);
    CHECK(mem0 != nullptr && mem0[0] == 0xAB && mem0[99] == 0xAB);
    CHECK(scripts.GetStreamedScriptWithThisStartAddress(mem0) == 0);
    static uint8 elsewhere;
    CHECK(scripts.GetStreamedScriptWithThisStartAddress(&elsewhere) == 82);

    // StartNewStreamedScript with memory present.
    g_isMissionSave = 0;
    g_runningScript = CRunningScript{};
    CRunningScript* running = scripts.StartNewStreamedScript(0);
    CHECK(running == &g_runningScript);
    CHECK(g_startedAt == mem0);
    CHECK(running->BaseAddressOfThisScript == mem0);
    CHECK(running->bIsThisAStreamedScript == 1);
    CHECK(scripts.GetNumUsersOfStreamedScript(0) == 1);
    CHECK(g_doesntRequireModel == 0x6676);
    CHECK(g_loadAllCalls == 0);

    // Missing memory, not a mission save: nullptr, no streaming.
    CHECK(scripts.StartNewStreamedScript(1) == nullptr);
    CHECK(g_loadAllCalls == 0);

    // Missing memory on mission save: request + load, then start.
    g_isMissionSave = 1;
    g_streamTarget = &scripts;
    running = scripts.StartNewStreamedScript(1);
    CHECK(running == &g_runningScript);
    CHECK(g_requestedModel == 0x6676 + 1);
    CHECK(g_requestedFlags == 12);
    CHECK(g_loadAllCalls == 1 && !g_loadAllPriority);
    CHECK(scripts.ScriptStructures[1].pStreamedScriptMemory != nullptr);
    CHECK(scripts.GetNumUsersOfStreamedScript(1) == 1);
    CHECK(g_doesntRequireModel == 0x6676 + 1);
    g_streamTarget = nullptr;
    g_isMissionSave = 0;

    // ReInitialise only zeroes user counts.
    scripts.SetNumUsersOfStreamedScript(2, 5);
    scripts.ReInitialise();
    CHECK(scripts.GetNumUsersOfStreamedScript(0) == 0);
    CHECK(scripts.GetNumUsersOfStreamedScript(1) == 0);
    CHECK(scripts.GetNumUsersOfStreamedScript(2) == 0);
    CHECK(scripts.ScriptStructures[0].pStreamedScriptMemory == mem0);

    // RemoveStreamedScriptFromMemory frees and nulls; idempotent.
    scripts.RemoveStreamedScriptFromMemory(0);
    CHECK(scripts.ScriptStructures[0].pStreamedScriptMemory == nullptr);
    scripts.RemoveStreamedScriptFromMemory(0);
    scripts.RemoveStreamedScriptFromMemory(1);
    CHECK(scripts.ScriptStructures[1].pStreamedScriptMemory == nullptr);

    if (failures == 0)
        std::printf("test_streamed_scripts: OK\n");
    return failures ? 1 : 0;
}
