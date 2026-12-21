// Host tests for Script10Free (Control/script10.cpp, 3
// functions: CorrectAspect + the 1800/1900 opcode handlers;
// reversed, NOT device-verified). Stub practice follows
// tests/test_script12_free.cpp: strong typed stubs where the
// test drives behaviour, weak inert stubs (return 0) for the
// remaining externals, data symbols defined here with their
// original mangled names. No libc/libm/std::/new/delete
// stubs: the real ones are used. The generated section (data
// storage + weak stubs) is inlined at the bottom so the file
// is self-contained.

#undef NDEBUG
#include "../source/game/Core/Script10Free.h"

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

// ---- data globals under test (asm aliases) ----
extern int32 ScriptParams[] asm("ScriptParams");
struct RsGlobalView {
    char pad[8];
    int32 maximumWidth;
    int32 maximumHeight;
    char rest[0x40];
};
extern RsGlobalView RsGlobal asm("RsGlobal");
struct PoolView {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 pad;
};
extern PoolView* pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* objectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern char players[] asm("_ZN6CWorld7PlayersE");
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern int32 suppressed[]
    asm("_ZN11CTheScripts23SuppressedVehicleModelsE");
extern uint16 numIntroRects
    asm("_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE");
extern char introRects[] asm("_ZN11CTheScripts15IntroRectanglesE");
extern char navZones[] asm("_ZN9CTheZones19NavigationZoneArrayE");
extern char zoneInfos[] asm("_ZN9CTheZones13ZoneInfoArrayE");
extern int32 patrolRoute[]
    asm("_ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE");
extern int32 lastBypass asm("_ZN6CCheat23m_nLastScriptBypasstimeE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 totalMissionPeds
    asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
extern int32 playerControlsCrane
    asm("_ZN6CRopes19PlayerControlsCraneE");
extern uint8 waterFog asm("_ZN11CWaterLevel17m_bWaterFogScriptE");
extern char shopLoaded[] asm("_ZN9CShopping13ms_shopLoadedE");
extern void* decisionMaker
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
extern char seekVtable[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
extern char climbVtable[] asm("_ZTV17CTaskComplexClimb");

// ---- controllable stub state ----
static std::vector<int32> ctlParams;
static std::size_t ctlCursor;
static std::vector<std::string> ctlLabels;
static std::size_t ctlLabelCursor;
static std::vector<int32> stored;
static int32 compareResult;
static int32 collectCalls, collectLast;
static int32 giveHandle, giveType;
static void* giveTask;
static int32 ctlActual;
static int32 ctlWidth = 1920, ctlHeight = 1080;
static int32 widthCalls, heightCalls;
static void* ctlHold;
static bool ctlBool;
static bool ctlPedDead;
static int32 ctlAppearance = 1;
static float ctlPitch;
static void* ctlNearest;
static void* ctlTag;
static void* ctlCarried;
static void* ctlCarriage;
static int32 ctlZoneIdx;
static int32 ctlStatus;
static void* ctlFindTask;
static int32 ctlBlip = -1;
static int32 decisionCtorCalls;
static float addFloats[4];
static int32 addInts[2], addArgs[3], flushArgs[2];
static void* dropPed;
static bool dropFlag;
static char varBuf[64];
alignas(16) static char beatBuf[256];
alignas(16) static char padBuf[512];
alignas(16) static char playerPedBuf[2048];
alignas(16) static char weaponBuf[256];

// ---- strong stubs (asm labels, original mangling) ----
extern "C" void stub_collect(void*, int n) asm(
    "_ZN14CRunningScript17CollectParametersEs");
extern "C" void stub_collect(void*, int n) {
    collectCalls++;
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
extern "C" void stub_label(void*, char* out, int) asm(
    "_ZN14CRunningScript23ReadTextLabelFromScriptEPch");
extern "C" void stub_label(void*, char* out, int) {
    std::string s = ctlLabelCursor < ctlLabels.size()
                        ? ctlLabels[ctlLabelCursor++]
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
extern "C" int stub_actual(int, int) asm(
    "_ZN11CTheScripts25GetActualScriptThingIndexEih");
extern "C" int stub_actual(int, int) { return ctlActual; }
extern "C" int stub_unique(int, int) asm(
    "_ZN11CTheScripts25GetUniqueScriptThingIndexEih");
extern "C" int stub_unique(int, int) { return ctlActual; }
extern "C" int stub_width() asm("_Z17OS_ScreenGetWidthv");
extern "C" int stub_width() {
    widthCalls++;
    return ctlWidth;
}
extern "C" int stub_height() asm("_Z18OS_ScreenGetHeightv");
extern "C" int stub_height() {
    heightCalls++;
    return ctlHeight;
}
extern "C" void* stub_hold(const void*, int) asm(
    "_ZNK16CPedIntelligence11GetTaskHoldEb");
extern "C" void* stub_hold(const void*, int) { return ctlHold; }
extern "C" void stub_drop(void*, void* ped, int flag) asm(
    "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb");
extern "C" void stub_drop(void*, void* ped, int flag) {
    dropPed = ped;
    dropFlag = flag != 0;
}
extern "C" int stub_bool1(void*) asm("_ZN14CRunningScript9IsPedDeadEP4CPed");
extern "C" int stub_bool1(void*) { return ctlPedDead; }
extern "C" int stub_valid(void*, unsigned, int, int, int) asm(
    "_ZN14CRunningScript21ThisIsAValidRandomPedEjiii");
extern "C" int stub_valid(void*, unsigned, int, int, int) {
    return ctlBool;
}
extern "C" void stub_flame(void*, int) asm(
    "_ZN14CRunningScript29FlameInAngledAreaCheckCommandEi");
extern "C" void stub_flame(void*, int) {}
extern "C" void stub_pickup(void*, int) asm(
    "_ZN14CRunningScript22ScriptTaskPickUpObjectEi");
extern "C" void stub_pickup(void*, int) {}
extern "C" void* stub_var(void*, int) asm(
    "_ZN14CRunningScript26GetPointerToScriptVariableEh");
extern "C" void* stub_var(void*, int) { return varBuf; }
extern "C" void* stub_tasknew(std::size_t n) asm("_ZN5CTasknwEm");
extern "C" void* stub_tasknew(std::size_t n) {
    return std::calloc(1, n);
}
extern "C" void stub_taskdel(void* p) asm("_ZN5CTaskdlEPv");
extern "C" void stub_taskdel(void* p) { std::free(p); }
extern "C" void stub_rgba(void* self, int r, int g, int b, int a) asm(
    "_ZN5CRGBAC1Ehhhh");
extern "C" void stub_rgba(void* self, int r, int g, int b, int a) {
    uint8* p = static_cast<uint8*>(self);
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
}
extern "C" unsigned stub_pedflag(int) asm("_ZN8CPedType10GetPedFlagEi");
extern "C" unsigned stub_pedflag(int) { return 0x10; }
extern "C" int stub_zone(char*, int) asm(
    "_ZN9CTheZones29FindZoneByLabelAndReturnIndexEPc9eZoneType");
extern "C" int stub_zone(char*, int) { return ctlZoneIdx; }
extern "C" void* stub_beat(void*) asm("_ZN12CAudioEngine11GetBeatInfoEv");
extern "C" void* stub_beat(void*) { return beatBuf; }
extern "C" void* stub_pad(int) asm("_ZN4CPad6GetPadEi");
extern "C" void* stub_pad(int) { return padBuf; }
extern "C" void* stub_findplayer(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_findplayer(int) { return playerPedBuf; }
extern "C" void stub_upper(char* s) asm("_Z13MakeUpperCasePc");
extern "C" void stub_upper(char* s) {
    for (; *s; s++)
        if (*s >= 'a' && *s <= 'z')
            *s -= 32;
}
extern "C" void stub_quatset(void* q, const void*) asm(
    "_ZN11CQuaternion3SetERK11RwMatrixTag");
extern "C" void stub_quatset(void* q, const void*) {
    float* f = static_cast<float*>(q);
    f[0] = 0.1f;
    f[1] = 0.2f;
    f[2] = 0.3f;
    f[3] = 0.9f;
}
extern "C" void stub_quatget(const void*, void*) asm(
    "_ZNK11CQuaternion3GetEP11RwMatrixTag");
extern "C" void stub_quatget(const void*, void*) {}
extern "C" void stub_matrix(void*, void*, int) asm(
    "_ZN7CMatrixC1EP11RwMatrixTagb");
extern "C" void stub_matrix(void*, void*, int) {}
extern "C" void stub_matrixdtor(void*) asm("_ZN7CMatrixD1Ev");
extern "C" void stub_matrixdtor(void*) {}
extern "C" void stub_setmatrix(void*, const void*) asm(
    "_ZN10CPlaceable9SetMatrixERK7CMatrix");
extern "C" void stub_setmatrix(void*, const void*) {}
extern "C" void* stub_weaponinfo(int, int) asm(
    "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stub_weaponinfo(int, int) { return weaponBuf; }
extern "C" void* stub_winch(void*) asm(
    "_ZN8CVehicle28QueryPickedUpEntityWithWinchEv");
extern "C" void* stub_winch(void*) { return ctlCarried; }
extern "C" void* stub_rope(void*) asm(
    "_ZN7CObject24GetObjectCarriedWithRopeEv");
extern "C" void* stub_rope(void*) { return ctlCarried; }
extern "C" void* stub_tag(const void*) asm(
    "_ZN11CTagManager13GetNearestTagERK7CVector");
extern "C" void* stub_tag(const void*) { return ctlTag; }
extern "C" void* stub_nearest(int, const void*, float, int, int, int,
                              int, int, int) asm(
    "_ZN6CWorld23FindNearestObjectOfTypeEiRK7CVectorfbbbbbb");
extern "C" void* stub_nearest(int, const void*, float, int, int, int,
                              int, int, int) {
    return ctlNearest;
}
extern "C" float stub_ground(float, float) asm(
    "_ZN6CWorld19FindGroundZForCoordEff");
extern "C" float stub_ground(float, float) { return 12.5f; }
extern "C" float stub_pitch(void*) asm("_ZN11CAutomobile11GetCarPitchEv");
extern "C" float stub_pitch(void*) { return ctlPitch; }
extern "C" int stub_candelete(const void*) asm(
    "_ZNK8CVehicle12CanBeDeletedEv");
extern "C" int stub_candelete(const void*) { return ctlBool; }
extern "C" int stub_appearance(const void*) asm(
    "_ZNK8CVehicle20GetVehicleAppearanceEv");
extern "C" int stub_appearance(const void*) { return ctlAppearance; }
extern "C" void* stub_group(const void*) asm(
    "_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" void* stub_group(const void*) { return nullptr; }
extern "C" int stub_onmission() asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
extern "C" int stub_onmission() { return ctlBool; }
extern "C" int stub_searchlight(void*, int* idx) asm(
    "_ZN11CTheScripts28IsEntityWithinAnySearchLightEP7CEntityPi");
extern "C" int stub_searchlight(void*, int* idx) {
    *idx = 5;
    return ctlBool;
}
extern "C" int stub_status(const void*, int) asm(
    "_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPedi");
extern "C" int stub_status(const void*, int) { return ctlStatus; }
extern "C" void* stub_findtask(const void*, int, int) asm(
    "_ZNK12CTaskManager14FindTaskByTypeEii");
extern "C" void* stub_findtask(const void*, int, int) {
    return ctlFindTask;
}
extern "C" float stub_ropeheight(void*) asm("_ZN7CObject13GetRopeHeightEv");
extern "C" float stub_ropeheight(void*) { return 2.5f; }
extern "C" int stub_conv(char*, void*) asm(
    "_ZN14CConversations20IsConversationAtNodeEPcP4CPed");
extern "C" int stub_conv(char*, void*) { return ctlBool; }
extern "C" int stub_blip(int) asm("_ZN6CRadar23GetActualBlipArrayIndexEi");
extern "C" int stub_blip(int) { return ctlBlip; }
extern "C" int stub_recording(int) asm(
    "_ZN17CVehicleRecording26HasRecordingFileBeenLoadedEi");
extern "C" int stub_recording(int) { return ctlBool; }
extern "C" int stub_rpinit(void*) asm(
    "_Z29RpAnimBlendClumpIsInitializedP7RpClump");
extern "C" int stub_rpinit(void*) { return 1; }
extern "C" int stub_door(const void*, int) asm(
    "_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei");
extern "C" int stub_door(const void*, int) { return 3; }
extern "C" const char* stub_nametag(unsigned) asm(
    "_ZN9CShopping10GetNameTagEj");
extern "C" const char* stub_nametag(unsigned) { return "TAGNAME"; }
extern "C" void stub_decisionctor(void*) asm(
    "_ZN19CDecisionMakerTypesC2Ev");
extern "C" void stub_decisionctor(void*) { decisionCtorCalls++; }
extern "C" void stub_addresponse(void*, int a, int b, int c, float* f,
                                 int* i) asm(
    "_ZN19CDecisionMakerTypes16AddEventResponseEiiiPfPi");
extern "C" void stub_addresponse(void*, int a, int b, int c, float* f,
                                 int* i) {
    addArgs[0] = a;
    addArgs[1] = b;
    addArgs[2] = c;
    std::memcpy(addFloats, f, sizeof(addFloats));
    std::memcpy(addInts, i, sizeof(addInts));
}
extern "C" void stub_flush(void*, int a, int b) asm(
    "_ZN19CDecisionMakerTypes31FlushDecisionMakerEventResponseEii");
extern "C" void stub_flush(void*, int a, int b) {
    flushArgs[0] = a;
    flushArgs[1] = b;
}
extern "C" int stub_fires(void*, float, float, float, float, float,
                          float) asm(
    "_ZN12CFireManager17GetNumFiresInAreaEffffff");
extern "C" int stub_fires(void*, float, float, float, float, float,
                          float) {
    return 7;
}
extern "C" int stub_extrainfo(unsigned, int) asm(
    "_ZN9CShopping12GetExtraInfoEji");
extern "C" int stub_extrainfo(unsigned, int) { return 11; }
extern "C" int stub_price(unsigned) asm("_ZN9CShopping8GetPriceEj");
extern "C" int stub_price(unsigned) { return 22; }
extern "C" void* stub_carriage(void*, int) asm(
    "_ZN6CTrain12FindCarriageEPS_h");
extern "C" void* stub_carriage(void*, int) { return ctlCarriage; }

// ---- fake pools/entities ----
alignas(16) static uint8 pedObjects[4 * 0x9C8];
alignas(16) static uint8 vehicleObjects[4 * 0xC68];
alignas(16) static uint8 objectObjects[4 * 0x220];
static uint8 pedFlags[4] = {1, 2, 3, 4};
static uint8 vehicleFlags[4] = {1, 2, 3, 4};
static uint8 objectFlags[4] = {1, 2, 3, 4};
static PoolView pedPoolView{pedObjects, pedFlags, 4, 0};
static PoolView vehiclePoolView{vehicleObjects, vehicleFlags, 4, 0};
static PoolView objectPoolView{objectObjects, objectFlags, 4, 0};
alignas(16) static char intelBuf[1024];
alignas(16) static char matrixBuf[256];
alignas(16) static char breakBuf[256];
alignas(16) static char clumpBuf[256];
alignas(16) static char frameBuf[256];
alignas(16) static char infoBuf[256];
alignas(16) static char taskBuf[256];
static void* vtableBuf[64];
static int vfnReturn;
static int vfn(void*) { return vfnReturn; }

template <typename T>
static T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static void* Ped(int i) { return pedObjects + i * 0x9C8; }
static void* Vehicle(int i) { return vehicleObjects + i * 0xC68; }
static void* Object(int i) { return objectObjects + i * 0x220; }
static int32 Handle(int i) { return (i << 8) | (i + 1); }

static void ResetEntities() {
    std::memset(pedObjects, 0, sizeof(pedObjects));
    std::memset(vehicleObjects, 0, sizeof(vehicleObjects));
    std::memset(objectObjects, 0, sizeof(objectObjects));
    std::memset(intelBuf, 0, sizeof(intelBuf));
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    std::memset(breakBuf, 0, sizeof(breakBuf));
    std::memset(clumpBuf, 0, sizeof(clumpBuf));
    std::memset(frameBuf, 0, sizeof(frameBuf));
    std::memset(infoBuf, 0, sizeof(infoBuf));
    std::memset(taskBuf, 0, sizeof(taskBuf));
    for (auto& p : vtableBuf)
        p = reinterpret_cast<void*>(&vfn);
    vfnReturn = 0;
    for (int i = 0; i < 4; i++) {
        Field<void*>(Ped(i), 0) = vtableBuf;
        Field<void*>(Ped(i), 0x538) = intelBuf;
        Field<void*>(Ped(i), 0x18) = matrixBuf;
        Field<void*>(Ped(i), 0x20) = clumpBuf;
        Field<uint8>(Ped(i), 0x548) = 1;
        Field<void*>(Vehicle(i), 0) = vtableBuf;
        Field<void*>(Vehicle(i), 0x18) = matrixBuf;
        Field<void*>(Vehicle(i), 0x20) = clumpBuf;
        Field<void*>(Object(i), 0) = vtableBuf;
        Field<void*>(Object(i), 0x18) = matrixBuf;
        Field<void*>(Object(i), 0x20) = clumpBuf;
        Field<void*>(Object(i), 0x1C4) = breakBuf;
    }
    Field<void*>(clumpBuf, 0x8) = frameBuf;
    Field<void*>(infoBuf, 0) = vtableBuf;
    Field<void*>(infoBuf, 0x50) = infoBuf;
    Field<void*>(taskBuf, 0) = vtableBuf;
    modelInfoPtrs[1] = infoBuf;
    // players[0].ped -> playerPedBuf, weapon/desc pointers
    Field<void*>(players, 0) = playerPedBuf;
    Field<void*>(players, 0x10) = infoBuf;
    Field<void*>(players + 0x1D8, 0) = playerPedBuf;
    Field<void*>(players + 0x1D8, 0x10) = infoBuf;
    Field<void*>(playerPedBuf, 0x540) = weaponBuf;
    ctlHold = nullptr;
    ctlBool = false;
    ctlNearest = nullptr;
    ctlTag = nullptr;
    ctlCarried = nullptr;
    ctlCarriage = nullptr;
    ctlFindTask = nullptr;
    ctlStatus = 0;
    ctlActual = 0;
    numIntroRects = 0;
    patrolRoute[0] = 0;
    compareResult = -99;
    stored.clear();
    giveTask = nullptr;
    giveType = -1;
}

alignas(16) static char scriptBuf[0x130];
static CRunningScript* Script() {
    return reinterpret_cast<CRunningScript*>(scriptBuf);
}
static int32 FBits(float f) {
    int32 i;
    std::memcpy(&i, &f, 4);
    return i;
}
static int Run(int32 opcode, std::vector<int32> params = {},
               std::vector<std::string> labels = {}) {
    ctlParams = params;
    ctlCursor = 0;
    ctlLabels = labels;
    ctlLabelCursor = 0;
    collectCalls = 0;
    std::memset(ScriptParams, 0, 64 * 4);
    if (opcode < 1900)
        return Script()->ProcessCommands1800To1899(opcode);
    return Script()->ProcessCommands1900To1999(opcode);
}

extern "C" int wave_br_script10free_anchor;
int main() {
    if (wave_br_script10free_anchor != 1) return 99;
    pedPool = &pedPoolView;
    vehiclePool = &vehiclePoolView;
    objectPool = &objectPoolView;
    RsGlobal.maximumWidth = 1920;
    RsGlobal.maximumHeight = 1080;

    // ---- CorrectAspect ----
    ResetEntities();
    widthCalls = heightCalls = 0;
    {
        float x = 320, y = 224, sx = 64, sy = 44.8f;
        CorrectAspect(x, y, sx, sy);
        CHECK(widthCalls == 3 && heightCalls == 3);
        // aspect = 1.3333/(1920/1080)=0.75; sx=64*3*0.75=144
        CHECK_F(sx, 144.0f);
        CHECK_F(sy, 44.8f * 1080.0f / 448.0f);
        // x = fma(0.75*320, 3, (1920-1440)/2)=720+240=960
        CHECK_F(x, 960.0f);
        CHECK_F(y, 224.0f * 1080.0f / 448.0f);
    }
    {
        // Narrower than 4:3: unsigned offset wraps huge.
        ctlWidth = 800;
        ctlHeight = 1000;
        float x = 0, y = 0, sx = 1, sy = 1;
        CorrectAspect(x, y, sx, sy);
        CHECK(x > 1e8f);
        ctlWidth = 1920;
        ctlHeight = 1080;
    }

    // ---- handler contract ----
    ResetEntities();
    CHECK(Run(1799) == -1);
    CHECK(Run(1900 - 101) == -1);
    CHECK(Run(1809) == 0 && collectCalls == 0);
    CHECK(Run(1894) == 0 && collectCalls == 0);
    CHECK(Run(1875) == -1);
    CHECK(Run(1897) == -1);
    CHECK(Run(1902) == 0 && collectCalls == 0);
    CHECK(Run(1999) == 0 && collectCalls == 0);
    CHECK(Run(1977) == -1);
    CHECK(Run(2000) == -1);
    CHECK(Script()->ProcessCommands1900To1999(1899) == -1);
    CHECK(Script()->ProcessCommands1800To1899(1900) == -1);

    // ---- 1800/1801 decision maker ----
    ResetEntities();
    decisionMaker = nullptr;
    decisionCtorCalls = 0;
    ctlActual = 3;
    CHECK(Run(1800, {7, 42}) == 0);
    CHECK(decisionCtorCalls == 1);
    CHECK(flushArgs[0] == 3 && flushArgs[1] == 42);
    CHECK(Run(1865, {7, 43}) == 0);
    CHECK(decisionCtorCalls == 1); // lazy singleton reused
    ctlActual = 0x14;
    CHECK(Run(1800, {7, 44}) == 0);
    CHECK(flushArgs[1] == 43); // out of range: no call
    ctlActual = 2;
    CHECK(Run(1801, {0, 10, 20, FBits(1), FBits(2), FBits(3),
                     FBits(4), 70, 80}) == 0);
    CHECK(addArgs[0] == 2 && addArgs[1] == 10 && addArgs[2] == 20);
    // float array order {P6,P5,P3,P4}, int array {P8,P7}
    CHECK_F(addFloats[0], 4);
    CHECK_F(addFloats[1], 3);
    CHECK_F(addFloats[2], 1);
    CHECK_F(addFloats[3], 2);
    CHECK(addInts[0] == 80 && addInts[1] == 70);

    // ---- 1803 drop held ----
    ResetEntities();
    ctlHold = taskBuf;
    CHECK(Run(1803, {Handle(0), 1}) == 0);
    CHECK(dropPed == Ped(0) && dropFlag);
    ctlHold = nullptr;
    dropPed = nullptr;
    CHECK(Run(1803, {Handle(0), 1}) == 0);
    CHECK(dropPed == nullptr);

    // ---- 1806/1807/1808 autopilot ----
    ResetEntities();
    Field<uint8>(Vehicle(0), 0x4EA) = 0x39; // protected mode
    Run(1806, {Handle(0), 0, 55});
    CHECK(Field<uint8>(Vehicle(0), 0x4EA) == 0x39);
    CHECK(Field<int32>(Vehicle(0), 0xBF0) == 55);
    Field<uint8>(Vehicle(0), 0x4EA) = 0;
    Run(1807, {Handle(0), FBits(180), 56, 57});
    CHECK(Field<uint8>(Vehicle(0), 0x4EA) == 0x24);
    CHECK_F(Field<float>(Vehicle(0), 0xBF4), 3.1415927f);
    CHECK(Field<int32>(Vehicle(0), 0xBE8) == 57);
    Run(1808, {Handle(0), Handle(1), -1, 58});
    CHECK(Field<void*>(Vehicle(0), 0x550) == Ped(1));
    CHECK(Field<uint64>(Vehicle(0), 0x568) & 0x10);
    // invalid vehicle target overwrites valid ped with null
    Run(1808, {Handle(0), Handle(1), 999, 58});
    CHECK(Field<void*>(Vehicle(0), 0x550) == nullptr);

    // ---- 1812/1851 inverted bits ----
    ResetEntities();
    Run(1812, {Handle(0), 1});
    CHECK(Field<uint16>(Vehicle(0), 0x50B) & 0x10);
    Run(1812, {Handle(0), 0});
    CHECK(!(Field<uint16>(Vehicle(0), 0x50B) & 0x10));
    Run(1851, {Handle(0), 1});
    CHECK(!(Field<uint16>(Vehicle(0), 0x50B) & 0x40));
    Run(1851, {Handle(0), 0});
    CHECK(Field<uint16>(Vehicle(0), 0x50B) & 0x40);

    // ---- 1842/1843/1844 suppressed models ----
    ResetEntities();
    for (int i = 0; i < 40; i++)
        suppressed[i] = -1;
    Run(1842, {411});
    Run(1842, {411}); // duplicate: no second slot
    CHECK(suppressed[0] == 411 && suppressed[1] == -1);
    Run(1842, {412});
    CHECK(suppressed[1] == 412);
    Run(1843, {411});
    CHECK(suppressed[0] == -1 && suppressed[1] == 412);
    Run(1844);
    CHECK(suppressed[1] == -1);

    // ---- 1845 keyboard csinc semantics ----
    ResetEntities();
    lastBypass = 0;
    Run(1845, {0x41}); // weak GetKeyDown returns false
    CHECK(compareResult == 1); // key byte 0 -> bypass+1 = 1
    lastBypass = 1000;
    timerMs = 1000;
    Run(1845, {0x53}); // bypass active
    CHECK(compareResult == 2);

    // ---- 1854/1855 nearest ----
    ResetEntities();
    ctlBool = true; // CanBeDeleted / ThisIsAValidRandomPed
    Field<CVector>(matrixBuf, 0x30) = CVector(3, 4, 0);
    Field<int16>(Vehicle(2), 0x32) = 411;
    Run(1854, {FBits(0), FBits(0), FBits(0), FBits(100), 411});
    // Only index 2 has model 411; P(4)=411 filters others out.
    CHECK(stored.size() == 1 && stored[0] == Handle(2));
    totalMissionPeds = 0;
    Run(1855, {FBits(0), FBits(0), FBits(0), FBits(100), 0, 0, 0});
    CHECK(stored[0] == Handle(3));
    CHECK(totalMissionPeds == 1);

    // ---- 1867 intro rectangle ----
    ResetEntities();
    Run(1867, {5, FBits(320), FBits(224), FBits(128), FBits(89.6f),
               FBits(90), 255, 128, 0, 64});
    CHECK(numIntroRects == 1);
    CHECK(Field<int32>(introRects, 0) == 5);
    CHECK(Field<uint16>(introRects, 0x6) == 4);
    CHECK_F(Field<float>(introRects, 0x8), 960 - 144);
    CHECK_F(Field<float>(introRects, 0x10), 960 + 144);
    CHECK((uint8)introRects[0x1C] == 255);
    CHECK((uint8)introRects[0x1F] == 64);

    // ---- 1877 patrol route ----
    ResetEntities();
    Run(1877, {1, 2, 3}, {"NONE", "PED"});
    CHECK(patrolRoute[0] == 1);
    CHECK(Field<int32>(patrolRoute, 0x144) == 1);
    CHECK(patrolRoute[1] == 0); // anim name cleared at +4
    Run(1877, {4, 5, 6}, {"WALK", "PED"});
    CHECK(patrolRoute[0] == 2);
    CHECK(std::strcmp(reinterpret_cast<char*>(patrolRoute) + 0x28 +
                          4,
                      "WALK") == 0);
    Run(1876);
    CHECK(patrolRoute[0] == 0);

    // ---- zone info 1895/1898/1899/1900/1901 ----
    ResetEntities();
    ctlZoneIdx = 1;
    Field<uint16>(navZones + 0x20, 0x1C) = 2;
    Run(1898, {77}, {"ZONE"});
    CHECK((uint8)zoneInfos[2 * 17 + 0xA] == 77);
    Run(1899, {}, {"ZONE"});
    CHECK(stored[0] == 77);
    Run(1895, {0x1F}, {"ZONE"});
    CHECK((Field<uint16>(zoneInfos + 2 * 17, 0xF) & 0x1F) == 0x1F);
    Run(1900, {3, 99}, {"ZONE"});
    CHECK((uint8)zoneInfos[2 * 17 + 3] == 99);
    Run(1901, {3}, {"ZONE"});
    CHECK(stored[0] == 99);
    ctlZoneIdx = -1;
    zoneInfos[2 * 17 + 0xA] = 55;
    Run(1898, {1}, {"ZONE"}); // negative index: no write
    CHECK((uint8)zoneInfos[2 * 17 + 0xA] == 55);

    // ---- 1906 seek entity inline ctor ----
    ResetEntities();
    Run(1906, {Handle(0), Handle(1), -5, 9});
    CHECK(giveType == 1906 && giveHandle == Handle(0));
    CHECK(Field<void*>(giveTask, 0) == seekVtable + 0x10);
    CHECK(Field<void*>(giveTask, 0x18) == Vehicle(1));
    CHECK(Field<int32>(giveTask, 0x20) == 0xC350);
    CHECK(Field<int32>(giveTask, 0x24) == 1000);
    CHECK(Field<int32>(giveTask, 0x28) == 9);
    CHECK(Field<uint8>(giveTask, 0x5C) & 3);
    CHECK(Field<int32>(giveTask, 0x58) == 6);

    // ---- 1917 pitch wrap ----
    ResetEntities();
    ctlPitch = -0.5f;
    Run(1917, {Handle(0)});
    float pitch;
    std::memcpy(&pitch, &stored[0], 4);
    CHECK_F(pitch, 360.0f - 0.5f * 180.0f / 3.1415927f);

    // ---- 1920 autopilot 0x33 ----
    ResetEntities();
    Run(1920, {Handle(0), Handle(1), -1, FBits(7.9f), 66});
    CHECK(Field<uint8>(Vehicle(0), 0x4EA) == 0x33);
    CHECK(Field<void*>(Vehicle(0), 0x550) == Ped(1));
    CHECK(Field<int32>(Vehicle(0), 0xBF0) == 66);
    CHECK(Field<uint8>(Vehicle(0), 0x500) == 100);
    CHECK(Field<uint8>(Vehicle(0), 0x508) == 7);

    // ---- 1931/1944 carried handles ----
    ResetEntities();
    Field<uint8>(Object(2), 0x5A) = 4;
    ctlCarried = Object(2);
    Run(1931, {Handle(0)});
    CHECK(stored.size() == 3 && stored[0] == -1 && stored[1] == -1 &&
          stored[2] == Handle(2));
    Field<uint8>(Ped(1), 0x5A) = 2;
    ctlCarried = Ped(1);
    Run(1944, {Handle(0)});
    CHECK(stored[0] == Handle(1) && stored[2] == -1);
    ctlCarried = nullptr;
    Run(1931, {Handle(0)});
    CHECK(stored[0] == -1 && stored[1] == -1 && stored[2] == -1);

    // ---- 1935 climb task ----
    ResetEntities();
    Run(1935, {Handle(0), 1});
    CHECK(giveType == 1935);
    CHECK(Field<void*>(giveTask, 0) == climbVtable + 0x10);
    CHECK(Field<uint8>(giveTask, 0x1C) == 1);

    // ---- 1949/1950/1951 crane ----
    ResetEntities();
    ctlBool = true;
    Run(1949);
    CHECK(playerControlsCrane == 1 && waterFog == 0);
    Run(1950);
    CHECK(playerControlsCrane == 2);
    Run(1951);
    CHECK(playerControlsCrane == 0 && waterFog == 1);

    // ---- 1956 scripted task indices ----
    ResetEntities();
    ctlStatus = 0;
    Run(1956, {Handle(0)});
    CHECK(stored[0] == -1 && stored[1] == -1);

    // ---- 1961 searchlight ----
    ResetEntities();
    ctlBool = true;
    Run(1961, {Handle(0)});
    CHECK(stored[0] == 5 && compareResult == 1);
    ctlBool = false;
    Run(1961, {Handle(0)});
    CHECK(stored[0] == -1 && compareResult == 0);

    // ---- 1963/1964 linked vehicle ----
    ResetEntities();
    Field<void*>(Vehicle(0), 0x638) = Vehicle(1);
    Run(1963, {Handle(0), Handle(1)});
    CHECK(compareResult == 1);
    Run(1963, {Handle(0), Handle(2)});
    CHECK(compareResult == 0);
    Run(1964, {Handle(0), Handle(1)}); // vcall into vfn: no crash

    // ---- 1969 beat info ----
    ResetEntities();
    std::memset(beatBuf, 0, sizeof(beatBuf));
    Run(1969, {0});
    CHECK(stored[0] == -1 && stored[1] == -1 && stored[2] == -1);
    Field<int32>(beatBuf, 0xA0) = 1;
    Field<int32>(beatBuf, 0xA8) = 9;
    Field<int32>(beatBuf, 0x50) = 3;
    Field<int32>(beatBuf, 0x54) = 4;
    Field<int32>(beatBuf, 0x48) = 10;
    Field<int32>(beatBuf, 0x4C) = 11;
    Run(1969, {0}); // |3| <= |10| -> a path
    CHECK(stored[0] == 3 && stored[1] == 4 && stored[2] == 9);
    Field<int32>(beatBuf, 0x50) = 30;
    Run(1969, {0}); // c path
    CHECK(stored[0] == 10 && stored[1] == 11 && stored[2] == 8);
    Field<int32>(beatBuf, 72) = 21; // (1+9)*8=80? pair at +80
    Field<int32>(beatBuf, 80) = 21;
    Field<int32>(beatBuf, 84) = 22;
    Run(1969, {1});
    CHECK(stored[0] == 21 && stored[1] == 22 && stored[2] == 9);

    // ---- 1980 decision maker ----
    ResetEntities();
    ctlActual = 4;
    Run(1980, {-1, 7});
    CHECK(giveType == 1980 && giveHandle == -1);
    CHECK(Field<int32>(giveTask, 0x10) == 4);
    Run(1980, {-1, -1});
    CHECK(Field<int32>(giveTask, 0x10) == -1);

    // ---- 1987-1990 quaternion ----
    ResetEntities();
    Run(1987, {Handle(0)});
    float q;
    std::memcpy(&q, &stored[0], 4);
    CHECK_F(q, 0.1f);
    CHECK(stored.size() == 4);
    Run(1988, {Handle(0), FBits(0), FBits(0), FBits(0), FBits(1)});
    Run(1989, {Handle(0)});
    Run(1990, {Handle(0), FBits(0), FBits(0), FBits(0), FBits(1)});

    // ---- 1968 shop name ----
    ResetEntities();
    std::strcpy(shopLoaded, "ammu");
    Run(1968);
    CHECK(std::strncmp(varBuf, "AMMU", 4) == 0);

    // ---- smoke: every implemented opcode, valid entities ----
    for (int32 op = 1800; op <= 1999; op++) {
        ResetEntities();
        ctlBool = true;
        ctlActual = 1;
        ctlZoneIdx = 0;
        Field<uint16>(navZones, 0x1C) = 0;
        for (int i = 0; i < 40; i++)
            suppressed[i] = -1;
        Field<CVector>(matrixBuf, 0x30) = CVector(1, 2, 3);
        std::vector<int32> params(12, Handle(0));
        params[3] = FBits(10);
        params[4] = FBits(10);
        params[5] = FBits(10);
        int r = Run(op, params, {"TEST", "TEST"});
        bool minusOne = (op == 1875 || op == 1878 || op == 1879 ||
                         op == 1896 || op == 1897 || op == 1977);
        CHECK(r == (minusOne ? -1 : 0));
        if (failures > 20)
            break;
    }

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures ? 1 : 0;
}
// ---- generated data storage (original mangled names) ----
extern "C" { alignas(16) char stub_data_734030[64] asm("AudioEngine"); }
extern "C" { alignas(16) char stub_data_864736[4] asm("DAMAGE_THESHOLD"); }
extern "C" { alignas(16) char stub_data_594352[64] asm("PS2Keyboard"); }
extern "C" { alignas(16) char stub_data_59229[80] asm("RsGlobal"); }
extern "C" { alignas(16) char stub_data_871505[256] asm("ScriptParams"); }
extern "C" { alignas(16) char stub_data_873478[8192] asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); }
extern "C" { alignas(16) char stub_data_859273[9472] asm("_ZN10CPedGroups9ms_groupsE"); }
extern "C" { alignas(16) char stub_data_938574[64] asm("_ZN11CPopulation20ms_nTotalMissionPedsE"); }
// Sizes below must match the real definitions in
// TheScripts.cpp (MissionCleanUp 604, IntroRectangles
// 128*0x3C, UsedObjectArray 395*28, StuckCars 576): the
// real TU is pulled in for other symbols and its ASan
// global registration uses the real size, so an undersized
// stub lets the registration redzone poison neighbours
// (batch27 asan-rest.md section 7).
extern "C" { alignas(16) char stub_data_979584[604] asm("_ZN11CTheScripts14MissionCleanUpE"); }
extern "C" { alignas(16) char stub_data_192676[64] asm("_ZN11CTheScripts14RadarZoomValueE"); }
extern "C" { alignas(16) char stub_data_702771[7680] asm("_ZN11CTheScripts15IntroRectanglesE"); }
extern "C" { alignas(16) char stub_data_648460[11060] asm("_ZN11CTheScripts15UsedObjectArrayE"); }
extern "C" { alignas(16) char stub_data_327669[224] asm("_ZN11CTheScripts23SuppressedVehicleModelsE"); }
extern "C" { alignas(16) char stub_data_392465[960] asm("_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE"); }
extern "C" { alignas(16) char stub_data_448494[576] asm("_ZN11CTheScripts9StuckCarsE"); }
extern "C" { alignas(16) char stub_data_621920[64] asm("_ZN11CWaterLevel17m_bWaterFogScriptE"); }
extern "C" { alignas(16) char stub_data_537023[64] asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE"); }
extern "C" { alignas(16) char stub_data_210903[4096] asm("_ZN18CScripted2dEffects10ms_effectsE"); }
extern "C" { alignas(16) char stub_data_606566[64] asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE"); }
extern "C" { alignas(16) char stub_data_63278[64] asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE"); }
extern "C" { alignas(16) char stub_data_229132[64] asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE"); }
extern "C" { alignas(16) char stub_data_452661[512] asm("_ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE"); }
extern "C" { alignas(16) char stub_data_497874[64] asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE"); }
extern "C" { alignas(16) char stub_data_957852[64] asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE"); }
extern "C" { alignas(16) char stub_data_489598[64] asm("_ZN5CGame8currAreaE"); }
extern "C" { alignas(16) char stub_data_286783[64] asm("_ZN6CCheat23m_nLastScriptBypasstimeE"); }
extern "C" { alignas(16) char stub_data_601987[8] asm("_ZN6CPools11ms_pPedPoolE"); }
extern "C" { alignas(16) char stub_data_186347[8] asm("_ZN6CPools14ms_pObjectPoolE"); }
extern "C" { alignas(16) char stub_data_276093[8] asm("_ZN6CPools15ms_pVehiclePoolE"); }
extern "C" { alignas(16) char stub_data_490199[64] asm("_ZN6CRopes19PlayerControlsCraneE"); }
extern "C" { alignas(16) char stub_data_507609[64] asm("_ZN6CTimer22m_snTimeInMillisecondsE"); }
extern "C" { alignas(16) char stub_data_190145[944] asm("_ZN6CWorld7PlayersE"); }
extern "C" { alignas(16) char stub_data_643820[64] asm("_ZN7CObject22bArea51SamSiteDisabledE"); }
extern "C" { alignas(16) char stub_data_948773[64] asm("_ZN9CMessages13BriefMessagesE"); }
extern "C" { alignas(16) char stub_data_289714[64] asm("_ZN9CShopping13ms_shopLoadedE"); }
extern "C" { alignas(16) char stub_data_500125[1024] asm("_ZN9CShopping15ms_shopContentsE"); }
extern "C" { alignas(16) char stub_data_432231[64] asm("_ZN9CShopping17ms_numItemsInShopE"); }
extern "C" { alignas(16) char stub_data_485453[272] asm("_ZN9CTheZones13ZoneInfoArrayE"); }
extern "C" { alignas(16) char stub_data_867971[512] asm("_ZN9CTheZones19NavigationZoneArrayE"); }
extern "C" { alignas(16) char stub_data_20503[128] asm("_ZTV17CTaskComplexClimb"); }
extern "C" { alignas(16) char stub_data_936153[128] asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE"); }
extern "C" { alignas(16) char stub_data_751676[128] asm("_ZTV31CTaskSimpleSetCharDecisionMaker"); }
extern "C" { alignas(16) char stub_data_545543[128] asm("_ZTV32CEntitySeekPosCalculatorStandard"); }
extern "C" { alignas(16) char stub_data_329127[64] asm("gFireManager"); }
extern "C" { alignas(16) char stub_data_292841[64] asm("g_breakMan"); }
// ---- generated weak inert stubs (return 0) ----
// The data storage above leaves the assembler in .bss;
// without .text these labels land in non-executable
// memory and calling any of them segfaults.
asm(".text");
asm(".globl _Z20RpAnimBlendClumpInitP7RpClump\n_Z20RpAnimBlendClumpInitP7RpClump: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN10CPlayerPed14SetWantedLevelEi\n_ZN10CPlayerPed14SetWantedLevelEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN10CStreaming15DisableCopBikesEb\n_ZN10CStreaming15DisableCopBikesEb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN11CAutomobile19TellHeliToGoToCoorsEfffff\n_ZN11CAutomobile19TellHeliToGoToCoorsEfffff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN11CPCKeyboard10GetKeyDownEthPc\n_ZN11CPCKeyboard10GetKeyDownEthPc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN11CPCKeyboard14GetKeyJustDownEthPc\n_ZN11CPCKeyboard14GetKeyJustDownEthPc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN11CTaskSimpleC2Ev\n_ZN11CTaskSimpleC2Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock\n_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif\n_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN12CAnimManager17GetAnimationBlockEPKc\n_ZN12CAnimManager17GetAnimationBlockEPKc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN12CTaskComplexC2Ev\n_ZN12CTaskComplexC2Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN13CAcquaintance17SetAsAcquaintanceEij\n_ZN13CAcquaintance17SetAsAcquaintanceEij: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN13CAcquaintance18ClearAcquaintancesEi\n_ZN13CAcquaintance18ClearAcquaintancesEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN13CAcquaintance19ClearAsAcquaintanceEij\n_ZN13CAcquaintance19ClearAsAcquaintanceEij: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN14BreakManager_c3AddEP7CObjectP5RwV3dfi\n_ZN14BreakManager_c3AddEP7CObjectP5RwV3dfi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN14CConversations25DoneSettingUpConversationEb\n_ZN14CConversations25DoneSettingUpConversationEb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN14CConversations26StartSettingUpConversationEP4CPed\n_ZN14CConversations26StartSettingUpConversationEP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN14CDamageManager11ApplyDamageEP11CAutomobile10tComponentff\n_ZN14CDamageManager11ApplyDamageEP11CAutomobile10tComponentff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN14CStuckCarCheck13AddCarToCheckEifjhhhha\n_ZN14CStuckCarCheck13AddCarToCheckEifjhhhha: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN15CMissionCleanup15AddEntityToListEih\n_ZN15CMissionCleanup15AddEntityToListEih: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN15CPedClothesDesc18SetTextureAndModelEjji\n_ZN15CPedClothesDesc18SetTextureAndModelEjji: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib\n_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN16CPedIntelligence16FlushImmediatelyEb\n_ZN16CPedIntelligence16FlushImmediatelyEb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN16CPedIntelligence23SetPedDecisionMakerTypeEi\n_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN16CTaskComplexJumpC1Ei\n_ZN16CTaskComplexJumpC1Ei: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN17CVehicleRecording20RequestRecordingFileEi\n_ZN17CVehicleRecording20RequestRecordingFileEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity\n_ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN20CTaskComplexSequence7AddTaskEP5CTask\n_ZN20CTaskComplexSequence7AddTaskEP5CTask: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN20CTaskComplexSequenceC1Ev\n_ZN20CTaskComplexSequenceC1Ev: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi\n_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity\n_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi\n_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab\n_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN23CTaskComplexUseSequenceC1Ei\n_ZN23CTaskComplexUseSequenceC1Ei: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN23CTaskSimpleSlideToCoordC1ERK7CVectorff\n_ZN23CTaskSimpleSlideToCoordC1ERK7CVectorff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif\n_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji\n_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN26CTaskComplexGoPickUpEntityC1EP7CEntity12AssocGroupId\n_ZN26CTaskComplexGoPickUpEntityC1EP7CEntity12AssocGroupId: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN26CTaskComplexUseMobilePhone4StopEP4CPed\n_ZN26CTaskComplexUseMobilePhone4StopEP4CPed: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN26CTaskComplexUseMobilePhoneC1Ei\n_ZN26CTaskComplexUseMobilePhoneC1Ei: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff\n_ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar\n_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar\n_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb\n_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN4CPed16SetCharCreatedByEh\n_ZN4CPed16SetCharCreatedByEh: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN6CGlass25WindowRespondsToCollisionEP7CEntityf7CVectorS2_b\n_ZN6CGlass25WindowRespondsToCollisionEP7CEntityf7CVectorS2_b: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN6CPlane15IsAlreadyFlyingEv\n_ZN6CPlane15IsAlreadyFlyingEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN6CRadar26SetBlipAlwaysDisplayInZoomEih\n_ZN6CRadar26SetBlipAlwaysDisplayInZoomEih: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN6CTrain19SetNewTrainPositionEPS_7CVector\n_ZN6CTrain19SetNewTrainPositionEPS_7CVector: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN6CTrain21RemoveOneMissionTrainEPS_\n_ZN6CTrain21RemoveOneMissionTrainEPS_: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN6CTrain22ReleaseOneMissionTrainEPS_\n_ZN6CTrain22ReleaseOneMissionTrainEPS_: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN7CEntity17RegisterReferenceEPPS_\n_ZN7CEntity17RegisterReferenceEPPS_: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN7CEntity19CleanUpOldReferenceEPPS_\n_ZN7CEntity19CleanUpOldReferenceEPPS_: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN7CMatrix10SetRotateZEf\n_ZN7CMatrix10SetRotateZEf: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN7CMatrix7RotateYEf\n_ZN7CMatrix7RotateYEf: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN7CObject13SetRopeHeightEf\n_ZN7CObject13SetRopeHeightEf: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN7CObject28ReleaseObjectCarriedWithRopeEv\n_ZN7CObject28ReleaseObjectCarriedWithRopeEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN7CRemote22TakeRemoteControlOfCarEP8CVehicle\n_ZN7CRemote22TakeRemoteControlOfCarEP8CVehicle: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN8CClothes13RebuildPlayerEP10CPlayerPedb\n_ZN8CClothes13RebuildPlayerEP10CPlayerPedb: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN8CPedType24SetPedTypeAsAcquaintanceEiij\n_ZN8CPedType24SetPedTypeAsAcquaintanceEiij: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN8CPedType26ClearPedTypeAsAcquaintanceEiij\n_ZN8CPedType26ClearPedTypeAsAcquaintanceEiij: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN8CVehicle19SetVehicleCreatedByEib\n_ZN8CVehicle19SetVehicleCreatedByEib: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN8CVehicle30ReleasePickedUpEntityWithWinchEv\n_ZN8CVehicle30ReleasePickedUpEntityWithWinchEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN8CVehicle9InitWinchEi\n_ZN8CVehicle9InitWinchEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CIplStore11FindIplSlotEPKc\n_ZN9CIplStore11FindIplSlotEPKc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CIplStore18RemoveIplAndIgnoreEi\n_ZN9CIplStore18RemoveIplAndIgnoreEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CIplStore19RequestIplAndIgnoreEi\n_ZN9CIplStore19RequestIplAndIgnoreEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CIplStore20RemoveIplWhenFarAwayEi\n_ZN9CIplStore20RemoveIplWhenFarAwayEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CPhysical20RemoveFromMovingListEv\n_ZN9CPhysical20RemoveFromMovingListEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CShopping10LoadPricesEPKc\n_ZN9CShopping10LoadPricesEPKc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CShopping17StoreClothesStateEv\n_ZN9CShopping17StoreClothesStateEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CShopping19RestoreClothesStateEv\n_ZN9CShopping19RestoreClothesStateEv: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CShopping3BuyEji\n_ZN9CShopping3BuyEji: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZN9CShopping8LoadShopEPKc\n_ZN9CShopping8LoadShopEPKc: xor %eax,%eax; pxor %xmm0,%xmm0; ret");
asm(".globl _ZNK16CPedIntelligence19IsRespondingToEventEi\n_ZNK16CPedIntelligence19IsRespondingToEventEi: xor %eax,%eax; pxor %xmm0,%xmm0; ret");

// Host g++ emits C1 for the placement ctors where clang/arm64
// (and the original binary) use C2; alias for the host link.
asm(".globl _ZN11CTaskSimpleC1Ev\n.set _ZN11CTaskSimpleC1Ev, _ZN11CTaskSimpleC2Ev");
asm(".globl _ZN12CTaskComplexC1Ev\n.set _ZN12CTaskComplexC1Ev, _ZN12CTaskComplexC2Ev");
asm(".globl _ZN19CDecisionMakerTypesC1Ev\n.set _ZN19CDecisionMakerTypesC1Ev, _ZN19CDecisionMakerTypesC2Ev");
