// Host tests for CTaskComplexSeekEntity<CEntitySeekPos
// Calculator> and <CEntitySeekPosCalculatorEntitySurface>
// (source/game/Task/TaskSeekEntityBaseSurf.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the base-class / FindPlayerPed helpers are
// strong and live only here. No libc/libm/std::/global
// new/delete stubs; vtable pointers are never asserted
// (the calculator vtable and base typeinfo storage below
// only satisfy the linker, like the other task tests).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "game/Task/TaskSeekEntityBaseSurf.h"

namespace {
struct Raw {
    alignas(16) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_target, g_sub, g_vehicle, g_player,
    g_playerData, g_poolPed, g_poolVehicle, g_poolObject;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbortResult = true;

std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
std::vector<std::pair<void*, void**>> g_registered, g_cleaned;
std::vector<std::string> g_events;
int g_subAbortCalls = 0;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int g_computeCalls = 0;
CVector g_seekPos{100.0f, 0.0f, 0.0f};
void* g_leaveVehicle = nullptr;
int32 g_leaveA = -1, g_leaveB = -1;
bool g_leaveC = false, g_leaveD = true;
int32 g_tiredTime = -1;
int g_standCalls = 0, g_standDtorCalls = 0,
    g_standProcessCalls = 0;
int32 g_standTime = -1;
bool g_standA = true, g_standB = true;
float g_standRadius = 0;
void* g_carDriveVehicle = nullptr;
void* g_carDriveLineUp = reinterpret_cast<void*>(1);
bool g_carDriveFlag = true;
int32 g_goToMove = -1;
CVector g_goToTarget;
float g_goToRadius = 0, g_goToSlow = 0;
bool g_goToA = true, g_goToB = true;
int32 g_followMove = -1, g_followTime = 0;
CVector g_followTarget;
float g_followRadius = 0, g_followSlow = 0, g_followThresh = 0;
bool g_followKeep = true, g_followBlend = false;
int g_setTargetCalls = 0;
CVector g_setTargetPos;
float g_setTargetRadius = 0, g_setTargetSlow = 0,
      g_setTargetThresh = 0;
bool g_setTargetForce = true;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
std::vector<void*> g_sequenceTasks;
int32 g_moveState = -1;
bool g_sameGroup = false, g_isPlayer = false,
     g_isMember = false;
const void* g_membershipThis = nullptr;
int g_detachCalls = 0;
void* g_attachEntity = nullptr;
CVector g_attachOffset;
uint16 g_attachAngle = 0;
float g_attachRadius = 0;
int32 g_attachWeapon = -1;
int g_sayCalls = 0;
uint16 g_sayId = 0;
float g_sayVolume = 0;
bool g_findZResult = false;
float g_findZZ = 0;
float g_angle = 0;
int g_matrixDtorCalls = 0;
const void* g_invertMatrix = nullptr;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;
int32 g_lastPoolRef = -1;
int g_getPedCalls = 0, g_getVehicleCalls = 0,
    g_getObjectCalls = 0;

void ClearRecords() {
    g_allocSizes.clear();
    g_registered.clear();
    g_cleaned.clear();
    g_events.clear();
    g_sequenceTasks.clear();
    g_subAbortCalls = 0;
    g_computeCalls = 0;
    g_standCalls = g_standDtorCalls = g_standProcessCalls = 0;
    g_setTargetCalls = 0;
    g_detachCalls = 0;
    g_sayCalls = 0;
    g_matrixDtorCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_getPedCalls = g_getVehicleCalls = g_getObjectCalls = 0;
    g_taskDeletes = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
}
void ResetFakes() {
    ClearRecords();
    for (Raw* r : {&g_ped, &g_target, &g_sub, &g_vehicle,
                   &g_player, &g_playerData, &g_poolPed,
                   &g_poolVehicle, &g_poolObject})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void* ped, int32 priority,
            const void* event) {
            ++g_subAbortCalls;
            g_subAbortPed = ped;
            g_subAbortPriority = priority;
            g_subAbortEvent = event;
            g_events.push_back("abort");
            return g_subAbortResult;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 999;
    g_subAbortResult = true;
    g_sameGroup = g_isPlayer = g_isMember = false;
    g_findZResult = false;
    g_seekPos = CVector(100.0f, 0.0f, 0.0f);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Target() {
    return reinterpret_cast<CEntity*>(g_target.b);
}
void SetPos(void* entity, float x, float y, float z) {
    Put<void*>(entity, 0x18, nullptr);
    Put<float>(entity, 0x08, x);
    Put<float>(entity, 0x0C, y);
    Put<float>(entity, 0x10, z);
}
void SetType(void* entity, int32 type) {
    Put<uint8>(entity, 0x5A, static_cast<uint8>(type));
}
template <typename T>
void AppendLoad(T value, bool fence = false) {
    if (fence) {
        g_load.push_back(0x34);
        g_load.push_back(0x12);
    }
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
int32 ReadSave(std::size_t pos) {
    int32 value;
    std::memcpy(&value, g_save.data() + pos, sizeof(value));
    return value;
}
using BaseTask = CTaskComplexSeekEntity<CEntitySeekPosCalculator>;
using SurfTask = CTaskComplexSeekEntity<
    CEntitySeekPosCalculatorEntitySurface>;
template <typename Task>
Task* MakeTask(CEntity* target = Target()) {
    auto* task = new Task(target);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void FreeSub(CTask* sub) { std::free(sub); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
__attribute__((weak)) alignas(16) char taskComplexTypeInfo[32]
    asm("_ZTI12CTaskComplex");
__attribute__((weak)) alignas(16) char calcVtable[24]
    asm("_ZTV24CEntitySeekPosCalculator");
__attribute__((weak)) alignas(16) char surfCalcVtable[24]
    asm("_ZTV37CEntitySeekPosCalculatorEntitySurface");
uint8 useDataFenceStub asm("UseDataFence") = 0;
int32 fenceCountStub asm("currentSaveFenceCount") = 0;
uint16 dataFenceStub asm("DataFence") = 0;
int32 timerStub asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
int32 frameStub asm("_ZN6CTimer14m_FrameCounterE") = 0;
alignas(16) char pedGroupsStub[0x10000]
    asm("_ZN10CPedGroups9ms_groupsE");
float headingFracStub
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChange"
        "RateFracE") = 0.5f;
float headingTolStub
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeading"
        "ToleranceE") = 0.2f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void** r) {
    g_registered.emplace_back(e, r);
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* e, void** r) {
    g_cleaned.emplace_back(e, r);
}
__attribute__((weak)) void StubBaseCompute(const void*,
                                           const void*,
                                           const void*,
                                           CVector&)
    asm("_ZNK24CEntitySeekPosCalculator20ComputeEntitySeek"
        "PosERK4CPedRK7CEntityR7CVector");
__attribute__((weak)) void StubBaseCompute(const void*,
                                           const void*,
                                           const void*,
                                           CVector&) {
    ++g_computeCalls; // no-op, like the original
}
__attribute__((weak)) void StubSurfCompute(const void*,
                                           const void*,
                                           const void*,
                                           CVector&)
    asm("_ZNK37CEntitySeekPosCalculatorEntitySurface20"
        "ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector");
__attribute__((weak)) void StubSurfCompute(const void*,
                                           const void*,
                                           const void*,
                                           CVector& out) {
    ++g_computeCalls;
    out = g_seekPos;
}
__attribute__((weak)) void StubLeaveCar(void*, void*, int32,
                                        int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b,
                                        bool c, bool d) {
    g_leaveVehicle = vehicle;
    g_leaveA = a;
    g_leaveB = b;
    g_leaveC = c;
    g_leaveD = d;
    g_events.push_back("leave-car");
}
__attribute__((weak)) void StubTired(void*, int32)
    asm("_ZN16CTaskSimpleTiredC1Ei");
__attribute__((weak)) void StubTired(void*, int32 time) {
    g_tiredTime = time;
    g_events.push_back("tired");
}
__attribute__((weak)) void StubStandStill(void*, int32, bool,
                                          bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStill(void*, int32 time,
                                          bool a, bool b,
                                          float radius) {
    ++g_standCalls;
    g_standTime = time;
    g_standA = a;
    g_standB = b;
    g_standRadius = radius;
    g_events.push_back("stand");
}
__attribute__((weak)) void StubStandStillDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
__attribute__((weak)) void StubStandStillDtor(void*) {
    ++g_standDtorCalls;
}
__attribute__((weak)) bool StubStandStillProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
__attribute__((weak)) bool StubStandStillProcess(void*,
                                                 void*) {
    ++g_standProcessCalls;
    return true;
}
__attribute__((weak)) void StubCarDrive(void*, void*, void*,
                                        bool)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTask"
        "UtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDrive(void*, void* vehicle,
                                        void* lineUp,
                                        bool flag) {
    g_carDriveVehicle = vehicle;
    g_carDriveLineUp = lineUp;
    g_carDriveFlag = flag;
    g_events.push_back("car-drive");
}
__attribute__((weak)) void StubGoTo(void*, int32,
                                    const CVector&, float,
                                    float, bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7"
        "CVectorffbb");
__attribute__((weak)) void StubGoTo(void*, int32 move,
                                    const CVector& target,
                                    float radius, float slow,
                                    bool a, bool b) {
    g_goToMove = move;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToSlow = slow;
    g_goToA = a;
    g_goToB = b;
    g_events.push_back("goto");
}
__attribute__((weak)) void StubFollow(void*, int32,
                                      const CVector&, float,
                                      float, float, bool,
                                      int32, bool)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVector"
        "fffbib");
__attribute__((weak)) void StubFollow(void*, int32 move,
                                      const CVector& target,
                                      float radius,
                                      float slow,
                                      float thresh, bool keep,
                                      int32 time, bool blend) {
    g_followMove = move;
    g_followTarget = target;
    g_followRadius = radius;
    g_followSlow = slow;
    g_followThresh = thresh;
    g_followKeep = keep;
    g_followTime = time;
    g_followBlend = blend;
    g_events.push_back("follow");
}
__attribute__((weak)) void StubSetTarget(void*, const void*,
                                         const CVector&,
                                         float, float, float,
                                         bool)
    asm("_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPed"
        "RK7CVectorfffb");
__attribute__((weak)) void StubSetTarget(void*, const void*,
                                         const CVector& pos,
                                         float radius,
                                         float slow,
                                         float thresh,
                                         bool force) {
    ++g_setTargetCalls;
    g_setTargetPos = pos;
    g_setTargetRadius = radius;
    g_setTargetSlow = slow;
    g_setTargetThresh = thresh;
    g_setTargetForce = force;
}
__attribute__((weak)) void StubTurn(void*, void*, float, float)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7"
        "CEntityff");
__attribute__((weak)) void StubTurn(void*, void* entity,
                                    float a, float b) {
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
    g_events.push_back("turn");
}
__attribute__((weak)) void StubSequence(void*)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequence(void*) {
    g_events.push_back("sequence");
}
__attribute__((weak)) void StubAddTask(void*, void*)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) void StubAddTask(void*, void* task) {
    g_sequenceTasks.push_back(task);
}
__attribute__((weak)) void StubSetMoveState(void*, int32)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*,
                                            int32 state) {
    g_moveState = state;
}
__attribute__((weak)) bool StubSameGroup(const void*,
                                         const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
__attribute__((weak)) bool StubSameGroup(const void*,
                                         const void*) {
    return g_sameGroup;
}
__attribute__((weak)) void StubDetach(void*)
    asm("_ZN4CPed20DettachPedFromEntityEv");
__attribute__((weak)) void StubDetach(void*) {
    ++g_detachCalls;
}
__attribute__((weak)) void StubAttach(void*, void*, CVector,
                                      uint16, float, int32)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf"
        "11eWeaponType");
__attribute__((weak)) void StubAttach(void*, void* entity,
                                      CVector offset,
                                      uint16 angle,
                                      float radius,
                                      int32 weapon) {
    g_attachEntity = entity;
    g_attachOffset = offset;
    g_attachAngle = angle;
    g_attachRadius = radius;
    g_attachWeapon = weapon;
    g_events.push_back("attach");
}
__attribute__((weak)) void StubSay(void*, uint16, uint32,
                                   float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32,
                                   float volume, uint8, uint8,
                                   uint8) {
    ++g_sayCalls;
    g_sayId = id;
    g_sayVolume = volume;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) bool StubIsMember(const void*,
                                        const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
__attribute__((weak)) bool StubIsMember(const void* self,
                                        const void*) {
    g_membershipThis = self;
    return g_isMember;
}
__attribute__((weak)) void StubNormalise(CVector*)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* v) {
    const float mag = std::sqrt(v->x * v->x + v->y * v->y +
                                v->z * v->z);
    if (mag != 0.0f) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    }
}
__attribute__((weak)) void StubFromMultiply(void*, const void*,
                                            const CVector&)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");
__attribute__((weak)) void StubFromMultiply(void* out,
                                            const void*,
                                            const CVector& v) {
    *static_cast<CVector*>(out) = v;
}
__attribute__((weak)) void StubInvert(const void*, void*)
    asm("_Z6InvertRK7CMatrixRS_");
__attribute__((weak)) void StubInvert(const void* matrix,
                                      void* out) {
    g_invertMatrix = matrix;
    std::memset(out, 0, 0x40);
}
__attribute__((weak)) bool StubFindZ(CVector*)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
__attribute__((weak)) bool StubFindZ(CVector* pos) {
    if (g_findZResult)
        pos->z = g_findZZ;
    return g_findZResult;
}
__attribute__((weak)) float StubRadian(float, float, float,
                                       float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadian(float, float, float,
                                       float) {
    return g_angle;
}
__attribute__((weak)) float StubLimit(float)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    return angle;
}
__attribute__((weak)) void StubMatrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void StubMatrixDtor(void*) {
    ++g_matrixDtorCalls;
}
__attribute__((weak)) void StubSave(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBuffer"
        "EPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void*, int32)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBuffer"
        "EPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
__attribute__((weak)) void* StubGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_lastPoolRef = ref;
    return g_poolPed.b;
}
__attribute__((weak)) void* StubGetVehicle(int32)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_lastPoolRef = ref;
    return g_poolVehicle.b;
}
__attribute__((weak)) void* StubGetObject(int32)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    ++g_getObjectCalls;
    g_lastPoolRef = ref;
    return g_poolObject.b;
}
__attribute__((weak)) int32 StubGetPedRef(void*)
    asm("_ZN6CPools9GetPedRefEP4CPed");
__attribute__((weak)) int32 StubGetPedRef(void*) { return 31; }
__attribute__((weak)) int32 StubGetVehicleRef(void*)
    asm("_ZN6CPools13GetVehicleRefEP8CVehicle");
__attribute__((weak)) int32 StubGetVehicleRef(void*) {
    return 32;
}
__attribute__((weak)) int32 StubGetObjectRef(void*)
    asm("_ZN6CPools12GetObjectRefEP7CObject");
__attribute__((weak)) int32 StubGetObjectRef(void*) {
    return 34;
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void* StubTaskNew(std::size_t) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched visible
    return p;
}
void StubTaskDelete(void*) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
void StubBaseCtor(void*) asm("_ZN12CTaskComplexC2Ev");
void StubBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubBaseDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubBaseDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return g_player.b; }
} // extern "C"

int main() {
    // Ctor defaults, flag poison, register, dtor cleanup.
    ResetFakes();
    timerStub = 1000;
    {
        auto* task = MakeTask<BaseTask>();
        assert(task->GetTaskType() == 907);
        assert(task->m_pEntity == Target());
        assert(task->m_iMaxSeekTime == 50000);
        assert(task->m_iPeriod == 1000);
        assert(task->m_fTargetRadius == 1.0f);
        assert(task->m_fSlowDownDistance == 2.0f);
        assert(task->m_fGoToPointDistance == 0.0f);
        assert(task->m_fFollowNodeThresholdHeightChange ==
               2.0f);
        assert(task->m_iMoveState == 6);
        assert(Get<uint8>(task, 0x5C) == 0xA3);
        assert(task->m_scanTimer.m_iStartTime == 0);
        assert(g_registered.size() == 1);
        delete task;
        assert(g_cleaned.size() == 1);
        assert(g_baseDtorCalls == 1);
    }
    // Clone quirks: face forced true, achieved cleared,
    // tracking/move/go-to copied, play copied.
    ResetFakes();
    {
        auto* task = new SurfTask(Target(), 1234, 55, 3.0f,
                                  4.0f, 5.0f, false, false);
        task->m_bAchievedSeekEntity = 1;
        task->m_bTrackingEntity = 1;
        task->m_iMoveState = 7;
        task->m_fGoToPointDistance = 9.0f;
        auto* clone =
            static_cast<SurfTask*>(task->Clone());
        assert(clone->m_iMaxSeekTime == 1234);
        assert(clone->m_iPeriod == 55);
        assert(clone->m_fTargetRadius == 3.0f);
        assert(clone->m_fSlowDownDistance == 4.0f);
        assert(clone->m_fFollowNodeThresholdHeightChange ==
               5.0f);
        assert(clone->m_bPlayTiredAnim == 0);
        assert(clone->m_bFaceEntityWhenDone == 1);
        assert(clone->m_bAchievedSeekEntity == 0);
        assert(clone->m_bTrackingEntity == 1);
        assert(clone->m_iMoveState == 7);
        assert(clone->m_fGoToPointDistance == 9.0f);
        delete clone;
        delete task;
    }
    // MakeAbortable.
    ResetFakes();
    timerStub = 2000;
    {
        auto* task = MakeTask<BaseTask>();
        assert(task->MakeAbortable(Ped(), 1, nullptr));
        assert(task->m_iMaxSeekTime == 50000);
        assert(task->m_scanTimer.m_iStartTime == 2000);
        assert(task->m_scanTimer.m_iDuration == 0);
        assert(task->m_scanTimer.m_bIsActive == 1);
        g_subAbortResult = false;
        assert(!task->MakeAbortable(Ped(), 0, nullptr));
        assert(task->m_iMaxSeekTime == -1);
        assert(task->m_seekTimer.m_iDuration == -1);
        assert(task->m_seekTimer.m_bIsActive == 1);
        delete task;
    }
    // CreateFirst: base achieved (distance 0), timers.
    ResetFakes();
    timerStub = 3000;
    SetPos(g_ped.b, 10.0f, 20.0f, 0.0f);
    {
        auto* task = MakeTask<BaseTask>();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(task->m_scanTimer.m_iStartTime == 3000);
        assert(task->m_scanTimer.m_iDuration == 1000);
        assert(task->m_seekTimer.m_iDuration == 50000);
        assert(task->m_bAchievedSeekEntity == 1);
        assert(g_moveState == 1);
        assert(g_events ==
               std::vector<std::string>({"sequence", "turn",
                                         "stand"}));
        assert(g_turnEntity == Target());
        assert(g_turnA == 0.5f && g_turnB == 0.2f);
        assert(g_standTime == 100);
        for (void* t : g_sequenceTasks)
            std::free(t);
        FreeSub(sub);
        delete task;
    }
    // CreateFirst: no entity -> tired; in vehicle -> leave.
    ResetFakes();
    {
        auto* task = MakeTask<BaseTask>(nullptr);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_tiredTime == 1000);
        FreeSub(sub);
        delete task;
    }
    ResetFakes();
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    {
        auto* task = MakeTask<BaseTask>();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_leaveVehicle == g_vehicle.b);
        assert(g_leaveA == 0 && g_leaveB == 0 && g_leaveC &&
               !g_leaveD);
        FreeSub(sub);
        delete task;
    }
    // CreateFirst surface: far seek -> 903, near -> achieved
    // sequence without face when flag clear.
    ResetFakes();
    SetPos(g_ped.b, 0.0f, 0.0f, 0.0f);
    g_seekPos = CVector(30.0f, 40.0f, 0.0f);
    {
        auto* task = new SurfTask(Target(), 50000, 1000,
                                  1.0f, 2.0f, 2.0f, true,
                                  false);
        task->m_fGoToPointDistance = 10.0f;
        task->m_bTrackingEntity = 1;
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_goToMove == 6);
        assert(g_goToTarget.x == 30.0f);
        assert((Get<uint8>(sub, 0x30) & 8) != 0);
        FreeSub(sub);
        g_seekPos = CVector(0.5f, 0.0f, 0.0f);
        ClearRecords();
        sub = task->CreateFirstSubTask(Ped());
        assert(g_events ==
               std::vector<std::string>({"sequence",
                                         "stand"}));
        for (void* t : g_sequenceTasks)
            std::free(t);
        FreeSub(sub);
        delete task;
    }
    // CreateFirst surface far but go-to distance 0 -> 906.
    ResetFakes();
    g_seekPos = CVector(30.0f, 0.0f, 0.0f);
    {
        auto* task = MakeTask<SurfTask>();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_followMove == 6 && g_followTime == -1 &&
               g_followBlend && !g_followKeep);
        assert(g_followTarget.x == 30.0f);
        FreeSub(sub);
        delete task;
    }
    // CreateNext branches.
    ResetFakes();
    {
        auto* task = MakeTask<BaseTask>(nullptr);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }
    ResetFakes();
    g_subType = 203;
    Put<void*>(g_ped.b, 0x150, g_vehicle.b);
    {
        auto* task = MakeTask<BaseTask>();
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_standTime == 2000 && g_standRadius == 8.0f);
        FreeSub(sub);
        delete task;
    }
    ResetFakes();
    g_subType = 219;
    {
        auto* task = MakeTask<BaseTask>();
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_standTime == -1);
        assert(g_standProcessCalls == 1);
        assert(g_standDtorCalls == 1);
        delete task;
    }
    ResetFakes();
    g_subType = 244;
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    {
        auto* task = MakeTask<BaseTask>();
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_carDriveVehicle == g_vehicle.b);
        assert(g_carDriveLineUp == nullptr);
        assert(!g_carDriveFlag);
        assert(Get<int32>(sub, 0x74) == 2000);
        assert(Get<int32>(sub, 0x78) == 0);
        assert(Get<uint16>(sub, 0x80) == 0);
        FreeSub(sub);
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }
    // CreateNext 906 achieved: face -> 1302 -> nullptr;
    // no face -> turn 920.
    ResetFakes();
    g_subType = 906;
    SetPos(g_ped.b, 0.0f, 0.0f, 0.0f);
    {
        auto* task = MakeTask<BaseTask>();
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(task->m_bAchievedSeekEntity == 1);
        task->m_bFaceEntityWhenDone = 0;
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_turnEntity == Target());
        FreeSub(sub);
        delete task;
    }
    // CreateNext surface far: go-to set -> 903, else 906.
    ResetFakes();
    g_subType = 903;
    g_seekPos = CVector(50.0f, 0.0f, 0.0f);
    {
        auto* task = MakeTask<SurfTask>();
        task->m_fGoToPointDistance = 10.0f;
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_events.back() == "follow");
        FreeSub(sub);
        task->m_fGoToPointDistance = 100.0f;
        sub = task->CreateNextSubTask(Ped());
        assert(g_events.back() == "goto");
        FreeSub(sub);
        delete task;
    }
    ResetFakes();
    g_subType = 999;
    {
        auto* task = MakeTask<BaseTask>();
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(task->CreateSubTask(1302, Ped()) == nullptr);
        assert(task->CreateSubTask(12345, Ped()) == nullptr);
        delete task;
    }
    // Control: other subtask type + speech gate.
    ResetFakes();
    g_subType = 999;
    SetType(g_target.b, 3);
    g_isPlayer = true;
    g_isMember = true;
    Put<void*>(g_player.b, 0x540, g_playerData.b);
    Put<int32>(g_playerData.b, 0x4C, 2);
    Put<int32>(g_ped.b, 0x550, 6);
    Put<uint16>(g_ped.b, 0x30, 5);
    frameStub = 0x3FFB; // +5 wraps gate to 0
    {
        auto* task = MakeTask<BaseTask>();
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_sayCalls == 1 && g_sayId == 0x5B &&
               g_sayVolume == 1.0f);
        assert(g_membershipThis ==
               pedGroupsStub + 2 * 0x4A0 + 0x10);
        frameStub = 1;
        task->ControlSubTask(Ped());
        assert(g_sayCalls == 1);
        delete task;
    }
    // Control: entity null aborts subtask.
    ResetFakes();
    g_subType = 906;
    {
        auto* task = MakeTask<BaseTask>(nullptr);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(g_subAbortCalls == 1);
        assert(g_subAbortPriority == 1);
        delete task;
    }
    // Control: seek timeout -> tired / nullptr / keep.
    ResetFakes();
    g_subType = 903;
    timerStub = 10000;
    {
        auto* task = MakeTask<BaseTask>();
        task->m_seekTimer.m_bIsActive = 1;
        task->m_seekTimer.m_iStartTime = 0;
        task->m_seekTimer.m_iDuration = 5000;
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_tiredTime == 1000);
        FreeSub(sub);
        task->m_bPlayTiredAnim = 0;
        assert(task->ControlSubTask(Ped()) == nullptr);
        g_subAbortResult = false;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }
    // Control scan elapsed 906 -> SetTarget; scan not
    // elapsed -> nothing.
    ResetFakes();
    g_subType = 906;
    timerStub = 10000;
    SetPos(g_ped.b, 0.0f, 0.0f, 0.0f);
    g_seekPos = CVector(3.0f, 4.0f, 0.0f);
    {
        auto* task = MakeTask<SurfTask>();
        task->m_scanTimer.m_bIsActive = 1;
        task->m_scanTimer.m_iStartTime = 9000;
        task->m_scanTimer.m_iDuration = 5000;
        task->ControlSubTask(Ped());
        assert(g_setTargetCalls == 0);
        task->m_scanTimer.m_iDuration = 500;
        task->ControlSubTask(Ped());
        assert(g_setTargetCalls == 1);
        assert(g_setTargetPos.x == 3.0f);
        assert(task->m_scanTimer.m_iStartTime == 10000);
        assert(task->m_scanTimer.m_iDuration == 1000);
        delete task;
    }
    // Control 906 close to go-to distance -> new 903,
    // seek position recomputed.
    ResetFakes();
    g_subType = 906;
    timerStub = 10000;
    g_seekPos = CVector(3.0f, 0.0f, 0.0f);
    {
        auto* task = MakeTask<SurfTask>();
        task->m_fGoToPointDistance = 10.0f;
        task->m_scanTimer.m_bIsActive = 1;
        task->m_scanTimer.m_iStartTime = 0;
        task->m_scanTimer.m_iDuration = 1;
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_events.back() == "goto");
        assert(g_computeCalls == 2);
        FreeSub(sub);
        delete task;
    }
    // Control 903: retarget in place, bit4 blocks, far
    // switches to 906.
    ResetFakes();
    g_subType = 903;
    timerStub = 10000;
    g_seekPos = CVector(3.0f, 0.0f, 1.0f);
    {
        auto* task = MakeTask<SurfTask>();
        task->m_fGoToPointDistance = 10.0f;
        task->m_scanTimer.m_bIsActive = 1;
        task->m_scanTimer.m_iStartTime = 0;
        task->m_scanTimer.m_iDuration = 1;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Get<float>(g_sub.b, 0x1C) == 3.0f);
        assert(Get<float>(g_sub.b, 0x24) == 1.0f);
        assert(Get<float>(g_sub.b, 0x28) == 1.0f);
        assert(Get<float>(g_sub.b, 0x2C) == 2.0f);
        assert((Get<uint8>(g_sub.b, 0x30) & 4) != 0);
        Put<uint8>(g_sub.b, 0x30, 0x10);
        task->m_scanTimer.m_iStartTime = 0;
        g_seekPos = CVector(99.0f, 0.0f, 0.0f);
        task->ControlSubTask(Ped());
        assert(Get<float>(g_sub.b, 0x1C) == 3.0f);
        Put<uint8>(g_sub.b, 0x30, 0);
        task->m_scanTimer.m_iStartTime = 0;
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_events.back() == "follow");
        assert(g_computeCalls >= 2);
        FreeSub(sub);
        delete task;
    }
    // Control attach prelude: detach when no vehicle.
    ResetFakes();
    g_subType = 999;
    SetType(g_target.b, 3);
    g_sameGroup = true;
    Put<void*>(g_ped.b, 0x150, g_vehicle.b);
    {
        auto* task = MakeTask<BaseTask>();
        task->ControlSubTask(Ped());
        assert(g_detachCalls == 1);
        // In water: still detach, no attach attempt.
        Put<uint8>(g_target.b, 0x65, 1);
        Put<void*>(g_target.b, 0x6D8, g_vehicle.b);
        SetType(g_vehicle.b, 2);
        Put<void*>(g_ped.b, 0x6D8, g_vehicle.b);
        task->ControlSubTask(Ped());
        assert(g_detachCalls == 2);
        delete task;
    }
    // Control attach success.
    ResetFakes();
    g_subType = 906;
    SetType(g_target.b, 3);
    g_sameGroup = true;
    SetType(g_vehicle.b, 2);
    Put<int32>(g_vehicle.b, 0x734, 5);
    Put<void*>(g_target.b, 0x6F8, g_vehicle.b);
    Put<void*>(g_ped.b, 0x6D8, g_vehicle.b);
    SetPos(g_vehicle.b, 10.0f, 0.0f, 0.0f);
    SetPos(g_ped.b, 0.0f, 0.0f, 0.0f);
    Put<int8>(g_ped.b, 0x8DC, 2);
    Put<int32>(g_ped.b, 0x730 + 2 * 0x20, 42);
    g_angle = 1.9f;
    {
        auto* task = MakeTask<BaseTask>();
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_subAbortCalls == 1);
        assert(g_attachEntity == g_vehicle.b);
        // point = ped + 0.25 * normal(vehicle-ped) = 0.25;
        // local offset = point - vehicle = -9.75.
        assert(std::fabs(g_attachOffset.x + 9.75f) < 1e-6f);
        assert(g_attachAngle == 1);
        assert(g_attachRadius == 0.2f);
        assert(g_attachWeapon == 42);
        assert(g_standTime == 2000);
        assert(g_matrixDtorCalls == 1);
        FreeSub(sub);
        delete task;
    }
    // Serialize: seek type, task type, entity ref; fence.
    ResetFakes();
    SetType(g_target.b, 2);
    {
        auto* task = MakeTask<BaseTask>();
        task->Serialize();
        assert(g_save.size() == 16);
        assert(ReadSave(0) == 0);
        assert(ReadSave(4) == 907);
        assert(ReadSave(8) == 2);
        assert(ReadSave(12) == 32);
        delete task;
    }
    ResetFakes();
    SetType(g_target.b, 3);
    useDataFenceStub = 1;
    fenceCountStub = 10;
    dataFenceStub = 0x100;
    {
        auto* task = MakeTask<SurfTask>();
        task->Serialize();
        // 4 fenced int32 saves: (2+4) * 4.
        assert(g_save.size() == 24);
        assert(ReadSave(2) == 4);
        assert(ReadSave(8) == 907);
        assert(ReadSave(14) == 3);
        assert(ReadSave(20) == 31);
        assert(fenceCountStub == 14);
        delete task;
    }
    useDataFenceStub = 0;
    ResetFakes();
    SetType(g_target.b, 7);
    {
        auto* task = MakeTask<BaseTask>();
        task->Serialize();
        assert(g_save.size() == 12);
        assert(ReadSave(8) == 7); // no ref for other types
        delete task;
    }
    ResetFakes();
    {
        auto* task = MakeTask<BaseTask>(nullptr);
        task->Serialize();
        assert(g_save.size() == 12);
        assert(ReadSave(8) == 0);
        delete task;
    }
    // CreateTask: pool entity + defaults; ref -1; other
    // type consumes no ref.
    ResetFakes();
    AppendLoad<int32>(3);
    AppendLoad<int32>(77);
    {
        auto* task =
            static_cast<BaseTask*>(BaseTask::CreateTask());
        assert(g_getPedCalls == 1 && g_lastPoolRef == 77);
        assert(task->m_pEntity ==
               reinterpret_cast<CEntity*>(g_poolPed.b));
        assert(task->m_iMaxSeekTime == 50000);
        assert(task->m_fTargetRadius == 1.0f);
        delete task;
    }
    ResetFakes();
    AppendLoad<int32>(2, true);
    AppendLoad<int32>(-1, true);
    useDataFenceStub = 1;
    {
        auto* task =
            static_cast<SurfTask*>(SurfTask::CreateTask());
        assert(g_getVehicleCalls == 0);
        assert(task->m_pEntity == nullptr);
        delete task;
    }
    useDataFenceStub = 0;
    ResetFakes();
    AppendLoad<int32>(9);
    {
        auto* task =
            static_cast<BaseTask*>(BaseTask::CreateTask());
        assert(task->m_pEntity == nullptr);
        assert(g_loadPos == 4);
        delete task;
    }
    std::printf("all seek entity base/surf tests passed\n");
    return 0;
}
