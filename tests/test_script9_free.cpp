
// Host tests for Script9Free (Control/script9.cpp, 2 opcode
// handlers; reversed, NOT device-verified). Stub practice
// follows tests/test_script10_free.cpp: strong typed stubs
// where the test drives behaviour, weak inert stubs (return
// 0) for the remaining externals, data symbols defined here
// with their original mangled names. No libc/libm/std::/new/
// delete stubs: the real ones are used. The generated
// section (data storage + weak stubs) is inlined at the
// bottom so the file is self-contained.

#undef NDEBUG
#include "../source/game/Core/Script9Free.h"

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
extern char checkpointArray[]
    asm("_ZN11CTheScripts21ScriptCheckpointArrayE");
extern char effectArray[]
    asm("_ZN11CTheScripts23ScriptEffectSystemArrayE");
extern char searchLightArray[]
    asm("_ZN11CTheScripts22ScriptSearchLightArrayE");
extern uint16 numCheckpoints
    asm("_ZN11CTheScripts25NumberOfScriptCheckpointsE");
extern int32 desiredMoveState
    asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char diveVtable[]
    asm("_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp");

static std::vector<int32> ctlParams;
static std::size_t ctlCursor;
static std::vector<std::string> ctlLabels;
static std::size_t ctlLabelCursor;
static std::vector<int32> stored;
static int32 compareResult;
static int32 collectLast;
static std::vector<int32> giveHandles, giveTypes;
static std::vector<void*> giveTasks;
static int32 ctlActual;
static int32 ctlNext;
static int32 ctlPickup = -1;
static int32 ctlStatus;
static void* ctlFx;
static void* ctlPedUsing;
static int32 addTaskCalls;
static void* addTaskLast;
static int32 missionAddCalls, missionRemoveCalls;
static int32 registerCalls, cleanCalls;
static int32 markerR, markerG, markerB, markerA, markerType;
static int32 deleteCpCalls;
static int32 partnerArg;
static char varBuf[64];
alignas(16) static char fxBuf[64];
alignas(16) static char markerBuf[64];
alignas(16) static char attractorBuf[64];

extern "C" void stub_collect(void*, int n) asm(
    "_ZN14CRunningScript17CollectParametersEs");
extern "C" void stub_collect(void*, int n) {
    collectLast = n;
    for (int i = 0; i < n; i++)
        ScriptParams[i] =
            ctlCursor < ctlParams.size() ? ctlParams[ctlCursor++] : 0;
}
extern "C" void stub_store(void*, int n) asm(
    "_ZN14CRunningScript15StoreParametersEs");
extern "C" void stub_store(void*, int n) {
    stored.assign(ScriptParams, ScriptParams + n);
}
extern "C" void stub_label(void*, char* out, int len) asm(
    "_ZN14CRunningScript23ReadTextLabelFromScriptEPch");
extern "C" void stub_label(void*, char* out, int len) {
    std::memset(out, 0, len);
    if (ctlLabelCursor < ctlLabels.size())
        std::strncpy(out, ctlLabels[ctlLabelCursor++].c_str(),
                     len - 1);
}
extern "C" void stub_compare(void*, int r) asm(
    "_ZN14CRunningScript17UpdateCompareFlagEh");
extern "C" void stub_compare(void*, int r) { compareResult = r; }
extern "C" void stub_give(void*, int handle, void* task,
                          int type) asm(
    "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski");
extern "C" void stub_give(void*, int handle, void* task, int type) {
    giveHandles.push_back(handle);
    giveTasks.push_back(task);
    giveTypes.push_back(type);
}
extern "C" int stub_next(void*) asm(
    "_ZN14CRunningScript39CollectNextParameterWithoutIncreasingPCEv");
extern "C" int stub_next(void*) { return ctlNext; }
extern "C" int32* stub_var(void*, int) asm(
    "_ZN14CRunningScript26GetPointerToScriptVariableEh");
extern "C" int32* stub_var(void*, int) {
    return reinterpret_cast<int32*>(varBuf);
}
extern "C" int stub_global_idx(void*) asm(
    "_ZN14CRunningScript24GetIndexOfGlobalVariableEv");
extern "C" int stub_global_idx(void*) { return 5; }
extern "C" int stub_actual(int, int) asm(
    "_ZN11CTheScripts25GetActualScriptThingIndexEih");
extern "C" int stub_actual(int, int) { return ctlActual; }
extern "C" int stub_new_unique(int index, int) asm(
    "_ZN11CTheScripts28GetNewUniqueScriptThingIndexEih");
extern "C" int stub_new_unique(int index, int) {
    return index + 100;
}
extern "C" void* stub_task_new(std::size_t size) asm(
    "_ZN5CTasknwEm");
extern "C" void* stub_task_new(std::size_t size) {
    return std::calloc(1, size);
}
extern "C" void stub_add_task(void*, void* task) asm(
    "_ZN20CTaskComplexSequence7AddTaskEP5CTask");
extern "C" void stub_add_task(void*, void* task) {
    addTaskCalls++;
    addTaskLast = task;
}
extern "C" float stub_stat(int) asm("_ZN6CStats12GetStatValueEt");
extern "C" float stub_stat(int) { return 42.7f; }
extern "C" float stub_ground(float, float) asm(
    "_ZN6CWorld19FindGroundZForCoordEff");
extern "C" float stub_ground(float, float) { return 7.5f; }
extern "C" void stub_normalise(CVector* v) asm(
    "_ZN7CVector9NormaliseEv");
extern "C" void stub_normalise(CVector* v) {
    float mag = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    } else {
        v->x = 1.0f;
    }
}
extern "C" void stub_register(void*, void**) asm(
    "_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" void stub_register(void*, void**) { registerCalls++; }
extern "C" void stub_clean(void*, void** ref) asm(
    "_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" void stub_clean(void*, void** ref) {
    cleanCalls++;
    *ref = nullptr;
}
extern "C" void* stub_fx1(void*, char*, void*, void*, int) asm(
    "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
extern "C" void* stub_fx1(void*, char*, void*, void*, int) {
    return ctlFx;
}
extern "C" void* stub_fx2(void*, char*, void*, void*, int) asm(
    "_ZN11FxManager_c14CreateFxSystemEPcP11RwMatrixTagS2_h");
extern "C" void* stub_fx2(void*, char*, void*, void*, int) {
    return ctlFx;
}
extern "C" void* stub_marker(unsigned, unsigned type, void*, void*,
                             float, int r, int g, int b, int a,
                             unsigned, float, int) asm(
    "_ZN12CCheckpoints11PlaceMarkerEjtR7CVectorS1_fhhhhtfs");
extern "C" void* stub_marker(unsigned, unsigned type, void*, void*,
                             float, int r, int g, int b, int a,
                             unsigned, float, int) {
    markerType = type;
    markerR = r; markerG = g; markerB = b; markerA = a;
    return markerBuf;
}
extern "C" void stub_delete_cp(unsigned, unsigned) asm(
    "_ZN12CCheckpoints8DeleteCPEjt");
extern "C" void stub_delete_cp(unsigned, unsigned) {
    deleteCpCalls++;
}
struct Vec3 { float x, y, z; };
extern "C" void stub_partner(void*, char*, void*, int, float,
                             int arg, int, int, Vec3) asm(
    "_ZN23CTaskComplexPartnerChatC1EPcP4CPedhfihh7CVector");
extern "C" void stub_partner(void*, char*, void*, int, float,
                             int arg, int, int, Vec3) {
    partnerArg = arg;
}
extern "C" int stub_pickup(int) asm(
    "_ZN8CPickups20GetActualPickupIndexEi");
extern "C" int stub_pickup(int) { return ctlPickup; }
extern "C" int stub_status(const void*, int) asm(
    "_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPedi");
extern "C" int stub_status(const void*, int) { return ctlStatus; }
extern "C" void* stub_attractor() asm("_Z22GetPedAttractorManagerv");
extern "C" void* stub_attractor() { return attractorBuf; }
extern "C" void* stub_ped_using(void*, const void*, const void*)
    asm("_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntity");
extern "C" void* stub_ped_using(void*, const void*, const void*) {
    return ctlPedUsing;
}
extern "C" void stub_mission_add(void*, int, int) asm(
    "_ZN15CMissionCleanup15AddEntityToListEih");
extern "C" void stub_mission_add(void*, int, int) {
    missionAddCalls++;
}
extern "C" void stub_mission_remove(void*, int, int) asm(
    "_ZN15CMissionCleanup20RemoveEntityFromListEih");
extern "C" void stub_mission_remove(void*, int, int) {
    missionRemoveCalls++;
}

// ---- pool fixtures ----
alignas(16) static uint8 pedObjects[4 * 0x9C8];
alignas(16) static uint8 vehicleObjects[4 * 0xC68];
alignas(16) static uint8 objectObjects[4 * 0x220];
static uint8 pedFlags[4], vehicleFlags[4], objectFlags[4];
static PoolView pedPoolView, vehiclePoolView, objectPoolView;

template <typename T>
T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static int32 FBits(float f) {
    int32 i;
    std::memcpy(&i, &f, 4);
    return i;
}
static float BitsF(int32 i) {
    float f;
    std::memcpy(&f, &i, 4);
    return f;
}
static void ResetPools() {
    std::memset(pedObjects, 0, sizeof(pedObjects));
    std::memset(vehicleObjects, 0, sizeof(vehicleObjects));
    std::memset(objectObjects, 0, sizeof(objectObjects));
    for (int i = 0; i < 4; i++)
        pedFlags[i] = vehicleFlags[i] = objectFlags[i] =
            static_cast<uint8>(i + 1);
    pedPoolView = {pedObjects, pedFlags, 4, 0};
    vehiclePoolView = {vehicleObjects, vehicleFlags, 4, 0};
    objectPoolView = {objectObjects, objectFlags, 4, 0};
    pedPool = &pedPoolView;
    vehiclePool = &vehiclePoolView;
    objectPool = &objectPoolView;
}
static int32 Handle(int index) {
    return (index << 8) | (index + 1);
}

static CRunningScript script;
static int Run(int32 op, std::vector<int32> params = {},
               std::vector<std::string> labels = {}) {
    ctlParams = params;
    ctlCursor = 0;
    ctlLabels = labels;
    ctlLabelCursor = 0;
    stored.clear();
    compareResult = -1;
    giveHandles.clear();
    giveTasks.clear();
    giveTypes.clear();
    if (op >= 1700)
        return script.ProcessCommands1700To1799(op);
    return script.ProcessCommands1600To1699(op);
}

extern "C" int wave_br_script9free_anchor;
int main() {
    if (wave_br_script9free_anchor != 1) return 99;
    ResetPools();
    std::memset(&script, 0, sizeof(script));
    std::strcpy(script.ScriptName, "TEST");

    // ---- dispatch contract ----
    CHECK(Run(1599) == -1);
    CHECK(Run(1600) == -1);
    CHECK(Run(1601) == -1);
    CHECK(Run(1604) == -1);
    CHECK(Run(1680) == -1);
    CHECK(Run(1610) == 0);
    CHECK(Run(1692) == 0);
    CHECK(Run(1700) == 0);
    CHECK(Run(1720) == -1);
    CHECK(Run(1747) == -1);
    CHECK(Run(1734) == 0);
    CHECK(Run(1792) == 0);
    CHECK(Run(1800) == -1);

    // ---- 1622 angle wrap ----
    Run(1622, {FBits(-370.0f)});
    CHECK_F(BitsF(stored[0]), 350.0f);
    Run(1622, {FBits(720.0f)});
    CHECK_F(BitsF(stored[0]), 360.0f);

    // ---- 1618/1619 stat ----
    Run(1618, {3});
    CHECK(stored[0] == 42);
    Run(1619, {3});
    CHECK_F(BitsF(stored[0]), 42.7f);

    // ---- 1627 pickup missing ----
    ctlPickup = -1;
    Run(1627, {7});
    CHECK(stored.size() == 3 && stored[0] == 0 &&
          BitsF(stored[2]) == -100.0f);

    // ---- 1602 ped using effect ----
    ctlActual = 0;
    ctlPedUsing = pedObjects;
    Run(1602, {-1, 5});
    CHECK(compareResult == 1);
    Run(1602, {Handle(1), 5});
    CHECK(compareResult == 0);
    ctlActual = 0x40;
    Run(1602, {-1, 5});
    CHECK(compareResult == 0);

    // ---- 1611 fx create success/failure ----
    std::memset(effectArray, 0, 512);
    ctlActual = 0;
    ctlFx = fxBuf;
    Run(1611, {FBits(1), FBits(2), FBits(-200), 1}, {"FX"});
    CHECK(stored[0] == 100);
    CHECK(Field<uint8>(effectArray, 0) == 1);
    ctlFx = nullptr;
    Run(1611, {FBits(1), FBits(2), FBits(3), 0}, {"FX"});
    CHECK(stored[0] == -1);

    // ---- 1655 partner chat csinv quirk ----
    Run(1655, {Handle(0), Handle(1), 1, 0});
    CHECK(partnerArg == -5);
    CHECK(giveTypes.size() == 1 && giveTypes[0] == 1655);
    Run(1655, {Handle(0), Handle(1), 1, 1});
    CHECK(partnerArg == 4);

    // ---- 1675 leave car ----
    ResetPools();
    void* vehicle = vehicleObjects;
    Field<void*>(vehicle, 0x5A0) = pedObjects;
    Field<uint8>(vehicle, 0x5EC) = 2;
    Field<void*>(vehicle, 0x5A8) = pedObjects + 0x9C8;
    Field<void*>(vehicle, 0x5B0) = nullptr;
    Run(1675, {Handle(0)});
    CHECK(giveHandles.size() == 2);
    CHECK(giveHandles[0] == Handle(0));
    CHECK(giveHandles[1] == Handle(1));
    CHECK(Field<int32>(giveTasks[0], 0x18) == 0);
    CHECK(Field<int16>(giveTasks[0], 0x1C) == 1);
    int32 delay = Field<int32>(giveTasks[1], 0x18);
    CHECK(delay >= 250 && delay < 750);

    // ---- 1701 dive vtable overwrite ----
    Run(1701, {Handle(0), 5});
    CHECK(giveTasks.size() == 1);
    CHECK(Field<void*>(giveTasks[0], 0) == diveVtable + 0x10);

    // ---- 1704 seek radius inline ----
    ResetPools();
    desiredMoveState = 2;
    Run(1704, {Handle(0), Handle(1), -1, 7, FBits(90)});
    CHECK(giveTasks.size() == 1 && giveTypes[0] == 1704);
    CHECK(Field<int32>(giveTasks[0], 0x20) == 50000);
    CHECK(Field<int32>(giveTasks[0], 0x24) == 1000);
    CHECK_F(Field<float>(giveTasks[0], 0x28), 1.0f);
    CHECK_F(Field<float>(giveTasks[0], 0x34), 2.0f);
    CHECK(Field<int32>(giveTasks[0], 0x58) == 7);
    CHECK_F(Field<float>(giveTasks[0], 0x5C), 1.5707963f);
    CHECK(Field<int32>(giveTasks[0], 0x60) == 2);
    CHECK(desiredMoveState == 6);
    CHECK((Field<uint8>(giveTasks[0], 0x64) & 0xF) == 3);
    CHECK(registerCalls >= 1);

    // ---- 1708 ped speed ----
    ResetPools();
    Field<uint8>(pedObjects, 0x585) = 1;
    Field<float>(pedObjects, 0x68) = 3.0f;
    Field<float>(pedObjects, 0x6C) = 4.0f;
    Run(1708, {Handle(0)});
    CHECK_F(BitsF(stored[0]), 250.0f);
    Field<uint8>(pedObjects, 0x585) = 0;
    Run(1708, {Handle(0)});
    CHECK_F(BitsF(stored[0]), 0.0f);

    // ---- 1716 move searchlight mode ----
    std::memset(searchLightArray, 0, 9728);
    ctlActual = 0;
    Field<float>(searchLightArray, 0x14) = 0.0f;
    Field<float>(searchLightArray, 0x18) = 0.0f;
    Run(1716, {5, FBits(1), FBits(0), FBits(0), FBits(10),
               FBits(0), FBits(0), 9});
    CHECK(Field<uint8>(searchLightArray, 0x03) == 0x81);
    CHECK(Field<int32>(searchLightArray, 0x40) == 9);
    Run(1716, {5, FBits(10), FBits(0), FBits(0), FBits(1),
               FBits(0), FBits(0), 9});
    CHECK(Field<uint8>(searchLightArray, 0x03) == 0x82);

    // ---- 1749/1750 checkpoint ----
    std::memset(checkpointArray, 0, 512);
    numCheckpoints = 0;
    ctlActual = 0;
    Run(1749, {5, FBits(1), FBits(2), FBits(3), FBits(4),
               FBits(5), FBits(6), FBits(2)});
    CHECK(stored[0] == 100);
    CHECK(markerType == 5 && markerR == 255 && markerA == 0x60);
    CHECK(numCheckpoints == 1);
    CHECK(Field<uint8>(checkpointArray, 0) == 1);
    Field<uint32>(markerBuf, 0x4) = 77;
    Field<uint16>(markerBuf, 0x0) = 5;
    ctlActual = 0;
    Run(1750, {100});
    CHECK(deleteCpCalls == 1);
    CHECK(numCheckpoints == 0);
    CHECK(Field<uint8>(checkpointArray, 0) == 0);

    // ---- 1762 seek standard inline ----
    ResetPools();
    Run(1762, {Handle(0), Handle(0), 11, 22});
    CHECK(Field<int32>(giveTasks[0], 0x20) == 11);
    CHECK(Field<int32>(giveTasks[0], 0x24) == 1000);
    CHECK(Field<int32>(giveTasks[0], 0x28) == 22);
    CHECK_F(Field<float>(giveTasks[0], 0x2C), 2.0f);
    CHECK(Field<int32>(giveTasks[0], 0x58) == 6);

    // ---- 1766 classification ----
    alignas(16) static char infoBuf[256];
    std::memset(infoBuf, 0, sizeof(infoBuf));
    modelInfoPtrs[10] = infoBuf;
    Field<uint16>(infoBuf, 0x2C) =
        static_cast<uint16>((1 << 10) | 0x100);
    Run(1766, {10});
    CHECK(stored[0] == 11);
    Field<uint16>(infoBuf, 0x2C) = static_cast<uint16>(17 << 10);
    Run(1766, {10});
    CHECK(stored[0] == 10);
    Field<uint16>(infoBuf, 0x2C) = static_cast<uint16>(3 << 10);
    Run(1766, {10});
    CHECK(stored[0] == 10); // unchanged quirk

    // ---- 1791 nearby ped ----
    ResetPools();
    Field<float>(pedObjects, 0x08) = 0.0f;
    Field<float>(pedObjects + 0x9C8, 0x08) = 3.0f;
    pedFlags[2] = pedFlags[3] = 0x80; // free slots
    Run(1791, {Handle(0), FBits(5)});
    CHECK(compareResult == 1);
    Run(1791, {Handle(0), FBits(2)});
    CHECK(compareResult == 0);

    // ---- 1793/1799 cutscene PC ----
    Run(1799, {1234});
    CHECK(script.EndOfScriptedCutscenePC == 1234);
    Run(1793);
    CHECK(script.EndOfScriptedCutscenePC == 0);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures ? 1 : 0;
}
// ---- generated data storage (original mangled names) ----
extern "C" { alignas(16) char stub_data_0[256] asm("ScriptParams"); }
extern "C" { alignas(16) char stub_data_1[4096] asm("TheCamera"); }
extern "C" { alignas(16) char stub_data_2[256] asm("ThePaths"); }
extern "C" { alignas(16) char stub_data_3[64] asm("_ZN10CGameLogic17MaxPlayerDistanceE"); }
extern "C" { alignas(16) char stub_data_4[64] asm("_ZN10CGameLogic20bLimitPlayerDistanceE"); }
extern "C" { alignas(16) char stub_data_5[64] asm("_ZN10CGameLogic27bPlayersCanBeInSeparateCarsE"); }
extern "C" { alignas(16) char stub_data_6[64] asm("_ZN10CGameLogic29bPlayersCannotTargetEachotherE"); }
extern "C" { alignas(16) char stub_data_7[8192] asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); }
extern "C" { alignas(16) char stub_data_8[64] asm("_ZN10CPedGroups15ms_activeGroupsE"); }
extern "C" { alignas(16) char stub_data_9[9472] asm("_ZN10CPedGroups9ms_groupsE"); }
extern "C" { alignas(16) char stub_data_10[64] asm("_ZN11CTheScripts14MissionCleanUpE"); }
extern "C" { alignas(16) char stub_data_11[1792] asm("_ZN11CTheScripts15UsedObjectArrayE"); }
extern "C" { alignas(16) char stub_data_12[512] asm("_ZN11CTheScripts21ScriptCheckpointArrayE"); }
extern "C" { alignas(16) char stub_data_13[64] asm("_ZN11CTheScripts21ScriptResourceManagerE"); }
extern "C" { alignas(16) char stub_data_14[9728] asm("_ZN11CTheScripts22ScriptSearchLightArrayE"); }
extern "C" { alignas(16) char stub_data_15[512] asm("_ZN11CTheScripts23ScriptEffectSystemArrayE"); }
extern "C" { alignas(16) char stub_data_16[64] asm("_ZN11CTheScripts25NumberOfScriptCheckpointsE"); }
extern "C" { alignas(16) char stub_data_17[64] asm("_ZN11CTheScripts9StuckCarsE"); }
extern "C" { alignas(16) char stub_data_18[64] asm("_ZN12CCutsceneMgr21ms_cutsceneLoadStatusE"); }
extern "C" { alignas(16) char stub_data_19[1024] asm("_ZN14CTaskSequences15ms_taskSequenceE"); }
extern "C" { alignas(16) char stub_data_20[64] asm("_ZN14CTaskSequences18ms_iActiveSequenceE"); }
extern "C" { alignas(16) char stub_data_21[64] asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE"); }
extern "C" { alignas(16) char stub_data_22[64] asm("_ZN17CVehicleModelInfo17ms_linkedUpgradesE"); }
extern "C" { alignas(16) char stub_data_23[4096] asm("_ZN18CScripted2dEffects10ms_effectsE"); }
extern "C" { alignas(16) char stub_data_24[2304] asm("_ZN18CScripted2dEffects12ms_userListsE"); }
extern "C" { alignas(16) char stub_data_25[64] asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE"); }
extern "C" { alignas(16) char stub_data_26[64] asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE"); }
extern "C" { alignas(16) char stub_data_27[512] asm("_ZN28CTaskComplexFollowPointRoute13ms_pointRouteE"); }
extern "C" { alignas(16) char stub_data_28[64] asm("_ZN38CTaskComplexSitDownThenIdleThenStandUp12ms_iDurationE"); }
extern "C" { alignas(16) char stub_data_29[8] asm("_ZN6CPools11ms_pPedPoolE"); }
extern "C" { alignas(16) char stub_data_30[8] asm("_ZN6CPools14ms_pObjectPoolE"); }
extern "C" { alignas(16) char stub_data_31[8] asm("_ZN6CPools15ms_pVehiclePoolE"); }
extern "C" { alignas(16) char stub_data_32[64] asm("_ZN6CTimer22m_snTimeInMillisecondsE"); }
extern "C" { alignas(16) char stub_data_33[944] asm("_ZN6CWorld7PlayersE"); }
extern "C" { alignas(16) char stub_data_34[64] asm("_ZN8CCarCtrl34bAllowEmergencyServicesToBeCreatedE"); }
extern "C" { alignas(16) char stub_data_35[2304] asm("_ZN8CPickups8aPickUpsE"); }
extern "C" { alignas(16) char stub_data_36[128] asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE"); }
extern "C" { alignas(16) char stub_data_37[128] asm("_ZTV22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE"); }
extern "C" { alignas(16) char stub_data_38[128] asm("_ZTV23CTaskComplexLeaveAnyCar"); }
extern "C" { alignas(16) char stub_data_39[128] asm("_ZTV32CEntitySeekPosCalculatorStandard"); }
extern "C" { alignas(16) char stub_data_40[128] asm("_ZTV33CTaskSimpleTogglePedThreatScanner"); }
extern "C" { alignas(16) char stub_data_41[128] asm("_ZTV41CEntitySeekPosCalculatorRadiusAngleOffset"); }
extern "C" { alignas(16) char stub_data_42[128] asm("_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp"); }
extern "C" { alignas(16) char stub_data_43[64] asm("gFireManager"); }
extern "C" { alignas(16) char stub_data_44[64] asm("g_fx"); }
extern "C" { alignas(16) char stub_data_45[64] asm("g_fxMan"); }
extern "C" { alignas(16) char stub_data_46[64] asm("g_ikChainMan"); }
extern "C" { alignas(16) char stub_data_47[64] asm("gbLARiots"); }
// ---- generated weak inert stubs (return 0) ----
// The data storage above leaves the assembler in .bss;
// without .text these labels land in non-executable
// memory and calling any of them segfaults.
asm(".text");
asm(".weak _Z22FireOneInstantHitRoundP7CVectorS0_i\n_Z22FireOneInstantHitRoundP7CVectorS0_i: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10CPedGroups12GetPedsGroupEPK4CPed\n_ZN10CPedGroups12GetPedsGroupEPK4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10CPlayerPed15RemovePlayerPedEi\n_ZN10CPlayerPed15RemovePlayerPedEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10CStreaming21RequestVehicleUpgradeEii\n_ZN10CStreaming21RequestVehicleUpgradeEii: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10CStreaming23HasVehicleUpgradeLoadedEi\n_ZN10CStreaming23HasVehicleUpgradeLoadedEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10CStreaming28SetMissionDoesntRequireModelEi\n_ZN10CStreaming28SetMissionDoesntRequireModelEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10FxSystem_c11PlayAndKillEv\n_ZN10FxSystem_c11PlayAndKillEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10FxSystem_c4KillEv\n_ZN10FxSystem_c4KillEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10FxSystem_c4PlayEv\n_ZN10FxSystem_c4PlayEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN10FxSystem_c4StopEv\n_ZN10FxSystem_c4StopEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CAutomobile10GetCarRollEv\n_ZN11CAutomobile10GetCarRollEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CAutomobile7FixDoorEi6eDoors\n_ZN11CAutomobile7FixDoorEi6eDoors: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CAutomobile7FixTyreE7eWheels\n_ZN11CAutomobile7FixTyreE7eWheels: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CAutomobile7PopDoorEi6eDoorsb\n_ZN11CAutomobile7PopDoorEi6eDoorsb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CAutomobile8FixPanelEi7ePanels\n_ZN11CAutomobile8FixPanelEi7ePanels: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CAutomobile8PopPanelEi7ePanelsb\n_ZN11CAutomobile8PopPanelEi7ePanelsb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CTagManager14SetAlphaInAreaER5CRecth\n_ZN11CTagManager14SetAlphaInAreaER5CRecth: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CTagManager25GetPercentageTaggedInAreaER5CRect\n_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CTaskSimpleC2Ev\n_ZN11CTaskSimpleC2Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CTaskSimpleD2Ev\n_ZN11CTaskSimpleD2Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CTheScripts20AddScriptSearchLightEfffP7CEntityfffff\n_ZN11CTheScripts20AddScriptSearchLightEfffP7CEntityfffff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CTheScripts23RemoveScriptSearchLightEi\n_ZN11CTheScripts23RemoveScriptSearchLightEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CTheScripts25IsEntityWithinSearchLightEiP7CEntity\n_ZN11CTheScripts25IsEntityWithinSearchLightEiP7CEntity: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CTheScripts36AttachSearchlightToSearchlightObjectEiP7CObjectS1_S1_fff\n_ZN11CTheScripts36AttachSearchlightToSearchlightObjectEiP7CObjectS1_S1_fff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea\n_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN12CFireManager18GetNumFiresInRangeEP7CVectorf\n_ZN12CFireManager18GetNumFiresInRangeEP7CVectorf: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN12CFireManager19GetScriptFireCoordsEs\n_ZN12CFireManager19GetScriptFireCoordsEs: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN12CTaskComplexC2Ev\n_ZN12CTaskComplexC2Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN14CDamageManager23GetCarNodeIndexFromDoorE6eDoors\n_ZN14CDamageManager23GetCarNodeIndexFromDoorE6eDoors: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN14CDamageManager24GetCarNodeIndexFromPanelE7ePanels\n_ZN14CDamageManager24GetCarNodeIndexFromPanelE7ePanels: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN14CStuckCarCheck20IsCarInStuckCarArrayEi\n_ZN14CStuckCarCheck20IsCarInStuckCarArrayEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN16CPedIntelligence10ClearTasksEbb\n_ZN16CPedIntelligence10ClearTasksEbb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN16IKChainManager_c11AbortLookAtEP4CPedi\n_ZN16IKChainManager_c11AbortLookAtEP4CPedi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih\n_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN16IKChainManager_c9IsLookingEP4CPed\n_ZN16IKChainManager_c9IsLookingEP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN17CVehicleModelInfo12GetNumRemapsEv\n_ZN17CVehicleModelInfo12GetNumRemapsEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc\n_ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN17CVehicleRecording16SetPlaybackSpeedEP8CVehiclef\n_ZN17CVehicleRecording16SetPlaybackSpeedEP8CVehiclef: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN17CVehicleRecording22SkipForwardInRecordingEP8CVehiclef\n_ZN17CVehicleRecording22SkipForwardInRecordingEP8CVehiclef: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN17CVehicleRecording24StartPlaybackRecordedCarEP8CVehiclejbb\n_ZN17CVehicleRecording24StartPlaybackRecordedCarEP8CVehiclejbb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN17CVehicleRecording35SkipToEndAndStopPlaybackRecordedCarEP8CVehicle\n_ZN17CVehicleRecording35SkipToEndAndStopPlaybackRecordedCarEP8CVehicle: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb\n_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN19CPedGroupMembership12RemoveMemberEP4CPed\n_ZN19CPedGroupMembership12RemoveMemberEP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN21CPedGroupIntelligence25SetGroupDecisionMakerTypeEi\n_ZN21CPedGroupIntelligence25SetGroupDecisionMakerTypeEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN21CTaskComplexArrestPedC1EP4CPed\n_ZN21CTaskComplexArrestPedC1EP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi\n_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN22CScriptResourceManager25RemoveFromResourceManagerEijP14CRunningScript\n_ZN22CScriptResourceManager25RemoveFromResourceManagerEijP14CRunningScript: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj\n_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN22CTaskSimpleClearLookAtC1Ev\n_ZN22CTaskSimpleClearLookAtC1Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN23CTaskSimpleThrowControlC1EP7CEntityPK7CVector\n_ZN23CTaskSimpleThrowControlC1EP7CEntityPK7CVector: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN24CTaskComplexShuffleSeatsC1EP8CVehicle\n_ZN24CTaskComplexShuffleSeatsC1EP8CVehicle: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN24CTaskSimpleTriggerLookAtC1EP7CEntityii5RwV3dhfii\n_ZN24CTaskSimpleTriggerLookAtC1EP7CEntityii5RwV3dhfii: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif\n_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN27CTaskComplexDrivePointRouteC1EP8CVehicleRK11CPointRoutefiifi\n_ZN27CTaskComplexDrivePointRouteC1EP8CVehicleRK11CPointRoutefiifi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN27CTaskComplexGoToPointAimingC1EiRK7CVectorP7CEntityS0_ff\n_ZN27CTaskComplexGoToPointAimingC1EiRK7CVectorP7CEntityS0_ff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN27CTaskSimpleCarSetTempActionC1EP8CVehicleii\n_ZN27CTaskSimpleCarSetTempActionC1EP8CVehicleii: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN29CDecisionMakerTypesFileLoader12GetGrpDMNameEiPc\n_ZN29CDecisionMakerTypesFileLoader12GetGrpDMNameEiPc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi\n_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi\n_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb\n_ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb\n_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN33CTaskSimpleTogglePedThreatScanner10ProcessPedEP4CPed\n_ZN33CTaskSimpleTogglePedThreatScanner10ProcessPedEP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN35CTaskComplexTurnToFaceEntityOrCoordC1ERK7CVectorff\n_ZN35CTaskComplexTurnToFaceEntityOrCoordC1ERK7CVectorff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN38CTaskComplexSitDownThenIdleThenStandUpC1Eihh\n_ZN38CTaskComplexSitDownThenIdleThenStandUpC1Eihh: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN4CPed15AttachPedToBikeEP7CEntity7CVectortff11eWeaponType\n_ZN4CPed15AttachPedToBikeEP7CEntity7CVectortff11eWeaponType: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN4CPed31RemoveWeaponForScriptedCutsceneEv\n_ZN4CPed31RemoveWeaponForScriptedCutsceneEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN4CPed31RemoveWeaponWhenEnteringVehicleEi\n_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN4CPed32ReplaceWeaponForScriptedCutsceneEv\n_ZN4CPed32ReplaceWeaponForScriptedCutsceneEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_\n_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc\n_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CRadar15ChangeBlipScaleEii\n_ZN6CRadar15ChangeBlipScaleEii: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CRadar23GetActualBlipArrayIndexEi\n_ZN6CRadar23GetActualBlipArrayIndexEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CTrain11FindCabooseEPS_\n_ZN6CTrain11FindCabooseEPS_: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CTrain13SetTrainSpeedEPS_f\n_ZN6CTrain13SetTrainSpeedEPS_f: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CTrain15RemoveAllTrainsEv\n_ZN6CTrain15RemoveAllTrainsEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib\n_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CTrain19DisableRandomTrainsEb\n_ZN6CTrain19DisableRandomTrainsEb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CTrain19RemoveMissionTrainsEv\n_ZN6CTrain19RemoveMissionTrainsEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CTrain19SetTrainCruiseSpeedEPS_f\n_ZN6CTrain19SetTrainCruiseSpeedEPS_f: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CTrain20ReleaseMissionTrainsEv\n_ZN6CTrain20ReleaseMissionTrainsEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb\n_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN7CCamera23StartCooperativeCamModeEv\n_ZN7CCamera23StartCooperativeCamModeEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN7CCamera25TakeControlAttachToEntityEP7CEntityS1_R7CVectorS3_fsi\n_ZN7CCamera25TakeControlAttachToEntityEP7CEntityS1_R7CVectorS3_fsi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN7CEntity40GetDistanceFromCentreOfMassToBaseOfModelEv\n_ZN7CEntity40GetDistanceFromCentreOfMassToBaseOfModelEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN8CCarCtrl30JoinCarWithRoadSystemGotoCoorsEP8CVehicleRK7CVectorbb\n_ZN8CCarCtrl30JoinCarWithRoadSystemGotoCoorsEP8CVehicleRK7CVectorbb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN8CVehicle17AddVehicleUpgradeEi\n_ZN8CVehicle17AddVehicleUpgradeEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN8CVehicle20RemoveVehicleUpgradeEi\n_ZN8CVehicle20RemoveVehicleUpgradeEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN8CVehicle8SetRemapEi\n_ZN8CVehicle8SetRemapEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressPb\n_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressPb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN9CPathFind25FindNthNodeClosestToCoorsE7CVectorhfbbibbP12CNodeAddress\n_ZN9CPathFind25FindNthNodeClosestToCoorsE7CVectorhfbbibbP12CNodeAddress: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN9CPathFind34FindNodeOrientationForCarPlacementE12CNodeAddress\n_ZN9CPathFind34FindNodeOrientationForCarPlacementE12CNodeAddress: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN9CPedGroup7ProcessEv\n_ZN9CPedGroup7ProcessEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN9CPhysical20AttachEntityToEntityEP7CEntity7CVectorS2_\n_ZN9CPhysical20AttachEntityToEntityEP7CEntity7CVectorS2_: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN9CPhysical20AttachEntityToEntityEP7CEntityP7CVectorP6RtQuat\n_ZN9CPhysical20AttachEntityToEntityEP7CEntityP7CVectorP6RtQuat: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZN9CPhysical23DettachEntityFromEntityEfffb\n_ZN9CPhysical23DettachEntityFromEntityEfffb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZNK17CVehicleModelInfo18CLinkedUpgradeList16FindOtherUpgradeEs\n_ZNK17CVehicleModelInfo18CLinkedUpgradeList16FindOtherUpgradeEs: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZNK19CPedGroupMembership8IsLeaderEPK4CPed\n_ZNK19CPedGroupMembership8IsLeaderEPK4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".weak _ZNK19CPedGroupMembership8IsMemberEPK4CPed\n_ZNK19CPedGroupMembership8IsMemberEPK4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
