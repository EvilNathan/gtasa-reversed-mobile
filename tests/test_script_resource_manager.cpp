// Host tests for CScriptResourceManager (reversed, not verified on
// device). Externals already reversed in the repo (CTheScripts,
// CStreaming, CGenericGameStorage, CModelInfo) get weak stubs;
// SaveStreamedScripts is not reversed yet and has a weak inert stub
// in collision_stubs.cpp, so its stub here is strong.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Scripts/ScriptResourceManager.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- minimal external declarations (mirror the .cpp) ----------------
class CTheScripts {
public:
    static CRunningScript ScriptsArray[96];
    static int32 GetScriptIndexFromPointer(CRunningScript* script);
};
class CStreaming {
public:
    static void RequestModel(int32 model, int32 flags);
    static void RequestSpecialChar(int32 model, const char* name,
                                   int32 flags);
    static void LoadAllRequestedModels(bool bPriorityOnly);
};
class CGenericGameStorage {
public:
    static bool _SaveDataToWorkBuffer(void* data, int32 size);
    static bool _LoadDataFromWorkBuffer(void* data, int32 size);
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[20000];
};
extern uint8 SaveStreamedScripts;

// ---- recording stub state -------------------------------------------
static std::vector<uint8> g_saved;
static std::vector<uint8> g_loadData;
static size_t g_loadPos = 0;
static int32 g_reqModel = -1, g_reqFlags = -1, g_reqCalls = 0;
static int32 g_specialModel = -1, g_specialFlags = -1;
static char g_specialName[64] = {};
static int g_loadAllCalls = 0;
static bool g_loadAllPriority = true;

__attribute__((weak)) CRunningScript CTheScripts::ScriptsArray[96];
__attribute__((weak)) int32
CTheScripts::GetScriptIndexFromPointer(CRunningScript* script) {
    return static_cast<int32>(script - ScriptsArray);
}
__attribute__((weak)) void CStreaming::RequestModel(int32 model,
                                                    int32 flags) {
    g_reqModel = model;
    g_reqFlags = flags;
    ++g_reqCalls;
}
__attribute__((weak)) void
CStreaming::RequestSpecialChar(int32 model, const char* name,
                               int32 flags) {
    g_specialModel = model;
    g_specialFlags = flags;
    std::strncpy(g_specialName, name, sizeof(g_specialName) - 1);
}
__attribute__((weak)) void
CStreaming::LoadAllRequestedModels(bool priority) {
    ++g_loadAllCalls;
    g_loadAllPriority = priority;
}
__attribute__((weak)) bool
CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
    return true;
}
__attribute__((weak)) bool
CGenericGameStorage::_LoadDataFromWorkBuffer(void* data, int32 size) {
    std::memcpy(data, g_loadData.data() + g_loadPos,
                static_cast<size_t>(size));
    g_loadPos += static_cast<size_t>(size);
    return true;
}
__attribute__((weak)) void* CModelInfo::ms_modelInfoPtrs[20000];
// Strong: not reversed yet (weak inert stub in collision_stubs.cpp).
uint8 SaveStreamedScripts = 0;

template <typename T>
static T SavedAt(size_t off) {
    T v;
    std::memcpy(&v, g_saved.data() + off, sizeof(T));
    return v;
}
template <typename T>
static void PushLoad(T v) {
    const uint8* p = reinterpret_cast<const uint8*>(&v);
    g_loadData.insert(g_loadData.end(), p, p + sizeof(T));
}

int main() {
    static CScriptResourceManager mgr;
    CRunningScript* s0 = &CTheScripts::ScriptsArray[0];
    CRunningScript* s1 = &CTheScripts::ScriptsArray[1];
    for (auto& s : CTheScripts::ScriptsArray) {
        s.bIsThisAStreamedScript = 0;
        s.ScriptBrainType = -1; // not streamed
    }

    // Initialise clears all 75 slots.
    std::memset(&mgr, 0xAA, sizeof(mgr));
    mgr.Initialise();
    for (const auto& r : mgr.m_resources)
        CHECK(r.m_nModelId == -1 && r.m_nType == 0 &&
              r.m_pRunningScript == nullptr);

    // Add: quirk — LAST free slot wins.
    mgr.AddToResourceManager(411, 2, s0);
    CHECK(mgr.m_resources[74].m_nModelId == 411 &&
          mgr.m_resources[74].m_nType == 2);
    CHECK(mgr.m_resources[74].m_pRunningScript == s0);
    // Duplicate exact triple is ignored.
    mgr.AddToResourceManager(411, 2, s0);
    CHECK(mgr.m_resources[73].m_nType == 0);
    CHECK(mgr.HasResourceBeenRequested(411, 2));
    CHECK(!mgr.HasResourceBeenRequested(411, 1));
    CHECK(!mgr.HasResourceBeenRequested(412, 2));
    // Same model+type, other script: second entry.
    mgr.AddToResourceManager(411, 2, s1);
    CHECK(mgr.m_resources[73].m_pRunningScript == s1);

    // Remove s0: cleared, but s1 still holds it -> false.
    CHECK(!mgr.RemoveFromResourceManager(411, 2, s0));
    CHECK(mgr.m_resources[74].m_nType == 0 &&
          mgr.m_resources[74].m_nModelId == -1);
    // Remove s1: now unused -> true. Removing again: quirk true.
    CHECK(mgr.RemoveFromResourceManager(411, 2, s1));
    CHECK(mgr.RemoveFromResourceManager(411, 2, s1));
    CHECK(!mgr.HasResourceBeenRequested(411, 2));

    // Type truncation: stored uint16, duplicate check uses full
    // uint32 so re-adding 0x10002 does not dedupe against stored 2.
    mgr.AddToResourceManager(500, 0x10002, s0);
    CHECK(mgr.m_resources[74].m_nType == 2);
    CHECK(!mgr.HasResourceBeenRequested(500, 0x10002));
    CHECK(mgr.HasResourceBeenRequested(500, 2));
    mgr.Initialise();

    // Full table: add silently dropped.
    for (int32 i = 0; i < 75; ++i)
        mgr.AddToResourceManager(1000 + i, 2, s0);
    mgr.AddToResourceManager(9999, 2, s0);
    CHECK(!mgr.HasResourceBeenRequested(9999, 2));
    mgr.Initialise();

    // Save: non-streamed entry + streamed entry (skipped unless
    // SaveStreamedScripts) + special char entry with name.
    static uint8 modelInfo[64];
    std::memcpy(modelInfo + 0xC, "SPECIAL", 8);
    CModelInfo::ms_modelInfoPtrs[292] = modelInfo;
    mgr.m_resources[3] = {411, 0, s0, 2, {}};
    mgr.m_resources[5] = {292, 0, s0, 2, {}};
    CTheScripts::ScriptsArray[2].bIsThisAStreamedScript = 1;
    mgr.m_resources[7] = {411, 0, &CTheScripts::ScriptsArray[2], 2, {}};
    SaveStreamedScripts = 0;
    g_saved.clear();
    mgr.Save();
    CHECK(SavedAt<uint16>(0) == 2);
    // entry slot 3: slot, script idx, model, type
    CHECK(SavedAt<uint16>(2) == 3 && SavedAt<uint16>(4) == 0 &&
          SavedAt<int32>(6) == 411 && SavedAt<uint16>(10) == 2);
    // entry slot 5: + name len + "SPECIAL\0"
    CHECK(SavedAt<uint16>(12) == 5 && SavedAt<int32>(16) == 292);
    CHECK(SavedAt<int32>(22) == 8);
    CHECK(std::memcmp(g_saved.data() + 26, "SPECIAL", 8) == 0);
    CHECK(g_saved.size() == 34);
    // With SaveStreamedScripts the streamed entry is included.
    SaveStreamedScripts = 1;
    g_saved.clear();
    mgr.Save();
    CHECK(SavedAt<uint16>(0) == 3);
    SaveStreamedScripts = 0;

    // Load: special char, TXD (type 1), plain model (type 2
    // out of special range), unknown type (no request).
    mgr.Initialise();
    mgr.m_resources[9].m_nModelId = 777; // quirk: survives Load
    g_loadData.clear();
    g_loadPos = 0;
    PushLoad<uint16>(4);
    PushLoad<uint16>(3); PushLoad<uint16>(1);
    PushLoad<int32>(293); PushLoad<uint16>(2);
    PushLoad<int32>(5);
    g_loadData.insert(g_loadData.end(), {'H', 'E', 'R', 'O', 0});
    PushLoad<uint16>(4); PushLoad<uint16>(0);
    PushLoad<int32>(10); PushLoad<uint16>(1);
    PushLoad<uint16>(6); PushLoad<uint16>(0);
    PushLoad<int32>(411); PushLoad<uint16>(2);
    PushLoad<uint16>(8); PushLoad<uint16>(0);
    PushLoad<int32>(55); PushLoad<uint16>(9);
    g_reqCalls = 0;
    g_loadAllCalls = 0;
    mgr.Load();
    CHECK(mgr.m_resources[3].m_pRunningScript == s1 &&
          mgr.m_resources[3].m_nModelId == 293 &&
          mgr.m_resources[3].m_nType == 2);
    CHECK(g_specialModel == 3 && g_specialFlags == 12 &&
          std::strcmp(g_specialName, "HERO") == 0);
    CHECK(mgr.m_resources[9].m_nModelId == 777);
    CHECK(g_reqCalls == 2); // TXD + plain model; type 9 none
    CHECK(g_reqModel == 411 && g_reqFlags == 12); // last request
    CHECK(g_loadAllCalls == 1 && !g_loadAllPriority);

    // TXD request values in isolation.
    g_loadData.clear();
    g_loadPos = 0;
    PushLoad<uint16>(1);
    PushLoad<uint16>(0); PushLoad<uint16>(0);
    PushLoad<int32>(10); PushLoad<uint16>(1);
    mgr.Load();
    CHECK(g_reqModel == 10 + 25575 && g_reqFlags == 4);

    // Empty save load still calls LoadAllRequestedModels(false).
    g_loadData.clear();
    g_loadPos = 0;
    PushLoad<uint16>(0);
    g_loadAllCalls = 0;
    mgr.Load();
    CHECK(g_loadAllCalls == 1 && !g_loadAllPriority);

    if (failures == 0)
        std::printf("test_script_resource_manager: OK\n");
    return failures ? 1 : 0;
}
