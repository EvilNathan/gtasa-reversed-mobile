// Host tests for Script8Free (Control/script8.cpp, 2 opcode
// handlers 1400-1499 / 1500-1599; reversed, NOT
// device-verified). Stub practice follows
// tests/test_script10_free.cpp: strong typed stubs where the
// test drives behaviour, weak inert stubs (return 0) for the
// remaining externals, data symbols defined here with their
// original mangled names (generated section at the bottom).
// No libc/libm/std::/new/delete stubs: the real ones are used
// (rand included; srand fixed where determinism matters).

#undef NDEBUG
#include "../source/game/Core/Script8Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures;
static int checks;
#define CHECK(cond)                                                \
    do {                                                           \
        checks++;                                                  \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)

// ---- data globals under test (asm aliases) ----
extern int32 ScriptParams[] asm("ScriptParams");
extern uint16 CardStack[] asm("_ZN11CTheScripts9CardStackE");
extern int16 CardStackPosition
    asm("_ZN11CTheScripts17CardStackPositionE");
extern uint8 bPlayerIsOffTheMap
    asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");
extern uint8 bScriptDontDisplayRadar
    asm("_ZN4CHud23bScriptDontDisplayRadarE");
extern uint32 LastMissionPassedTime
    asm("_ZN11CTheScripts21LastMissionPassedTimeE");
extern uint32 TimeInMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float TimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern char IntroTextLines[] asm("_ZN11CTheScripts14IntroTextLinesE");
extern uint16 NumIntroTextLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern char TaskSequence[]
    asm("_ZN14CTaskSequences15ms_taskSequenceE");
extern uint8 SequenceIsOpened[]
    asm("_ZN14CTaskSequences12ms_bIsOpenedE");
extern int32 ActiveSequence
    asm("_ZN14CTaskSequences18ms_iActiveSequenceE");
extern uint8 ScriptSequenceTaskArray[]
    asm("_ZN11CTheScripts23ScriptSequenceTaskArrayE");
extern char MsEffects[] asm("_ZN18CScripted2dEffects10ms_effectsE");
extern uint8 EffectsActivated[]
    asm("_ZN18CScripted2dEffects12ms_activatedE");
extern int32 EffectSequenceTaskIDs[]
    asm("_ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE");
extern char MsGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern uint8 ActiveGroups[] asm("_ZN10CPedGroups15ms_activeGroupsE");
extern char ScriptedTasks[]
    asm("_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE");
extern int32 TotalMissionPeds
    asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
extern char PointRoute[]
    asm("_ZN28CTaskComplexFollowPointRoute13ms_pointRouteE");
extern char Players[] asm("_ZN6CWorld7PlayersE");
extern char TheCamera[] asm("TheCamera");
extern void* MovingEntityPtrs
    asm("_ZN6CWorld23ms_listMovingEntityPtrsE");
extern void* PedPool asm("_ZN6CPools11ms_pPedPoolE");
extern void* VehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern void* ObjectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern int32 StandStillTime
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE");
extern uint16 DuckLength asm("_ZN15CTaskSimpleDuck16ms_nLengthOfDuckE");
extern int32 DesiredMoveState
    asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE");
extern float WanderRadius asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
extern float HeadingRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float HeadingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern int32 FollowNodeDefaultTime
    asm("_ZN27CTaskComplexFollowNodeRoute15ms_iDefaultTimeE");
extern int32 EnterPassengerTime
    asm("_ZN36CTaskComplexEnterCarAsPassengerTimed8ms_iTimeE");
extern int32 EnterDriverTime
    asm("_ZN33CTaskComplexEnterCarAsDriverTimed8ms_iTimeE");
extern int32 GoToTimedTime
    asm("_ZN39CTaskComplexGoToPointAndStandStillTimed8ms_iTimeE");

// ---- recording ----
struct Rec {
    const char* name;
    long a[8];
    double f[4];
    void* p[4];
};
static std::vector<Rec> g_recs;
static Rec* LastRec(const char* name) {
    for (auto it = g_recs.rbegin(); it != g_recs.rend(); ++it)
        if (std::strcmp(it->name, name) == 0)
            return &*it;
    return nullptr;
}
static int CountRec(const char* name) {
    int n = 0;
    for (auto& r : g_recs)
        if (std::strcmp(r.name, name) == 0)
            n++;
    return n;
}
static void Record(const char* name) {
    Rec r{};
    r.name = name;
    g_recs.push_back(r);
}

// ---- control knobs ----
static std::vector<int32> g_collectQueue;
static std::vector<int32> g_collectCounts;
static std::vector<int32> g_storeCounts;
static int32 g_stored[16];
static int g_compare = -1;
static int g_compareCount;
static int32 g_giveHandle;
static void* g_giveTask;
static int32 g_giveType;
static int g_giveCount;
static char g_label[64] = "TESTLBL";
static int32 g_nextParam;
static int32 g_varBuffer[16];
static int32 g_globalIndex = 7;
static int g_playAnim = -1;
static int g_charInAngled = -1;
static int g_charInAngledCount;
static bool g_actualOverride;
static int32 g_actualValue;
static int32 g_modelOut = 7;
static void* g_assoc;
static bool g_zoneResult;
static uint64 g_zoneName;
static float g_percentage = 42.5f;
static float g_statValue = 3.0f;
static float g_atan = 0.0f;
static float g_groundZ = 9.0f;
static bool g_playbackGoing;
static int32 g_availableSlot = 1;
static int32 g_effectIndex = 1;
static int32 g_groupIndex = 1;
static int32 g_status = 2;
static bool g_isPlayer;
static void* g_leader;
static int32 g_memberCount;
static void* g_findTask;
static void* g_defaultTask;
static int16 g_responseType;
static int32 g_door = 2;
static CVector g_playerPos{1.0f, 2.0f, 3.0f};

// ---- fake pools / entities ----
struct PoolHeader {
    void* objects;
    uint8* flags;
    int32 size;
    int32 pad;
};
alignas(16) static char g_pedBuf[0x9C8 * 4];
alignas(16) static char g_vehicleBuf[0xC68 * 4];
alignas(16) static char g_objectBuf[0x220 * 4];
static uint8 g_pedFlags[16], g_vehicleFlags[16], g_objectFlags[16];
static PoolHeader g_pedPool, g_vehiclePool, g_objectPool;
alignas(16) static char g_matrixBuf[0x60];
alignas(16) static char g_intelBuf[0x200];
alignas(16) static char g_clumpBuf[0x40];
__attribute__((used)) long InertFn() { return 0; }
static void* g_vfnTable[64];

static char* Ped(int i) { return g_pedBuf + i * 0x9C8; }
static char* Vehicle(int i) { return g_vehicleBuf + i * 0xC68; }
static char* Object(int i) { return g_objectBuf + i * 0x220; }
static int32 Handle(int i) { return (i << 8) | 1; }

template <typename T>
static T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

static CRunningScript g_script;
static uint8 g_pcBuf[0x1000];

static void Reset() {
    g_recs.clear();
    g_collectQueue.clear();
    g_collectCounts.clear();
    g_storeCounts.clear();
    std::memset(g_stored, 0, sizeof(g_stored));
    g_compare = -1;
    g_compareCount = 0;
    g_giveHandle = 0;
    g_giveTask = nullptr;
    g_giveType = 0;
    g_giveCount = 0;
    std::strcpy(g_label, "TESTLBL");
    g_nextParam = 0;
    std::memset(g_varBuffer, 0, sizeof(g_varBuffer));
    g_globalIndex = 7;
    g_playAnim = -1;
    g_charInAngled = -1;
    g_charInAngledCount = 0;
    g_actualOverride = false;
    g_actualValue = 0;
    g_modelOut = 7;
    g_assoc = nullptr;
    g_zoneResult = false;
    g_zoneName = 0;
    g_percentage = 42.5f;
    g_statValue = 3.0f;
    g_atan = 0.0f;
    g_groundZ = 9.0f;
    g_playbackGoing = false;
    g_availableSlot = 1;
    g_effectIndex = 1;
    g_groupIndex = 1;
    g_status = 2;
    g_isPlayer = false;
    g_leader = nullptr;
    g_memberCount = 0;
    g_findTask = nullptr;
    g_defaultTask = nullptr;
    g_responseType = 0;
    g_door = 2;
    g_playerPos = CVector{1.0f, 2.0f, 3.0f};

    std::memset(g_pedBuf, 0, sizeof(g_pedBuf));
    std::memset(g_vehicleBuf, 0, sizeof(g_vehicleBuf));
    std::memset(g_objectBuf, 0, sizeof(g_objectBuf));
    std::memset(g_matrixBuf, 0, sizeof(g_matrixBuf));
    std::memset(g_intelBuf, 0, sizeof(g_intelBuf));
    std::memset(g_clumpBuf, 0, sizeof(g_clumpBuf));
    for (int i = 0; i < 64; i++)
        g_vfnTable[i] = reinterpret_cast<void*>(&InertFn);
    auto setup = [](char* e, bool intelligence) {
        Field<void*>(e, 0) = g_vfnTable;
        Field<void*>(e, 0x18) = g_matrixBuf;
        Field<void*>(e, 0x20) = g_clumpBuf;
        if (intelligence)
            Field<void*>(e, 0x538) = g_intelBuf;
    };
    for (int i = 0; i < 4; i++) {
        setup(Ped(i), true);
        setup(Vehicle(i), true);
        setup(Object(i), false); // stride 0x220 < 0x538
        g_pedFlags[i] = g_vehicleFlags[i] = g_objectFlags[i] = 1;
    }
    g_pedPool = PoolHeader{g_pedBuf, g_pedFlags, 4, 0};
    g_vehiclePool = PoolHeader{g_vehicleBuf, g_vehicleFlags, 4, 0};
    g_objectPool = PoolHeader{g_objectBuf, g_objectFlags, 4, 0};
    PedPool = &g_pedPool;
    VehiclePool = &g_vehiclePool;
    ObjectPool = &g_objectPool;

    std::memset(ScriptParams, 0, 64 * sizeof(int32));
    std::memset(CardStack, 0, 0x270);
    CardStackPosition = 0;
    bPlayerIsOffTheMap = 0;
    bScriptDontDisplayRadar = 0;
    LastMissionPassedTime = 0;
    TimeInMs = 123456;
    TimeStep = 2.0f;
    std::memset(IntroTextLines, 0, 0x44 * 16);
    NumIntroTextLines = 0;
    std::memset(TaskSequence, 0, 0x70 * 64);
    std::memset(SequenceIsOpened, 0, 64);
    ActiveSequence = -1;
    std::memset(ScriptSequenceTaskArray, 0, 256);
    std::memset(MsEffects, 0, 0x40 * 64);
    std::memset(EffectsActivated, 1, 64);
    std::memset(EffectSequenceTaskIDs, 0, 64 * sizeof(int32));
    std::memset(MsGroups, 0, 0x4A0 * 8);
    std::memset(ActiveGroups, 0, 64);
    std::memset(ScriptedTasks, 0, 0x28 * 64);
    TotalMissionPeds = 0;
    std::memset(PointRoute, 0, 128);
    std::memset(Players, 0, 0x1D8 * 2);
    std::memset(TheCamera, 0, 64);
    MovingEntityPtrs = nullptr;
    StandStillTime = 1111;
    DuckLength = 2222;
    DesiredMoveState = 3;
    WanderRadius = 1.5f;
    HeadingRateFrac = 0.25f;
    HeadingTolerance = 0.5f;
    FollowNodeDefaultTime = 3333;
    EnterPassengerTime = 4444;
    EnterDriverTime = 5555;
    GoToTimedTime = 6666;

    std::memset(&g_script, 0, sizeof(g_script));
    g_script.PCPointer = g_pcBuf + 0x100;
    g_script.IsThisAMissionScript = 0;
}

static void SetP(int i, int32 v) { ScriptParams[i] = v; }
static void SetF(int i, float v) {
    std::memcpy(&ScriptParams[i], &v, 4);
}
static float GetF(int i) {
    float v;
    std::memcpy(&v, &ScriptParams[i], 4);
    return v;
}
static int8 Run1400(int cmd) {
    return g_script.ProcessCommands1400To1499(cmd);
}
static int8 Run1500(int cmd) {
    return g_script.ProcessCommands1500To1599(cmd);
}

// ---- strong stubs ----
#define STUB(ret, name, mangled, args) \
    ret name args asm(mangled);        \
    ret name args
#define REC(name) Record(name); Rec& r = g_recs.back()

STUB(void, StubCollect, "_ZN14CRunningScript17CollectParametersEs",
     (void*, int16 n)) {
    g_collectCounts.push_back(n);
    for (int i = 0; i < n && !g_collectQueue.empty(); i++) {
        ScriptParams[i] = g_collectQueue.front();
        g_collectQueue.erase(g_collectQueue.begin());
    }
}
STUB(void, StubStore, "_ZN14CRunningScript15StoreParametersEs",
     (void*, int16 n)) {
    g_storeCounts.push_back(n);
    for (int i = 0; i < n && i < 16; i++)
        g_stored[i] = ScriptParams[i];
}
STUB(void, StubCompare, "_ZN14CRunningScript17UpdateCompareFlagEh",
     (void*, uint8 v)) {
    g_compare = v;
    g_compareCount++;
}
STUB(void, StubGive, "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski",
     (void*, int32 handle, void* task, int32 type)) {
    g_giveHandle = handle;
    g_giveTask = task;
    g_giveType = type;
    g_giveCount++;
}
STUB(void, StubLabel, "_ZN14CRunningScript23ReadTextLabelFromScriptEPch",
     (void*, char* out, uint8 len)) {
    std::strncpy(out, g_label, len);
}
STUB(int32, StubCollectNext,
     "_ZN14CRunningScript39CollectNextParameterWithoutIncreasingPCEv",
     (void*)) {
    return g_nextParam;
}
STUB(int32*, StubGetVar,
     "_ZN14CRunningScript26GetPointerToScriptVariableEh",
     (void*, uint8)) {
    return g_varBuffer;
}
STUB(uint16, StubGetIndex,
     "_ZN14CRunningScript24GetIndexOfGlobalVariableEv", (void*)) {
    return g_globalIndex;
}
STUB(void, StubPlayAnim, "_ZN14CRunningScript21PlayAnimScriptCommandEi",
     (void*, int32 cmd)) {
    g_playAnim = cmd;
}
STUB(void, StubCharInAngled,
     "_ZN14CRunningScript28CharInAngledAreaCheckCommandEi",
     (void*, int32 cmd)) {
    g_charInAngled = cmd;
    g_charInAngledCount++;
}
STUB(void, StubGetModel,
     "_ZN14CRunningScript46GetCorrectPedModelIndexForEmergencyServiceTypeEiPi",
     (void*, int32 type, int32* out)) {
    REC("GetCorrectPedModel");
    r.a[0] = type;
    *out = g_modelOut;
}
STUB(int32, StubGetActual,
     "_ZN11CTheScripts25GetActualScriptThingIndexEih",
     (int32 v, uint8 kind)) {
    REC("GetActual");
    r.a[0] = v;
    r.a[1] = kind;
    return g_actualOverride ? g_actualValue : v;
}
STUB(int32, StubGetNewUnique,
     "_ZN11CTheScripts28GetNewUniqueScriptThingIndexEih",
     (int32 v, uint8 kind)) {
    REC("GetNewUnique");
    r.a[0] = v;
    r.a[1] = kind;
    return v + 1000;
}
STUB(void, StubClearSpace,
     "_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity",
     (const CVector& pos, void* entity)) {
    REC("ClearSpace");
    r.f[0] = pos.x; r.f[1] = pos.y; r.f[2] = pos.z;
    r.p[0] = entity;
}
STUB(void, StubCleanupAdd, "_ZN15CMissionCleanup15AddEntityToListEih",
     (void*, int32 v, uint8 kind)) {
    REC("CleanupAdd");
    r.a[0] = v; r.a[1] = kind;
}
STUB(void, StubCleanupRemove,
     "_ZN15CMissionCleanup20RemoveEntityFromListEih",
     (void*, int32 v, uint8 kind)) {
    REC("CleanupRemove");
    r.a[0] = v; r.a[1] = kind;
}
static void* ZeroAlloc(std::size_t n) {
    void* p = std::malloc(n);
    std::memset(p, 0, n);
    return p;
}
STUB(void*, StubTaskNew, "_ZN5CTasknwEm", (std::size_t n)) {
    return ZeroAlloc(n);
}
STUB(void*, StubPedNew, "_ZN4CPednwEm", (std::size_t n)) {
    // The real operator new allocates from the ped pool; hand
    // back slot 3 so PoolHandle arithmetic stays in range.
    std::memset(Ped(3), 0, n < 0x9C8 ? n : 0x9C8);
    return Ped(3);
}
STUB(void*, StubEventNew, "_ZN6CEventnwEm", (std::size_t n)) {
    return ZeroAlloc(n);
}
STUB(void, StubNormalise, "_ZN7CVector9NormaliseEv", (CVector* v)) {
    float mag = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag == 0.0f) {
        v->x = 1.0f;
        return;
    }
    v->x /= mag; v->y /= mag; v->z /= mag;
}
STUB(CVector, StubMultiplyMV, "_Z11Multiply3x3RK7CMatrixRK7CVector",
     (const void*, const CVector& v)) {
    return v;
}
STUB(CVector, StubMultiplyVM, "_Z11Multiply3x3RK7CVectorRK7CMatrix",
     (const CVector& v, const void*)) {
    return v;
}
STUB(CVector, StubCross, "_Z12CrossProductRK7CVectorS1_",
     (const CVector& a, const CVector& b)) {
    return CVector{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x};
}
STUB(void*, StubGetAssoc, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpPKc",
     (void* clump, const char* label)) {
    REC("GetAssociation");
    r.p[0] = clump;
    r.p[1] = const_cast<char*>(label);
    return g_assoc;
}
STUB(CVector, StubGetPos, "_ZN11CPlayerInfo6GetPosEv", (void* self)) {
    REC("GetPos");
    r.p[0] = self;
    return g_playerPos;
}
STUB(bool, StubZone,
     "_ZN9CTheZones35DoesPointLieWithinZoneWithGivenNameEPK7CVectory9eZoneType",
     (const CVector* pos, unsigned long long name, int32 type)) {
    REC("ZoneCheck");
    r.f[0] = pos->x; r.f[1] = pos->y; r.f[2] = pos->z;
    r.a[0] = type;
    g_zoneName = name;
    return g_zoneResult;
}
STUB(void, StubAddLight, "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
     (uint8 type, CVector from, CVector dir, float a, float b,
      float c, float d, uint8 e, bool f, void* g)) {
    REC("AddLight");
    r.a[0] = type; r.a[1] = e; r.a[2] = f;
    r.f[0] = from.x; r.f[1] = a; r.f[2] = b; r.f[3] = c;
    (void)dir; (void)d; (void)g;
}
STUB(void, StubGunshot, "_ZN4Fx_c14TriggerGunshotEP7CEntityR7CVectorS3_b",
     (void*, void* entity, CVector& from, CVector& dir, bool b)) {
    REC("TriggerGunshot");
    r.p[0] = entity;
    r.f[0] = from.x; r.f[1] = dir.x; r.f[2] = dir.y; r.f[3] = dir.z;
    r.a[0] = b;
}
STUB(void, StubSetClumpAlpha,
     "_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi",
     (void* clump, int32 alpha)) {
    REC("SetClumpAlpha");
    r.p[0] = clump; r.a[0] = alpha;
}
STUB(void, StubIncrementStat, "_ZN6CStats13IncrementStatEtf",
     (uint16 stat, float v)) {
    REC("IncrementStat"); r.a[0] = stat; r.f[0] = v;
}
STUB(void, StubDecrementStat, "_ZN6CStats13DecrementStatEtf",
     (uint16 stat, float v)) {
    REC("DecrementStat"); r.a[0] = stat; r.f[0] = v;
}
STUB(void, StubSetNewRecord, "_ZN6CStats16SetNewRecordStatEtf",
     (uint16 stat, float v)) {
    REC("SetNewRecordStat"); r.a[0] = stat; r.f[0] = v;
}
STUB(void, StubSetStatValue, "_ZN6CStats12SetStatValueEtf",
     (uint16 stat, float v)) {
    REC("SetStatValue"); r.a[0] = stat; r.f[0] = v;
}
STUB(float, StubGetStatValue, "_ZN6CStats12GetStatValueEt",
     (uint16 stat)) {
    REC("GetStatValue"); r.a[0] = stat;
    return g_statValue;
}
STUB(float, StubGetPercentage, "_ZN6CStats21GetPercentageProgressEv",
     ()) {
    return g_percentage;
}
STUB(void, StubDisplayStat,
     "_ZN6CStats30DisplayScriptStatUpdateMessageEhjf",
     (uint8 flag, uint32 stat, float v)) {
    REC("DisplayStat");
    r.a[0] = flag; r.a[1] = stat; r.f[0] = v;
}
STUB(void, StubRegisterBest, "_ZN6CStats20RegisterBestPositionEii",
     (int32 a, int32 b)) {
    REC("RegisterBestPosition"); r.a[0] = a; r.a[1] = b;
}
STUB(void, StubCounterFlash,
     "_ZN14COnscreenTimer33SetCounterFlashWhenFirstDisplayedEjh",
     (void*, uint32 index, uint8 flag)) {
    REC("CounterFlash"); r.a[0] = index; r.a[1] = flag;
}
STUB(float, StubATan, "_ZN8CGeneral11GetATanOfXYEff", (float, float)) {
    return g_atan;
}
STUB(float, StubGroundZ, "_ZN6CWorld19FindGroundZForCoordEff",
     (float x, float y)) {
    REC("FindGroundZ"); r.f[0] = x; r.f[1] = y;
    return g_groundZ;
}
STUB(bool, StubPlaybackGoing,
     "_ZN17CVehicleRecording23IsPlaybackGoingOnForCarEP8CVehicle",
     (void* v)) {
    REC("IsPlaybackGoingOn"); r.p[0] = v;
    return g_playbackGoing;
}
STUB(void, StubStartPlayback,
     "_ZN17CVehicleRecording24StartPlaybackRecordedCarEP8CVehiclejbb",
     (void* v, uint32 n, bool a, bool b)) {
    REC("StartPlayback");
    r.p[0] = v; r.a[0] = n; r.a[1] = a; r.a[2] = b;
}
STUB(void, StubStopPlayback,
     "_ZN17CVehicleRecording23StopPlaybackRecordedCarEP8CVehicle",
     (void* v)) {
    REC("StopPlayback"); r.p[0] = v;
}
STUB(void, StubPausePlayback,
     "_ZN17CVehicleRecording24PausePlaybackRecordedCarEP8CVehicle",
     (void* v)) {
    REC("PausePlayback"); r.p[0] = v;
}
STUB(void, StubUnpausePlayback,
     "_ZN17CVehicleRecording26UnpausePlaybackRecordedCarEP8CVehicle",
     (void* v)) {
    REC("UnpausePlayback"); r.p[0] = v;
}
STUB(void, StubMakeRequest,
     "_ZN9CPathFind29MakeRequestForNodesToBeLoadedEffff",
     (void*, float a, float b, float c, float d)) {
    REC("MakeRequest");
    r.f[0] = a; r.f[1] = b; r.f[2] = c; r.f[3] = d;
}
STUB(void, StubReleaseNodes, "_ZN9CPathFind21ReleaseRequestedNodesEv",
     (void*)) {
    Record("ReleaseNodes");
}
STUB(void, StubGetPedDMName,
     "_ZN29CDecisionMakerTypesFileLoader12GetPedDMNameEiPc",
     (int32 id, char* out)) {
    REC("GetPedDMName"); r.a[0] = id;
    std::strcpy(out, "DMNAME");
}
STUB(int32, StubLoadDM,
     "_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi",
     (const char* name, uint8 a, uint8 b, int32 c)) {
    REC("LoadDecisionMaker");
    r.p[0] = const_cast<char*>(name);
    r.a[0] = a; r.a[1] = b; r.a[2] = c;
    return 5;
}
STUB(void, StubSeeing, "_ZN16CPedIntelligence14SetSeeingRangeEf",
     (void* self, float v)) {
    REC("SetSeeingRange"); r.p[0] = self; r.f[0] = v;
}
STUB(void, StubHearing, "_ZN16CPedIntelligence15SetHearingRangeEf",
     (void* self, float v)) {
    REC("SetHearingRange"); r.p[0] = self; r.f[0] = v;
}
STUB(void, StubSetDMType,
     "_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi",
     (void* self, int32 type)) {
    REC("SetPedDecisionMakerType"); r.p[0] = self; r.a[0] = type;
}
STUB(void, StubSetCurrentTime,
     "_ZN21CAnimBlendAssociation14SetCurrentTimeEf",
     (void* self, float v)) {
    REC("SetCurrentTime"); r.p[0] = self; r.f[0] = v;
}
STUB(int32, StubAvailableSlot,
     "_ZN14CTaskSequences16GetAvailableSlotEh", (uint8 mission)) {
    REC("GetAvailableSlot"); r.a[0] = mission;
    return g_availableSlot;
}
STUB(void, StubFlush, "_ZN20CTaskComplexSequence5FlushEv",
     (void* self)) {
    REC("Flush"); r.p[0] = self;
}
STUB(void, StubSeqAddTask, "_ZN20CTaskComplexSequence7AddTaskEP5CTask",
     (void* self, void* task)) {
    REC("SequenceAddTask"); r.p[0] = self; r.p[1] = task;
}
STUB(int32, StubAddGroup, "_ZN10CPedGroups8AddGroupEv", ()) {
    Record("AddGroup");
    return g_groupIndex;
}
STUB(void, StubRemoveGroup, "_ZN10CPedGroups11RemoveGroupEi",
     (int32 g)) {
    REC("RemoveGroup"); r.a[0] = g;
}
STUB(void, StubRemoveAllFollowers,
     "_ZN10CPedGroups27RemoveAllFollowersFromGroupEi", (int32 g)) {
    REC("RemoveAllFollowers"); r.a[0] = g;
}
STUB(void, StubSetLeader, "_ZN19CPedGroupMembership9SetLeaderEP4CPed",
     (void* self, void* ped)) {
    REC("SetLeader"); r.p[0] = self; r.p[1] = ped;
}
STUB(void, StubAddFollower, "_ZN19CPedGroupMembership11AddFollowerEP4CPed",
     (void* self, void* ped)) {
    REC("AddFollower"); r.p[0] = self; r.p[1] = ped;
}
STUB(void, StubRemoveNFollowers,
     "_ZN19CPedGroupMembership16RemoveNFollowersEi",
     (void* self, int32 n)) {
    REC("RemoveNFollowers"); r.p[0] = self; r.a[0] = n;
}
STUB(int32, StubCountMembers,
     "_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv",
     (void*)) {
    return g_memberCount;
}
STUB(void*, StubGetLeader, "_ZNK19CPedGroupMembership9GetLeaderEv",
     (void*)) {
    Record("GetLeader");
    return g_leader;
}
STUB(bool, StubIsPlayer, "_ZNK4CPed8IsPlayerEv", (void* self)) {
    REC("IsPlayer"); r.p[0] = self;
    return g_isPlayer;
}
STUB(void, StubGroupProcess, "_ZN9CPedGroup7ProcessEv", (void* self)) {
    REC("GroupProcess"); r.p[0] = self;
}
STUB(void, StubSetAllocator,
     "_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi",
     (void* self, int32 type)) {
    REC("SetDefaultTaskAllocatorType"); r.p[0] = self; r.a[0] = type;
}
STUB(void, StubSetScriptCmdTask,
     "_ZN21CPedGroupIntelligence20SetScriptCommandTaskEP4CPedRK5CTask",
     (void* self, void* ped, void* task)) {
    REC("SetScriptCommandTask");
    r.p[0] = self; r.p[1] = ped; r.p[2] = task;
}
STUB(void, StubSetDefaultTask,
     "_ZN21CPedGroupIntelligence14SetDefaultTaskEP4CPedRK5CTask",
     (void* self, void* ped, void* task)) {
    REC("SetDefaultTask");
    r.p[0] = self; r.p[1] = ped; r.p[2] = task;
}
STUB(void*, StubGetTaskDefault,
     "_ZNK21CPedGroupIntelligence14GetTaskDefaultEP4CPed",
     (void*, void*)) {
    Record("GetTaskDefault");
    return g_defaultTask;
}
STUB(void, StubGroupAddEvent, "_ZN21CPedGroupIntelligence8AddEventER6CEvent",
     (void* self, void* event)) {
    REC("GroupAddEvent"); r.p[0] = self; r.p[1] = event;
}
STUB(void*, StubEventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
     (void* self, void* event, bool b)) {
    REC("EventGroupAdd");
    r.p[0] = self; r.p[1] = event; r.a[0] = b;
    return event;
}
STUB(void, StubComputeResponse,
     "_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup",
     (void* self, void* group)) {
    REC("ComputeResponseTaskType");
    r.p[0] = self; r.p[1] = group;
    Field<int16>(self, 0xE) = g_responseType;
}
STUB(void*, StubFindTask, "_ZNK16CPedIntelligence14FindTaskByTypeEi",
     (void* self, int32 type)) {
    REC("FindTaskByType"); r.p[0] = self; r.a[0] = type;
    return g_findTask;
}
STUB(int32, StubGetStatus,
     "_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPedi",
     (void* ped, int32 type)) {
    REC("GetStatus"); r.p[0] = ped; r.a[0] = type;
    return g_status;
}
STUB(int32, StubVacantSlot, "_ZN22CPedScriptedTaskRecord13GetVacantSlotEv",
     ()) {
    return 0;
}
STUB(void, StubRecordSet,
     "_ZN26CPedScriptedTaskRecordData3SetEP4CPediPK19CEventScriptCommand",
     (void* self, void* ped, int32 type, void* event)) {
    REC("RecordSet");
    r.p[0] = self; r.p[1] = ped; r.a[0] = type; r.p[2] = event;
}
STUB(void, StubPlacePed,
     "_ZN22CPedAttractorPedPlacer16PlacePedAtEffectERK9C2dEffectP7CEntityP4CPedf",
     (void* effect, void* entity, void* ped, float v)) {
    REC("PlacePedAtEffect");
    r.p[0] = effect; r.p[1] = entity; r.p[2] = ped; r.f[0] = v;
}
STUB(void, StubSetCreatedBy, "_ZN4CPed16SetCharCreatedByEh",
     (void* self, uint8 v)) {
    REC("SetCharCreatedBy"); r.p[0] = self; r.a[0] = v;
}
STUB(void, StubWorldAdd, "_ZN6CWorld3AddEP7CEntity", (void* e)) {
    REC("WorldAdd"); r.p[0] = e;
}
STUB(void, StubWorldRemove, "_ZN6CWorld6RemoveEP7CEntity", (void* e)) {
    REC("WorldRemove"); r.p[0] = e;
}
STUB(void, StubRegisterRef, "_ZN7CEntity17RegisterReferenceEPPS_",
     (void* self, void** slot)) {
    REC("RegisterReference"); r.p[0] = self; r.p[1] = slot;
}
STUB(void, StubCleanUpRef, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
     (void* self, void** slot)) {
    REC("CleanUpOldReference"); r.p[0] = self; r.p[1] = slot;
}
STUB(void, StubAddMoving, "_ZN9CPhysical15AddToMovingListEv",
     (void* self)) {
    REC("AddToMovingList"); r.p[0] = self;
}
STUB(int32, StubComputeDoor,
     "_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei",
     (void* vehicle, int32 seat)) {
    REC("ComputeDoor"); r.p[0] = vehicle; r.a[0] = seat;
    return g_door;
}
STUB(void, StubLookAt,
     "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     (void* self, char* name, void* ped, void* target, int32 time,
      int32 bone, void* offset, uint16 a, float b, int32 c, int32 d,
      uint16 e)) {
    REC("LookAt");
    r.p[0] = self; r.p[1] = name; r.p[2] = ped; r.p[3] = target;
    r.a[0] = time; r.a[1] = bone; r.a[2] = a; r.a[3] = c;
    r.a[4] = d; r.a[5] = e; r.f[0] = b;
    (void)offset;
}
STUB(void, StubSetTask, "_ZN12CTaskManager7SetTaskEP5CTaskib",
     (void* self, void* task, int32 type, bool b)) {
    REC("SetTask");
    r.p[0] = self; r.p[1] = task; r.a[0] = type; r.a[1] = b;
}
STUB(void, StubSetTaskSecondary,
     "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski",
     (void* self, void* task, int32 type)) {
    REC("SetTaskSecondary");
    r.p[0] = self; r.p[1] = task; r.a[0] = type;
}
STUB(void, StubProcessPed,
     "_ZN29CTaskSimpleSetStayInSamePlace10ProcessPedEP4CPed",
     (void* self, void* ped)) {
    REC("ProcessPed"); r.p[0] = self; r.p[1] = ped;
}
STUB(int32, StubAddEffect, "_ZN18CScripted2dEffects19AddScripted2DEffectEf",
     (float v)) {
    REC("AddScripted2DEffect"); r.f[0] = v;
    return g_effectIndex;
}
STUB(void, StubRGBA, "_ZN5CRGBAC1Ehhhh",
     (uint8* self, uint8 r_, uint8 g_, uint8 b_, uint8 a_)) {
    self[0] = r_; self[1] = g_; self[2] = b_; self[3] = a_;
}
STUB(void, StubCivilianPed, "_ZN12CCivilianPedC1E8ePedTypej", (void* self, int32 type, uint32 model)) {
    REC("CivilianPed"); r.p[0]=self; r.a[0]=type; r.a[1]=model; Field<void*>(self,0x538)=g_intelBuf;
}
STUB(void, StubCopPed, "_ZN7CCopPedC1E8eCopType", (void* self, int32 type)) {
    REC("CopPed"); r.p[0]=self; r.a[0]=type; Field<void*>(self,0x538)=g_intelBuf;
}
STUB(void, StubEmergencyPed, "_ZN13CEmergencyPedC1Ejj", (void* self, uint32 type, uint32 model)) {
    REC("EmergencyPed"); r.p[0]=self; r.a[0]=type; r.a[1]=model; Field<void*>(self,0x538)=g_intelBuf;
}
STUB(void, StubTaskSimple, "_ZN11CTaskSimpleC1Ev", (void* self)) {
    REC("TaskSimple"); r.p[0]=self;
}
STUB(void, StubTaskComplex, "_ZN12CTaskComplexC1Ev", (void* self)) {
    REC("TaskComplex"); r.p[0]=self;
}
STUB(void, StubWander, "_ZN18CTaskComplexWanderC1Eihbf", (void* self, int32 type, uint16 heading, bool b, float radius)) {
    REC("Wander"); r.p[0]=self; r.a[0]=type; r.a[1]=heading; r.a[2]=b; r.f[0]=radius;
}
STUB(void, StubRunAnim, "_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfiPKcb", (void* self, int32 group, int32 anim, float speed, int32 flags, const char* name, bool b)) {
    REC("RunAnim"); r.p[0]=self; r.a[0]=group; r.a[1]=anim; r.f[0]=speed; r.a[2]=flags; r.p[1]=const_cast<char*>(name); r.a[3]=b;
}
STUB(void, StubRunTimedAnim, "_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffiiPKcb", (void* self, int32 group, int32 anim, float a, float b, int32 flags, int32 time, const char* name, bool c)) {
    REC("RunTimedAnim"); r.p[0]=self; r.a[0]=group; r.a[1]=anim; r.f[0]=a; r.f[1]=b; r.a[2]=flags; r.a[3]=time; r.p[1]=const_cast<char*>(name); r.a[4]=c;
}
STUB(void, StubStandStill, "_ZN21CTaskSimpleStandStillC1Eibbf", (void* self, int32 time, bool a, bool b, float c)) {
    REC("StandStill"); r.p[0]=self; r.a[0]=time; r.a[1]=a; r.a[2]=b; r.f[0]=c;
}
STUB(void, StubDuck, "_ZN15CTaskSimpleDuckC1Ehts", (void* self, uint8 a, uint16 time, int16 b)) {
    REC("Duck"); r.p[0]=self; r.a[0]=a; r.a[1]=time; r.a[2]=b;
}
STUB(void, StubJump, "_ZN16CTaskComplexJumpC1Ei", (void* self, int32 a)) {
    REC("Jump"); r.p[0]=self; r.a[0]=a;
}
STUB(void, StubTired, "_ZN16CTaskSimpleTiredC1Ei", (void* self, int32 a)) {
    REC("Tired"); r.p[0]=self; r.a[0]=a;
}
STUB(void, StubShakeFist, "_ZN20CTaskSimpleShakeFistC1Ev", (void* self)) {
    REC("ShakeFist"); r.p[0]=self;
}
STUB(void, StubFallAndGetUp, "_ZN24CTaskComplexFallAndGetUpC1Eii", (void* self, int32 a, int32 b)) {
    REC("FallAndGetUp"); r.p[0]=self; r.a[0]=a; r.a[1]=b;
}
STUB(void, StubDie, "_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib", (void* self, int32 w, int32 g, int32 anim, float a, float b, bool c, bool d, int32 e, bool f)) {
    REC("Die"); r.p[0]=self; r.a[0]=w; r.a[1]=g; r.a[2]=anim; r.f[0]=a; r.f[1]=b; r.a[3]=c; r.a[4]=d; r.a[5]=e; r.a[6]=f;
}
STUB(void, StubTriggerLookAt, "_ZN24CTaskSimpleTriggerLookAtC1EP7CEntityii5RwV3dhfii", (void* self, void* target, int32 time, int32 bone, CVector offset, uint16 a, float b, int32 c, int32 d)) {
    REC("TriggerLookAt"); r.p[0]=self; r.p[1]=target; r.a[0]=time; r.a[1]=bone; r.f[0]=offset.x; r.a[2]=a; r.f[1]=b; r.a[3]=c; r.a[4]=d;
}
STUB(void, StubAffectSecondary, "_ZN35CTaskSimpleAffectSecondaryBehaviourC1EbiP5CTask", (void* self, bool a, int32 type, void* task)) {
    REC("AffectSecondary"); r.p[0]=self; r.a[0]=a; r.a[1]=type; r.p[1]=task;
}
STUB(void, StubEnterPassenger, "_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib", (void* self, void* v, int32 door, bool b)) {
    REC("EnterPassenger"); r.p[0]=self; r.p[1]=v; r.a[0]=door; r.a[1]=b;
}
STUB(void, StubEnterPassengerTimed, "_ZN36CTaskComplexEnterCarAsPassengerTimedC1EP8CVehicleiib", (void* self, void* v, int32 door, int32 time, bool b)) {
    REC("EnterPassengerTimed"); r.p[0]=self; r.p[1]=v; r.a[0]=door; r.a[1]=time; r.a[2]=b;
}
STUB(void, StubEnterDriverTimed, "_ZN33CTaskComplexEnterCarAsDriverTimedC1EP8CVehiclei", (void* self, void* v, int32 time)) {
    REC("EnterDriverTimed"); r.p[0]=self; r.p[1]=v; r.a[0]=time;
}
STUB(void, StubLeaveCar, "_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb", (void* self, void* v, int32 a, int32 b, bool c, bool d)) {
    REC("LeaveCar"); r.p[0]=self; r.p[1]=v; r.a[0]=a; r.a[1]=b; r.a[2]=c; r.a[3]=d;
}
STUB(void, StubLeaveCarAndFlee, "_ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib", (void* self, void* v, const CVector& p, int32 a, int32 b, bool c)) {
    REC("LeaveCarAndFlee"); r.p[0]=self; r.p[1]=v; r.f[0]=p.x; r.f[1]=p.y; r.f[2]=p.z; r.a[0]=a; r.a[1]=b; r.a[2]=c;
}
STUB(void, StubDriveToPoint, "_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVectorfiifi", (void* self, void* v, const CVector& p, float speed, int32 a, int32 mode, float b, int32 c)) {
    REC("DriveToPoint"); r.p[0]=self; r.p[1]=v; r.f[0]=p.x; r.f[1]=p.y; r.f[2]=p.z; r.f[3]=speed; r.a[0]=a; r.a[1]=mode; r.f[0]=p.x; r.a[2]=c; (void)b;
}
STUB(void, StubCarDriveWander, "_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif", (void* self, void* v, int32 a, float speed)) {
    REC("CarDriveWander"); r.p[0]=self; r.p[1]=v; r.a[0]=a; r.f[0]=speed;
}
STUB(void, StubCarDrive, "_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb", (void* self, void* v, void* util, bool b)) {
    REC("CarDrive"); r.p[0]=self; r.p[1]=v; r.p[2]=util; r.a[0]=b;
}
STUB(void, StubGoToStandStill, "_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb", (void* self, int32 mode, const CVector& p, float a, float b, bool c, bool d)) {
    REC("GoToStandStill"); r.p[0]=self; r.a[0]=mode; r.f[0]=p.x; r.f[1]=a; r.f[2]=b; r.a[1]=c; r.a[2]=d;
}
STUB(void, StubGoToStandStillTimed, "_ZN39CTaskComplexGoToPointAndStandStillTimedC1EiRK7CVectorffi", (void* self, int32 mode, const CVector& p, float a, float b, int32 time)) {
    REC("GoToStandStillTimed"); r.p[0]=self; r.a[0]=mode; r.f[0]=p.x; r.f[1]=a; r.f[2]=b; r.a[1]=time;
}
STUB(void, StubAchieveHeading, "_ZN25CTaskSimpleAchieveHeadingC1Efff", (void* self, float a, float b, float c)) {
    REC("AchieveHeading"); r.p[0]=self; r.f[0]=a; r.f[1]=b; r.f[2]=c;
}
STUB(void, StubFollowPointRoute, "_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb", (void* self, int32 mode, const void* route, int32 a, float b, float c, bool d, bool e, bool f)) {
    REC("FollowPointRoute"); r.p[0]=self; r.a[0]=mode; r.p[1]=const_cast<void*>(route); r.a[1]=a; r.f[0]=b; r.f[1]=c; r.a[2]=d; r.a[3]=e; r.a[4]=f;
}
STUB(void, StubFollowNodeRoute, "_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib", (void* self, int32 mode, const CVector& p, float a, float b, float c, bool d, int32 time, bool e)) {
    REC("FollowNodeRoute"); r.p[0]=self; r.a[0]=mode; r.f[0]=p.x; r.f[1]=a; r.f[2]=b; r.f[3]=c; r.a[1]=d; r.a[2]=time; r.a[3]=e;
}
STUB(void, StubFleePoint, "_ZN21CTaskComplexFleePointC1ERK7CVectorbfi", (void* self, const CVector& p, bool b, float radius, int32 time)) {
    REC("FleePoint"); r.p[0]=self; r.f[0]=p.x; r.a[0]=b; r.f[1]=radius; r.a[1]=time;
}
STUB(void, StubSmartFleePoint, "_ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi", (void* self, const CVector& p, bool b, float radius, int32 time)) {
    REC("SmartFleePoint"); r.p[0]=self; r.f[0]=p.x; r.a[0]=b; r.f[1]=radius; r.a[1]=time;
}
STUB(void, StubFleeEntity, "_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif", (void* self, void* e, bool b, float radius, int32 time, int32 period, float threshold)) {
    REC("FleeEntity"); r.p[0]=self; r.p[1]=e; r.a[0]=b; r.f[0]=radius; r.a[1]=time; r.a[2]=period; r.f[1]=threshold;
}
STUB(void, StubSmartFleeEntity, "_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif", (void* self, void* e, bool b, float radius, int32 time, int32 period, float threshold)) {
    REC("SmartFleeEntity"); r.p[0]=self; r.p[1]=e; r.a[0]=b; r.f[0]=radius; r.a[1]=time; r.a[2]=period; r.f[1]=threshold;
}
STUB(void, StubKillPedOnFoot, "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji", (void* self, void* ped, int32 a, uint32 b, uint32 c, uint32 d, int32 e)) {
    REC("KillPedOnFoot"); r.p[0]=self; r.p[1]=ped; r.a[0]=a; r.a[1]=b; r.a[2]=c; r.a[3]=d; r.a[4]=e;
}
STUB(void, StubGunControl, "_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi", (void* self, void* e, const void* a, const void* b, int8 c, int16 d, int32 f)) {
    REC("GunControl"); r.p[0]=self; r.p[1]=e; r.p[2]=const_cast<void*>(a); r.p[3]=const_cast<void*>(b); r.a[0]=c; r.a[1]=d; r.a[2]=f;
}
STUB(void, StubGoToAnyMeans, "_ZN29CTaskComplexGoToPointAnyMeansC1EiRK7CVectorP8CVehiclefi", (void* self, int32 mode, const CVector& p, void* v, float radius, int32 time)) {
    REC("GoToAnyMeans"); r.p[0]=self; r.a[0]=mode; r.f[0]=p.x; r.p[1]=v; r.f[1]=radius; r.a[1]=time;
}
STUB(void, StubGoToShooting, "_ZN29CTaskComplexGoToPointShootingC1EiRK7CVectorP7CEntityS0_ff", (void* self, int32 mode, const CVector& p, void* e, CVector offset, float a, float b)) {
    REC("GoToShooting"); r.p[0]=self; r.a[0]=mode; r.f[0]=p.x; r.p[1]=e; r.f[1]=offset.x; r.f[2]=a; r.f[3]=b;
}
STUB(void, StubUseSequence, "_ZN23CTaskComplexUseSequenceC1Ei", (void* self, int32 index)) {
    REC("UseSequence"); r.p[0]=self; r.a[0]=index;
}
STUB(void, StubBeInGroup, "_ZN21CTaskComplexBeInGroupC1Eib", (void* self, int32 group, bool leader)) {
    REC("BeInGroup"); r.p[0]=self; r.a[0]=group; r.a[1]=leader;
}
STUB(void, StubUseEffect, "_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity", (void* self, void* effect, void* e)) {
    REC("UseEffect"); r.p[0]=self; r.p[1]=effect; r.p[2]=e;
}
STUB(void, StubSetStayInSamePlace, "_ZN29CTaskSimpleSetStayInSamePlaceC1Eb", (void* self, bool b)) {
    REC("SetStayInSamePlace"); r.p[0]=self; r.a[0]=b;
}
STUB(void, StubTurnToFace, "_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff", (void* self, void* e, float a, float b)) {
    REC("TurnToFace"); r.p[0]=self; r.p[1]=e; r.f[0]=a; r.f[1]=b;
}
STUB(void, StubSequenceCtor, "_ZN20CTaskComplexSequenceC1Ev", (void* self)) {
    REC("SequenceCtor"); r.p[0]=self; std::memset(self,0,0x70);
}
STUB(void, StubEventScriptCommandCtor, "_ZN19CEventScriptCommandC1EiP5CTaskb", (void* self, int32 a, void* task, bool b)) {
    REC("EventScriptCommandCtor"); r.p[0]=self; r.a[0]=a; r.p[1]=task; r.a[1]=b;
}
STUB(void, StubEventGroupEventCtor, "_ZN16CEventGroupEventC1EP4CPedP6CEvent", (void* self, void* ped, void* event)) {
    REC("EventGroupEventCtor"); r.p[0]=self; r.p[1]=ped; r.p[2]=event;
}
STUB(void, StubEditableResponseCtor, "_ZN22CEventEditableResponseC1Ev", (void* self)) {
    REC("EditableResponseCtor"); r.p[0]=self; std::memset(self,0,0x20);
}
STUB(void, StubSequenceDtor, "_ZN20CTaskComplexSequenceD1Ev", (void* self)) {
    REC("SequenceDtor"); r.p[0] = self;
}
STUB(void, StubEventScriptCommandDtor, "_ZN19CEventScriptCommandD1Ev", (void* self)) {
    REC("EventScriptCommandDtor"); r.p[0] = self;
}
STUB(void, StubEventGroupEventDtor, "_ZN16CEventGroupEventD1Ev", (void* self)) {
    REC("EventGroupEventDtor"); r.p[0] = self;
}
STUB(void, StubEditableResponseDtor, "_ZN22CEventEditableResponseD1Ev", (void* self)) {
    REC("EditableResponseDtor"); r.p[0] = self;
}
STUB(void, StubEnterPassengerDtor, "_ZN31CTaskComplexEnterCarAsPassengerD1Ev", (void* self)) {
    REC("EnterPassengerDtor"); r.p[0] = self;
}
STUB(void, StubSetStayInSamePlaceDtor, "_ZN29CTaskSimpleSetStayInSamePlaceD1Ev", (void* self)) {
    REC("SetStayInSamePlaceDtor"); r.p[0] = self;
}

// ---- behaviour tests ----
static void Test1400Basics() {
    Reset();
    // Dispatch quirk: 1400-1402 and 1500+ return -1 untouched.
    for (int cmd : {1399, 1400, 1401, 1402, 1500, 1600})
        CHECK(Run1400(cmd) == -1);
    CHECK(g_collectCounts.empty());
    // No-case opcodes returning -1.
    for (int cmd : {1404, 1408, 1412, 1414, 1417, 1419, 1423, 1424,
                    1427, 1432, 1433, 1451, 1452, 1455, 1460})
        CHECK(Run1400(cmd) == -1);
    // No-case opcodes returning 0.
    for (int cmd : {1403, 1405, 1407, 1413, 1421, 1422, 1425, 1426,
                    1435, 1457, 1458, 1459, 1461, 1463, 1464, 1478,
                    1484, 1486, 1488, 1493})
        CHECK(Run1400(cmd) == 0);
    CHECK(g_collectCounts.empty());

    Reset();
    SetP(0, 1);
    CHECK(Run1400(1406) == 0);
    CHECK(bPlayerIsOffTheMap == 1);
    SetP(0, 0);
    Run1400(1406);
    CHECK(bPlayerIsOffTheMap == 0);
    SetP(0, 0);
    Run1400(1409);
    CHECK(bScriptDontDisplayRadar == 1);
    SetP(0, 5);
    Run1400(1409);
    CHECK(bScriptDontDisplayRadar == 0);

    Reset();
    SetP(0, 11);
    SetP(1, 22);
    Run1400(1410);
    Rec* rec = LastRec("RegisterBestPosition");
    CHECK(rec && rec->a[0] == 11 && rec->a[1] == 22);

    // 1411 zone check: name bytes, player stride, compare.
    Reset();
    std::strcpy(g_label, "ZONEONE");
    g_zoneResult = true;
    SetP(0, 1);
    Run1400(1411);
    CHECK(g_compare == 1);
    rec = LastRec("GetPos");
    CHECK(rec && rec->p[0] == Players + 0x1D8);
    rec = LastRec("ZoneCheck");
    CHECK(rec && rec->a[0] == 2);
    CHECK_F(rec->f[0], 1.0f);
    char name[9] = {};
    std::memcpy(name, &g_zoneName, 8);
    CHECK(std::strcmp(name, "ZONEONE") == 0);

    // 1415/1416 mission-entity flag dance.
    Reset();
    Field<uint64>(Vehicle(0), 0x28) = 0x40000 | 4;
    SetP(0, Handle(0));
    SetP(1, 0);
    Run1400(1415);
    CHECK(Field<uint32>(Vehicle(0), 0x64) & 0x4000);
    // flags bit2 set -> no AddToMovingList, 0x40000 cleared.
    CHECK(Field<uint64>(Vehicle(0), 0x28) == 4);
    CHECK(CountRec("AddToMovingList") == 0);
    Field<uint64>(Vehicle(0), 0x28) = 0x40000;
    Run1400(1415);
    CHECK(Field<uint64>(Vehicle(0), 0x28) == 0);
    CHECK(CountRec("AddToMovingList") == 1);
    // Without 0x40000: early return after setting +0x64 bit.
    Field<uint32>(Vehicle(0), 0x64) = 0;
    Field<uint64>(Vehicle(0), 0x28) = 0;
    Run1400(1415);
    CHECK(Field<uint32>(Vehicle(0), 0x64) & 0x4000);
    CHECK(CountRec("AddToMovingList") == 1);
    // P1 != 0, not a mission script: only clears +0x64 bit.
    SetP(1, 1);
    Run1400(1415);
    CHECK(!(Field<uint32>(Vehicle(0), 0x64) & 0x4000));
    CHECK(CountRec("WorldRemove") == 0);
    // Mission script: Remove, set flag, Add. Ped variant 1416.
    g_script.IsThisAMissionScript = 1;
    SetP(0, Handle(0));
    SetP(1, 1);
    Run1400(1416);
    CHECK(CountRec("WorldRemove") == 1);
    CHECK(CountRec("WorldAdd") == 1);
    CHECK(Field<uint64>(Ped(0), 0x28) & 0x40000);

    // 1418 gunshot light: normalised direction.
    Reset();
    SetF(0, 0); SetF(1, 0); SetF(2, 0);
    SetF(3, 3); SetF(4, 4); SetF(5, 0);
    Run1400(1418);
    rec = LastRec("AddLight");
    CHECK(rec && rec->a[0] == 0 && rec->a[1] == 0);
    CHECK_F(rec->f[1], 5.0f);
    CHECK_F(rec->f[2], 1.0f);
    CHECK_F(rec->f[3], 0.8f);
    rec = LastRec("TriggerGunshot");
    CHECK(rec && rec->p[0] == nullptr && rec->a[0] == 1);
    CHECK_F(rec->f[1], 0.6f);
    CHECK_F(rec->f[2], 0.8f);
    CHECK_F(rec->f[3], 0.0f);

    Reset();
    Run1400(1420);
    CHECK_F(GetF(0), 42.5f);
    CHECK(g_storeCounts.back() == 1);

    Reset();
    SetP(0, Handle(0));
    SetP(1, 128);
    Run1400(1428);
    rec = LastRec("SetClumpAlpha");
    CHECK(rec && rec->p[0] == g_clumpBuf && rec->a[0] == 128);

    Reset();
    Run1400(1429);
    CHECK(CountRec("IncrementStat") == 2);
    rec = LastRec("IncrementStat");
    CHECK(rec->a[0] == 0xB1);
    CHECK_F(rec->f[0], 3.0f);
    rec = LastRec("SetStatValue");
    CHECK(rec->a[0] == 0xB0);
    CHECK_F(rec->f[0], 0.0f);
    CHECK(LastMissionPassedTime == 123456);

    Reset();
    SetP(0, 0);
    Run1400(1430);
    CHECK(g_compare == 0); // always 0 (TERAMATI)
    SetP(0, 9);
    Run1400(1430);
    CHECK(g_compare == 0);
    // 1434 collects nothing, always compares 0.
    g_collectCounts.clear();
    Run1400(1434);
    CHECK(g_collectCounts.empty());
    CHECK(g_compare == 0);

    Reset();
    SetP(0, Handle(0));
    Run1400(1431);
    CHECK(g_compare == 0);
    Field<uint8>(Ped(0), 0x587) = 0x04; // bit 26 of +0x584
    Run1400(1431);
    CHECK(g_compare == 1);

    Reset();
    g_globalIndex = 0x12345;
    SetP(0, 1);
    Run1400(1436);
    rec = LastRec("CounterFlash");
    CHECK(rec && rec->a[0] == 0x2345 && rec->a[1] == 1);
}

static void TestCards() {
    Reset();
    std::srand(42);
    SetP(0, 6);
    Run1400(1437);
    CHECK(CardStackPosition == 0);
    int counts[53] = {};
    for (int i = 0; i < 312; i++) {
        CHECK(CardStack[i] >= 1 && CardStack[i] <= 52);
        counts[CardStack[i]]++;
    }
    for (int v = 1; v <= 52; v++)
        CHECK(counts[v] == 6);
    // Draw walks the stack; wrap goes to 1, not 0 (quirk).
    Reset();
    for (int i = 0; i < 312; i++)
        CardStack[i] = static_cast<uint16>(i + 1);
    CardStackPosition = 0;
    Run1400(1438);
    CHECK(ScriptParams[0] == 1);
    CHECK(CardStackPosition == 1);
    Run1400(1438);
    CHECK(ScriptParams[0] == 2);
    CHECK(CardStackPosition == 2);
    CardStackPosition = 311;
    Run1400(1438);
    CHECK(ScriptParams[0] == 312);
    CHECK(CardStackPosition == 1); // csinc quirk
    // Zero slot restarts at the first card.
    Reset();
    CardStack[0] = 77;
    CardStackPosition = 5;
    Run1400(1438);
    CHECK(ScriptParams[0] == 77);
    CHECK(CardStackPosition == 1);
}

static void Test1400Geometry() {
    Reset();
    Field<CVector>(Object(0), 0x68) = CVector{1.0f, 2.0f, 3.0f};
    SetP(0, Handle(0));
    Run1400(1439);
    CHECK_F(GetF(0), 50.0f);
    CHECK_F(GetF(1), 100.0f);
    CHECK_F(GetF(2), 150.0f);
    CHECK(g_storeCounts.back() == 3);

    Reset();
    TheCamera[0x5C] = 1;
    Run1400(1440);
    CHECK(g_compare == 1);
    TheCamera[0x5C] = 0;
    Run1400(1440);
    CHECK(g_compare == 0);

    // 1441: pos += rotated(offset / 50); identity matrix stub.
    Reset();
    Field<CVector>(Object(0), 0x74) = CVector{10.0f, 20.0f, 30.0f};
    SetP(0, Handle(0));
    SetF(1, 50); SetF(2, 100); SetF(3, 150);
    Run1400(1441);
    CVector pos = Field<CVector>(Object(0), 0x74);
    CHECK_F(pos.x, 11.0f);
    CHECK_F(pos.y, 22.0f);
    CHECK_F(pos.z, 33.0f);
    CHECK(CountRec("AddToMovingList") == 0);
    // With flags bit2 the vcall + AddToMovingList path runs.
    Field<uint64>(Object(0), 0x28) = 4;
    Run1400(1441);
    CHECK(CountRec("AddToMovingList") == 1);

    // 1442: velocity = params * timeStep, stored / 50.
    Reset();
    SetP(0, Handle(0));
    SetF(1, 25); SetF(2, 50); SetF(3, 75);
    Run1400(1442);
    pos = Field<CVector>(Object(0), 0x74);
    CHECK_F(pos.x, 1.0f); // 25 * 2 / 50
    CHECK_F(pos.y, 2.0f);
    CHECK_F(pos.z, 3.0f);

    Reset();
    SetP(0, Handle(0));
    Run1400(1443);
    CHECK(g_compare == 0);
    Field<uint64>(Object(0), 0x28) = 0x40000;
    Run1400(1443);
    CHECK(g_compare == 1);
    Field<uint64>(Object(0), 0x28) = 4;
    Run1400(1443);
    CHECK(g_compare == 1);

    // 1444: angle between (1,0) and (0,1) is 90 degrees.
    Reset();
    SetF(0, 1); SetF(1, 0); SetF(2, 0); SetF(3, 1);
    Run1400(1444);
    CHECK_F(GetF(0), 90.0f);

    // 1445: overlapping rectangles.
    Reset();
    SetF(0, 0); SetF(1, 0); SetF(2, 4); SetF(3, 4);
    SetF(4, 3); SetF(5, 0); SetF(6, 4); SetF(7, 4);
    Run1400(1445);
    CHECK(g_compare == 1);
    SetF(4, 100);
    Run1400(1445);
    CHECK(g_compare == 0);

    // 1446: rotated pos * 50.
    Reset();
    Field<CVector>(Object(0), 0x74) = CVector{1.0f, 2.0f, 3.0f};
    SetP(0, Handle(0));
    Run1400(1446);
    CHECK_F(GetF(0), 50.0f);
    CHECK_F(GetF(2), 150.0f);

    // 1447: axis rotation offset; z == 1 early-returns.
    Reset();
    Field<CVector>(Object(0), 0x68) = CVector{1.0f, 0.0f, 0.0f};
    SetP(0, Handle(0));
    SetF(1, 0); SetF(2, 0); SetF(3, 0);
    Run1400(1447);
    pos = Field<CVector>(Object(0), 0x68);
    CHECK_F(pos.x, 1.0f);
    Field<CVector>(Object(0), 0x68) = CVector{0.0f, 0.0f, 1.0f};
    SetF(1, 100);
    Run1400(1447);
    pos = Field<CVector>(Object(0), 0x68);
    CHECK_F(pos.z, 1.0f);
    CHECK_F(pos.x, 0.0f);

    Reset();
    Field<CVector>(Object(0), 0x68) = CVector{3.0f, 4.0f, 0.0f};
    SetP(0, Handle(0));
    Run1400(1448);
    CHECK_F(GetF(0), 250.0f);

    // 1449/1450 store label; 1453/1454 compare.
    Reset();
    std::strcpy(g_label, "ABCDEFGH");
    Run1400(1449);
    CHECK(std::strncmp(reinterpret_cast<char*>(g_varBuffer),
                       "ABCDEFGH", 8) == 0);
    Run1400(1453);
    CHECK(g_compare == 1);
    std::strcpy(g_label, "XYZ");
    Run1400(1453);
    CHECK(g_compare == 0);

    // 1456: crossing segments intersect at (1,1).
    Reset();
    SetF(0, 0); SetF(1, 0); SetF(2, 2); SetF(3, 2);
    SetF(4, 0); SetF(5, 2); SetF(6, 2); SetF(7, 0);
    Run1400(1456);
    CHECK(g_compare == 1);
    CHECK_F(GetF(0), 1.0f);
    CHECK_F(GetF(1), 1.0f);
    CHECK(g_storeCounts.back() == 2);
    // Parallel segments: reject with the sentinel bits.
    SetF(4, 0); SetF(5, 1); SetF(6, 2); SetF(7, 3);
    Run1400(1456);
    CHECK(g_compare == 0);
    CHECK(ScriptParams[0] == static_cast<int32>(0xC9742400));
    CHECK(ScriptParams[1] == static_cast<int32>(0xC9742400));
    // Crossing outside the segments: reject.
    SetF(0, 0); SetF(1, 0); SetF(2, 1); SetF(3, 1);
    SetF(4, 5); SetF(5, 6); SetF(6, 6); SetF(7, 5);
    Run1400(1456);
    CHECK(g_compare == 0);

    Reset();
    uint8* before = g_script.PCPointer;
    Run1400(1462);
    CHECK(g_script.PCPointer == before + 0x80);
}

static void Test1400Tasks() {
    // 1465 inline Pause: fields + give type.
    Reset();
    SetP(0, Handle(0));
    SetP(1, 5000);
    Run1400(1465);
    CHECK(g_giveType == 0x5B9);
    CHECK(g_giveHandle == Handle(0));
    CHECK(Field<int32>(g_giveTask, 0x1C) == 5000);
    CHECK(Field<uint16>(g_giveTask, 0x18) == 0);
    CHECK(Field<void*>(g_giveTask, 0) != nullptr); // vtable+0x10

    // 1466 StandStill time mapping.
    Reset();
    SetP(0, Handle(0));
    SetP(1, -1);
    Run1400(1466);
    Rec* rec = LastRec("StandStill");
    CHECK(rec->a[0] == 1111 && rec->a[1] == 0);
    CHECK_F(rec->f[0], 8.0f);
    CHECK(g_giveType == 0x5BA);
    SetP(1, -2);
    Run1400(1466);
    rec = LastRec("StandStill");
    CHECK(rec->a[0] == 999999 && rec->a[1] == 1);
    SetP(1, 42);
    Run1400(1466);
    rec = LastRec("StandStill");
    CHECK(rec->a[0] == 42 && rec->a[1] == 0);

    Reset();
    SetP(0, Handle(0)); SetP(1, 3); SetP(2, 4);
    Run1400(1467);
    rec = LastRec("FallAndGetUp");
    CHECK(rec->a[0] == 3 && rec->a[1] == 4);
    CHECK(g_giveType == 0x5BB);

    Reset();
    SetP(0, Handle(0)); SetP(1, 1);
    Run1400(1468);
    rec = LastRec("Jump");
    CHECK(rec->a[0] == 0);
    CHECK(Field<uint8>(g_giveTask, 0x1C) == 1);
    CHECK(g_giveType == 0x5BC);

    Reset();
    SetP(0, Handle(0)); SetP(1, 7000);
    Run1400(1469);
    rec = LastRec("Tired");
    CHECK(rec->a[0] == 7000);
    CHECK(g_giveType == 0x5BD);

    Reset();
    SetP(0, Handle(0));
    Run1400(1470);
    rec = LastRec("Die");
    CHECK(rec->a[2] == 15);
    CHECK_F(rec->f[0], 4.0f);
    CHECK(g_giveType == 0x5BE);

    // 1471/1472 look-at: actor -1 queues into the sequence,
    // otherwise IKChainManager::LookAt with mapped time.
    Reset();
    ActiveSequence = 2;
    SetP(0, -1); SetP(1, Handle(0)); SetP(2, -1);
    Run1400(1471);
    rec = LastRec("TriggerLookAt");
    CHECK(rec->p[1] == Ped(0));
    CHECK(rec->a[0] == 20000 && rec->a[1] == 5);
    CHECK_F(rec->f[1], 0.25f);
    CHECK(rec->a[3] == 1000 && rec->a[4] == 3);
    rec = LastRec("SequenceAddTask");
    CHECK(rec->p[0] == TaskSequence + 2 * 0x70);
    Reset();
    SetP(0, Handle(1)); SetP(1, Handle(0)); SetP(2, -2);
    Run1400(1471);
    rec = LastRec("LookAt");
    CHECK(rec->p[2] == Ped(1));
    CHECK(rec->p[3] == Ped(0));
    CHECK(rec->a[0] == -1 && rec->a[1] == 5);
    CHECK(std::strcmp(static_cast<char*>(rec->p[1]),
                      "COMMAND_TASK_LOOK_AT_CHAR") == 0);
    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(0)); SetP(2, -2);
    Run1400(1472);
    rec = LastRec("LookAt");
    CHECK(rec->p[3] == Vehicle(0));
    CHECK(rec->a[0] == 999999 && rec->a[1] == -1);
    CHECK(std::strcmp(static_cast<char*>(rec->p[1]),
                      "COMMAND_TASK_LOOK_AT_VEHICLE") == 0);

    // 1473 inline Say, secondary type 2.
    Reset();
    SetP(0, Handle(0)); SetP(1, 123);
    Run1400(1473);
    rec = LastRec("SetTaskSecondary");
    CHECK(rec->p[0] == g_intelBuf + 8);
    CHECK(rec->a[0] == 2);
    CHECK(Field<int32>(rec->p[1], 0x10) == 123);
    CHECK(Field<int32>(rec->p[1], 0x14) == -1);
    Reset();
    ActiveSequence = 0;
    SetP(0, -1); SetP(1, 9);
    Run1400(1473);
    rec = LastRec("AffectSecondary");
    CHECK(rec->a[0] == 1 && rec->a[1] == 2);
    CHECK(CountRec("SequenceAddTask") == 1);

    Reset();
    SetP(0, Handle(0));
    Run1400(1474);
    rec = LastRec("SetTaskSecondary");
    CHECK(rec->a[0] == 4);
    CHECK(CountRec("ShakeFist") == 1);

    // Anim tasks: ids/flags/types.
    struct AnimCase { int cmd; const char* ctor; long anim; long flags;
                      int type; };
    for (auto c : {AnimCase{1475, "RunAnim", 0x8F, 0x19C, 0x5C3},
                   AnimCase{1479, "RunAnim", 0x97, 0x1A4, 0x5C7},
                   AnimCase{1480, "RunAnim", 0x87, 0x1A5, 0x5C8}}) {
        Reset();
        SetP(0, Handle(0));
        Run1400(c.cmd);
        rec = LastRec(c.ctor);
        CHECK(rec && rec->a[1] == c.anim && rec->a[2] == c.flags);
        CHECK(g_giveType == c.type);
    }
    for (auto c : {AnimCase{1476, "RunTimedAnim", 0x8E, 0x19D, 0x5C4},
                   AnimCase{1481, "RunTimedAnim", 9, 0x1A6, 0x5C9}}) {
        Reset();
        SetP(0, Handle(0));
        SetP(1, -1);
        Run1400(c.cmd);
        rec = LastRec(c.ctor);
        CHECK(rec && rec->a[1] == c.anim && rec->a[3] == c.flags);
        CHECK(rec->a[2] == 20000);
        CHECK(g_giveType == c.type);
        SetP(1, -2);
        Run1400(c.cmd);
        rec = LastRec(c.ctor);
        CHECK(rec->a[2] == 999999);
    }

    // 1477 Duck time mapping.
    Reset();
    SetP(0, Handle(0)); SetP(1, -2);
    Run1400(1477);
    rec = LastRec("Duck");
    CHECK(rec->a[1] == 0 && rec->a[2] == -1);
    CHECK(g_giveType == 0x5C5);
    SetP(1, -1);
    Run1400(1477);
    rec = LastRec("Duck");
    CHECK(rec->a[1] == 2222);
    SetP(1, 300);
    Run1400(1477);
    rec = LastRec("Duck");
    CHECK(rec->a[1] == 300);

    // 1482/1483 enter car timed: door, time, move state field.
    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(0)); SetP(2, -1); SetP(3, -1);
    Run1400(1482);
    rec = LastRec("EnterPassengerTimed");
    CHECK(rec->p[1] == Vehicle(0));
    CHECK(rec->a[0] == 0); // door -1 -> 0, no ComputeDoor
    CHECK(CountRec("ComputeDoor") == 0);
    CHECK(rec->a[1] == 4444);
    CHECK(Field<int32>(g_giveTask, 0x2C) == 3);
    CHECK(DesiredMoveState == 6);
    CHECK(g_giveType == 0x5CA);
    SetP(3, 1);
    SetP(2, -2);
    Run1400(1482);
    rec = LastRec("EnterPassengerTimed");
    CHECK(rec->a[0] == 2); // ComputeDoor stub
    CHECK(rec->a[1] == -1);
    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(0)); SetP(2, -1);
    Run1400(1483);
    rec = LastRec("EnterDriverTimed");
    CHECK(rec->a[0] == 5555);
    CHECK(Field<int32>(g_giveTask, 0x24) == 3);
    CHECK(DesiredMoveState == 6);
    CHECK(g_giveType == 0x5CB);

    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(0));
    Run1400(1485);
    rec = LastRec("LeaveCar");
    CHECK(rec->a[2] == 1 && rec->a[3] == 0);
    CHECK(g_giveType == 0x5CD);

    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(0));
    SetF(2, 1); SetF(3, 2); SetF(4, 3);
    Run1400(1487);
    rec = LastRec("LeaveCarAndFlee");
    CHECK_F(rec->f[0], 1.0f);
    CHECK_F(rec->f[2], 3.0f);
    CHECK(g_giveType == 0x5CF);

    // 1489 DriveToPoint: ground-z fixup + mode mapping.
    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(0));
    SetF(2, 10); SetF(3, 20); SetF(4, -200); SetF(5, 15);
    SetP(6, 1); SetP(7, 0); SetP(8, 2);
    Run1400(1489);
    rec = LastRec("DriveToPoint");
    CHECK_F(rec->f[2], 9.0f); // FindGroundZ stub
    CHECK(rec->a[1] == -1);
    CHECK(g_giveType == 0x5D1);
    SetF(4, 5);
    SetP(7, 1);
    Run1400(1489);
    rec = LastRec("DriveToPoint");
    CHECK_F(rec->f[2], 5.0f);
    CHECK(rec->a[1] == 0x19F);
    CHECK(CountRec("FindGroundZ") == 1);

    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(0));
    SetF(2, 12.5f); SetP(3, 3);
    Run1400(1490);
    rec = LastRec("CarDriveWander");
    CHECK(rec->a[0] == 3);
    CHECK_F(rec->f[0], 12.5f);
    CHECK(g_giveType == 0x5D2);

    // 1491 go-to: -2 untimed, -1 default time, else explicit.
    Reset();
    SetP(0, Handle(0));
    SetF(1, 1); SetF(2, 2); SetF(3, 3);
    SetP(4, 4); SetP(5, -2);
    Run1400(1491);
    CHECK(CountRec("GoToStandStill") == 1);
    CHECK(g_giveType == 0x5D3);
    SetP(5, -1);
    Run1400(1491);
    rec = LastRec("GoToStandStillTimed");
    CHECK(rec->a[1] == 6666);
    SetP(5, 8000);
    Run1400(1491);
    rec = LastRec("GoToStandStillTimed");
    CHECK(rec->a[1] == 8000);

    Reset();
    SetP(0, Handle(0));
    SetF(1, 180.0f);
    Run1400(1492);
    rec = LastRec("AchieveHeading");
    CHECK_F(rec->f[0], 3.14159f);
    CHECK_F(rec->f[1], 0.25f);
    CHECK_F(rec->f[2], 0.5f);
    CHECK(g_giveType == 0x5D4);

    // 1494/1495/1496 point route.
    Reset();
    Field<int32>(PointRoute, 0) = 5;
    Run1400(1494);
    CHECK(Field<int32>(PointRoute, 0) == 0);
    SetF(0, 1); SetF(1, 2); SetF(2, 3);
    Run1400(1495);
    CHECK(Field<int32>(PointRoute, 0) == 1);
    CVector pt = Field<CVector>(PointRoute, 4);
    CHECK_F(pt.x, 1.0f);
    CHECK_F(pt.z, 3.0f);
    Field<int32>(PointRoute, 0) = 8;
    Run1400(1495);
    CHECK(Field<int32>(PointRoute, 0) == 8); // > 7: untouched
    Reset();
    SetP(0, Handle(0)); SetP(1, 4); SetP(2, 1);
    Run1400(1496);
    rec = LastRec("FollowPointRoute");
    CHECK(rec->a[0] == 4 && rec->a[1] == 1);
    CHECK(g_giveType == 0x5D8);

    // 1497 inline SeekEntity fields.
    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(1)); SetP(2, -1); SetP(3, 9);
    Run1400(1497);
    CHECK(g_giveType == 0x5D9);
    CHECK(Field<void*>(g_giveTask, 0x18) == Ped(1));
    CHECK(Field<int32>(g_giveTask, 0x20) == 0xC350);
    CHECK(Field<int32>(g_giveTask, 0x24) == 1000);
    CHECK(Field<int32>(g_giveTask, 0x28) == 9);
    CHECK(Field<uint8>(g_giveTask, 0x5C) == 3);
    CHECK(Field<int32>(g_giveTask, 0x58) == 6);
    CHECK(CountRec("RegisterReference") == 1);
    SetP(2, -2);
    Run1400(1497);
    CHECK(Field<int32>(g_giveTask, 0x20) == -1);

    Reset();
    SetP(0, Handle(0));
    SetF(1, 1); SetF(2, 2); SetF(3, 3); SetF(4, 10);
    SetP(5, 5000);
    Run1400(1498);
    rec = LastRec("FleePoint");
    CHECK(rec->a[0] == 1 && rec->a[1] == 5000);
    CHECK_F(rec->f[1], 10.0f);
    CHECK(g_giveType == 0x5DA);

    // 1499: P2 is an int converted to float (scvtf).
    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(1)); SetP(2, 25); SetP(3, 4000);
    Run1400(1499);
    rec = LastRec("FleeEntity");
    CHECK(rec->p[1] == Ped(1));
    CHECK_F(rec->f[0], 25.0f);
    CHECK(rec->a[1] == 4000);
    CHECK(g_giveType == 0x5DB);
}

static void Test1500Basics() {
    Reset();
    for (int cmd : {1499, 1594, 1595, 1599, 1600})
        CHECK(Run1500(cmd) == -1);
    for (int cmd : {1503, 1504, 1505, 1507, 1508, 1509, 1510, 1511,
                    1512, 1514, 1519, 1520, 1544, 1545, 1548, 1552,
                    1559, 1564, 1568, 1579, 1580, 1581})
        CHECK(Run1500(cmd) == 0);
    CHECK(g_collectCounts.empty());
    // 1526-1537 delegate.
    for (int cmd = 1526; cmd <= 1537; cmd++)
        CHECK(Run1500(cmd) == 0);
    CHECK(g_charInAngledCount == 12);
    CHECK(g_charInAngled == 1537);

    Reset();
    SetP(0, Handle(0));
    SetF(1, 1); SetF(2, 2); SetF(3, 3); SetF(4, 10);
    SetP(5, 5000);
    Run1500(1500);
    Rec* rec = LastRec("SmartFleePoint");
    CHECK(rec && rec->a[1] == 5000);
    CHECK(g_giveType == 0x5DC);

    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(1)); SetP(2, 25); SetP(3, 4000);
    Run1500(1501);
    rec = LastRec("SmartFleeEntity");
    CHECK(rec->p[1] == Ped(1));
    CHECK_F(rec->f[0], 25.0f);
    CHECK(g_giveType == 0x5DD);

    Reset();
    std::srand(7);
    SetP(0, Handle(0));
    Run1500(1502);
    rec = LastRec("Wander");
    CHECK(rec->a[0] == 4 && rec->a[2] == 1);
    CHECK(rec->a[1] >= 0 && rec->a[1] <= 7);
    CHECK_F(rec->f[0], 1.5f);
    CHECK(g_giveType == 0x5DE);
    CHECK(Field<void*>(g_giveTask, 0) != nullptr);

    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(1));
    Run1500(1506);
    rec = LastRec("KillPedOnFoot");
    CHECK(rec->p[1] == Ped(1));
    CHECK(rec->a[0] == -1 && rec->a[4] == 1);
    CHECK(g_giveType == 0x5E2);

    // 1513/1590 collect only.
    Reset();
    Run1500(1513);
    CHECK(g_collectCounts.back() == 2);
    Run1500(1590);
    CHECK(g_collectCounts.back() == 9);

    // Playback controls.
    Reset();
    SetP(0, Handle(0)); SetP(1, 3);
    Run1500(1515);
    rec = LastRec("StartPlayback");
    CHECK(rec->p[0] == Vehicle(0) && rec->a[0] == 3);
    Run1500(1516);
    CHECK(CountRec("StopPlayback") == 1);
    SetP(0, -1); // checked lookup -> nullptr -> no stop call
    Run1500(1516);
    CHECK(CountRec("StopPlayback") == 1);
    SetP(0, Handle(0));
    Run1500(1517);
    CHECK(CountRec("PausePlayback") == 1);
    Run1500(1518);
    CHECK(CountRec("UnpausePlayback") == 1);

    // 1521-1524 trailer link + mode byte.
    for (int i = 0; i < 4; i++) {
        Reset();
        SetP(0, Handle(0)); SetP(1, Handle(1));
        Run1500(1521 + i);
        CHECK(Field<void*>(Vehicle(0), 0x550) == Vehicle(1));
        CHECK(CountRec("RegisterReference") == 1);
        CHECK(Field<uint8>(Vehicle(0), 0x4EA) == 0x1D + i);
    }
    Reset();
    Field<uint8>(Vehicle(0), 0x4EA) = 0x39;
    SetP(0, Handle(0)); SetP(1, Handle(1));
    Run1500(1521);
    CHECK(Field<uint8>(Vehicle(0), 0x4EA) == 0x39); // guarded

    // 1525 FollowNodeRoute time mapping.
    Reset();
    SetP(0, Handle(0));
    SetF(1, 1); SetF(2, 2); SetF(3, 3);
    SetP(4, 4); SetP(5, -1);
    Run1500(1525);
    rec = LastRec("FollowNodeRoute");
    CHECK(rec->a[0] == 4 && rec->a[2] == 3333);
    CHECK(g_giveType == 0x5F5);
    SetP(5, -2);
    Run1500(1525);
    rec = LastRec("FollowNodeRoute");
    CHECK(rec->a[2] == -1);

    // 1538 in-vehicle weapon-ish check.
    Reset();
    SetP(0, Handle(0));
    Run1500(1538);
    CHECK(g_compare == 0);
    Field<uint8>(Ped(0), 0x585) = 1;
    Run1500(1538);
    CHECK(g_compare == 0); // +0x708 null
    static char other[0x40];
    std::memset(other, 0, sizeof(other));
    Field<void*>(Ped(0), 0x708) = other;
    Field<int16>(other, 0x32) = 0x1B6;
    Run1500(1538);
    CHECK(g_compare == 1);
    Field<int16>(other, 0x32) = 0x1A4;
    Run1500(1538);
    CHECK(g_compare == 1);
    Field<int16>(other, 0x32) = 5;
    Run1500(1538);
    CHECK(g_compare == 0);

    Reset();
    SetP(0, Handle(0));
    SetF(1, 1); SetF(2, 2); SetF(3, 3);
    SetP(4, 4); SetP(5, Handle(0));
    Run1500(1539);
    rec = LastRec("GoToAnyMeans");
    CHECK(rec->a[0] == 4 && rec->p[1] == Vehicle(0));
    CHECK(rec->a[1] == -1);
    CHECK(g_giveType == 0x603);

    // 1540 heading from atan: 0 -> -90 -> +360 = 270.
    Reset();
    g_atan = 0.0f;
    Run1500(1540);
    CHECK_F(GetF(0), 270.0f);
    g_atan = 3.14159265f;
    Run1500(1540);
    CHECK_F(GetF(0), 90.0f);

    Reset();
    Run1500(1541);
    CHECK(g_playAnim == 1541);

    Reset();
    SetF(0, 10); SetF(1, 20); SetF(2, -5); SetF(3, 30);
    Run1500(1542);
    rec = LastRec("MakeRequest");
    CHECK_F(rec->f[0], -5.0f);
    CHECK_F(rec->f[1], 10.0f);
    CHECK_F(rec->f[2], 20.0f);
    CHECK_F(rec->f[3], 30.0f);
    Run1500(1543);
    CHECK(CountRec("ReleaseNodes") == 1);
}

static void Test1500Mid() {
    // 1546 load decision maker (+ mission cleanup).
    Reset();
    g_script.IsThisAMissionScript = 1;
    SetP(0, 3);
    Run1500(1546);
    Rec* rec = LastRec("LoadDecisionMaker");
    CHECK(rec && rec->a[1] == 1 && rec->a[2] == -1);
    CHECK(ScriptParams[0] == 1005);
    rec = LastRec("CleanupAdd");
    CHECK(rec && rec->a[0] == 1005 && rec->a[1] == 9);

    // 1547 set decision maker type.
    Reset();
    SetP(0, Handle(0)); SetP(1, -1);
    Run1500(1547);
    rec = LastRec("SetPedDecisionMakerType");
    CHECK(rec->p[0] == g_intelBuf && rec->a[0] == -1);
    SetP(1, 4);
    Run1500(1547);
    rec = LastRec("SetPedDecisionMakerType");
    CHECK(rec->a[0] == 4);
    g_actualOverride = true;
    g_actualValue = -1;
    int before = CountRec("SetPedDecisionMakerType");
    Run1500(1547);
    CHECK(CountRec("SetPedDecisionMakerType") == before);

    // 1549 intro text line colour + type byte.
    Reset();
    NumIntroTextLines = 2;
    SetP(0, 7); SetP(1, 10); SetP(2, 20); SetP(3, 30); SetP(4, 40);
    Run1500(1549);
    char* line = IntroTextLines + 2 * 0x44;
    CHECK(static_cast<uint8>(line[0x1D]) == 10);
    CHECK(static_cast<uint8>(line[0x1E]) == 20);
    CHECK(static_cast<uint8>(line[0x1F]) == 30);
    CHECK(static_cast<uint8>(line[0x20]) == 40);
    CHECK(static_cast<uint8>(line[0x21]) == 7);

    Reset();
    g_playbackGoing = true;
    SetP(0, Handle(0));
    Run1500(1550);
    CHECK(g_compare == 1);

    // 1551 seeing/hearing ranges, single ped and all-peds walk.
    Reset();
    SetP(0, Handle(0));
    SetF(1, 50.0f);
    Run1500(1551);
    rec = LastRec("SetSeeingRange");
    CHECK(rec->p[0] == g_intelBuf);
    CHECK_F(rec->f[0], 50.0f);
    CHECK(CountRec("SetHearingRange") == 1);
    Reset();
    struct Node { void* entity; void* next; };
    static Node nodes[3];
    Field<uint8>(Ped(0), 0x5A) = 3;
    Field<uint8>(Ped(0), 0x548) = 2;
    Field<uint8>(Ped(1), 0x5A) = 3;
    Field<uint8>(Ped(1), 0x548) = 1; // skipped
    Field<uint8>(Ped(2), 0x5A) = 2;  // skipped
    Field<uint8>(Ped(2), 0x548) = 2;
    nodes[0] = Node{Ped(0), &nodes[1]};
    nodes[1] = Node{Ped(1), &nodes[2]};
    nodes[2] = Node{Ped(2), nullptr};
    MovingEntityPtrs = &nodes[0];
    SetP(0, -1);
    SetF(1, 25.0f);
    Run1500(1551);
    CHECK(CountRec("SetSeeingRange") == 1);

    // Anim association cases 1553-1556, 1563.
    alignas(16) static char assoc[0x60];
    alignas(16) static char hierarchy[0x30];
    Reset();
    std::memset(assoc, 0, sizeof(assoc));
    std::memset(hierarchy, 0, sizeof(hierarchy));
    Field<void*>(assoc, 0x28) = hierarchy;
    Field<float>(assoc, 0x38) = 1.0f;
    Field<float>(hierarchy, 0x18) = 4.0f;
    g_assoc = assoc;
    SetP(0, Handle(0));
    Run1500(1553);
    CHECK(g_compare == 1);
    g_assoc = nullptr;
    Run1500(1553);
    CHECK(g_compare == 0);
    g_assoc = assoc;
    g_collectQueue = {Handle(0), 1};
    Run1500(1554);
    CHECK(Field<uint16>(assoc, 0x46) & 1);
    g_collectQueue = {Handle(0), 0};
    Run1500(1554);
    CHECK(!(Field<uint16>(assoc, 0x46) & 1));
    SetP(0, Handle(0));
    Run1500(1555);
    CHECK_F(GetF(0), 0.25f);
    g_assoc = nullptr;
    SetP(0, Handle(0));
    Run1500(1555);
    CHECK(ScriptParams[0] == 0);
    g_assoc = assoc;
    g_collectQueue = {Handle(0), 0};
    SetF(0, 0.5f);
    // second collect overwrites P0 with 0; preset via queue bits
    g_collectQueue.clear();
    int32 half;
    float halfF = 0.5f;
    std::memcpy(&half, &halfF, 4);
    g_collectQueue = {Handle(0), half};
    Run1500(1556);
    rec = LastRec("SetCurrentTime");
    CHECK(rec && rec->p[0] == assoc);
    CHECK_F(rec->f[0], 2.0f);
    SetP(0, Handle(0));
    Run1500(1563);
    CHECK_F(GetF(0), 4000.0f);

    // 1557/1558/1560/1565 sequence lifecycle.
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_availableSlot = 5;
    Run1500(1557);
    CHECK(ScriptParams[0] == 1005);
    CHECK(SequenceIsOpened[5] == 1);
    CHECK(ActiveSequence == 5);
    rec = LastRec("Flush");
    CHECK(rec->p[0] == TaskSequence + 5 * 0x70);
    rec = LastRec("CleanupAdd");
    CHECK(rec->a[0] == 1005 && rec->a[1] == 8);
    g_availableSlot = 64;
    Run1500(1557);
    CHECK(ScriptParams[0] == -1);
    Reset();
    SequenceIsOpened[5] = 1;
    ActiveSequence = 5;
    SetP(0, 5);
    Run1500(1558);
    CHECK(SequenceIsOpened[5] == 0);
    CHECK(ActiveSequence == -1);
    SetP(0, 64);
    ActiveSequence = 3;
    Run1500(1558);
    CHECK(ActiveSequence == 3); // out of range: untouched
    Reset();
    SetP(0, Handle(0)); SetP(1, 5);
    Run1500(1560);
    rec = LastRec("UseSequence");
    CHECK(rec->a[0] == 5);
    CHECK(g_giveType == 0x618);
    SetP(1, 64);
    int giveBefore = g_giveCount;
    Run1500(1560);
    CHECK(g_giveCount == giveBefore);
    // 1565 close sequence: empty -> flush, non-empty -> flag.
    Reset();
    g_script.IsThisAMissionScript = 1;
    SequenceIsOpened[5] = 1;
    ScriptSequenceTaskArray[5 * 4] = 9;
    SetP(0, 5);
    Run1500(1565);
    CHECK(SequenceIsOpened[5] == 0);
    CHECK(ScriptSequenceTaskArray[5 * 4] == 0);
    CHECK(CountRec("Flush") == 1);
    rec = LastRec("CleanupRemove");
    CHECK(rec->a[0] == 5 && rec->a[1] == 8);
    Reset();
    Field<int32>(TaskSequence + 5 * 0x70, 0x6C) = 2;
    SetP(0, 5);
    Run1500(1565);
    CHECK(TaskSequence[5 * 0x70 + 0x68] == 1);
    CHECK(CountRec("Flush") == 0);

    // 1562 ped flag bit0.
    Reset();
    SetP(0, Handle(0)); SetP(1, 1);
    Run1500(1562);
    CHECK(Field<uint64>(Ped(0), 0x28) & 1);
    SetP(1, 0);
    Run1500(1562);
    CHECK(!(Field<uint64>(Ped(0), 0x28) & 1));
}

static void Test1500Effects() {
    // 1566 create scripted 2D effect.
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_effectIndex = 3;
    SetF(0, 1); SetF(1, 2); SetF(2, 3);
    SetF(3, 0);   // direction (0,1,0)
    SetF(4, 90);  // direction (-1,0,0)
    SetP(5, 5);
    Run1500(1566);
    CHECK(ScriptParams[0] == 1003);
    CHECK(EffectSequenceTaskIDs[3] == 5);
    char* eff = MsEffects + 3 * 0x40;
    CHECK(eff[0xC] == 3);
    CHECK(eff[0x34] == 7);
    CVector v = Field<CVector>(eff, 0x10);
    CHECK_F(v.x, 0.0f);
    CHECK_F(v.y, 1.0f);
    v = Field<CVector>(eff, 0x1C);
    CHECK_F(v.y, 1.0f);
    v = Field<CVector>(eff, 0x28);
    CHECK_F(v.x, -1.0f);
    CHECK_F(v.y, 0.0f);
    v = Field<CVector>(eff, 0);
    CHECK_F(v.x, 1.0f);
    CHECK_F(v.z, 3.0f);
    Rec* rec = LastRec("CleanupAdd");
    CHECK(rec->a[0] == 1003 && rec->a[1] == 7);
    // Out-of-range sequence or effect -> -1.
    Reset();
    SetP(5, 64);
    Run1500(1566);
    CHECK(ScriptParams[0] == -1);
    Reset();
    g_effectIndex = 64;
    SetP(5, 1);
    Run1500(1566);
    CHECK(ScriptParams[0] == -1);

    // 1567 deactivate effect.
    Reset();
    g_script.IsThisAMissionScript = 1;
    EffectsActivated[3] = 1;
    SetP(0, 3);
    Run1500(1567);
    CHECK(EffectsActivated[3] == 0);
    rec = LastRec("CleanupRemove");
    CHECK(rec->a[0] == 3 && rec->a[1] == 7);
    SetP(0, 64);
    Run1500(1567); // out of range: no write, still cleanup
    CHECK(CountRec("CleanupRemove") == 2);

    // 1569 create ped at effect: cop / emergency / civilian,
    // default-task switch on P3.
    Reset();
    std::srand(3);
    g_script.IsThisAMissionScript = 1;
    SetP(0, 6); SetP(1, 0); SetP(2, 3); SetP(3, 1503);
    Run1500(1569);
    rec = LastRec("CopPed");
    CHECK(rec && rec->a[0] == 7); // model from stub
    CHECK(CountRec("SetCharCreatedBy") == 1);
    rec = LastRec("PlacePedAtEffect");
    CHECK(rec->p[0] == MsEffects + 3 * 0x40);
    CHECK_F(rec->f[0], 0.01f);
    CHECK(CountRec("ClearSpace") == 1);
    CHECK(CountRec("WorldAdd") == 1);
    CHECK(CountRec("SetTask") == 0); // 1503: no default task
    rec = LastRec("UseEffect");
    CHECK(rec->p[1] == MsEffects + 3 * 0x40);
    rec = LastRec("RecordSet");
    CHECK(rec->a[0] == 0x621);
    CHECK(TotalMissionPeds == 1);
    // Handle stored: pool index 0 with generation byte from the
    // fake pool flags (slot 0 -> handle 1) or a fresh slot.
    CHECK(ScriptParams[0] == Handle(3));
    rec = LastRec("CleanupAdd");
    CHECK(rec->a[1] == 2);
    CHECK(CountRec("EventScriptCommandDtor") == 1);

    Reset();
    SetP(0, 0x12); SetP(1, 0); SetP(2, 0); SetP(3, 1466);
    Run1500(1569);
    rec = LastRec("EmergencyPed");
    CHECK(rec && rec->a[0] == 0x12 && rec->a[1] == 7);
    rec = LastRec("StandStill");
    CHECK(rec->a[0] == 0 && rec->a[1] == 1);
    rec = LastRec("SetTask");
    CHECK(rec->a[0] == 4 && rec->a[1] == 0);

    Reset();
    std::srand(3);
    SetP(0, 4); SetP(1, 0); SetP(2, 0); SetP(3, 1504);
    Run1500(1569);
    CHECK(CountRec("CivilianPed") == 1);
    CHECK(CountRec("Wander") == 1);
    CHECK(CountRec("SetTask") == 1);

    Reset();
    SetP(0, 4); SetP(1, 0); SetP(2, 64); SetP(3, 0);
    Run1500(1569);
    CHECK(ScriptParams[0] == -1);
    CHECK(CountRec("CivilianPed") == 0);
}

static void Test1500Tail() {
    // 1570 leave car (bool differs from 1485).
    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(0));
    Run1500(1570);
    Rec* rec = LastRec("LeaveCar");
    CHECK(rec->a[2] == 0 && rec->a[3] == 0);
    CHECK(g_giveType == 0x622);

    // Stat cases 1571-1578: int/float value, display flag.
    struct StatCase { int cmd; const char* name; int flag; };
    for (auto c : {StatCase{1571, "IncrementStat", 1},
                   StatCase{1572, "IncrementStat", 1},
                   StatCase{1573, "DecrementStat", 0},
                   StatCase{1574, "DecrementStat", 0},
                   StatCase{1575, "SetNewRecordStat", 1},
                   StatCase{1576, "SetNewRecordStat", 1},
                   StatCase{1577, "SetStatValue", 1},
                   StatCase{1578, "SetStatValue", 1}}) {
        Reset();
        SetP(0, 0x1234);
        if (c.cmd & 1)
            SetP(1, 25);
        else
            SetF(1, 2.5f);
        Run1500(c.cmd);
        rec = LastRec(c.name);
        CHECK(rec && rec->a[0] == 0x1234);
        CHECK_F(rec->f[0], (c.cmd & 1) ? 25.0f : 2.5f);
        rec = LastRec("DisplayStat");
        CHECK(rec && rec->a[0] == c.flag && rec->a[1] == 0x1234);
    }

    Reset();
    g_status = -1;
    SetP(0, Handle(0)); SetP(1, 0x5B9);
    Run1500(1582);
    CHECK(ScriptParams[0] == 7);
    g_status = 3;
    Run1500(1582);
    CHECK(ScriptParams[0] == 3);

    // 1583 create group.
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_groupIndex = 2;
    SetP(0, 9);
    Run1500(1583);
    rec = LastRec("SetDefaultTaskAllocatorType");
    CHECK(rec->a[0] == 9);
    CHECK(rec->p[0] == MsGroups + 2 * 0x4A0 + 0x60);
    CHECK(MsGroups[2 * 0x4A0 + 0x498] == 1);
    CHECK(ScriptParams[0] == 1002);
    rec = LastRec("CleanupAdd");
    CHECK(rec->a[0] == 1002 && rec->a[1] == 5);

    // 1584 set leader: non-player gets BeInGroup event.
    Reset();
    SetP(0, 2); SetP(1, Handle(0));
    Run1500(1584);
    rec = LastRec("BeInGroup");
    CHECK(rec->a[0] == 2 && rec->a[1] == 1);
    CHECK(CountRec("EventGroupAdd") == 1);
    rec = LastRec("SetLeader");
    CHECK(rec->p[0] == MsGroups + 2 * 0x4A0 + 0x10);
    CHECK(rec->p[1] == Ped(0));
    CHECK(CountRec("GroupProcess") == 1);
    Reset();
    g_isPlayer = true;
    SetP(0, 2); SetP(1, Handle(0));
    Run1500(1584);
    CHECK(CountRec("BeInGroup") == 0);
    CHECK(CountRec("SetLeader") == 1);
    Reset();
    SetP(0, 8); SetP(1, Handle(0));
    Run1500(1584);
    CHECK(CountRec("SetLeader") == 0);

    // 1585 add follower, no leader.
    Reset();
    SetP(0, 2); SetP(1, Handle(0));
    Run1500(1585);
    rec = LastRec("BeInGroup");
    CHECK(rec->a[0] == 2 && rec->a[1] == 0);
    CHECK(CountRec("AddFollower") == 1);
    CHECK(CountRec("GroupProcess") == 1);
    CHECK(CountRec("EventScriptCommandDtor") == 1);
    // Full group with player leader: drop one follower first.
    Reset();
    g_memberCount = 7;
    g_leader = Ped(1);
    g_isPlayer = true;
    SetP(0, 2); SetP(1, Handle(0));
    Run1500(1585);
    CHECK(CountRec("RemoveNFollowers") == 1);
    // Leader with vehicle, response 0x5E9: group event path.
    Reset();
    alignas(16) static char vehicleHolder[0x700];
    std::memset(vehicleHolder, 0, sizeof(vehicleHolder));
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = vehicleHolder;
    Field<uint8>(vehicleHolder, 0x5EC) = 1;
    g_leader = Ped(1);
    g_responseType = 0x5E9;
    SetP(0, 2); SetP(1, Handle(0));
    Run1500(1585);
    CHECK(CountRec("ComputeResponseTaskType") == 1);
    CHECK(CountRec("GroupAddEvent") == 1);
    CHECK(CountRec("CleanUpOldReference") == 1);
    CHECK(CountRec("EditableResponseDtor") == 1);
    // Response 0x5E8: passenger + default sequence path.
    Reset();
    std::memset(vehicleHolder, 0, sizeof(vehicleHolder));
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = vehicleHolder;
    Field<uint8>(vehicleHolder, 0x5EC) = 1;
    g_leader = Ped(1);
    g_responseType = 0x5E8;
    SetP(0, 2); SetP(1, Handle(0));
    Run1500(1585);
    CHECK(CountRec("SetScriptCommandTask") == 1);
    CHECK(Field<uint64>(Ped(0), 0x58C) & (uint64(1) << 25));
    CHECK(CountRec("CarDrive") == 1);
    CHECK(CountRec("SetDefaultTask") == 1);
    CHECK(CountRec("SequenceDtor") == 1);
    CHECK(CountRec("EnterPassengerDtor") == 1);

    // 1586 remove group / followers.
    Reset();
    g_script.IsThisAMissionScript = 1;
    SetP(0, 2);
    Run1500(1586);
    CHECK(CountRec("RemoveGroup") == 1); // not active
    rec = LastRec("CleanupRemove");
    CHECK(rec->a[0] == 2 && rec->a[1] == 5);
    Reset();
    ActiveGroups[2] = 1;
    g_leader = Ped(1);
    g_isPlayer = true;
    SetP(0, 2);
    Run1500(1586);
    CHECK(CountRec("RemoveAllFollowers") == 1);
    CHECK(CountRec("RemoveGroup") == 0);
    Reset();
    ActiveGroups[2] = 1;
    g_leader = nullptr;
    SetP(0, 2);
    Run1500(1586);
    CHECK(CountRec("RemoveGroup") == 1);

    // 1587 inline LeaveAnyCar.
    Reset();
    SetP(0, Handle(0));
    Run1500(1587);
    CHECK(g_giveType == 0x633);
    CHECK(Field<int32>(g_giveTask, 0x18) == 0);
    CHECK(Field<uint16>(g_giveTask, 0x1C) == 1);
    CHECK(Field<void*>(g_giveTask, 0) != nullptr);

    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(1));
    SetP(2, 1); SetP(3, 2); SetP(4, 3);
    Run1500(1588);
    rec = LastRec("KillPedOnFoot");
    CHECK(rec->a[1] == 1 && rec->a[2] == 2 && rec->a[3] == 3);
    CHECK(g_giveType == 0x634);

    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(1)); SetP(2, 9);
    Run1500(1589);
    rec = LastRec("GunControl");
    CHECK(rec->p[1] == Ped(1));
    CHECK(rec->p[2] == nullptr && rec->p[3] == nullptr);
    CHECK(rec->a[0] == 0 && rec->a[1] == 1 && rec->a[2] == 9);
    CHECK(g_giveType == 0x635);

    Reset();
    SetP(0, Handle(0));
    SetF(1, 1); SetF(2, 2); SetF(3, 3);
    SetP(4, 4); SetF(5, 5); SetF(6, 6);
    SetP(7, Handle(1));
    Run1500(1591);
    rec = LastRec("GoToShooting");
    CHECK(rec->a[0] == 4 && rec->p[1] == Ped(1));
    CHECK_F(rec->f[2], 5.0f);
    CHECK_F(rec->f[3], 6.0f);
    CHECK(g_giveType == 0x637);

    // 1592 stay in same place: sequence vs direct.
    Reset();
    ActiveSequence = 1;
    SetP(0, -1); SetP(1, 1);
    Run1500(1592);
    rec = LastRec("SetStayInSamePlace");
    CHECK(rec->a[0] == 1);
    rec = LastRec("SequenceAddTask");
    CHECK(rec->p[0] == TaskSequence + 0x70);
    Reset();
    SetP(0, Handle(0)); SetP(1, 0);
    Run1500(1592);
    rec = LastRec("ProcessPed");
    CHECK(rec->p[1] == Ped(0));
    CHECK(CountRec("SetStayInSamePlaceDtor") == 1);

    Reset();
    SetP(0, Handle(0)); SetP(1, Handle(1));
    Run1500(1593);
    rec = LastRec("TurnToFace");
    CHECK(rec->p[1] == Ped(1));
    CHECK_F(rec->f[0], 0.25f);
    CHECK_F(rec->f[1], 0.5f);
    CHECK(g_giveType == 0x639);
}

// Smoke: every opcode 1400-1599 with benign parameters.
// Return -1 only for out-of-range / -1 no-case opcodes.
static void TestSmoke() {
    static const int kMinusOne1400[] = {1400, 1401, 1402, 1404, 1408,
                                        1412, 1414, 1417, 1419, 1423,
                                        1424, 1427, 1432, 1433, 1451,
                                        1452, 1455, 1460};
    for (int cmd = 1400; cmd <= 1599; cmd++) {
        Reset();
        std::srand(1234);
        ActiveSequence = 0;
        // Every slot a valid pool handle (float slots read it as
        // a denormal ~0, which all cases tolerate).
        for (int i = 0; i < 16; i++)
            SetP(i, Handle(0));
        int8 result = cmd < 1500 ? Run1400(cmd) : Run1500(cmd);
        bool expectMinus = cmd >= 1594;
        for (int c : kMinusOne1400)
            if (c == cmd)
                expectMinus = true;
        if (expectMinus)
            CHECK(result == -1);
        else
            CHECK(result == 0);
    }
}

extern "C" int wave_br_script8free_anchor;
int main() {
    if (wave_br_script8free_anchor != 1) return 99;
    std::setbuf(stdout, nullptr);
    std::printf("Test1400Basics\n");
    Test1400Basics();
    std::printf("TestCards\n");
    TestCards();
    std::printf("Test1400Geometry\n");
    Test1400Geometry();
    std::printf("Test1400Tasks\n");
    Test1400Tasks();
    std::printf("Test1500Basics\n");
    Test1500Basics();
    std::printf("Test1500Mid\n");
    Test1500Mid();
    std::printf("Test1500Effects\n");
    Test1500Effects();
    std::printf("Test1500Tail\n");
    Test1500Tail();
    std::printf("TestSmoke\n");
    TestSmoke();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}

// ---- generated: data storage + weak inert stubs ----
// (from nm -u of the host object; strong stubs above win)
asm(
    ".section .bss\n"
    ".globl ScriptParams\n"
    ".balign 16\nScriptParams: .zero 256\n"
    ".section .bss\n"
    ".globl TheCamera\n"
    ".balign 16\nTheCamera: .zero 256\n"
    ".section .bss\n"
    ".globl ThePaths\n"
    ".balign 16\nThePaths: .zero 64\n"
    ".section .bss\n"
    ".globl _ZN10CPedGroups15ms_activeGroupsE\n"
    ".balign 16\n_ZN10CPedGroups15ms_activeGroupsE: .zero 64\n"
    ".section .bss\n"
    ".globl _ZN10CPedGroups9ms_groupsE\n"
    ".balign 16\n_ZN10CPedGroups9ms_groupsE: .zero 9472\n"
    ".section .bss\n"
    ".globl _ZN11CPopulation20ms_nTotalMissionPedsE\n"
    ".balign 16\n_ZN11CPopulation20ms_nTotalMissionPedsE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN11CTheScripts14IntroTextLinesE\n"
    ".balign 16\n_ZN11CTheScripts14IntroTextLinesE: .zero 1088\n"
    ".section .bss\n"
    ".globl _ZN11CTheScripts14MissionCleanUpE\n"
    ".balign 16\n_ZN11CTheScripts14MissionCleanUpE: .zero 64\n"
    ".section .bss\n"
    ".globl _ZN11CTheScripts17CardStackPositionE\n"
    ".balign 16\n_ZN11CTheScripts17CardStackPositionE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN11CTheScripts18bPlayerIsOffTheMapE\n"
    ".balign 16\n_ZN11CTheScripts18bPlayerIsOffTheMapE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN11CTheScripts21LastMissionPassedTimeE\n"
    ".balign 16\n_ZN11CTheScripts21LastMissionPassedTimeE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN11CTheScripts23ScriptSequenceTaskArrayE\n"
    ".balign 16\n_ZN11CTheScripts23ScriptSequenceTaskArrayE: .zero 256\n"
    ".section .bss\n"
    ".globl _ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE\n"
    ".balign 16\n_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN11CTheScripts9CardStackE\n"
    ".balign 16\n_ZN11CTheScripts9CardStackE: .zero 624\n"
    ".section .bss\n"
    ".globl _ZN12CUserDisplay10OnscnTimerE\n"
    ".balign 16\n_ZN12CUserDisplay10OnscnTimerE: .zero 64\n"
    ".section .bss\n"
    ".globl _ZN14CTaskSequences12ms_bIsOpenedE\n"
    ".balign 16\n_ZN14CTaskSequences12ms_bIsOpenedE: .zero 64\n"
    ".section .bss\n"
    ".globl _ZN14CTaskSequences15ms_taskSequenceE\n"
    ".balign 16\n_ZN14CTaskSequences15ms_taskSequenceE: .zero 7168\n"
    ".section .bss\n"
    ".globl _ZN14CTaskSequences18ms_iActiveSequenceE\n"
    ".balign 16\n_ZN14CTaskSequences18ms_iActiveSequenceE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN15CTaskSimpleDuck16ms_nLengthOfDuckE\n"
    ".balign 16\n_ZN15CTaskSimpleDuck16ms_nLengthOfDuckE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN16CPedIntelligence20ms_iDesiredMoveStateE\n"
    ".balign 16\n_ZN16CPedIntelligence20ms_iDesiredMoveStateE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN18CScripted2dEffects10ms_effectsE\n"
    ".balign 16\n_ZN18CScripted2dEffects10ms_effectsE: .zero 4096\n"
    ".section .bss\n"
    ".globl _ZN18CScripted2dEffects12ms_activatedE\n"
    ".balign 16\n_ZN18CScripted2dEffects12ms_activatedE: .zero 64\n"
    ".section .bss\n"
    ".globl _ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE\n"
    ".balign 16\n_ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE: .zero 256\n"
    ".section .bss\n"
    ".globl _ZN18CTaskComplexWander16ms_fTargetRadiusE\n"
    ".balign 16\n_ZN18CTaskComplexWander16ms_fTargetRadiusE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN21CTaskSimpleStandStill18ms_iStandStillTimeE\n"
    ".balign 16\n_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN22CPedScriptedTaskRecord16ms_scriptedTasksE\n"
    ".balign 16\n_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE: .zero 2560\n"
    ".section .bss\n"
    ".globl _ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE\n"
    ".balign 16\n_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE\n"
    ".balign 16\n_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE\n"
    ".balign 16\n_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE\n"
    ".balign 16\n_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN27CTaskComplexFollowNodeRoute15ms_iDefaultTimeE\n"
    ".balign 16\n_ZN27CTaskComplexFollowNodeRoute15ms_iDefaultTimeE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN27CTaskComplexFollowNodeRoute16ms_fTargetRadiusE\n"
    ".balign 16\n_ZN27CTaskComplexFollowNodeRoute16ms_fTargetRadiusE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN27CTaskComplexFollowNodeRoute20ms_fSlowDownDistanceE\n"
    ".balign 16\n_ZN27CTaskComplexFollowNodeRoute20ms_fSlowDownDistanceE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN27CTaskComplexFollowNodeRoute35ms_fFollowNodeThresholdHeightChangeE\n"
    ".balign 16\n_ZN27CTaskComplexFollowNodeRoute35ms_fFollowNodeThresholdHeightChangeE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE\n"
    ".balign 16\n_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE\n"
    ".balign 16\n_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN28CTaskComplexFollowPointRoute13ms_pointRouteE\n"
    ".balign 16\n_ZN28CTaskComplexFollowPointRoute13ms_pointRouteE: .zero 128\n"
    ".section .bss\n"
    ".globl _ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE\n"
    ".balign 16\n_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE\n"
    ".balign 16\n_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN29CTaskComplexGoToPointAnyMeans16ms_fTargetRadiusE\n"
    ".balign 16\n_ZN29CTaskComplexGoToPointAnyMeans16ms_fTargetRadiusE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN33CTaskComplexEnterCarAsDriverTimed8ms_iTimeE\n"
    ".balign 16\n_ZN33CTaskComplexEnterCarAsDriverTimed8ms_iTimeE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE\n"
    ".balign 16\n_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE\n"
    ".balign 16\n_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN36CTaskComplexEnterCarAsPassengerTimed8ms_iTimeE\n"
    ".balign 16\n_ZN36CTaskComplexEnterCarAsPassengerTimed8ms_iTimeE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN39CTaskComplexGoToPointAndStandStillTimed8ms_iTimeE\n"
    ".balign 16\n_ZN39CTaskComplexGoToPointAndStandStillTimed8ms_iTimeE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN4CHud23bScriptDontDisplayRadarE\n"
    ".balign 16\n_ZN4CHud23bScriptDontDisplayRadarE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN6CPools11ms_pPedPoolE\n"
    ".balign 16\n_ZN6CPools11ms_pPedPoolE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN6CPools14ms_pObjectPoolE\n"
    ".balign 16\n_ZN6CPools14ms_pObjectPoolE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN6CPools15ms_pVehiclePoolE\n"
    ".balign 16\n_ZN6CPools15ms_pVehiclePoolE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN6CTimer12ms_fTimeStepE\n"
    ".balign 16\n_ZN6CTimer12ms_fTimeStepE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN6CTimer22m_snTimeInMillisecondsE\n"
    ".balign 16\n_ZN6CTimer22m_snTimeInMillisecondsE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN6CWorld23ms_listMovingEntityPtrsE\n"
    ".balign 16\n_ZN6CWorld23ms_listMovingEntityPtrsE: .zero 8\n"
    ".section .bss\n"
    ".globl _ZN6CWorld7PlayersE\n"
    ".balign 16\n_ZN6CWorld7PlayersE: .zero 944\n"
    ".section .bss\n"
    ".globl _ZTV14CTaskSimpleSay\n"
    ".balign 16\n_ZTV14CTaskSimpleSay: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV16CTaskSimpleCower\n"
    ".balign 16\n_ZTV16CTaskSimpleCower: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV16CTaskSimplePause\n"
    ".balign 16\n_ZTV16CTaskSimplePause: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV17CTaskSimpleUseAtm\n"
    ".balign 16\n_ZTV17CTaskSimpleUseAtm: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV18CTaskSimpleHandsUp\n"
    ".balign 16\n_ZTV18CTaskSimpleHandsUp: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV20CTaskSimpleLookAbout\n"
    ".balign 16\n_ZTV20CTaskSimpleLookAbout: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE\n"
    ".balign 16\n_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV22CTaskSimpleScratchHead\n"
    ".balign 16\n_ZTV22CTaskSimpleScratchHead: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV23CTaskComplexLeaveAnyCar\n"
    ".balign 16\n_ZTV23CTaskComplexLeaveAnyCar: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV26CTaskComplexWanderCriminal\n"
    ".balign 16\n_ZTV26CTaskComplexWanderCriminal: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV26CTaskComplexWanderStandard\n"
    ".balign 16\n_ZTV26CTaskComplexWanderStandard: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV30CEventLeaderEnteredCarAsDriver\n"
    ".balign 16\n_ZTV30CEventLeaderEnteredCarAsDriver: .zero 128\n"
    ".section .bss\n"
    ".globl _ZTV32CEntitySeekPosCalculatorStandard\n"
    ".balign 16\n_ZTV32CEntitySeekPosCalculatorStandard: .zero 128\n"
    ".section .bss\n"
    ".globl g_fx\n"
    ".balign 16\ng_fx: .zero 64\n"
    ".section .bss\n"
    ".globl g_ikChainMan\n"
    ".balign 16\ng_ikChainMan: .zero 64\n"
    ".weak _ZN11CTaskSimpleC2Ev\n.set _ZN11CTaskSimpleC2Ev, _ZN11CTaskSimpleC1Ev\n"
    ".weak _ZN12CCivilianPedC2E8ePedTypej\n.set _ZN12CCivilianPedC2E8ePedTypej, _ZN12CCivilianPedC1E8ePedTypej\n"
    ".weak _ZN12CTaskComplexC2Ev\n.set _ZN12CTaskComplexC2Ev, _ZN12CTaskComplexC1Ev\n"
    ".weak _ZN13CEmergencyPedC2Ejj\n.set _ZN13CEmergencyPedC2Ejj, _ZN13CEmergencyPedC1Ejj\n"
    ".weak _ZN15CTaskComplexDieC2E11eWeaponType12AssocGroupId11AnimationIdffbbib\n.set _ZN15CTaskComplexDieC2E11eWeaponType12AssocGroupId11AnimationIdffbbib, _ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib\n"
    ".weak _ZN15CTaskSimpleDuckC2Ehts\n.set _ZN15CTaskSimpleDuckC2Ehts, _ZN15CTaskSimpleDuckC1Ehts\n"
    ".weak _ZN16CEventGroupEventC2EP4CPedP6CEvent\n.set _ZN16CEventGroupEventC2EP4CPedP6CEvent, _ZN16CEventGroupEventC1EP4CPedP6CEvent\n"
    ".weak _ZN16CEventGroupEventD2Ev\n.set _ZN16CEventGroupEventD2Ev, _ZN16CEventGroupEventD1Ev\n"
    ".weak _ZN16CTaskComplexJumpC2Ei\n.set _ZN16CTaskComplexJumpC2Ei, _ZN16CTaskComplexJumpC1Ei\n"
    ".weak _ZN16CTaskSimpleTiredC2Ei\n.set _ZN16CTaskSimpleTiredC2Ei, _ZN16CTaskSimpleTiredC1Ei\n"
    ".weak _ZN18CTaskComplexWanderC2Eihbf\n.set _ZN18CTaskComplexWanderC2Eihbf, _ZN18CTaskComplexWanderC1Eihbf\n"
    ".weak _ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb\n.set _ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb, _ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfiPKcb\n"
    ".weak _ZN19CEventScriptCommandC2EiP5CTaskb\n.set _ZN19CEventScriptCommandC2EiP5CTaskb, _ZN19CEventScriptCommandC1EiP5CTaskb\n"
    ".weak _ZN19CEventScriptCommandD2Ev\n.set _ZN19CEventScriptCommandD2Ev, _ZN19CEventScriptCommandD1Ev\n"
    ".weak _ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb\n.set _ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb, _ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb\n"
    ".weak _ZN20CTaskComplexSequenceC2Ev\n.set _ZN20CTaskComplexSequenceC2Ev, _ZN20CTaskComplexSequenceC1Ev\n"
    ".weak _ZN20CTaskComplexSequenceD2Ev\n.set _ZN20CTaskComplexSequenceD2Ev, _ZN20CTaskComplexSequenceD1Ev\n"
    ".weak _ZN20CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtilityLineUpPedWithCarb\n.set _ZN20CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtilityLineUpPedWithCarb, _ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb\n"
    ".weak _ZN20CTaskSimpleShakeFistC2Ev\n.set _ZN20CTaskSimpleShakeFistC2Ev, _ZN20CTaskSimpleShakeFistC1Ev\n"
    ".weak _ZN21CTaskComplexBeInGroupC2Eib\n.set _ZN21CTaskComplexBeInGroupC2Eib, _ZN21CTaskComplexBeInGroupC1Eib\n"
    ".weak _ZN21CTaskComplexFleePointC2ERK7CVectorbfi\n.set _ZN21CTaskComplexFleePointC2ERK7CVectorbfi, _ZN21CTaskComplexFleePointC1ERK7CVectorbfi\n"
    ".weak _ZN21CTaskComplexUseEffectC2EP9C2dEffectP7CEntity\n.set _ZN21CTaskComplexUseEffectC2EP9C2dEffectP7CEntity, _ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity\n"
    ".weak _ZN21CTaskSimpleGunControlC2EP7CEntityPK7CVectorS4_asi\n.set _ZN21CTaskSimpleGunControlC2EP7CEntityPK7CVectorS4_asi, _ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi\n"
    ".weak _ZN21CTaskSimpleStandStillC2Eibbf\n.set _ZN21CTaskSimpleStandStillC2Eibbf, _ZN21CTaskSimpleStandStillC1Eibbf\n"
    ".weak _ZN22CEventEditableResponseC2Ev\n.set _ZN22CEventEditableResponseC2Ev, _ZN22CEventEditableResponseC1Ev\n"
    ".weak _ZN22CEventEditableResponseD2Ev\n.set _ZN22CEventEditableResponseD2Ev, _ZN22CEventEditableResponseD1Ev\n"
    ".weak _ZN22CTaskComplexFleeEntityC2EP7CEntitybfiif\n.set _ZN22CTaskComplexFleeEntityC2EP7CEntitybfiif, _ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif\n"
    ".weak _ZN23CTaskComplexUseSequenceC2Ei\n.set _ZN23CTaskComplexUseSequenceC2Ei, _ZN23CTaskComplexUseSequenceC1Ei\n"
    ".weak _ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb\n.set _ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb, _ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffiiPKcb\n"
    ".weak _ZN24CTaskComplexDriveToPointC2EP8CVehicleRK7CVectorfiifi\n.set _ZN24CTaskComplexDriveToPointC2EP8CVehicleRK7CVectorfiifi, _ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVectorfiifi\n"
    ".weak _ZN24CTaskComplexFallAndGetUpC2Eii\n.set _ZN24CTaskComplexFallAndGetUpC2Eii, _ZN24CTaskComplexFallAndGetUpC1Eii\n"
    ".weak _ZN24CTaskSimpleTriggerLookAtC2EP7CEntityii5RwV3dhfii\n.set _ZN24CTaskSimpleTriggerLookAtC2EP7CEntityii5RwV3dhfii, _ZN24CTaskSimpleTriggerLookAtC1EP7CEntityii5RwV3dhfii\n"
    ".weak _ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji\n.set _ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji, _ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji\n"
    ".weak _ZN25CTaskSimpleAchieveHeadingC2Efff\n.set _ZN25CTaskSimpleAchieveHeadingC2Efff, _ZN25CTaskSimpleAchieveHeadingC1Efff\n"
    ".weak _ZN26CTaskComplexCarDriveWanderC2EP8CVehicleif\n.set _ZN26CTaskComplexCarDriveWanderC2EP8CVehicleif, _ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif\n"
    ".weak _ZN26CTaskComplexSmartFleePointC2ERK7CVectorbfi\n.set _ZN26CTaskComplexSmartFleePointC2ERK7CVectorbfi, _ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi\n"
    ".weak _ZN27CTaskComplexFollowNodeRouteC2EiRK7CVectorfffbib\n.set _ZN27CTaskComplexFollowNodeRouteC2EiRK7CVectorfffbib, _ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib\n"
    ".weak _ZN27CTaskComplexLeaveCarAndFleeC2EP8CVehicleRK7CVectoriib\n.set _ZN27CTaskComplexLeaveCarAndFleeC2EP8CVehicleRK7CVectoriib, _ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib\n"
    ".weak _ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif\n.set _ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif, _ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif\n"
    ".weak _ZN28CTaskComplexFollowPointRouteC2EiRK11CPointRouteiffbbb\n.set _ZN28CTaskComplexFollowPointRouteC2EiRK11CPointRouteiffbbb, _ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb\n"
    ".weak _ZN29CTaskComplexGoToPointAnyMeansC2EiRK7CVectorP8CVehiclefi\n.set _ZN29CTaskComplexGoToPointAnyMeansC2EiRK7CVectorP8CVehiclefi, _ZN29CTaskComplexGoToPointAnyMeansC1EiRK7CVectorP8CVehiclefi\n"
    ".weak _ZN29CTaskComplexGoToPointShootingC2EiRK7CVectorP7CEntityS0_ff\n.set _ZN29CTaskComplexGoToPointShootingC2EiRK7CVectorP7CEntityS0_ff, _ZN29CTaskComplexGoToPointShootingC1EiRK7CVectorP7CEntityS0_ff\n"
    ".weak _ZN29CTaskSimpleSetStayInSamePlaceC2Eb\n.set _ZN29CTaskSimpleSetStayInSamePlaceC2Eb, _ZN29CTaskSimpleSetStayInSamePlaceC1Eb\n"
    ".weak _ZN29CTaskSimpleSetStayInSamePlaceD2Ev\n.set _ZN29CTaskSimpleSetStayInSamePlaceD2Ev, _ZN29CTaskSimpleSetStayInSamePlaceD1Ev\n"
    ".weak _ZN31CTaskComplexEnterCarAsPassengerC2EP8CVehicleib\n.set _ZN31CTaskComplexEnterCarAsPassengerC2EP8CVehicleib, _ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib\n"
    ".weak _ZN31CTaskComplexEnterCarAsPassengerD2Ev\n.set _ZN31CTaskComplexEnterCarAsPassengerD2Ev, _ZN31CTaskComplexEnterCarAsPassengerD1Ev\n"
    ".weak _ZN33CTaskComplexEnterCarAsDriverTimedC2EP8CVehiclei\n.set _ZN33CTaskComplexEnterCarAsDriverTimedC2EP8CVehiclei, _ZN33CTaskComplexEnterCarAsDriverTimedC1EP8CVehiclei\n"
    ".weak _ZN34CTaskComplexGoToPointAndStandStillC2EiRK7CVectorffbb\n.set _ZN34CTaskComplexGoToPointAndStandStillC2EiRK7CVectorffbb, _ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb\n"
    ".weak _ZN35CTaskComplexTurnToFaceEntityOrCoordC2EP7CEntityff\n.set _ZN35CTaskComplexTurnToFaceEntityOrCoordC2EP7CEntityff, _ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff\n"
    ".weak _ZN35CTaskSimpleAffectSecondaryBehaviourC2EbiP5CTask\n.set _ZN35CTaskSimpleAffectSecondaryBehaviourC2EbiP5CTask, _ZN35CTaskSimpleAffectSecondaryBehaviourC1EbiP5CTask\n"
    ".weak _ZN36CTaskComplexEnterCarAsPassengerTimedC2EP8CVehicleiib\n.set _ZN36CTaskComplexEnterCarAsPassengerTimedC2EP8CVehicleiib, _ZN36CTaskComplexEnterCarAsPassengerTimedC1EP8CVehicleiib\n"
    ".weak _ZN39CTaskComplexGoToPointAndStandStillTimedC2EiRK7CVectorffi\n.set _ZN39CTaskComplexGoToPointAndStandStillTimedC2EiRK7CVectorffi, _ZN39CTaskComplexGoToPointAndStandStillTimedC1EiRK7CVectorffi\n"
    ".weak _ZN5CRGBAC2Ehhhh\n.set _ZN5CRGBAC2Ehhhh, _ZN5CRGBAC1Ehhhh\n"
    ".weak _ZN7CCopPedC2E8eCopType\n.set _ZN7CCopPedC2E8eCopType, _ZN7CCopPedC1E8eCopType\n"
    ".section .text\n"
);
