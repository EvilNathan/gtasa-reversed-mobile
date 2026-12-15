// Host tests for CClothes. No device, no game process.
// Externals are stubbed with call counters; stubs for symbols
// already reversed elsewhere are weak (attribute in front of
// the out-of-line definition). RwTexDictionaryCreate and the
// data globals below have weak inert stubs in
// collision_stubs.cpp, so their definitions here are strong.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Peds/Clothes.h"
#include "../source/game/Peds/ClothesBuilder.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- stub state ----
static float g_fat = 0.0f, g_muscle = 0.0f;
static int g_statCalls = 0;
static std::vector<std::string> g_log;
static void Log(const char* what) { g_log.push_back(what); }
static int LogCount(const char* what) {
    int n = 0;
    for (auto& s : g_log)
        if (s == what)
            ++n;
    return n;
}

// CPedClothesDesc ctor: unmapped ledger row, no collision stub.
__attribute__((weak)) CPedClothesDesc::CPedClothesDesc() {
    std::memset(this, 0, sizeof(*this));
}

class CStats {
public:
    static float GetStatValue(uint16);
};
__attribute__((weak)) float CStats::GetStatValue(uint16 stat) {
    ++g_statCalls;
    return stat == 21 ? g_fat : g_muscle;
}
class CTimer {
public:
    static void Suspend();
    static void Resume();
};
__attribute__((weak)) void CTimer::Suspend() { Log("suspend"); }
__attribute__((weak)) void CTimer::Resume() { Log("resume"); }

class CStreaming {
public:
    static int32 AddImageToList(const char*, bool);
    static void RequestModel(int32, int32);
    static void SetModelIsDeletable(int32);
    static void LoadAllRequestedModels(bool);
};
static std::string g_imageName;
static bool g_imageRegister = true;
static std::vector<int32> g_requested, g_deletable;
static bool g_loadAllArg = false;
__attribute__((weak)) int32
CStreaming::AddImageToList(const char* name, bool bRegister) {
    g_imageName = name;
    g_imageRegister = bRegister;
    Log("addImage");
    return 42;
}
__attribute__((weak)) void CStreaming::RequestModel(int32 model,
                                                    int32 flags) {
    CHECK(flags == 0x12);
    g_requested.push_back(model);
    Log("requestModel");
}
__attribute__((weak)) void
CStreaming::SetModelIsDeletable(int32 model) {
    g_deletable.push_back(model);
    Log("deletable");
}
__attribute__((weak)) void
CStreaming::LoadAllRequestedModels(bool priority) {
    g_loadAllArg = priority;
    Log("loadAll");
}

class CAnimManager {
public:
    static int32 GetAnimationBlockIndex(const char*);
};
__attribute__((weak)) int32
CAnimManager::GetAnimationBlockIndex(const char* name) {
    return std::strcmp(name, "fat") == 0 ? 10 : 20;
}

class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char*);
};
__attribute__((weak)) uint32
CKeyGen::GetUppercaseKey(const char* str) {
    uint32 hash = 0;
    for (const char* p = str; *p; ++p)
        hash = hash * 31 + (uint8)std::toupper(*p);
    return hash ? hash : 1;
}
static uint32 Key(const char* s) {
    return CKeyGen::GetUppercaseKey(s);
}

class CFileMgr {
public:
    static unsigned long long OpenFile(const char*, const char*);
    static int32 CloseFile(unsigned long long);
};
class CFileLoader {
public:
    static char* LoadLine(unsigned long long);
};
static std::vector<std::string> g_lines;
static size_t g_linePos = 0;
static std::string g_openName, g_openMode;
static int g_closeCalls = 0;
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    g_openName = name;
    g_openMode = mode;
    g_linePos = 0;
    return 7;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    CHECK(file == 7);
    ++g_closeCalls;
    return 0;
}
__attribute__((weak)) char*
CFileLoader::LoadLine(unsigned long long) {
    if (g_linePos >= g_lines.size())
        return nullptr;
    return g_lines[g_linePos++].data();
}

// Unmapped same-TU helper, no collision stub: weak.
__attribute__((weak)) int32 GetClothesModelFromName(const char* name)
    asm("_Z23GetClothesModelFromNamePKc");
__attribute__((weak)) int32 GetClothesModelFromName(const char*) {
    return 777;
}

class CEntity;
class CWorld {
public:
    static void Remove(CEntity*);
};
__attribute__((weak)) void CWorld::Remove(CEntity*) {
    Log("remove");
}
class CPed {
public:
    void Dress();
};
__attribute__((weak)) void CPed::Dress() { Log("dress"); }

class CTaskManager {
public:
    void* GetTaskSecondary(int32) const;
};
static void* g_ikTask = nullptr;
static int32 g_ikSlot = -1;
__attribute__((weak)) void*
CTaskManager::GetTaskSecondary(int32 slot) const {
    g_ikSlot = slot;
    return g_ikTask;
}

static void* g_assoc = (void*)0x1234;
static RpClump* g_extractClump = nullptr;
static RpClump* g_giveClump = nullptr;
static void* g_giveAssoc = nullptr;
__attribute__((weak)) void*
RpAnimBlendClumpExtractAssociations(RpClump* clump)
    asm("_Z35RpAnimBlendClumpExtractAssociationsP7RpClump");
__attribute__((weak)) void*
RpAnimBlendClumpExtractAssociations(RpClump* clump) {
    g_extractClump = clump;
    Log("extract");
    return g_assoc;
}
__attribute__((weak)) void
RpAnimBlendClumpGiveAssociations(RpClump*, void*)
    asm("_Z32RpAnimBlendClumpGiveAssociationsP7RpClump"
        "P21CAnimBlendAssociation");
__attribute__((weak)) void
RpAnimBlendClumpGiveAssociations(RpClump* clump, void* assoc) {
    g_giveClump = clump;
    g_giveAssoc = assoc;
    Log("give");
}

// Strong: weak inert stub exists in collision_stubs.cpp.
static RwTexDictionary g_createdDict;
static int g_dictCreateCalls = 0;
extern "C" RwTexDictionary* RwTexDictionaryCreate() {
    ++g_dictCreateCalls;
    return &g_createdDict;
}

class CBaseModelInfo {
public:
    void AddTexDictionaryRef();
    void RemoveTexDictionaryRef();
};
__attribute__((weak)) void CBaseModelInfo::AddTexDictionaryRef() {
    Log("addTxdRef");
}
__attribute__((weak)) void
CBaseModelInfo::RemoveTexDictionaryRef() {
    Log("removeTxdRef");
}

// CClothesBuilder::CreateSkinnedClump is reversed: weak stub.
static RpClump g_builtClump;
static RpClump* g_createResult = &g_builtClump;
static RpClump* g_createClumpArg = nullptr;
static RwTexDictionary* g_createDictArg = nullptr;
static const CPedClothesDesc* g_createOldArg = nullptr;
static bool g_createForceArg = false;
static uint32 g_createOldModel0 = 0;
static int g_createCalls = 0;
__attribute__((weak)) RpClump* CClothesBuilder::CreateSkinnedClump(
    RpClump* clump, RwTexDictionary* dict, CPedClothesDesc&,
    const CPedClothesDesc* oldDesc, bool force) {
    ++g_createCalls;
    g_createClumpArg = clump;
    g_createDictArg = dict;
    g_createOldArg = oldDesc;
    g_createForceArg = force;
    g_createOldModel0 = oldDesc ? oldDesc->modelsKeyArray[0] : 0;
    Log("createSkinned");
    return g_createResult;
}

// ---- data globals (strong; weak inert in collision_stubs) ----
struct FakeModelInfo {
    uint8 pad00[0x24];
    int16 m_txdIndex;
    uint8 pad26[0x40 - 0x26];
    RpClump* m_pRwObject;
};
static FakeModelInfo g_modelInfo;
void* g_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

struct FakeTxdDef {
    RwTexDictionary* pTxd;
    uint8 pad[0x38];
};
struct FakeTxdPool {
    FakeTxdDef* m_pObjects;
};
static FakeTxdDef g_txdDefs[4];
static FakeTxdPool g_txdPool{g_txdDefs};
FakeTxdPool* g_txdPoolPtr asm("_ZN9CTxdStore11ms_pTxdPoolE") =
    &g_txdPool;

struct FakeAssocGroup {
    uint8* m_pAnimBlock;
    uint8 pad[0x18];
};
static FakeAssocGroup g_assocGroups[64];
FakeAssocGroup* g_assocGroupsPtr
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE") = g_assocGroups;

// ---- fake player / task ----
static void FakeDeleteRwObject(void*) { Log("deleteRwObject"); }
static void FakeSetClump(void*, RpClump*) { Log("setClump"); }
static bool g_makeAbortableArgsOk = false;
static bool FakeMakeAbortable(void*, void* ped, int32 priority,
                              void* event) {
    g_makeAbortableArgsOk = ped != nullptr && priority == 2 &&
                            event == nullptr;
    Log("makeAbortable");
    return true;
}

struct FakePlayer {
    uint8 bytes[0x998];
    void** vtable;
    void* intelligence;
    void* playerData;
    CPedClothesDesc desc;
    RpClump clump;
    FakePlayer() {
        std::memset(bytes, 0, sizeof(bytes));
        static void* vt[16];
        vt[9] = (void*)&FakeDeleteRwObject;
        vtable = vt;
        std::memcpy(bytes, &vtable, sizeof(vtable));
        RpClump* rw = &clump;
        std::memcpy(bytes + 0x20, &rw, sizeof(rw));
        int16 modelIndex = 3;
        std::memcpy(bytes + 0x32, &modelIndex, sizeof(modelIndex));
        intelligence = std::calloc(1, 0x440);
        playerData = std::calloc(1, 0xD8);
        CPedClothesDesc* d = &desc;
        std::memcpy((uint8*)playerData + 0x8, &d, sizeof(d));
        std::memcpy(bytes + 0x538, &intelligence,
                    sizeof(intelligence));
        std::memcpy(bytes + 0x540, &playerData, sizeof(playerData));
    }
    CPlayerPed* Ped() { return (CPlayerPed*)bytes; }
};

int main() {
    // Dependency tables, including out-of-range quirks.
    const int32 dep[18] = {0, 1, 3, 4, 10, 10, 10, 10, 10,
                           10, 10, 10, 10, 5, 6, 7, 8, 9};
    for (int32 i = 0; i < 18; ++i)
        CHECK(CClothes::GetTextureDependency(i) == dep[i]);
    CHECK(CClothes::GetTextureDependency(18) == 10);
    CHECK(CClothes::GetTextureDependency(-1) == 10);
    const int32 tex[10] = {0, 1, 18, 2, 3, 13, 14, 15, 16, 17};
    for (int32 i = 0; i < 10; ++i)
        CHECK(CClothes::GetDependentTexture(i) == tex[i]);
    CHECK(CClothes::GetDependentTexture(10) == 18);
    CHECK(CClothes::GetDependentTexture(-5) == 18);

    // Motion group selection.
    g_fat = 0; g_muscle = 0;
    CHECK(CClothes::GetPlayerMotionGroupToLoad() == 54);
    g_fat = 600; g_muscle = 100;
    CHECK(CClothes::GetPlayerMotionGroupToLoad() == 55);
    g_fat = 600; g_muscle = 700;
    CHECK(CClothes::GetPlayerMotionGroupToLoad() == 56);
    g_fat = 500; g_muscle = 501;
    CHECK(CClothes::GetPlayerMotionGroupToLoad() == 56);
    g_fat = 501; g_muscle = 501;
    CHECK(CClothes::GetPlayerMotionGroupToLoad() == 56);

    // Default group falls back until the block is loaded.
    static uint8 block[0x20];
    std::memset(block, 0, sizeof(block));
    g_assocGroups[55].m_pAnimBlock = block;
    g_assocGroups[56].m_pAnimBlock = nullptr;
    g_fat = 600; g_muscle = 100;
    CHECK(CClothes::GetDefaultPlayerMotionGroup() == 54);
    block[0x10] = 1;
    CHECK(CClothes::GetDefaultPlayerMotionGroup() == 55);
    g_fat = 0; g_muscle = 700;
    CHECK(CClothes::GetDefaultPlayerMotionGroup() == 54);
    g_fat = 0; g_muscle = 0;
    CHECK(CClothes::GetDefaultPlayerMotionGroup() == 54);

    // RequestMotionGroupAnims branches.
    g_requested.clear(); g_deletable.clear();
    g_fat = 600; g_muscle = 100;
    CClothes::RequestMotionGroupAnims();
    CHECK(g_requested.size() == 1 &&
          g_requested[0] == 10 + 25575);
    CHECK(g_deletable.size() == 1 &&
          g_deletable[0] == 20 + 25575);
    g_requested.clear(); g_deletable.clear();
    g_fat = 0; g_muscle = 700;
    CClothes::RequestMotionGroupAnims();
    CHECK(g_requested.size() == 1 &&
          g_requested[0] == 20 + 25575);
    CHECK(g_deletable.size() == 1 &&
          g_deletable[0] == 10 + 25575);
    g_requested.clear(); g_deletable.clear();
    g_fat = 0; g_muscle = 0;
    CClothes::RequestMotionGroupAnims();
    CHECK(g_requested.empty());
    CHECK(g_deletable.size() == 2 &&
          g_deletable[0] == 20 + 25575 &&
          g_deletable[1] == 10 + 25575);

    // LoadClothesFile rule stream.
    g_lines = {
        "# comment",
        "cuts outside block",
        "rule",
        "cuts torso_a legs_a",
        "SETC shirt1 model1 - tex2",
        "hide hat1 hatmodel",
        "ignore ig1",
        " exclusive ex1",
        " endexclusive ex2",
        " endignore ig2",
        "tex t1 t2",
        "bogus b1 b2",
        "end",
        "cuts after end",
    };
    CClothes::LoadClothesFile();
    CHECK(g_openName == "DATA\\CLOTHES.DAT");
    CHECK(g_openMode == "r");
    CHECK(g_closeCalls == 1);
    const uint32 expected[] = {
        0, Key("torso_a"), Key("legs_a"),
        1, Key("shirt1"), 777, 0, Key("tex2"),
        3, Key("hat1"), 777,
        5, Key("ig1"),
        7, Key("ex1"),
        6, Key("ex2"),
        4, Key("ig2"),
        2, Key("t1"), Key("t2"),
        2, Key("b1"), Key("b2"), // unknown tag reuses previous
    };
    CHECK(CClothes::ms_numRuleTags ==
          sizeof(expected) / sizeof(expected[0]));
    for (uint32 i = 0; i < CClothes::ms_numRuleTags; ++i)
        CHECK(CClothes::ms_clothesRules[i] == expected[i]);

    // Init: image registration + empty file; old state reset is
    // observed through RebuildPlayer below.
    g_lines.clear();
    CClothes::Init();
    CHECK(g_imageName == "TEXDB\\PLAYER.IMG");
    CHECK(!g_imageRegister);
    CHECK(CClothes::ms_clothesImageId == 42);
    CHECK(CClothes::ms_numRuleTags == 0);

    // ConstructPedModel success + missing dictionary creation.
    std::memset(&g_modelInfo, 0, sizeof(g_modelInfo));
    static RpClump modelClump;
    g_modelInfo.m_txdIndex = 2;
    g_modelInfo.m_pRwObject = &modelClump;
    // The vtable pointer lives at offset 0 of the model info.
    static void* modelVtable[20];
    modelVtable[9] = (void*)&FakeDeleteRwObject;
    modelVtable[17] = (void*)&FakeSetClump;
    void** vtPtr = modelVtable;
    std::memcpy(&g_modelInfo, &vtPtr, sizeof(vtPtr));
    g_modelInfoPtrs[3] = &g_modelInfo;
    g_txdDefs[2].pTxd = nullptr;
    g_log.clear();
    g_createResult = &g_builtClump;
    g_fat = 0; g_muscle = 0;
    CPedClothesDesc desc;
    CClothes::ConstructPedModel(3, desc, nullptr, true);
    CHECK(g_dictCreateCalls == 1);
    CHECK(g_txdDefs[2].pTxd == &g_createdDict);
    CHECK(g_createClumpArg == &modelClump);
    CHECK(g_createDictArg == &g_createdDict);
    CHECK(g_createOldArg == nullptr);
    CHECK(g_createForceArg);
    CHECK(LogCount("suspend") == 1 && LogCount("resume") == 1);
    CHECK(LogCount("addTxdRef") == 1);
    CHECK(LogCount("deleteRwObject") == 1);
    CHECK(LogCount("setClump") == 1);
    CHECK(LogCount("removeTxdRef") == 1);
    CHECK(LogCount("loadAll") == 1 && g_loadAllArg);
    // Order: suspend < create < addRef < delete < setClump <
    // removeRef < loadAll < resume.
    auto pos = [](const char* what) {
        for (size_t i = 0; i < g_log.size(); ++i)
            if (g_log[i] == what)
                return (int)i;
        return -1;
    };
    CHECK(pos("suspend") < pos("createSkinned"));
    CHECK(pos("createSkinned") < pos("addTxdRef"));
    CHECK(pos("addTxdRef") < pos("deleteRwObject"));
    CHECK(pos("deleteRwObject") < pos("setClump"));
    CHECK(pos("setClump") < pos("removeTxdRef"));
    CHECK(pos("removeTxdRef") < pos("loadAll"));
    CHECK(pos("loadAll") < pos("resume"));

    // ConstructPedModel with failed construction: only
    // suspend/resume around the attempt.
    g_log.clear();
    g_createResult = nullptr;
    CClothes::ConstructPedModel(3, desc, nullptr, false);
    CHECK(LogCount("suspend") == 1 && LogCount("resume") == 1);
    CHECK(LogCount("setClump") == 0);
    CHECK(LogCount("loadAll") == 0);
    g_createResult = &g_builtClump;

    // RebuildPlayer full path with IK task present.
    FakePlayer player;
    static void* taskVtable[16];
    taskVtable[7] = (void*)&FakeMakeAbortable;
    static void* taskObject[2];
    void** taskVt = taskVtable;
    std::memcpy(taskObject, &taskVt, sizeof(taskVt));
    g_ikTask = taskObject;
    g_fat = 123.0f; g_muscle = 456.0f;
    g_log.clear();
    int createsBefore = g_createCalls;
    CClothes::RebuildPlayer(player.Ped(), false);
    CHECK(g_extractClump == &player.clump);
    CHECK(g_ikSlot == 5);
    CHECK(g_makeAbortableArgsOk);
    CHECK(LogCount("makeAbortable") == 1);
    CHECK(LogCount("deleteRwObject") == 2); // player + model info
    CHECK(LogCount("remove") == 1);
    CHECK(player.desc.m_fatStat == 123.0f);
    CHECK(player.desc.m_strengthStat == 456.0f);
    CHECK(g_createCalls == createsBefore + 1);
    CHECK(!g_createForceArg);
    CHECK(g_createOldArg != nullptr);
    // gOldClothesState was reset by Init, then overwritten with
    // the player desc at the end of RebuildPlayer; a second
    // rebuild therefore sees the copied desc as old state.
    player.desc.modelsKeyArray[0] = 999;
    CClothes::RebuildPlayer(player.Ped(), true);
    CHECK(g_createOldModel0 != 999);
    CHECK(player.desc.m_fatStat == 123.0f); // arg=true: no refresh
    g_fat = 1.0f;
    CClothes::RebuildPlayer(player.Ped(), true);
    CHECK(player.desc.m_fatStat == 123.0f);
    CHECK(g_createOldModel0 == 999);
    CHECK(LogCount("dress") == 3);
    CHECK(g_giveClump == &player.clump);
    CHECK(g_giveAssoc == g_assoc);
    g_ikTask = nullptr;

    // RebuildPlayerIfNeeded exact-compare behaviour.
    player.desc.m_fatStat = 10.0f;
    player.desc.m_strengthStat = 20.0f;
    g_fat = 10.0f; g_muscle = 20.0f;
    createsBefore = g_createCalls;
    CClothes::RebuildPlayerIfNeeded(player.Ped());
    CHECK(g_createCalls == createsBefore);
    g_muscle = 21.0f;
    CClothes::RebuildPlayerIfNeeded(player.Ped());
    CHECK(g_createCalls == createsBefore + 1);

    // RebuildCutscenePlayer: refresh + force, null old desc.
    g_fat = 55.0f; g_muscle = 66.0f;
    CClothes::RebuildCutscenePlayer(player.Ped(), 3);
    CHECK(player.desc.m_fatStat == 55.0f);
    CHECK(player.desc.m_strengthStat == 66.0f);
    CHECK(g_createOldArg == nullptr);
    CHECK(g_createForceArg);

    if (failures == 0)
        std::printf("test_clothes: all checks passed\n");
    return failures ? 1 : 0;
}
