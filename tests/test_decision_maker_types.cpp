// Host tests for CDecisionMakerTypes (reversed, NOT verified
// on device). Already-reversed externals (CFileMgr,
// CGenericGameStorage, CTheScripts::GetUniqueScriptThingIndex,
// CPedGroupIntelligence::SetGroupDecisionMakerType, CPedGroup
// ctor/dtor) are stubbed weak; not-yet-reversed externals
// (CDecisionMaker ctor, CDecision::operator=/Add/MakeDecision,
// CDecisionMakerTypesFileLoader, CMissionCleanup::
// AddEntityToList) are stubbed strong, only in this test. No
// libc/std::/new/delete/vtable/typeinfo stubs.
#include "../source/game/Peds/DecisionMakerTypes.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/GenericGameStorage.h"
#include "../source/game/Core/Pools.h"
#include "../source/game/Peds/PedGroups.h"
#include "../source/game/Scripts/TheScripts.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- fixture state ----
static int cntMakerCtor = 0, cntDecisionAssign = 0;
static const void* lastDecisionThis = nullptr;
static int32 lastAddTask = -999;
static int32 lastMakeArgs[6];
static int16 seenTaskPreset = 0, seenFacialPreset = 0;
static std::vector<std::string> setDirs;
static std::string openedName, openedMode;
static std::vector<std::string> readLines;
static std::size_t readPos = 0;
static unsigned long long closedFile = 0;
static std::vector<std::vector<uint8>> savedChunks;
static std::vector<uint8> loadSource;
static std::size_t loadPos = 0;
static std::vector<std::string> loaderCalls;
static int cntSetGroupType = 0;
static void* lastSetGroupThis = nullptr;
static int32 lastSetGroupValue = 999;

// ---- strong stubs: not yet reversed ----
CDecisionMaker::CDecisionMaker() {
    ++cntMakerCtor;
    std::memset(static_cast<void*>(this), 0, sizeof(*this));
}
CDecision& CDecision::operator=(const CDecision& src) {
    ++cntDecisionAssign;
    std::memcpy(this, &src, sizeof(*this));
    return *this;
}
void CDecision::Add(int32 task, float*, int32*) {
    lastDecisionThis = this;
    lastAddTask = task;
}
void CDecision::MakeDecision(int32 a, bool b, int32 c, int32 d,
                             int32 e, int32 f, int16& task,
                             int16& facial) const {
    lastDecisionThis = this;
    lastMakeArgs[0] = a; lastMakeArgs[1] = b; lastMakeArgs[2] = c;
    lastMakeArgs[3] = d; lastMakeArgs[4] = e; lastMakeArgs[5] = f;
    seenTaskPreset = task;
    seenFacialPreset = facial;
    task = 42;
    facial = -3;
}
void FileLoader_GetPedDMName(int32 i, char* buf)
    asm("_ZN29CDecisionMakerTypesFileLoader12GetPedDMNameEiPc");
void FileLoader_GetPedDMName(int32 i, char* buf) {
    std::snprintf(buf, 256, "dm%d", i);
    loaderCalls.push_back("name" + std::to_string(i));
}
int32 FileLoader_LoadDecisionMaker(const char* name, uint8 type,
                                   uint8 flag, int32 slot)
    asm("_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi");
int32 FileLoader_LoadDecisionMaker(const char* name, uint8 type,
                                   uint8 flag, int32 slot) {
    loaderCalls.push_back(std::string("load:") + name + ":" +
                          std::to_string(type) + ":" +
                          std::to_string(flag) + ":" +
                          std::to_string(slot));
    return slot;
}
void MissionCleanup_AddEntityToList(void* self, int32 index,
                                    uint8 type)
    asm("_ZN15CMissionCleanup15AddEntityToListEih");
void MissionCleanup_AddEntityToList(void* self, int32 index,
                                    uint8 type) {
    CHECK(self == CTheScripts::MissionCleanUp);
    loaderCalls.push_back("cleanup:" + std::to_string(index) +
                          ":" + std::to_string(type));
}

// ---- weak stubs: already reversed ----
__attribute__((weak)) void CFileMgr::SetDir(const char* dir) {
    setDirs.push_back(dir);
}
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    openedName = name;
    openedMode = mode;
    return 123;
}
__attribute__((weak)) bool
CFileMgr::ReadLine(unsigned long long file, char* buf, int32) {
    CHECK(file == 123);
    if (readPos >= readLines.size())
        return false;
    std::strcpy(buf, readLines[readPos++].c_str());
    return true;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    closedFile = file;
    return 0;
}
__attribute__((weak)) bool
CGenericGameStorage::_SaveDataToWorkBuffer(void* data,
                                           int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    savedChunks.emplace_back(p, p + size);
    return true;
}
__attribute__((weak)) bool
CGenericGameStorage::_LoadDataFromWorkBuffer(void* data,
                                             int32 size) {
    std::memcpy(data, loadSource.data() + loadPos, size);
    loadPos += size;
    return true;
}
__attribute__((weak)) int32
CTheScripts::GetUniqueScriptThingIndex(int32 index, uint8 type) {
    loaderCalls.push_back("unique:" + std::to_string(index) +
                          ":" + std::to_string(type));
    return 1000 + index;
}
__attribute__((weak)) void
CPedGroupIntelligence::SetGroupDecisionMakerType(int32 type) {
    ++cntSetGroupType;
    lastSetGroupThis = this;
    lastSetGroupValue = type;
}
__attribute__((weak)) CPedGroup::CPedGroup() {}
__attribute__((weak)) CPedGroup::~CPedGroup() {}
__attribute__((weak)) CPedGroupMembership::CPedGroupMembership() {}
__attribute__((weak)) CPedGroupMembership::~CPedGroupMembership() {}
__attribute__((weak)) CPedGroupIntelligence::CPedGroupIntelligence() {}
__attribute__((weak)) CPedGroupIntelligence::~CPedGroupIntelligence() {}

// ---- data statics owned by other classes (strong) ----
bool CPedGroups::ms_activeGroups[8];
CPedGroup CPedGroups::ms_groups[8];
CPedPool* CPools::ms_pPedPool;
uint8 CTheScripts::MissionCleanUp[604];

int main() {
    // ---- ctor: statics reset, 25 makers, indices untouched --
    std::memset(CDecisionMakerTypes::m_bIsActive, 1, 20);
    std::memset(CDecisionMakerTypes::m_types, 9, 20);
    std::memset(CDecisionMakerTypes::ScriptReferenceIndex, 0, 40);
    void* raw = ::operator new(sizeof(CDecisionMakerTypes));
    std::memset(raw, 0x5A, sizeof(CDecisionMakerTypes));
    cntMakerCtor = 0;
    auto* types = new (raw) CDecisionMakerTypes;
    CHECK(types->m_iNoOfDecisionMakers == 0);
    CHECK(cntMakerCtor == 25);
    for (int i = 0; i < 20; ++i) {
        CHECK(!CDecisionMakerTypes::m_bIsActive[i]);
        CHECK(CDecisionMakerTypes::m_types[i] == 0);
        CHECK(CDecisionMakerTypes::ScriptReferenceIndex[i] == 1);
    }
    CHECK(types->m_eventIndices[0] == 0x5A5A5A5A);
    CHECK(types->m_eventIndices[95] == 0x5A5A5A5A);
    for (int i = 0; i < 96; ++i)
        types->m_eventIndices[i] = i; // identity for later tests

    // ---- LoadEventIndices(int*, const char*) ----
    readLines = {"EVENT_A 5\n", "\n", "EVENT_B 2\n", "",
                 "EVENT_C 5\n"};
    readPos = 0;
    int32 indices[96];
    for (int i = 0; i < 96; ++i)
        indices[i] = 9;
    types->LoadEventIndices(indices, "PedEvent.txt");
    CHECK(indices[5] == 2); // overwritten by EVENT_C
    CHECK(indices[2] == 1);
    CHECK(indices[0] == 0 && indices[95] == 0);
    CHECK(setDirs.size() == 3 && setDirs[0].empty() &&
          setDirs[1] == "data\\decision\\" && setDirs[2].empty());
    CHECK(openedName == "PedEvent.txt" && openedMode == "r");
    CHECK(closedFile == 123);

    readLines = {"X 7\n"};
    readPos = 0;
    types->LoadEventIndices();
    CHECK(openedName == "PedEvent.txt");
    CHECK(types->m_eventIndices[7] == 0);
    CHECK(types->m_eventIndices[8] == 0);
    for (int i = 0; i < 96; ++i)
        types->m_eventIndices[i] = i;

    // ---- fake ped ----
    alignas(16) static uint8 ped[0x800];
    alignas(16) static uint8 intel[0x200];
    alignas(16) static uint8 stats[0x40];
    std::memset(ped, 0, sizeof(ped));
    std::memset(intel, 0, sizeof(intel));
    std::memset(stats, 0, sizeof(stats));
    at<void*>(ped, 0x538) = intel;
    at<void*>(ped, 0x728) = stats;
    const CPed& cped = *reinterpret_cast<const CPed*>(ped);

    // ---- MakeDecision ped: maker selection + presets ----
    at<int32>(intel, 0x160) = -1;
    at<int32>(intel, 0x164) = 3;
    at<uint8>(ped, 0x548) = 2; // mission default
    int16 task = 0, facial = 0;
    types->MakeDecision(cped, 10, 7, true, 1, 2, 3, 4, false,
                        task, facial);
    CHECK(lastDecisionThis ==
          &types->m_defaultMissionPedDecisionMaker.m_decisions[10]);
    CHECK(seenTaskPreset == 200 && seenFacialPreset == -1);
    CHECK(task == 42 && facial == -3);
    CHECK(lastMakeArgs[0] == 7 && lastMakeArgs[1] == 1 &&
          lastMakeArgs[2] == 1 && lastMakeArgs[5] == 4);
    at<uint8>(ped, 0x548) = 1; // random default
    types->MakeDecision(cped, 10, 7, false, 1, 2, 3, 4, false,
                        task, facial);
    CHECK(lastDecisionThis ==
          &types->m_defaultRandomPedDecisionMaker.m_decisions[10]);
    types->MakeDecision(cped, 10, 7, false, 1, 2, 3, 4, true,
                        task, facial); // in-group type 3
    CHECK(lastDecisionThis ==
          &types->m_decisionMakers[3].m_decisions[10]);
    at<int32>(intel, 0x160) = -2; // player default
    types->MakeDecision(cped, 10, 7, false, 1, 2, 3, 4, false,
                        task, facial);
    CHECK(lastDecisionThis ==
          &types->m_defaultPlayerPedDecisionMaker.m_decisions[10]);

    // ---- MakeDecision group ----
    CPedGroup& group = CPedGroups::ms_groups[0];
    group.m_intelligence.m_iDecisionMaker = -1;
    group.m_iGroupCreatedBy = 1; // mission group default
    CHECK(types->MakeDecision(group, 11, 5, false, 1, 2, 3, 4) ==
          42);
    CHECK(lastDecisionThis ==
          &types->m_defaultMissionPedGroupDecisionMaker
               .m_decisions[11]);
    group.m_iGroupCreatedBy = 0; // random group default
    types->MakeDecision(group, 11, 5, false, 1, 2, 3, 4);
    CHECK(lastDecisionThis ==
          &types->m_defaultRandomPedGroupDecisionMaker
               .m_decisions[11]);
    group.m_intelligence.m_iDecisionMaker = 4;
    types->MakeDecision(group, 11, 5, false, 1, 2, 3, 4);
    CHECK(lastDecisionThis ==
          &types->m_decisionMakers[4].m_decisions[11]);

    // ---- HasResponse ----
    at<int32>(intel, 0x160) = 4;
    for (int j = 0; j < 6; ++j)
        types->m_decisionMakers[4].m_decisions[20].m_tasks[j] = 200;
    const int32 events[] = {20, 21};
    CHECK(!types->HasResponse(cped, events, 0));
    CHECK(!types->HasResponse(cped, events, -1));
    CHECK(!types->HasResponse(cped, events, 1));
    types->m_decisionMakers[4].m_decisions[21].m_tasks[5] = 199;
    CHECK(types->HasResponse(cped, events, 2));
    types->m_decisionMakers[4].m_decisions[21].m_tasks[5] = 200;

    // ---- AddDecisionMaker ----
    CDecisionMaker src;
    src.m_decisions[0].m_tasks[0] = 1234;
    cntDecisionAssign = 0;
    CHECK(types->AddDecisionMaker(src, 0, 0, -1) == 0);
    CHECK(cntDecisionAssign == 41);
    CHECK(types->m_decisionMakers[0].m_decisions[0].m_tasks[0] ==
          1234);
    CHECK(CDecisionMakerTypes::m_bIsActive[0]);
    CHECK(types->m_iNoOfDecisionMakers == 1);
    CHECK(types->AddDecisionMaker(src, 1, 1, -1) == 15);
    CHECK(CDecisionMakerTypes::m_types[15] == 1);
    CHECK(types->m_iNoOfDecisionMakers == 2);
    // explicit slot overwrites even when active (quirk); slot 0
    // can never be requested explicitly (needs slot > 0)
    src.m_decisions[0].m_tasks[0] = 77;
    CHECK(types->AddDecisionMaker(src, 1, 1, 15) == 15);
    CHECK(types->m_decisionMakers[15].m_decisions[0].m_tasks[0] ==
          77);
    CHECK(types->m_iNoOfDecisionMakers == 3);
    // slot 0 explicit in the high range never matches; 0/-2 fail
    CHECK(types->AddDecisionMaker(src, 0, 1, 3) == -1);
    CHECK(types->AddDecisionMaker(src, 0, 0, 0) == -1);
    CHECK(types->AddDecisionMaker(src, 0, 0, -2) == -1);
    CHECK(types->m_iNoOfDecisionMakers == 3);

    // ---- CopyDecisionMaker ----
    types->m_defaultMissionPedDecisionMaker.m_decisions[1]
        .m_tasks[0] = 55;
    types->m_defaultMissionPedGroupDecisionMaker.m_decisions[1]
        .m_tasks[0] = 66;
    CHECK(types->CopyDecisionMaker(-1, 0, 0) == 1);
    CHECK(types->m_decisionMakers[1].m_decisions[1].m_tasks[0] ==
          55);
    CHECK(types->CopyDecisionMaker(-1, 1, 1) == 16);
    CHECK(types->m_decisionMakers[16].m_decisions[1].m_tasks[0] ==
          66);
    CHECK(CDecisionMakerTypes::m_types[16] == 1);
    CHECK(types->CopyDecisionMaker(1, 0, 0) == 2);
    CHECK(types->m_decisionMakers[2].m_decisions[1].m_tasks[0] ==
          55);
    CHECK(types->m_iNoOfDecisionMakers == 6);

    // ---- Flush / AddEventResponse ----
    CDecision& dec = types->m_decisionMakers[2].m_decisions[30];
    std::memset(static_cast<void*>(&dec), 0x11, sizeof(dec));
    types->FlushDecisionMakerEventResponse(2, 30);
    for (int j = 0; j < 6; ++j)
        CHECK(dec.m_tasks[j] == -1);
    CHECK(dec.m_probs[5][3] == 0 && !dec.m_bools[5][1]);
    float probs[4] = {0};
    int32 bools[2] = {0};
    types->AddEventResponse(2, 30, 999, probs, bools);
    CHECK(lastDecisionThis == &dec && lastAddTask == 999);

    // ---- RemoveDecisionMaker: group-typed slot 15 ----
    CPedGroups::ms_activeGroups[0] = true;
    CPedGroups::ms_activeGroups[1] = false;
    CPedGroups::ms_groups[0].m_intelligence.m_iDecisionMaker = 15;
    CPedGroups::ms_groups[1].m_intelligence.m_iDecisionMaker = 15;
    cntSetGroupType = 0;
    types->RemoveDecisionMaker(15);
    CHECK(cntSetGroupType == 1);
    CHECK(lastSetGroupThis ==
          &CPedGroups::ms_groups[0].m_intelligence);
    CHECK(lastSetGroupValue == -1);
    CHECK(!CDecisionMakerTypes::m_bIsActive[15]);
    CHECK(CDecisionMakerTypes::m_types[15] == 0);
    CHECK(types->m_iNoOfDecisionMakers == 5);
    types->RemoveDecisionMaker(15); // inactive: no-op
    CHECK(types->m_iNoOfDecisionMakers == 5);
    CHECK(cntSetGroupType == 1);

    // ---- RemoveDecisionMaker: ped-typed slot 2, pool walk ----
    static uint8 poolStorage[3 * 0x9C8];
    static uint8 poolFlags[3];
    static uint8 poolIntel[3][0x200];
    static uint8 poolStats[3][0x40];
    std::memset(poolStorage, 0, sizeof(poolStorage));
    std::memset(poolIntel, 0, sizeof(poolIntel));
    std::memset(poolStats, 0, sizeof(poolStats));
    CPedPool pool{};
    pool.m_aStorage = reinterpret_cast<CCopPed*>(poolStorage);
    pool.m_aFlags = poolFlags;
    pool.m_nSize = 3;
    CPools::ms_pPedPool = &pool;
    for (int i = 0; i < 3; ++i) {
        uint8* p = poolStorage + i * 0x9C8;
        at<void*>(p, 0x538) = poolIntel[i];
        at<void*>(p, 0x728) = poolStats[i];
        at<int32>(poolIntel[i], 0x160) = 2;
        poolFlags[i] = 0;
    }
    at<int8>(poolStats[0], 0x32) = 0; // -> InGroup=2, Type=0
    at<int8>(poolStats[1], 0x32) = 7; // -> Type=7 + friend info
    poolFlags[2] = 0x80;              // free: skipped
    types->RemoveDecisionMaker(2);
    CHECK(at<int32>(poolIntel[0], 0x160) == 0);
    CHECK(at<int32>(poolIntel[0], 0x164) == 2);
    CHECK(at<int32>(poolIntel[1], 0x160) == 7);
    CHECK(at<int32>(poolIntel[1], 0x170) == 15);
    CHECK(at<float>(poolIntel[1], 0x174) == 5.0f);
    CHECK(at<int32>(poolIntel[2], 0x160) == 2);
    CHECK(types->m_iNoOfDecisionMakers == 4);

    // slot 0 removal only writes InGroup
    at<int32>(poolIntel[0], 0x160) = 0;
    at<int8>(poolStats[0], 0x32) = 3;
    types->RemoveDecisionMaker(0);
    CHECK(at<int32>(poolIntel[0], 0x160) == 0);
    CHECK(at<int32>(poolIntel[0], 0x164) == 3);
    CHECK(types->m_iNoOfDecisionMakers == 3);

    // ---- Save ----
    CDecisionMakerTypes::m_pPedDecisionTypes = types;
    CDecisionMakerTypes::ScriptReferenceIndex[3] = 0xBEEF;
    savedChunks.clear();
    types->Save();
    CHECK(savedChunks.size() == 4);
    CHECK(savedChunks[0].size() == 20 &&
          savedChunks[0][1] == 1); // slot 1 still active
    CHECK(savedChunks[1].size() == 40 &&
          savedChunks[1][6] == 0xEF && savedChunks[1][7] == 0xBE);
    CHECK(savedChunks[2].size() == 20);
    CHECK(savedChunks[3].size() == 0xF1C0);
    CHECK(std::memcmp(savedChunks[3].data(), types, 0xF1C0) == 0);

    // ---- Load: slots 15 and 17 active get reloaded ----
    loadSource.clear();
    uint8 active[20] = {};
    active[15] = 1;
    active[17] = 1;
    uint16 refs[20];
    for (int i = 0; i < 20; ++i)
        refs[i] = static_cast<uint16>(i + 1);
    uint8 typeBytes[20] = {};
    typeBytes[15] = 1;
    typeBytes[17] = 0;
    loadSource.insert(loadSource.end(), active, active + 20);
    loadSource.insert(loadSource.end(),
                      reinterpret_cast<uint8*>(refs),
                      reinterpret_cast<uint8*>(refs) + 40);
    loadSource.insert(loadSource.end(), typeBytes, typeBytes + 20);
    const uint8* obj = reinterpret_cast<const uint8*>(types);
    loadSource.insert(loadSource.end(), obj, obj + 0xF1C0);
    // marker count inside the loaded object image
    loadSource[20 + 40 + 20 + 0] = 9;
    loadSource[20 + 40 + 20 + 1] = 0;
    loadSource[20 + 40 + 20 + 2] = 0;
    loadSource[20 + 40 + 20 + 3] = 0;
    loadPos = 0;
    loaderCalls.clear();
    types->Load();
    CHECK(types->m_iNoOfDecisionMakers == 9);
    CHECK(CDecisionMakerTypes::m_bIsActive[15]);
    CHECK(CDecisionMakerTypes::ScriptReferenceIndex[17] == 18);
    CHECK(CDecisionMakerTypes::m_types[15] == 1);
    const std::vector<std::string> expected = {
        "unique:15:7", "name0", "load:dm0:1:1:15",
        "cleanup:1015:9",
        "unique:17:7", "name2", "load:dm2:0:1:17",
        "cleanup:1017:9",
    };
    CHECK(loaderCalls == expected);

    if (failures == 0)
        std::printf("all decision maker types tests passed\n");
    return failures ? 1 : 0;
}
