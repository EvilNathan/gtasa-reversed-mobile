// Host tests for Script11Free (Control/script11.cpp, 2
// functions: the 2000/2100 opcode handlers; reversed, NOT
// device-verified). Stub practice follows
// tests/test_script10_free.cpp: strong typed stubs where the
// test drives behaviour, weak inert stubs (return 0) for the
// remaining externals, data symbols defined here with their
// original mangled names. No libc/libm/std::/new/delete
// stubs: the real ones are used. The generated section (data
// storage + weak stubs) is inlined at the bottom so the file
// is self-contained.

#undef NDEBUG
#include "../source/game/Core/Script11Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)

extern int32 ScriptParams[] asm("ScriptParams");
struct PoolView {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 pad;
};
extern PoolView* pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* objectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern uint8 currentDay asm("_ZN6CClock10CurrentDayE");
extern uint8 clockDays asm("_ZN6CClock17ms_nGameClockDaysE");
extern uint8 clockMonths asm("_ZN6CClock19ms_nGameClockMonthsE");
extern char streamedScripts[]
    asm("_ZN11CTheScripts15StreamedScriptsE");
extern uint16 numIntroTextLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern char introTextLines[] asm("_ZN11CTheScripts14IntroTextLinesE");
extern char pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern int32 switchValue
    asm("_ZN11CTheScripts29ValueToCheckInSwitchStatementE");
extern int32 switchDefaultAddress
    asm("_ZN11CTheScripts20SwitchDefaultAddressE");
extern uint8 switchDefaultExists
    asm("_ZN11CTheScripts19SwitchDefaultExistsE");
extern uint16 switchEntries
    asm("_ZN11CTheScripts28NumberOfEntriesInSwitchTableE");
extern uint16 switchStill
    asm("_ZN11CTheScripts35NumberOfEntriesStillToReadForSwitchE");
extern int32 switchTable[] asm("_ZN11CTheScripts15SwitchJumpTableE");
extern char navZones[] asm("_ZN9CTheZones19NavigationZoneArrayE");
extern char zoneInfos[] asm("_ZN9CTheZones13ZoneInfoArrayE");
extern float camHeadingStep
    asm("_ZN11CTheScripts38fCameraHeadingStepWhenPlayerIsAttachedE");
extern void* entryExitPool
    asm("_ZN17CEntryExitManager17mp_poolEntryExitsE");
struct RsGlobalView {
    char pad[8];
    int32 maximumWidth;
    int32 maximumHeight;
    char rest[0x40];
};
extern RsGlobalView RsGlobal asm("RsGlobal");

// ---- controllable stub state ----
static std::vector<std::vector<int32>> paramQueue;
static std::size_t paramCursor;
static std::vector<std::string> labelQueue;
static std::size_t labelCursor;
static std::vector<int32> stored;
static int32 compareResult = -1;
static int32 giveHandle, giveType;
static void* giveTask;
static int32 playAnimId = -1;
static int32 vars[4];
static int32 ctlIndex = 7;
static int32 ctlNext = 0;
static int32 updatePcValue = -999;
static float ctlGround = 5.0f;
static int32 brainIndex, brainType;
static std::string brainLabel;
static int32 copyArgs[3];
static int32 decisionCtorCalls;
static std::vector<void*> ctlEntities;
static int32 zoneIndex = 0;
static char zoneBuf[64];
static int32 entryExitIndex = 0;
static int32 blipScaleArgs[2];

static int32 FB(float f) {
    int32 i;
    std::memcpy(&i, &f, 4);
    return i;
}
static float BF(int32 i) {
    float f;
    std::memcpy(&f, &i, 4);
    return f;
}
static void Queue(std::vector<int32> params) {
    paramQueue.push_back(params);
}
static void ResetQueues() {
    paramQueue.clear();
    paramCursor = 0;
    labelQueue.clear();
    labelCursor = 0;
    stored.clear();
    compareResult = -1;
}

// ---- strong stubs (asm labels, original mangling) ----
extern "C" void stub_collect(void*, int n) asm(
    "_ZN14CRunningScript17CollectParametersEs");
extern "C" void stub_collect(void*, int n) {
    std::vector<int32> params =
        paramCursor < paramQueue.size() ? paramQueue[paramCursor++]
                                        : std::vector<int32>{};
    for (int i = 0; i < n; i++)
        ScriptParams[i] =
            i < (int)params.size() ? params[i] : 0;
}
extern "C" void stub_store(void*, int n) asm(
    "_ZN14CRunningScript15StoreParametersEs");
extern "C" void stub_store(void*, int n) {
    stored.assign(ScriptParams, ScriptParams + n);
}
extern "C" void stub_label(void*, char* out, int) asm(
    "_ZN14CRunningScript23ReadTextLabelFromScriptEPch");
extern "C" void stub_label(void*, char* out, int) {
    std::string s = labelCursor < labelQueue.size()
                        ? labelQueue[labelCursor++]
                        : "TEST";
    std::strcpy(out, s.c_str());
}
extern "C" void stub_compare(void*, int v) asm(
    "_ZN14CRunningScript17UpdateCompareFlagEh");
extern "C" void stub_compare(void*, int v) { compareResult = v; }
extern "C" void stub_give(void*, int h, void* t, int type) asm(
    "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski");
extern "C" void stub_give(void*, int h, void* t, int type) {
    giveHandle = h;
    giveTask = t;
    giveType = type;
}
extern "C" void stub_play(void*, int id) asm(
    "_ZN14CRunningScript21PlayAnimScriptCommandEi");
extern "C" void stub_play(void*, int id) { playAnimId = id; }
extern "C" int32* stub_var(void*, int n) asm(
    "_ZN14CRunningScript26GetPointerToScriptVariableEh");
extern "C" int32* stub_var(void*, int n) { return &vars[n - 1]; }
extern "C" int stub_index(void*) asm(
    "_ZN14CRunningScript24GetIndexOfGlobalVariableEv");
extern "C" int stub_index(void*) { return ctlIndex; }
extern "C" int stub_next(void*) asm(
    "_ZN14CRunningScript39CollectNextParameterWithoutIncreasingPCEv");
extern "C" int stub_next(void*) { return ctlNext; }
extern "C" void stub_update_pc(void*, int v) asm(
    "_ZN14CRunningScript8UpdatePCEi");
extern "C" void stub_update_pc(void*, int v) {
    updatePcValue = v;
}
extern "C" int stub_actual(int ref, int) asm(
    "_ZN11CTheScripts25GetActualScriptThingIndexEih");
extern "C" int stub_actual(int ref, int) { return ref; }
extern "C" int stub_unique(int ref, int) asm(
    "_ZN11CTheScripts28GetNewUniqueScriptThingIndexEih");
extern "C" int stub_unique(int ref, int) { return ref + 100; }
extern "C" void* stub_task_new(std::size_t size) asm(
    "_ZN5CTasknwEm");
extern "C" void* stub_task_new(std::size_t size) {
    return std::malloc(size);
}
extern "C" void stub_brain(void*, int index, char* label,
                           int type) asm(
    "_ZN17CScriptsForBrains35AddNewStreamedScriptBrainForCodeUseEsPca");
extern "C" void stub_brain(void*, int index, char* label,
                           int type) {
    brainIndex = index;
    brainLabel = label;
    brainType = type;
}
extern "C" void stub_decision_ctor(void*) asm(
    "_ZN19CDecisionMakerTypesC2Ev");
extern "C" void stub_decision_ctor(void*) {
    decisionCtorCalls++;
}
extern "C" void stub_copy(void*, int a, int b, int c) asm(
    "_ZN19CDecisionMakerTypes17CopyDecisionMakerEiih");
extern "C" void stub_copy(void*, int a, int b, int c) {
    copyArgs[0] = a;
    copyArgs[1] = b;
    copyArgs[2] = c;
}
struct Vec3 {
    float x, y, z;
};
extern "C" Vec3 stub_multiply(const void*, const Vec3& v) asm(
    "_Z11Multiply3x3RK7CMatrixRK7CVector");
extern "C" Vec3 stub_multiply(const void*, const Vec3& v) {
    return v;
}
extern "C" Vec3 stub_cross(const Vec3& a, const Vec3& b) asm(
    "_Z12CrossProductRK7CVectorS1_");
extern "C" Vec3 stub_cross(const Vec3& a, const Vec3& b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x};
}
extern "C" void stub_normalise(Vec3* v) asm(
    "_ZN7CVector9NormaliseEv");
extern "C" void stub_normalise(Vec3* v) {
    float len = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    }
}
extern "C" void stub_correct_aspect(float&, float&, float&,
                                    float&) asm(
    "_Z13CorrectAspectRfS_S_S_");
extern "C" void stub_correct_aspect(float&, float&, float&,
                                    float&) {}
extern "C" float stub_ground(float, float) asm(
    "_ZN6CWorld19FindGroundZForCoordEff");
extern "C" float stub_ground(float, float) { return ctlGround; }
extern "C" void stub_rgba(void* self, int r, int g, int b,
                          int a) asm("_ZN5CRGBAC1Ehhhh");
extern "C" void stub_rgba(void* self, int r, int g, int b,
                          int a) {
    uint8* p = static_cast<uint8*>(self);
    p[0] = (uint8)r;
    p[1] = (uint8)g;
    p[2] = (uint8)b;
    p[3] = (uint8)a;
}
extern "C" char* stub_text_get(void*, const char* label) asm(
    "_ZN5CText3GetEPKc");
extern "C" char* stub_text_get(void*, const char* label) {
    return const_cast<char*>(label);
}
extern "C" int stub_zone_index(char*, int) asm(
    "_ZN9CTheZones29FindZoneByLabelAndReturnIndexEPc9eZoneType");
extern "C" int stub_zone_index(char*, int) { return zoneIndex; }
extern "C" void* stub_smallest_zone(const void*, int) asm(
    "_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh");
extern "C" void* stub_smallest_zone(const void*, int) {
    return zoneBuf;
}
extern "C" int stub_entry_exit(const void*, float, int) asm(
    "_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi");
extern "C" int stub_entry_exit(const void*, float, int) {
    return entryExitIndex;
}
extern "C" void stub_find_objects(const void*, float, bool,
                                  int16* count, int16,
                                  void** entities, bool, bool,
                                  bool, bool, bool) asm(
    "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
extern "C" void stub_find_objects(const void*, float, bool,
                                  int16* count, int16,
                                  void** entities, bool, bool,
                                  bool, bool, bool) {
    *count = (int16)ctlEntities.size();
    for (std::size_t i = 0; i < ctlEntities.size(); i++)
        entities[i] = ctlEntities[i];
}
extern "C" void stub_find_objects_type(
    unsigned, const void*, float, bool, int16* count, int16,
    void** entities, bool, bool, bool, bool, bool) asm(
    "_ZN6CWorld24FindObjectsOfTypeInRangeEjRK7CVectorfbPssPP7CEntitybbbbb");
extern "C" void stub_find_objects_type(
    unsigned, const void*, float, bool, int16* count, int16,
    void** entities, bool, bool, bool, bool, bool) {
    *count = (int16)ctlEntities.size();
    for (std::size_t i = 0; i < ctlEntities.size(); i++)
        entities[i] = ctlEntities[i];
}
extern "C" int stub_set_blip(int, int, unsigned, int,
                             char*) asm(
    "_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc");
extern "C" int stub_set_blip(int, int, unsigned, int, char*) {
    return 42;
}
extern "C" void stub_blip_scale(int a, int b) asm(
    "_ZN6CRadar15ChangeBlipScaleEii");
extern "C" void stub_blip_scale(int a, int b) {
    blipScaleArgs[0] = a;
    blipScaleArgs[1] = b;
}

// ---- pool fixtures ----
alignas(16) static uint8 pedObjects[0x9C8 * 4];
alignas(16) static uint8 vehicleObjects[0xC68 * 4];
alignas(16) static uint8 objectObjects[0x220 * 8];
static uint8 pedFlags[4], vehicleFlags[4], objectFlags[8];
static PoolView pedPoolView, vehiclePoolView, objectPoolView;

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

extern "C" int wave_br_script11free_anchor;
int main() {
    if (wave_br_script11free_anchor != 1) return 99;
    pedPoolView = PoolView{pedObjects, pedFlags, 4, 0};
    vehiclePoolView =
        PoolView{vehicleObjects, vehicleFlags, 4, 0};
    objectPoolView = PoolView{objectObjects, objectFlags, 8, 0};
    pedPool = &pedPoolView;
    vehiclePool = &vehiclePoolView;
    objectPool = &objectPoolView;
    for (int i = 0; i < 4; i++)
        pedFlags[i] = vehicleFlags[i] = (uint8)(i + 1);
    for (int i = 0; i < 8; i++)
        objectFlags[i] = (uint8)(i + 1);
    RsGlobal.maximumWidth = 640;
    RsGlobal.maximumHeight = 448;

    alignas(16) static char scriptBuf[sizeof(CRunningScript)];
    CRunningScript* script =
        reinterpret_cast<CRunningScript*>(scriptBuf);
    std::memset(scriptBuf, 0, sizeof(scriptBuf));
    std::strcpy(script->ScriptName, "TESTSCR");

    // Handler contract: out of range / -1 cases / defaults.
    CHECK(script->ProcessCommands2000To2099(1999) == -1);
    CHECK(script->ProcessCommands2000To2099(2100) == -1);
    CHECK(script->ProcessCommands2000To2099(2008) == -1);
    CHECK(script->ProcessCommands2000To2099(2095) == -1);
    CHECK(script->ProcessCommands2000To2099(2001) == 0);
    CHECK(script->ProcessCommands2000To2099(2098) == 0);
    CHECK(script->ProcessCommands2100To2199(2099) == -1);
    CHECK(script->ProcessCommands2100To2199(2200) == -1);
    CHECK(script->ProcessCommands2100To2199(2132) == -1);
    CHECK(script->ProcessCommands2100To2199(2149) == -1);
    CHECK(script->ProcessCommands2100To2199(2104) == 0);
    CHECK(script->ProcessCommands2100To2199(2198) == 0);

    // 2000 / 2101: clock stores.
    ResetQueues();
    currentDay = 3;
    CHECK(script->ProcessCommands2000To2099(2000) == 0);
    CHECK(stored.size() == 1 && stored[0] == 3);
    clockDays = 12;
    clockMonths = 6;
    CHECK(script->ProcessCommands2100To2199(2101) == 0);
    CHECK(stored.size() == 2 && stored[0] == 12 &&
          stored[1] == 6);

    // 2003: streamed script brain lookup (82 entries).
    ResetQueues();
    std::memset(streamedScripts, 0, 0x28 * 82);
    At<uint16>(streamedScripts, 5 * 0x28 + 0x0A) = 77;
    Queue({77});
    labelQueue = {"BRAIN"};
    CHECK(script->ProcessCommands2000To2099(2003) == 0);
    CHECK(brainIndex == 5 && brainType == 3 &&
          brainLabel == "BRAIN");
    ResetQueues();
    Queue({78});
    labelQueue = {"NONE"};
    CHECK(script->ProcessCommands2000To2099(2003) == 0);
    CHECK(brainIndex == -1);

    // 2006/2007 + 2116/2117: variable compares.
    vars[0] = 9;
    vars[1] = 9;
    CHECK(script->ProcessCommands2000To2099(2006) == 0);
    CHECK(compareResult == 1);
    vars[1] = 8;
    CHECK(script->ProcessCommands2000To2099(2006) == 0);
    CHECK(compareResult == 0);
    vars[0] = FB(1.5f);
    vars[1] = FB(1.5f);
    CHECK(script->ProcessCommands2000To2099(2007) == 0);
    CHECK(compareResult == 1);
    vars[0] = 0;
    vars[1] = 0x100;
    CHECK(script->ProcessCommands2100To2199(2117) == 0);
    CHECK(compareResult == 1);
    CHECK(script->ProcessCommands2100To2199(2116) == 0);
    CHECK(compareResult == 1);

    // 2013/2030/2077/2126: unchecked pool field writes.
    ResetQueues();
    Queue({(1 << 8) | 2, 0xAB});
    CHECK(script->ProcessCommands2000To2099(2013) == 0);
    CHECK(At<uint8>(pedObjects, 0x9C8 + 0x8DD) == 0xAB);
    ResetQueues();
    Queue({(0 << 8) | 1, 1});
    CHECK(script->ProcessCommands2000To2099(2030) == 0);
    CHECK(At<uint64>(vehicleObjects, 0x568) ==
          0x10000000000ull);
    Queue({(0 << 8) | 1, 0});
    CHECK(script->ProcessCommands2000To2099(2030) == 0);
    CHECK(At<uint64>(vehicleObjects, 0x568) == 0);
    At<uint64>(vehicleObjects, 0x568) = ~0ull;
    Queue({(0 << 8) | 1, 1});
    CHECK(script->ProcessCommands2000To2099(2077) == 0);
    CHECK(At<uint64>(vehicleObjects, 0x568) ==
          (~0ull & ~0x10200ull));
    Queue({(0 << 8) | 1, 1});
    CHECK(script->ProcessCommands2100To2199(2126) == 0);
    CHECK(At<uint64>(vehicleObjects, 0x568) &
          0x40000000000ull);

    // 2032: object of model near point (reverse pool scan).
    ResetQueues();
    std::memset(objectObjects, 0, sizeof(objectObjects));
    void* object = objectObjects + 2 * 0x220;
    At<uint8>(object, 0x1A5) = 4;
    At<int16>(object, 0x32) = 1234;
    At<void*>(object, 0x18) = nullptr;
    At<float>(object, 0x08) = 10.0f;
    At<float>(object, 0x0C) = 20.0f;
    At<float>(object, 0x10) = 5.0f;
    Queue({FB(10.0f), FB(20.0f), FB(-200.0f), FB(1.0f), 1234});
    CHECK(script->ProcessCommands2000To2099(2032) == 0);
    CHECK(compareResult == 1);
    Queue({FB(10.0f), FB(20.0f), FB(5.0f), FB(1.0f), 999});
    CHECK(script->ProcessCommands2000To2099(2032) == 0);
    CHECK(compareResult == 0);

    // 2038: group index out of range stores zeroes.
    ResetQueues();
    Queue({9});
    CHECK(script->ProcessCommands2000To2099(2038) == 0);
    CHECK(stored.size() == 2 && stored[0] == 0 &&
          stored[1] == 0);

    // 2044/2076: intro text line + colour.
    ResetQueues();
    numIntroTextLines = 0;
    Queue({FB(100.0f), FB(50.0f)});
    labelQueue = {"HELLO"};
    Queue({FB(12.34f), 2});
    CHECK(script->ProcessCommands2000To2099(2044) == 0);
    CHECK(numIntroTextLines == 1);
    CHECK_F(At<float>(introTextLines, 0x2C), 100.0f);
    CHECK_F(At<float>(introTextLines, 0x30), 50.0f);
    CHECK(std::strncmp(introTextLines + 0x34, "HELLO", 5) == 0);
    CHECK(At<int32>(introTextLines, 0x3C) == 12);
    CHECK(At<int32>(introTextLines, 0x40) == 34);
    Queue({7, 10, 20, 30, 40});
    CHECK(script->ProcessCommands2000To2099(2076) == 0);
    CHECK(At<uint8>(introTextLines, 0x44 + 0x1D) == 10);
    CHECK(At<uint8>(introTextLines, 0x44 + 0x22) == 7);

    // 2046: ped bytes +0x8FD/+0x8FE.
    ResetQueues();
    Queue({(0 << 8) | 1, 3, 6});
    CHECK(script->ProcessCommands2000To2099(2046) == 0);
    CHECK(At<uint8>(pedObjects, 0x8FD) == 3);
    CHECK(At<uint8>(pedObjects, 0x8FE) == 0xF);
    Queue({(0 << 8) | 1, 3, 2});
    CHECK(script->ProcessCommands2000To2099(2046) == 0);
    CHECK(At<uint8>(pedObjects, 0x8FE) == 0xF);

    // 2066/2185: play anim ids.
    CHECK(script->ProcessCommands2000To2099(2066) == 0);
    CHECK(playAnimId == 0x812);
    CHECK(script->ProcessCommands2100To2199(2185) == 0);
    CHECK(playAnimId == 0x88A);

    // 2099: object flag bit 12 consumed.
    ResetQueues();
    At<uint32>(object, 0x1A4) = 0x1000;
    Queue({(2 << 8) | 3});
    CHECK(script->ProcessCommands2000To2099(2099) == 0);
    CHECK(compareResult == 1);
    CHECK(At<uint32>(object, 0x1A4) == 0);
    Queue({(2 << 8) | 3});
    CHECK(script->ProcessCommands2000To2099(2099) == 0);
    CHECK(compareResult == 0);

    // 2108/2109: ped velocity scale round trip.
    ResetQueues();
    Queue({(0 << 8) | 1, FB(100.0f), FB(-50.0f), FB(25.0f)});
    CHECK(script->ProcessCommands2100To2199(2108) == 0);
    CHECK_F(At<float>(pedObjects, 0x68), 2.0f);
    CHECK_F(At<float>(pedObjects, 0x6C), -1.0f);
    Queue({(0 << 8) | 1});
    CHECK(script->ProcessCommands2100To2199(2109) == 0);
    CHECK(stored.size() == 3);
    CHECK_F(BF(stored[0]), 100.0f);
    CHECK_F(BF(stored[1]), -50.0f);

    // 2115: smallest zone name to variable.
    ResetQueues();
    std::memset(zoneBuf, 0, sizeof(zoneBuf));
    std::strcpy(zoneBuf + 8, "ZONE1234");
    Queue({FB(0.0f), FB(0.0f), FB(0.0f)});
    CHECK(script->ProcessCommands2100To2199(2115) == 0);
    CHECK(std::strncmp(reinterpret_cast<char*>(&vars[1]),
                       "ZONE1234", 8) == 0);

    // 2129: ped float drain without die event.
    ResetQueues();
    At<float>(pedObjects, 0x6B4) = 30.0f;
    At<float>(pedObjects, 0x6AC) = 100.0f;
    Queue({(0 << 8) | 1, 50, 1});
    CHECK(script->ProcessCommands2100To2199(2129) == 0);
    CHECK_F(At<float>(pedObjects, 0x6B4), 0.0f);
    CHECK_F(At<float>(pedObjects, 0x6AC), 80.0f);

    // 2148: entry/exit flag bit 8 with linked entry.
    ResetQueues();
    alignas(16) static uint8 entryObjects[0x40 * 2];
    static uint8 entryFlags[2] = {1, 1};
    static PoolView entryPoolView;
    entryPoolView = PoolView{entryObjects, entryFlags, 2, 0};
    entryExitPool = &entryPoolView;
    std::memset(entryObjects, 0, sizeof(entryObjects));
    At<void*>(entryObjects, 0x38) = entryObjects + 0x40;
    entryExitIndex = 0;
    Queue({FB(0.0f), FB(0.0f), FB(1.0f), 1});
    CHECK(script->ProcessCommands2100To2199(2148) == 0);
    CHECK(At<uint16>(entryObjects, 0x30) == 0x100);
    CHECK(At<uint16>(entryObjects, 0x40 + 0x30) == 0x100);
    Queue({FB(0.0f), FB(0.0f), FB(1.0f), 0});
    CHECK(script->ProcessCommands2100To2199(2148) == 0);
    CHECK(At<uint16>(entryObjects, 0x30) == 0);

    // 2150: nearest flagged object handle.
    ResetQueues();
    At<uint8>(object, 0x5A) = 4;
    At<uint8>(object, 0x1A5) = 0x20;
    ctlEntities = {object};
    Queue({FB(10.0f), FB(20.0f), FB(5.0f), FB(2.0f)});
    CHECK(script->ProcessCommands2100To2199(2150) == 0);
    CHECK(stored.size() == 1 && stored[0] == ((2 << 8) | 3));
    ctlEntities.clear();
    Queue({FB(10.0f), FB(20.0f), FB(5.0f), FB(2.0f)});
    CHECK(script->ProcessCommands2100To2199(2150) == 0);
    CHECK(stored[0] == -1);

    // 2161: switch table, two chunks then jump; and default.
    ResetQueues();
    switchEntries = 0;
    switchStill = 0;
    updatePcValue = -999;
    // 7 entries: value 30 -> address 3333. P(1)=7 entries.
    Queue({30, 7, 1, 9999});
    Queue({10, 1111, 20, 2222, 30, 3333, 40, 4444, 50, 5555,
           60, 6666, 70, 7777});
    CHECK(script->ProcessCommands2100To2199(2161) == 0);
    CHECK(updatePcValue == 3333);
    CHECK(switchEntries == 0 && switchValue == 0 &&
          switchDefaultExists == 0 &&
          switchDefaultAddress == 0);
    // More than 7 entries: one invocation consumes only the
    // first 7 and returns with entries still to read
    // (TERAMATI quirk; the script repeats the opcode).
    ResetQueues();
    switchEntries = 0;
    updatePcValue = -999;
    Queue({30, 8, 1, 9999});
    Queue({10, 1111, 20, 2222, 30, 3333, 40, 4444, 50, 5555,
           60, 6666, 70, 7777});
    CHECK(script->ProcessCommands2100To2199(2161) == 0);
    CHECK(updatePcValue == -999);
    CHECK(switchEntries == 7 && switchStill == 2);
    ResetQueues();
    switchEntries = 0;
    Queue({35, 2, 1, 9999});
    Queue({10, 1111, 20, 2222});
    CHECK(script->ProcessCommands2100To2199(2161) == 0);
    CHECK(updatePcValue == 9999);

    // 2163: zone info bits 8..11.
    ResetQueues();
    zoneIndex = 1;
    At<uint16>(navZones, 0x20 + 0x1C) = 2;
    std::memset(zoneInfos, 0, 17 * 4);
    labelQueue = {"ZONE"};
    Queue({0xD});
    CHECK(script->ProcessCommands2100To2199(2163) == 0);
    uint16 field;
    std::memcpy(&field, zoneInfos + 2 * 17 + 0x0F, 2);
    CHECK(field == 0xD00);

    // 2183: entity blip.
    ResetQueues();
    ctlNext = 5;
    Queue({123});
    CHECK(script->ProcessCommands2100To2199(2183) == 0);
    CHECK(stored.size() == 1 && stored[0] == 42);
    CHECK(blipScaleArgs[0] == 42 && blipScaleArgs[1] == 3);

    // 2188: nearest object of model flag bit 0.
    ResetQueues();
    ctlEntities = {object};
    At<uint64>(object, 0x28) = 0;
    Queue({FB(10.0f), FB(20.0f), FB(5.0f), FB(2.0f), 1234, 1});
    CHECK(script->ProcessCommands2100To2199(2188) == 0);
    CHECK(At<uint64>(object, 0x28) == 1);
    ctlEntities.clear();

    if (failures == 0)
        std::printf("test_script11_free: all checks passed\n");
    return failures ? 1 : 0;
}

// ---- generated section: data storage + weak stubs ----
asm(".globl MI_HYDRAULICS\n.bss\n.align 16\nMI_HYDRAULICS: .zero 2");
asm(".globl ScriptParams\n.bss\n.align 16\nScriptParams: .zero 256");
asm(".globl TheCamera\n.bss\n.align 16\nTheCamera: .zero 8192");
asm(".globl ThePaths\n.bss\n.align 16\nThePaths: .zero 256");
asm(".globl TheText\n.bss\n.align 16\nTheText: .zero 256");
asm(".globl _ZN10CModelInfo16ms_modelInfoPtrsE\n.bss\n.align 16\n_ZN10CModelInfo16ms_modelInfoPtrsE: .zero 32768");
asm(".globl _ZN10CPedGroups9ms_groupsE\n.bss\n.align 16\n_ZN10CPedGroups9ms_groupsE: .zero 32768");
asm(".globl _ZN11CTheScripts11bDisplayHudE\n.bss\n.align 16\n_ZN11CTheScripts11bDisplayHudE: .zero 32768");
asm(".globl _ZN11CTheScripts14IntroTextLinesE\n.bss\n.align 16\n_ZN11CTheScripts14IntroTextLinesE: .zero 32768");
asm(".globl _ZN11CTheScripts14MissionCleanUpE\n.bss\n.align 16\n_ZN11CTheScripts14MissionCleanUpE: .zero 32768");
asm(".globl _ZN11CTheScripts15StreamedScriptsE\n.bss\n.align 16\n_ZN11CTheScripts15StreamedScriptsE: .zero 32768");
asm(".globl _ZN11CTheScripts15SwitchJumpTableE\n.bss\n.align 16\n_ZN11CTheScripts15SwitchJumpTableE: .zero 32768");
asm(".globl _ZN11CTheScripts15UsedObjectArrayE\n.bss\n.align 16\n_ZN11CTheScripts15UsedObjectArrayE: .zero 32768");
asm(".globl _ZN11CTheScripts16ScriptsForBrainsE\n.bss\n.align 16\n_ZN11CTheScripts16ScriptsForBrainsE: .zero 32768");
asm(".globl _ZN11CTheScripts19SwitchDefaultExistsE\n.bss\n.align 16\n_ZN11CTheScripts19SwitchDefaultExistsE: .zero 32768");
asm(".globl _ZN11CTheScripts20SwitchDefaultAddressE\n.bss\n.align 16\n_ZN11CTheScripts20SwitchDefaultAddressE: .zero 32768");
asm(".globl _ZN11CTheScripts21ScriptCheckpointArrayE\n.bss\n.align 16\n_ZN11CTheScripts21ScriptCheckpointArrayE: .zero 32768");
asm(".globl _ZN11CTheScripts23ScriptEffectSystemArrayE\n.bss\n.align 16\n_ZN11CTheScripts23ScriptEffectSystemArrayE: .zero 32768");
asm(".globl _ZN11CTheScripts28NumberOfEntriesInSwitchTableE\n.bss\n.align 16\n_ZN11CTheScripts28NumberOfEntriesInSwitchTableE: .zero 32768");
asm(".globl _ZN11CTheScripts29ValueToCheckInSwitchStatementE\n.bss\n.align 16\n_ZN11CTheScripts29ValueToCheckInSwitchStatementE: .zero 32768");
asm(".globl _ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE\n.bss\n.align 16\n_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE: .zero 32768");
asm(".globl _ZN11CTheScripts34fCameraHeadingWhenPlayerIsAttachedE\n.bss\n.align 16\n_ZN11CTheScripts34fCameraHeadingWhenPlayerIsAttachedE: .zero 32768");
asm(".globl _ZN11CTheScripts35NumberOfEntriesStillToReadForSwitchE\n.bss\n.align 16\n_ZN11CTheScripts35NumberOfEntriesStillToReadForSwitchE: .zero 32768");
asm(".globl _ZN11CTheScripts38fCameraHeadingStepWhenPlayerIsAttachedE\n.bss\n.align 16\n_ZN11CTheScripts38fCameraHeadingStepWhenPlayerIsAttachedE: .zero 32768");
asm(".globl _ZN11CWaterLevel17m_bWaterFogScriptE\n.bss\n.align 16\n_ZN11CWaterLevel17m_bWaterFogScriptE: .zero 32768");
asm(".globl _ZN12CUserDisplay10OnscnTimerE\n.bss\n.align 16\n_ZN12CUserDisplay10OnscnTimerE: .zero 32768");
asm(".globl _ZN14CTaskSequences15ms_taskSequenceE\n.bss\n.align 16\n_ZN14CTaskSequences15ms_taskSequenceE: .zero 32768");
asm(".globl _ZN14CTaskSequences18ms_iActiveSequenceE\n.bss\n.align 16\n_ZN14CTaskSequences18ms_iActiveSequenceE: .zero 32768");
asm(".globl _ZN17CEntryExitManager17mp_poolEntryExitsE\n.bss\n.align 16\n_ZN17CEntryExitManager17mp_poolEntryExitsE: .zero 32768");
asm(".globl _ZN17CEntryExitManager21ms_entryExitStackPosnE\n.bss\n.align 16\n_ZN17CEntryExitManager21ms_entryExitStackPosnE: .zero 32768");
asm(".globl _ZN28CTaskComplexFollowPointRoute13ms_pointRouteE\n.bss\n.align 16\n_ZN28CTaskComplexFollowPointRoute13ms_pointRouteE: .zero 32768");
asm(".globl _ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE\n.bss\n.align 16\n_ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE: .zero 32768");
asm(".globl _ZN29CTaskComplexFollowPatrolRoute16ms_fTargetRadiusE\n.bss\n.align 16\n_ZN29CTaskComplexFollowPatrolRoute16ms_fTargetRadiusE: .zero 32768");
asm(".globl _ZN29CTaskComplexFollowPatrolRoute20ms_fSlowDownDistanceE\n.bss\n.align 16\n_ZN29CTaskComplexFollowPatrolRoute20ms_fSlowDownDistanceE: .zero 32768");
asm(".globl _ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE\n.bss\n.align 16\n_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE: .zero 32768");
asm(".globl _ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE\n.bss\n.align 16\n_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE: .zero 32768");
asm(".globl _ZN6CClock10CurrentDayE\n.bss\n.align 16\n_ZN6CClock10CurrentDayE: .zero 32768");
asm(".globl _ZN6CClock17ms_nGameClockDaysE\n.bss\n.align 16\n_ZN6CClock17ms_nGameClockDaysE: .zero 32768");
asm(".globl _ZN6CClock19ms_nGameClockMonthsE\n.bss\n.align 16\n_ZN6CClock19ms_nGameClockMonthsE: .zero 32768");
asm(".globl _ZN6CPools11ms_pPedPoolE\n.bss\n.align 16\n_ZN6CPools11ms_pPedPoolE: .zero 32768");
asm(".globl _ZN6CPools14ms_pObjectPoolE\n.bss\n.align 16\n_ZN6CPools14ms_pObjectPoolE: .zero 32768");
asm(".globl _ZN6CPools15ms_pVehiclePoolE\n.bss\n.align 16\n_ZN6CPools15ms_pVehiclePoolE: .zero 32768");
asm(".globl _ZN6CRopes19PlayerControlsCraneE\n.bss\n.align 16\n_ZN6CRopes19PlayerControlsCraneE: .zero 32768");
asm(".globl _ZN6CTimer12ms_fTimeStepE\n.bss\n.align 16\n_ZN6CTimer12ms_fTimeStepE: .zero 32768");
asm(".globl _ZN6CWorld15SnookerTableMaxE\n.bss\n.align 16\n_ZN6CWorld15SnookerTableMaxE: .zero 32768");
asm(".globl _ZN6CWorld15SnookerTableMinE\n.bss\n.align 16\n_ZN6CWorld15SnookerTableMinE: .zero 32768");
asm(".globl _ZN6CWorld7PlayersE\n.bss\n.align 16\n_ZN6CWorld7PlayersE: .zero 32768");
asm(".globl _ZN8CVehicle23m_aSpecialHydraulicDataE\n.bss\n.align 16\n_ZN8CVehicle23m_aSpecialHydraulicDataE: .zero 32768");
asm(".globl _ZN9CTheZones11m_CurrLevelE\n.bss\n.align 16\n_ZN9CTheZones11m_CurrLevelE: .zero 32768");
asm(".globl _ZN9CTheZones13ZoneInfoArrayE\n.bss\n.align 16\n_ZN9CTheZones13ZoneInfoArrayE: .zero 32768");
asm(".globl _ZN9CTheZones19NavigationZoneArrayE\n.bss\n.align 16\n_ZN9CTheZones19NavigationZoneArrayE: .zero 32768");
asm(".globl gFireManager\n.bss\n.align 16\ngFireManager: .zero 4096");
asm(".globl g_interiorMan\n.bss\n.align 16\ng_interiorMan: .zero 256");
asm(".globl RsGlobal\n.bss\n.align 16\nRsGlobal: .zero 80");
asm(".text\n.weak _Z19GetEventGlobalGroupv\n_Z19GetEventGlobalGroupv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _Z29RpAnimBlendClumpIsInitializedP7RpClump\n_Z29RpAnimBlendClumpIsInitializedP7RpClump: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _Z30RpAnimBlendClumpGetAssociationP7RpClumpPKc\n_Z30RpAnimBlendClumpGetAssociationP7RpClumpPKc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _Z44MarkSurroundingEntitiesForCollisionWithTrain7CVectorfP7CEntityb\n_Z44MarkSurroundingEntitiesForCollisionWithTrain7CVectorfP7CEntityb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN10CGameLogic17IsCoopGameGoingOnEv\n_ZN10CGameLogic17IsCoopGameGoingOnEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN10CModelInfo11IsBoatModelEi\n_ZN10CModelInfo11IsBoatModelEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN10CModelInfo11IsHeliModelEi\n_ZN10CModelInfo11IsHeliModelEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN10CModelInfo12IsPlaneModelEi\n_ZN10CModelInfo12IsPlaneModelEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN10CStreaming17IsObjectInCdImageEi\n_ZN10CStreaming17IsObjectInCdImageEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN10CTimeCycle15StopExtraColourEb\n_ZN10CTimeCycle15StopExtraColourEb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN10FxSystem_c12AttachToBoneEP7CEntityi\n_ZN10FxSystem_c12AttachToBoneEP7CEntityi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN11CEventGroup3AddER6CEventb\n_ZN11CEventGroup3AddER6CEventb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity\n_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN11CTheScripts30AddToListOfConnectedLodObjectsEP7CObjectS1_\n_ZN11CTheScripts30AddToListOfConnectedLodObjectsEP7CObjectS1_: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN12CCheckpoints9UpdatePosEjR7CVector\n_ZN12CCheckpoints9UpdatePosEjR7CVector: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN14COnscreenTimer25SetClockBeepCountdownSecsEjj\n_ZN14COnscreenTimer25SetClockBeepCountdownSecsEjj: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN14CTaskSimpleDieC1EPKcS1_iff\n_ZN14CTaskSimpleDieC1EPKcS1_iff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN15CMissionCleanup15AddEntityToListEih\n_ZN15CMissionCleanup15AddEntityToListEih: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN15CPedClothesDesc18SetTextureAndModelEPKcS1_i\n_ZN15CPedClothesDesc18SetTextureAndModelEPKcS1_i: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib\n_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN15CTaskSimpleSwimC1EPK7CVectorP4CPed\n_ZN15CTaskSimpleSwimC1EPK7CVectorP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN17CEntryExitManager16SetEnabledByNameEPKcb\n_ZN17CEntryExitManager16SetEnabledByNameEPKcb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN17CEventGlobalGroup13GetSoundLevelEP7CEntityR7CVector\n_ZN17CEventGlobalGroup13GetSoundLevelEP7CEntityR7CVector: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN17CStuntJumpManager6AddOneERK9CBoundBoxS2_RK7CVectori\n_ZN17CStuntJumpManager6AddOneERK9CBoundBoxS2_RK7CVectori: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN17CVehicleRecording19RemoveRecordingFileEi\n_ZN17CVehicleRecording19RemoveRecordingFileEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN17CVehicleRecording24StartPlaybackRecordedCarEP8CVehiclejbb\n_ZN17CVehicleRecording24StartPlaybackRecordedCarEP8CVehiclejbb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN17InteriorManager_c12ActivatePedsEh\n_ZN17InteriorManager_c12ActivatePedsEh: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN17InteriorManager_c13IsGroupActiveEi\n_ZN17InteriorManager_c13IsGroupActiveEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN19CDecisionMakerTypes19m_pPedDecisionTypesE\n_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN19CDecisionMakerTypesC1Ev\n_ZN19CDecisionMakerTypesC1Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN19CEventScriptCommandC1EiP5CTaskb\n_ZN19CEventScriptCommandC1EiP5CTaskb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN19CEventScriptCommandD1Ev\n_ZN19CEventScriptCommandD1Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN20CTaskComplexSequence7AddTaskEP5CTask\n_ZN20CTaskComplexSequence7AddTaskEP5CTask: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN20CTaskComplexSequenceC1Ev\n_ZN20CTaskComplexSequenceC1Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN21CAnimBlendAssociation14SetCurrentTimeEf\n_ZN21CAnimBlendAssociation14SetCurrentTimeEf: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN23CTaskSimpleSlideToCoordC1ERK7CVectorffPKcS4_ifbi\n_ZN23CTaskSimpleSlideToCoordC1ERK7CVectorffPKcS4_ifbi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector\n_ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN27CTaskComplexDrivePointRouteC1EP8CVehicleRK11CPointRoutefiifi\n_ZN27CTaskComplexDrivePointRouteC1EP8CVehicleRK11CPointRoutefiifi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN28CTaskComplexWalkAlongsidePedC1EP4CPedf\n_ZN28CTaskComplexWalkAlongsidePedC1EP4CPedf: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN29CTaskComplexFollowPatrolRouteC1EiRK12CPatrolRouteiff\n_ZN29CTaskComplexFollowPatrolRouteC1EiRK12CPatrolRouteiff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN30CTaskComplexFollowPedFootstepsC1EP4CPed\n_ZN30CTaskComplexFollowPedFootstepsC1EP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb\n_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN34CTaskSimpleSetKindaStayInSamePlace10ProcessPedEP4CPed\n_ZN34CTaskSimpleSetKindaStayInSamePlace10ProcessPedEP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN34CTaskSimpleSetKindaStayInSamePlaceC1Eb\n_ZN34CTaskSimpleSetKindaStayInSamePlaceC1Eb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN34CTaskSimpleSetKindaStayInSamePlaceD1Ev\n_ZN34CTaskSimpleSetKindaStayInSamePlaceD1Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN4CCam9DoCamBumpEff\n_ZN4CCam9DoCamBumpEff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN4CPad6GetPadEi\n_ZN4CPad6GetPadEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN4CPed15GetBonePositionER5RwV3djb\n_ZN4CPed15GetBonePositionER5RwV3djb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN6CBirds19CreateNumberOfBirdsE7CVectorS0_iib\n_ZN6CBirds19CreateNumberOfBirdsE7CVectorS0_iib: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN6CCarAI23TellCarToFollowOtherCarEP8CVehicleS1_f\n_ZN6CCarAI23TellCarToFollowOtherCarEP8CVehicleS1_f: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN6CClock17OffsetClockByADayEj\n_ZN6CClock17OffsetClockByADayEj: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN6CRadar15SetBlipFriendlyEih\n_ZN6CRadar15SetBlipFriendlyEih: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN6CRadar23GetActualBlipArrayIndexEi\n_ZN6CRadar23GetActualBlipArrayIndexEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity\n_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN6CWorld3AddEP7CEntity\n_ZN6CWorld3AddEP7CEntity: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN6CWorld6RemoveEP7CEntity\n_ZN6CWorld6RemoveEP7CEntity: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN7CDarkel27FindTotalPedsKilledByPlayerEi\n_ZN7CDarkel27FindTotalPedsKilledByPlayerEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN7CEntity16SetupBigBuildingEv\n_ZN7CEntity16SetupBigBuildingEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN7CEntity21FindTriggerPointCoorsEi\n_ZN7CEntity21FindTriggerPointCoorsEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN7CKeyGen15GetUppercaseKeyEPKc\n_ZN7CKeyGen15GetUppercaseKeyEPKc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN7CMatrix9SetRotateEfff\n_ZN7CMatrix9SetRotateEfff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh\n_ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN8CCarCtrl37ScriptGenerateOneEmergencyServicesCarEj7CVector\n_ZN8CCarCtrl37ScriptGenerateOneEmergencyServicesCarEj7CVector: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN8CPedType10GetPedFlagEi\n_ZN8CPedType10GetPedFlagEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN8CPedType23GetPedTypeAcquaintancesEii\n_ZN8CPedType23GetPedTypeAcquaintancesEii: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN8CShadows15RemoveOilInAreaEffff\n_ZN8CShadows15RemoveOilInAreaEffff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN8CVehicle17AddVehicleUpgradeEi\n_ZN8CVehicle17AddVehicleUpgradeEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN8CVehicle18GetSpecialColModelEv\n_ZN8CVehicle18GetSpecialColModelEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN8CVehicle20RemoveVehicleUpgradeEi\n_ZN8CVehicle20RemoveVehicleUpgradeEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CGangWars14GangWarGoingOnEv\n_ZN9CGangWars14GangWarGoingOnEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CGangWars17SetGangWarsActiveEb\n_ZN9CGangWars17SetGangWarsActiveEb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CPathFind21FindParkingNodeInAreaEffffff\n_ZN9CPathFind21FindParkingNodeInAreaEffffff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CPhysical10ApplyForceE7CVectorS0_b\n_ZN9CPhysical10ApplyForceE7CVectorS0_b: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CPhysical15AddToMovingListEv\n_ZN9CPhysical15AddToMovingListEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CPhysical18GetHasCollidedWithEP7CEntity\n_ZN9CPhysical18GetHasCollidedWithEP7CEntity: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CShopping16RemoveLoadedShopEv\n_ZN9CShopping16RemoveLoadedShopEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CShopping18SetPlayerHasBoughtEj\n_ZN9CShopping18SetPlayerHasBoughtEj: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZN9CTheZones20GetLevelFromPositionEPK7CVector\n_ZN9CTheZones20GetLevelFromPositionEPK7CVector: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZNK12CTaskManager20FindActiveTaskByTypeEi\n_ZNK12CTaskManager20FindActiveTaskByTypeEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZNK12CTaskManager21GetSimplestActiveTaskEv\n_ZNK12CTaskManager21GetSimplestActiveTaskEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZNK16CPedIntelligence11GetTaskSwimEv\n_ZNK16CPedIntelligence11GetTaskSwimEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv\n_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZNK19CPedGroupMembership9GetLeaderEv\n_ZNK19CPedGroupMembership9GetLeaderEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZNK4CPed8IsPlayerEv\n_ZNK4CPed8IsPlayerEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".text\n.weak _ZNK8CVehicle20GetVehicleAppearanceEv\n_ZNK8CVehicle20GetVehicleAppearanceEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
