// Host tests for CTaskGangHassleVehicle
// (source/game/Task/TaskGangHassleVehicle.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition), the
// rest are strong and live only here. No libc/libm/std::/global
// new/delete or vtable/typeinfo stubs for this class (the
// inline-constructed CTaskGangHasslePed vtable is a weak extern
// in the .cpp and stays null here, so that vtable pointer reads
// as 0x10); the base class typeinfo is provided like the other
// task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskGangHassleVehicle.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
bool Near(float a, float b) { return std::fabs(a - b) < 0.0001f; }

struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
    void Clear() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_vehicle, g_matrix, g_pedMatrix, g_intel, g_sub,
    g_driver, g_playerPed, g_playerVehicle, g_modelInfo, g_bound,
    g_clump, g_assocRaw, g_colModel, g_heldVehicle;
void* g_subVtable[16];
int g_subType = 906;
bool g_subAbort = true;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32, const void*) {
    return g_subAbort;
}

// config
bool g_visible = true, g_busy = true;
uint8 g_looking = 0, g_handSignal = 0;
int g_blockIndex = 2, g_spare = 2, g_processResult = 1;
void* g_secondary = nullptr;
void* g_assoc[512] = {};
void** g_clearOnSetHassle = nullptr;
// records
std::vector<std::size_t> g_allocSizes;
std::vector<uint16> g_sayPhrases;
int g_registerCalls = 0, g_cleanUpCalls = 0, g_setHassleCalls = 0;
int g_setHassleId = -99;
bool g_setHassleFlag = false;
void* g_lastRegisterEntity = nullptr;
void** g_lastRegisterRef = nullptr;
int g_addRefCalls = 0, g_removeRefCalls = 0, g_requestModel = -1;
int g_requestFlags = -1, g_busyCalls = 0, g_dropCalls = 0;
int g_lookAtCalls = 0, g_lookAtDuration = -1;
std::string g_lookAtName;
void* g_lookAtEntity = nullptr;
int g_smartFleeCalls = 0, g_trackCalls = 0, g_killCalls = 0;
int g_leaveCarCalls = 0, g_handSignalTaskCalls = 0;
float g_fleeSafe = 0, g_fleeThreshold = 0;
int32 g_fleeTime = 0, g_fleePeriod = 0;
bool g_fleeScream = true;
CVector g_trackOffset;
int g_trackMove = -1, g_trackTime = 0, g_trackHeading = -1;
float g_trackMin = 0, g_trackMax = 0;
void* g_killTarget = nullptr;
int32 g_killDuration = 0, g_killCompetence = 0;
int g_leaveDoor = -1, g_leaveDelay = -1;
bool g_leaveSensible = false, g_leaveForce = true;
int g_shakeCalls = 0, g_runAnimCalls = 0, g_runAnimGroup = -1;
int g_runAnimAnim = -1, g_setSecondarySlot = -1;
void* g_setSecondaryTask = nullptr;
CVector g_turnForce, g_turnPoint;
int g_fightCtorCalls = 0, g_fightDtorCalls = 0, g_matrixDtorCalls = 0;
int32 g_fightCommand = 0;
uint32 g_fightIdle = 0;
float g_fightColRadius = 0, g_matrixPosX = 0;
int g_hitCarCalls = 0, g_hitPiece = -1, g_hitSurface = -1;
int16 g_fightField38 = 0;
uint8 g_fightField3B = 0;
int g_audioEvent = -1;
float g_audioVolume = -1;
void* g_audioEntity = nullptr;

void ResetRecords() {
    g_allocSizes.clear();
    g_sayPhrases.clear();
    g_registerCalls = g_cleanUpCalls = g_setHassleCalls = 0;
    g_addRefCalls = g_removeRefCalls = g_busyCalls = g_dropCalls = 0;
    g_requestModel = -1;
    g_lookAtCalls = 0;
    g_smartFleeCalls = g_trackCalls = g_killCalls = 0;
    g_leaveCarCalls = g_handSignalTaskCalls = 0;
    g_shakeCalls = g_runAnimCalls = 0;
    g_setSecondarySlot = -1;
    g_setSecondaryTask = nullptr;
    g_fightCtorCalls = g_fightDtorCalls = g_matrixDtorCalls = 0;
    g_hitCarCalls = 0;
    g_audioEvent = -1;
}

// Find an srand seed whose n-th rand01 satisfies pred(value).
template <typename Pred>
unsigned FindSeed(int nth, Pred pred) {
    for (unsigned seed = 1; seed < 1000000; ++seed) {
        std::srand(seed);
        float v = 0;
        for (int i = 0; i < nth; ++i)
            v = static_cast<float>(std::rand() & 0xFFFF) *
                (1.0f / 65536.0f);
        if (pred(v))
            return seed;
    }
    return 1;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char ikChainMan[64] asm("g_ikChainMan");
__attribute__((weak)) int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
__attribute__((weak)) char worldPlayers[2 * 0x1D8]
    asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) uint8 playerInFocus
    asm("_ZN6CWorld13PlayerInFocusE") = 0;
__attribute__((weak)) char tempColPts[0x100]
    asm("_ZN6CWorld13m_aTempColPtsE");
__attribute__((weak)) char animBlocks[0x20 * 8]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
__attribute__((weak)) void* modelInfoPtrs[64]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) char strikeColModel[0x100]
    asm("_ZN16CTaskSimpleFight17m_sStrikeColModelE");
__attribute__((weak)) int32 fleeTime
    asm("_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE") = 111;
__attribute__((weak)) int32 fleeCheckPeriod
    asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE") =
        222;
__attribute__((weak)) float fleeChangeThreshold
    asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE") =
        3.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* e, void** r)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void** r) {
    ++g_registerCalls;
    g_lastRegisterEntity = e;
    g_lastRegisterRef = r;
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) bool StubIsVisible(void*)
    asm("_ZN7CEntity9IsVisibleEv");
__attribute__((weak)) bool StubIsVisible(void*) { return g_visible; }
__attribute__((weak)) void* StubGetColModel(void*)
    asm("_ZN7CEntity11GetColModelEv");
__attribute__((weak)) void* StubGetColModel(void*) {
    return g_colModel.b;
}
__attribute__((weak)) int32 StubGetSpare(void*)
    asm("_ZN8CVehicle19GetSpareHasslePosIdEv");
__attribute__((weak)) int32 StubGetSpare(void*) { return g_spare; }
__attribute__((weak)) void StubSetHassle(void*, int32 id, bool flag)
    asm("_ZN8CVehicle14SetHasslePosIdEib");
__attribute__((weak)) void StubSetHassle(void*, int32 id, bool flag) {
    ++g_setHassleCalls;
    g_setHassleId = id;
    g_setHassleFlag = flag;
    if (g_clearOnSetHassle)
        *g_clearOnSetHassle = nullptr;
}
__attribute__((weak)) void StubDrop(void*, uint8)
    asm("_ZN4CPed30DropEntityThatThisPedIsHoldingEh");
__attribute__((weak)) void StubDrop(void*, uint8) { ++g_dropCalls; }
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32, float,
                                  uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32, float,
                                  uint8, uint8, uint8) {
    g_sayPhrases.push_back(phrase);
}
__attribute__((weak)) uint8 StubHandSignal(void*)
    asm("_ZN4CPed19IsPlayingHandSignalEv");
__attribute__((weak)) uint8 StubHandSignal(void*) {
    return g_handSignal;
}
__attribute__((weak)) int32 StubBlockIndex(const char*)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubBlockIndex(const char*) {
    return g_blockIndex;
}
__attribute__((weak)) void StubAddRef(int32)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32) { ++g_addRefCalls; }
__attribute__((weak)) void StubRemoveRef(int32)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32) { ++g_removeRefCalls; }
__attribute__((weak)) bool StubIsVeryBusy()
    asm("_ZN10CStreaming10IsVeryBusyEv");
__attribute__((weak)) bool StubIsVeryBusy() {
    ++g_busyCalls;
    return g_busy;
}
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags) {
    g_requestModel = model;
    g_requestFlags = flags;
}
__attribute__((weak)) uint8 StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) uint8 StubIsLooking(void*, void*) {
    return g_looking;
}
__attribute__((weak)) void StubLookAt(void*, const char* name, void*,
                                     void* entity, int32 duration,
                                     int32, void*, uint16, float,
                                     int32, int32, uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, const char* name, void*,
                                     void* entity, int32 duration,
                                     int32, void*, uint16, float,
                                     int32, int32, uint8) {
    ++g_lookAtCalls;
    g_lookAtName = name;
    g_lookAtEntity = entity;
    g_lookAtDuration = duration;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*, int32) {
    return g_secondary;
}
__attribute__((weak)) void StubSetSecondary(void*, void* task,
                                           int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void*, void* task,
                                           int32 slot) {
    g_setSecondaryTask = task;
    g_setSecondarySlot = slot;
}
__attribute__((weak)) void* StubGetAssoc(void*, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void*, uint32 anim) {
    return anim < 512 ? g_assoc[anim] : nullptr;
}
__attribute__((weak)) void StubApplyTurnForce(void*, CVector force,
                                              CVector point)
    asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
__attribute__((weak)) void StubApplyTurnForce(void*, CVector force,
                                              CVector point) {
    g_turnForce = force;
    g_turnPoint = point;
}
__attribute__((weak)) void StubFightCtor(void*, void*, int32 command,
                                         uint32 idle)
    asm("_ZN16CTaskSimpleFightC1EP7CEntityij");
__attribute__((weak)) void StubFightCtor(void*, void*, int32 command,
                                         uint32 idle) {
    ++g_fightCtorCalls;
    g_fightCommand = command;
    g_fightIdle = idle;
}
__attribute__((weak)) void StubFightDtor(void*)
    asm("_ZN16CTaskSimpleFightD1Ev");
__attribute__((weak)) void StubFightDtor(void*) { ++g_fightDtorCalls; }
__attribute__((weak)) void StubFightSetUpCol(void*, float radius)
    asm("_ZN16CTaskSimpleFight13FightSetUpColEf");
__attribute__((weak)) void StubFightSetUpCol(void*, float radius) {
    g_fightColRadius = radius;
}
__attribute__((weak)) void StubFightHitCar(void* self, void*, void*,
                                           void*, void*, int16 piece,
                                           uint8 surface)
    asm("_ZN16CTaskSimpleFight11FightHitCarEP4CPedP8CVehicleR7CVectorS5_sh");
__attribute__((weak)) void StubFightHitCar(void* self, void*, void*,
                                           void*, void*, int16 piece,
                                           uint8 surface) {
    ++g_hitCarCalls;
    g_hitPiece = piece;
    g_hitSurface = surface;
    g_fightField38 = Get<int16>(self, 0x38);
    g_fightField3B = Get<uint8>(self, 0x3B);
    Put<float>(g_vehicle.b, 0x634, 1.0f); // must be restored
}
__attribute__((weak)) void StubMatrixCopy(void* self, const void* other)
    asm("_ZN7CMatrixC1ERKS_");
__attribute__((weak)) void StubMatrixCopy(void* self,
                                          const void* other) {
    std::memcpy(self, other, 0x50);
}
__attribute__((weak)) void StubMatrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void StubMatrixDtor(void*) {
    ++g_matrixDtorCalls;
}
__attribute__((weak)) int32 StubProcessCol(const void* matrixA, void*,
                                           const void*, void*, void*,
                                           void*, float*, bool)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
__attribute__((weak)) int32 StubProcessCol(const void* matrixA, void*,
                                           const void*, void*, void*,
                                           void*, float*, bool) {
    g_matrixPosX = Get<float>(matrixA, 0x30);
    return g_processResult;
}
__attribute__((weak)) void StubAddAudio(void* entity, int32 event,
                                        float volume)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
__attribute__((weak)) void StubAddAudio(void* entity, int32 event,
                                        float volume) {
    g_audioEntity = entity;
    g_audioEvent = event;
    g_audioVolume = volume;
}
__attribute__((weak)) void StubSmartFleeCtor(void*, void*, bool scream,
                                             float safe, int32 flee,
                                             int32 period,
                                             float threshold)
    asm("_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif");
__attribute__((weak)) void StubSmartFleeCtor(void*, void*, bool scream,
                                             float safe, int32 flee,
                                             int32 period,
                                             float threshold) {
    ++g_smartFleeCalls;
    g_fleeScream = scream;
    g_fleeSafe = safe;
    g_fleeTime = flee;
    g_fleePeriod = period;
    g_fleeThreshold = threshold;
}
__attribute__((weak)) void StubTrackCtor(void*, void*, CVector offset,
                                         uint8 move, int32 time,
                                         float minDist, float maxDist,
                                         uint8 heading)
    asm("_ZN23CTaskComplexTrackEntityC1EP7CEntity7CVectorhiffh");
__attribute__((weak)) void StubTrackCtor(void*, void*, CVector offset,
                                         uint8 move, int32 time,
                                         float minDist, float maxDist,
                                         uint8 heading) {
    ++g_trackCalls;
    g_trackOffset = offset;
    g_trackMove = move;
    g_trackTime = time;
    g_trackMin = minDist;
    g_trackMax = maxDist;
    g_trackHeading = heading;
}
__attribute__((weak)) void StubKillCtor(void*, void* target,
                                        int32 duration, uint32, uint32,
                                        uint32, int32 competence)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKillCtor(void*, void* target,
                                        int32 duration, uint32, uint32,
                                        uint32, int32 competence) {
    ++g_killCalls;
    g_killTarget = target;
    g_killDuration = duration;
    g_killCompetence = competence;
}
__attribute__((weak)) void StubLeaveCarCtor(void*, void*, int32 door,
                                            int32 delay, bool sensible,
                                            bool force)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCarCtor(void*, void*, int32 door,
                                            int32 delay, bool sensible,
                                            bool force) {
    ++g_leaveCarCalls;
    g_leaveDoor = door;
    g_leaveDelay = delay;
    g_leaveSensible = sensible;
    g_leaveForce = force;
}
__attribute__((weak)) void StubHandSignalCtor(void*, int32, float)
    asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
__attribute__((weak)) void StubHandSignalCtor(void*, int32, float) {
    ++g_handSignalTaskCalls;
}
__attribute__((weak)) float StubGetRadian(float x, float y, float,
                                          float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubGetRadian(float x, float y, float,
                                          float) {
    return x * 10.0f + y;
}
__attribute__((weak)) float StubLimitRadian(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitRadian(float angle) {
    return angle + 100.0f;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubComplexAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubShakeFistCtor(void*) asm("_ZN20CTaskSimpleShakeFistC1Ev");
void StubShakeFistCtor(void*) { ++g_shakeCalls; }
void StubRunAnimCtor(void*, int32 group, int32 anim, float, bool)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void*, int32 group, int32 anim, float, bool) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
}
} // extern "C"

namespace {
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() { return reinterpret_cast<CVehicle*>(g_vehicle.b); }

void Setup() {
    g_ped.Clear();
    g_vehicle.Clear();
    g_matrix.Clear();
    g_pedMatrix.Clear();
    g_intel.Clear();
    g_sub.Clear();
    g_driver.Clear();
    g_playerPed.Clear();
    g_playerVehicle.Clear();
    g_modelInfo.Clear();
    g_bound.Clear();
    g_assocRaw.Clear();
    std::memset(worldPlayers, 0, sizeof(worldPlayers));
    std::memset(animBlocks, 0, sizeof(animBlocks));
    std::memset(tempColPts, 0, sizeof(tempColPts));
    for (void*& a : g_assoc)
        a = nullptr;
    g_visible = true;
    g_busy = true;
    g_looking = 0;
    g_handSignal = 0;
    g_spare = 2;
    g_processResult = 1;
    g_secondary = nullptr;
    g_clearOnSetHassle = nullptr;
    g_subType = 906;
    g_subAbort = true;
    timeInMilliseconds = 100000;
    playerInFocus = 0;
    // subtask vtable: slot 5 GetTaskType, slot 7 MakeAbortable
    for (void*& s : g_subVtable)
        s = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<float>(g_sub.b, 0x60, 1.0f); // distSq
    // ped: intelligence, clump
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    // vehicle: matrix, model 7, driver, health float
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<int16>(g_vehicle.b, 0x32, 7);
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    Put<float>(g_vehicle.b, 0x634, 300.0f);
    // matrix right (1,0,0), forward (0,1,0)
    Put<float>(g_matrix.b, 0x0, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    // model bound min (-2,-4) max (2,4)
    modelInfoPtrs[7] = g_modelInfo.b;
    Put<void*>(g_modelInfo.b, 0x30, g_bound.b);
    Put<float>(g_bound.b, 0x0, -2.0f);
    Put<float>(g_bound.b, 0x4, -4.0f);
    Put<float>(g_bound.b, 0xC, 2.0f);
    Put<float>(g_bound.b, 0x10, 4.0f);
    // player ped, no vehicle
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    // anim block 2 loaded
    animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
    ResetRecords();
}

CTaskGangHassleVehicle* MakeTask(uint8 aggressive = 0,
                                 float radius = 2.0f,
                                 float bb = 0.5f) {
    auto* task =
        new CTaskGangHassleVehicle(Vehicle(), 4, aggressive, radius, bb);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    ResetRecords();
    return task;
}
void FreeTask(CTaskGangHassleVehicle* task) { std::free(task); }
} // namespace

int main() {
    // ctor quirks: posId ignored, untouched fields stay 0xAB
    Setup();
    {
        alignas(8) char buf[0x60];
        std::memset(buf, 0xAB, sizeof(buf));
        auto* task = ::new (buf) CTaskGangHassleVehicle(
            Vehicle(), 3, 1, 2.5f, 0.75f);
        CHECK(task->m_posId == -1);
        CHECK(task->m_beAggressive == 1);
        CHECK(Near(task->m_targetRadius, 2.5f));
        CHECK(Near(task->m_bbOffset, 0.75f));
        CHECK(task->m_pDriver == nullptr);
        CHECK(task->m_animsReferenced == 0);
        CHECK(task->m_timer.m_iStartTime == 0);
        CHECK(task->m_timer.m_bIsActive == 0);
        CHECK(Get<uint8>(buf, 0x18) == 0xAB); // PartnerType_e
        CHECK(Get<uint8>(buf, 0x38) == 0xAB); // m_entityOffset
        CHECK(Get<uint8>(buf, 0x45) == 0xAB); // m_state
        CHECK(g_registerCalls == 1);
        CHECK(g_lastRegisterEntity == g_vehicle.b);
        CHECK(g_lastRegisterRef ==
              reinterpret_cast<void**>(&task->m_pVehicle));
        task->~CTaskGangHassleVehicle();
        CHECK(g_cleanUpCalls == 1); // vehicle only, posId -1
        CHECK(g_setHassleCalls == 0);
    }
    // dtor: posId >= 0, driver, anims
    Setup();
    {
        auto* task = MakeTask();
        task->m_posId = 2;
        task->m_pDriver = reinterpret_cast<CPed*>(g_driver.b);
        task->m_animsReferenced = 1;
        task->~CTaskGangHassleVehicle();
        CHECK(g_setHassleCalls == 1 && g_setHassleId == 2 &&
              !g_setHassleFlag);
        CHECK(g_cleanUpCalls == 2);
        CHECK(g_removeRefCalls == 1);
        CHECK(task->m_animsReferenced == 0);
        FreeTask(task);
    }
    // dtor: SetHasslePosId clearing m_pVehicle skips cleanup
    Setup();
    {
        auto* task = MakeTask();
        task->m_posId = 1;
        g_clearOnSetHassle =
            reinterpret_cast<void**>(&task->m_pVehicle);
        task->~CTaskGangHassleVehicle();
        CHECK(g_cleanUpCalls == 0);
        FreeTask(task);
    }
    // Clone + GetTaskType
    Setup();
    {
        auto* task = MakeTask(1, 3.0f, 0.25f);
        task->m_posId = 5;
        task->m_state = 2;
        CHECK(task->GetTaskType() == 1205);
        CTask* clone = task->Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x60);
        auto* c = static_cast<CTaskGangHassleVehicle*>(clone);
        CHECK(c->m_pVehicle == Vehicle() && c->m_posId == -1);
        CHECK(c->m_beAggressive == 1 && Near(c->m_targetRadius, 3.0f));
        CHECK(g_registerCalls == 1);
        std::free(clone);
        FreeTask(task);
    }
    // CalcTargetOffset, all positions + invalid
    Setup();
    {
        auto* task = MakeTask();
        const float expect[6][2] = {{-2.5f, 2.0f}, {2.5f, 2.0f},
                                    {-2.5f, -2.0f}, {2.5f, -2.0f},
                                    {0.0f, -4.5f}, {0.0f, 4.5f}};
        for (int i = 0; i < 6; ++i) {
            task->m_posId = i;
            task->CalcTargetOffset();
            CHECK(Near(task->m_entityOffset.x, expect[i][0]));
            CHECK(Near(task->m_entityOffset.y, expect[i][1]));
            CHECK(Near(task->m_entityOffset.z, 0.0f));
        }
        task->m_posId = 6;
        task->CalcTargetOffset();
        CHECK(Near(task->m_entityOffset.x, 0.0f) &&
              Near(task->m_entityOffset.y, 0.0f));
        FreeTask(task);
    }
    // GetTargetHeading mapping (fake: x*10+y, then +100)
    Setup();
    {
        auto* task = MakeTask();
        const float expect[7] = {110, 90, 110, 90, 101, 99, 110};
        for (int i = 0; i < 7; ++i) {
            task->m_posId = i;
            CHECK(Near(task->GetTargetHeading(Ped()), expect[i]));
        }
        FreeTask(task);
    }
    // CreateNextSubTask branches
    Setup();
    {
        auto* task = MakeTask();
        task->m_entityOffset = CVector(1, 2, 3);
        g_subType = 911;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        g_subType = 906;
        Put<float>(g_vehicle.b, 0x634, 249.0f);
        CTask* flee = task->CreateNextSubTask(Ped());
        CHECK(flee != nullptr && g_smartFleeCalls == 1);
        CHECK(!g_fleeScream && Near(g_fleeSafe, 30.0f));
        CHECK(g_fleeTime == 111 && g_fleePeriod == 222);
        CHECK(Near(g_fleeThreshold, 3.5f));
        CHECK(g_allocSizes.back() == 0x50);
        std::free(flee);
        Put<float>(g_vehicle.b, 0x634, 300.0f);
        g_subType = 1212;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        g_subType = 925;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        g_subType = 906;
        CTask* track = task->CreateNextSubTask(Ped());
        CHECK(track != nullptr && g_trackCalls == 1);
        CHECK(g_allocSizes.back() == 0x68);
        CHECK(Near(g_trackOffset.x, 1.0f) &&
              Near(g_trackOffset.z, 3.0f));
        CHECK(g_trackMove == 1 && g_trackTime == -1);
        CHECK(Near(g_trackMin, 10.0f) && Near(g_trackMax, 40.0f));
        CHECK(g_trackHeading == 1);
        std::free(track);
        task->m_pVehicle = nullptr;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        FreeTask(task);
    }
    // CreateFirstSubTask: bound too wide, spare -1, success, leave car
    Setup();
    {
        auto* task = MakeTask();
        Put<float>(g_bound.b, 0xC, 3.0f); // width 5 > 4
        CHECK(task->CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_registerCalls == 1); // driver registered first
        Put<float>(g_bound.b, 0xC, 2.0f);
        g_spare = -1;
        CHECK(task->CreateFirstSubTask(Ped()) == nullptr);
        CHECK(task->m_posId == -1);
        g_spare = 2;
        ResetRecords();
        CTask* next = task->CreateFirstSubTask(Ped());
        CHECK(next != nullptr && g_trackCalls == 1);
        CHECK(g_setHassleCalls == 1 && g_setHassleFlag);
        CHECK(task->m_state == 0 && g_dropCalls == 1);
        CHECK(task->m_timer.m_bIsActive == 1);
        CHECK(task->m_timer.m_iDuration >= 150000 &&
              task->m_timer.m_iDuration < 250000);
        CHECK(Near(task->m_entityOffset.x, -2.5f));
        std::free(next);
        Put<uint8>(g_ped.b, 0x585, 1);
        Put<void*>(g_ped.b, 0x708, g_heldVehicle.b);
        ResetRecords();
        CTask* leave = task->CreateFirstSubTask(Ped());
        CHECK(leave != nullptr && g_leaveCarCalls == 1);
        CHECK(g_leaveDoor == 0 && g_leaveDelay == 0);
        CHECK(g_leaveSensible && !g_leaveForce);
        std::free(leave);
        FreeTask(task);
    }
    // Control: no vehicle + abortable subtask
    Setup();
    {
        auto* task = MakeTask();
        task->m_pVehicle = nullptr;
        g_subAbort = true;
        CHECK(task->ControlSubTask(Ped()) == nullptr);
        g_subAbort = false;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        FreeTask(task);
    }
    // Control: anim add / remove / request / fast player vehicle
    Setup();
    {
        auto* task = MakeTask();
        task->m_state = 3;
        g_subType = 1000;
        g_busy = false;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_addRefCalls == 1 && task->m_animsReferenced == 1);
        g_busy = true;
        task->ControlSubTask(Ped());
        CHECK(g_removeRefCalls == 1 && task->m_animsReferenced == 0);
        animBlocks[g_blockIndex * 0x20 + 0x10] = 0;
        g_busy = false;
        task->ControlSubTask(Ped());
        CHECK(g_requestModel == g_blockIndex + 25575);
        CHECK(g_requestFlags == 8 && task->m_animsReferenced == 0);
        // fast player vehicle: no IsVeryBusy call, anims removed
        task->m_animsReferenced = 1;
        Put<void*>(g_playerPed.b, 0x708, g_playerVehicle.b);
        Put<uint64>(g_playerPed.b, 0x584, 0x100);
        Put<float>(g_playerVehicle.b, 0x68, 1.0f);
        ResetRecords();
        task->ControlSubTask(Ped());
        CHECK(g_busyCalls == 0 && g_removeRefCalls == 1);
        FreeTask(task);
    }
    // Control: timer out + aggressive -> KillPedOnFoot; stopped restart
    Setup();
    {
        auto* task = MakeTask(1);
        task->m_state = 3;
        task->m_pDriver = reinterpret_cast<CPed*>(g_driver.b);
        task->m_timer.m_iStartTime = 0;
        task->m_timer.m_iDuration = 10;
        task->m_timer.m_bIsActive = 1;
        CTask* kill = task->ControlSubTask(Ped());
        CHECK(kill != nullptr && g_killCalls == 1);
        CHECK(g_killTarget == g_driver.b && g_killDuration == -1);
        CHECK(g_killCompetence == 1);
        CHECK(g_allocSizes.back() == 0x50);
        std::free(kill);
        g_subType = 1000;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // stopped timer restarts from now, not out of time
        g_subType = 906;
        task->m_timer.m_bIsStopped = 1;
        task->m_timer.m_iDuration = 100000;
        task->ControlSubTask(Ped());
        CHECK(task->m_timer.m_bIsStopped == 0);
        CHECK(task->m_timer.m_iStartTime == timeInMilliseconds);
        FreeTask(task);
    }
    // Control: driver gone -> inline HasslePed
    Setup();
    {
        auto* task = MakeTask(0);
        task->m_pDriver = reinterpret_cast<CPed*>(g_driver.b);
        Put<void*>(g_vehicle.b, 0x5A0, nullptr);
        CTask* hassle = task->ControlSubTask(Ped());
        CHECK(hassle != nullptr && task->m_state == 3);
        CHECK(g_allocSizes.back() == 0x40);
        CHECK(Get<void*>(hassle, 0x18) == g_driver.b);
        CHECK(Get<int32>(hassle, 0x20) == 1);
        CHECK(Get<int32>(hassle, 0x24) == 12000);
        CHECK(Get<int32>(hassle, 0x28) == 20000);
        CHECK(Get<uint8>(hassle, 0x2C) == 0);
        CHECK(Get<void*>(hassle, 0) ==
              reinterpret_cast<void*>(std::size_t(0x10)));
        CHECK(g_registerCalls == 1);
        std::free(hassle);
        FreeTask(task);
    }
    // Control: LookAt when tracking close + visible
    Setup();
    {
        auto* task = MakeTask();
        task->m_state = 3;
        g_subType = 925;
        unsigned seed = FindSeed(1, [](float v) {
            return static_cast<int32>(v * 100.0f) >= 61;
        });
        std::srand(seed);
        task->ControlSubTask(Ped());
        CHECK(g_lookAtCalls == 1);
        CHECK(g_lookAtName == "TaskHassleVehicle");
        CHECK(g_lookAtEntity == g_driver.b);
        CHECK(g_lookAtDuration >= 1000 && g_lookAtDuration < 3000);
        FreeTask(task);
    }
    // Control state 0: align + Say 257, shake fist roll
    Setup();
    {
        auto* task = MakeTask();
        task->m_state = 0;
        g_subType = 925;
        g_visible = false; // skip LookAt rand
        unsigned seed = FindSeed(1, [](float v) {
            return static_cast<int32>(v * 100.0f) < 61;
        });
        std::srand(seed);
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task->m_state == 1);
        CHECK(g_sayPhrases.size() == 1 && g_sayPhrases[0] == 257);
        CHECK(g_shakeCalls == 0);
        task->m_state = 0;
        seed = FindSeed(1, [](float v) {
            return static_cast<int32>(v * 100.0f) >= 61;
        });
        std::srand(seed);
        ResetRecords();
        task->ControlSubTask(Ped());
        CHECK(g_shakeCalls == 1 && g_setSecondarySlot == 4);
        CHECK(g_allocSizes.back() == 0x20);
        std::free(g_setSecondaryTask);
        FreeTask(task);
    }
    // Control state 1: aligned -> 2, too far -> 0
    Setup();
    {
        auto* task = MakeTask();
        task->m_state = 1;
        task->m_posId = 0; // target heading fake = 110
        g_subType = 925;
        g_visible = false;
        Put<float>(g_ped.b, 0x14, 110.0f);
        task->ControlSubTask(Ped());
        CHECK(task->m_state == 2);
        CHECK(Near(Get<float>(g_ped.b, 0x6C8), 110.0f));
        task->m_state = 1;
        Put<float>(g_sub.b, 0x60, 100.0f); // distSq > radiusSq
        task->ControlSubTask(Ped());
        CHECK(task->m_state == 0);
        FreeTask(task);
    }
    // Control state 2: secondary-task rolls (2nd rand)
    Setup();
    {
        auto* task = MakeTask();
        task->m_state = 2;
        task->m_posId = 0;
        task->m_animsReferenced = 1;
        g_busy = false; // keep anims referenced
        g_subType = 925;
        g_visible = false;
        Put<float>(g_ped.b, 0x14, 110.0f);
        unsigned seed = FindSeed(2, [](float v) {
            return static_cast<int32>(v * 200.0f) >= 167;
        });
        std::srand(seed);
        task->ControlSubTask(Ped());
        CHECK(g_runAnimCalls == 1 && g_runAnimGroup == 52);
        CHECK(g_runAnimAnim == 296 && g_setSecondarySlot == 4);
        std::free(g_setSecondaryTask);
        task->m_state = 2;
        seed = FindSeed(2, [](float v) {
            int32 roll = static_cast<int32>(v * 200.0f);
            return roll >= 41 && roll < 61;
        });
        std::srand(seed);
        ResetRecords();
        task->ControlSubTask(Ped());
        CHECK(task->m_state == 0 && g_runAnimCalls == 0);
        FreeTask(task);
    }
    // Control state 2: FightHitCar path
    Setup();
    {
        auto* task = MakeTask();
        task->m_state = 2;
        task->m_posId = 1; // dir = +right, target heading 90
        task->m_animsReferenced = 1;
        g_busy = false;
        g_subType = 925;
        g_visible = false;
        g_secondary = g_sub.b;
        Put<float>(g_ped.b, 0x14, 90.0f);
        Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
        Put<float>(g_pedMatrix.b, 0x10, 0.0f);
        Put<float>(g_pedMatrix.b, 0x14, 1.0f);
        Put<float>(g_pedMatrix.b, 0x30, 10.0f); // matrix pos x
        Put<float>(g_vehicle.b, 0xB0, 10.0f);
        g_assoc[296] = g_assocRaw.b;
        Put<float>(g_assocRaw.b, 0x38, 0.6f);
        Put<float>(g_assocRaw.b, 0x40, 0.2f);
        tempColPts[0x24] = 7;
        tempColPts[0x23] = 9;
        task->ControlSubTask(Ped());
        CHECK(Near(g_turnForce.z, 0.2f));
        CHECK(Near(g_turnPoint.x, 1.0f) && Near(g_turnPoint.y, 0.0f));
        CHECK(g_fightCtorCalls == 1 && g_fightCommand == 11);
        CHECK(g_fightIdle == 20000);
        CHECK(Near(g_matrixPosX, 10.0f)); // + forward.x (0)
        CHECK(Near(g_fightColRadius, 0.5f));
        CHECK(g_hitCarCalls == 1 && g_hitPiece == 7 &&
              g_hitSurface == 9);
        CHECK(g_fightField38 == 0x104 && g_fightField3B == 11);
        CHECK(Near(Get<float>(g_vehicle.b, 0x634), 300.0f));
        CHECK(g_audioEvent == 108 && Near(g_audioVolume, 0.0f));
        CHECK(g_audioEntity == g_vehicle.b + 0x198);
        CHECK(g_matrixDtorCalls == 1 && g_fightDtorCalls == 1);
        // assoc below threshold: no fight
        Put<float>(g_assocRaw.b, 0x38, 0.4f);
        ResetRecords();
        task->m_state = 2;
        task->ControlSubTask(Ped());
        CHECK(g_fightCtorCalls == 0 && g_hitCarCalls == 0);
        FreeTask(task);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
