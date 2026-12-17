// Host tests for CTaskComplexSeekEntity<CEntitySeekPos-
// CalculatorFixedPos>, <CEntitySeekPosCalculatorXYOffset>
// and CTaskComplexSeekEntityAnyMeans<CEntitySeekPos-
// CalculatorXYOffset> (source/game/Task/
// TaskSeekEntityFixedXY.cpp). Recording fakes for every
// external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), the
// base-class (CTask/CTaskComplex) and FindPlayerPed helpers
// are strong and live only here. No libc/libm/std::/global
// new/delete stubs; vtable pointers are never asserted (the
// calculator vtable and base typeinfo storage below only
// satisfy the linker, like the other task tests). Reversed
// != verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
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

#include "game/Task/TaskSeekEntityFixedXY.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

Raw g_ped, g_target, g_sub, g_vehicle, g_player, g_playerData,
    g_poolPed, g_poolVehicle, g_poolObject;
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
const void* g_computeThis = nullptr;
const void* g_computePed = nullptr;
const void* g_computeEntity = nullptr;
CVector g_seekPos{100.0f, 0.0f, 0.0f};
void* g_leaveVehicle = nullptr;
int32 g_leaveA = -1, g_leaveB = -1;
bool g_leaveC = false, g_leaveD = true;
int32 g_tiredTime = -1;
int g_standCalls = 0, g_standDtorCalls = 0,
    g_standProcessCalls = 0;
void* g_standSelf = nullptr;
void* g_standProcessSelf = nullptr;
void* g_standDtorSelf = nullptr;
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
void* g_driveVehicle = reinterpret_cast<void*>(1);
CVector g_driveTarget;
float g_driveA = 0, g_driveRadius = 0;
int32 g_driveB = 0, g_driveC = 0, g_driveD = 0;
bool g_sameGroup = false, g_isPlayer = false, g_isMember = false;
const void* g_membershipThis = nullptr;
int g_detachCalls = 0;
void* g_attachEntity = nullptr;
CVector g_attachOffset;
uint16 g_attachAngle = 0;
float g_attachDist = 0;
int32 g_attachWeapon = -1;
int g_sayCalls = 0;
uint16 g_sayId = 0;
uint32 g_sayDelay = 1;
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
    g_angle = 0;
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
using FixedTask = CTaskComplexSeekEntityFixedPos;
using XYTask = CTaskComplexSeekEntityXYOffset;
using AnyTask = CTaskComplexSeekEntityAnyMeansXYOffset;
template <typename Task>
Task* MakeTask(CEntity* target = Target()) {
    auto* task = new Task(target);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
struct TestableFixed : FixedTask {
    using FixedTask::FixedTask;
    using FixedTask::CreateSubTask;
};
struct TestableXY : XYTask {
    using XYTask::XYTask;
    using XYTask::CreateSubTask;
};
void FreeSub(CTask* sub) { std::free(sub); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
__attribute__((weak)) alignas(16) char taskComplexTypeInfo[32]
    asm("_ZTI12CTaskComplex");
__attribute__((weak)) alignas(16) char baseCalcVtable[24]
    asm("_ZTV24CEntitySeekPosCalculator");
__attribute__((weak)) alignas(16) char fixedCalcVtable[24]
    asm("_ZTV32CEntitySeekPosCalculatorFixedPos");
__attribute__((weak)) alignas(16) char xyCalcVtable[24]
    asm("_ZTV32CEntitySeekPosCalculatorXYOffset");
uint8 useDataFenceStub asm("UseDataFence") = 0;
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

// --- strong stubs (base class / not yet reversed) ---------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* mem = std::malloc(size);
    std::memset(mem, 0xA5, size); // allocation garbage
    return mem;
}
void StubTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* ptr) {
    ++g_taskDeletes;
    std::free(ptr);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x08, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimpleTask(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubComplexMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubTaskSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubTaskSerialize(void*) {}
void StubTaskStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubTaskStopTimer(void*, const void*) {}
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return g_player.b; }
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
__attribute__((weak)) void StubFixedCompute(const void*,
                                            const void*,
                                            const void*,
                                            CVector&)
    asm("_ZNK32CEntitySeekPosCalculatorFixedPos20"
        "ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector");
__attribute__((weak)) void StubFixedCompute(const void* self,
                                            const void* ped,
                                            const void* entity,
                                            CVector& out) {
    ++g_computeCalls;
    g_computeThis = self;
    g_computePed = ped;
    g_computeEntity = entity;
    out = g_seekPos;
}
__attribute__((weak)) void StubXYCompute(const void*, const void*,
                                         const void*, CVector&)
    asm("_ZNK32CEntitySeekPosCalculatorXYOffset20"
        "ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector");
__attribute__((weak)) void StubXYCompute(const void* self,
                                         const void* ped,
                                         const void* entity,
                                         CVector& out) {
    ++g_computeCalls;
    g_computeThis = self;
    g_computePed = ped;
    g_computeEntity = entity;
    out = g_seekPos;
}
__attribute__((weak)) void StubStandStill(void*, int32, bool,
                                          bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStill(void* self, int32 time,
                                          bool a, bool b,
                                          float radius) {
    ++g_standCalls;
    g_standSelf = self;
    g_standTime = time;
    g_standA = a;
    g_standB = b;
    g_standRadius = radius;
    g_events.push_back("stand");
}
__attribute__((weak)) bool StubStandProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
__attribute__((weak)) bool StubStandProcess(void* self, void*) {
    ++g_standProcessCalls;
    g_standProcessSelf = self;
    g_events.push_back("standProcess");
    return true;
}
__attribute__((weak)) void StubStandDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
__attribute__((weak)) void StubStandDtor(void* self) {
    ++g_standDtorCalls;
    g_standDtorSelf = self;
    g_events.push_back("standDtor");
}
__attribute__((weak)) void StubTired(void*, int32)
    asm("_ZN16CTaskSimpleTiredC1Ei");
__attribute__((weak)) void StubTired(void*, int32 time) {
    g_tiredTime = time;
    g_events.push_back("tired");
}
__attribute__((weak)) void StubLeaveCar(void*, void*, int32,
                                        int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d) {
    g_leaveVehicle = vehicle;
    g_leaveA = a;
    g_leaveB = b;
    g_leaveC = c;
    g_leaveD = d;
    g_events.push_back("leaveCar");
}
__attribute__((weak)) void StubCarDrive(void*, void*, void*, bool)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDrive(void*, void* vehicle,
                                        void* lineUp, bool flag) {
    g_carDriveVehicle = vehicle;
    g_carDriveLineUp = lineUp;
    g_carDriveFlag = flag;
    g_events.push_back("carDrive");
}
__attribute__((weak)) void StubSequence(void*)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequence(void*) {
    g_events.push_back("sequence");
}
__attribute__((weak)) void StubSequenceAdd(void*, void*)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) void StubSequenceAdd(void*, void* task) {
    g_sequenceTasks.push_back(task);
    g_events.push_back("addTask");
}
__attribute__((weak)) void StubTurn(void*, void*, float, float)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
__attribute__((weak)) void StubTurn(void*, void* entity, float a,
                                    float b) {
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
    g_events.push_back("turn");
}
__attribute__((weak)) void StubGoTo(void*, int32, const CVector&,
                                    float, float, bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
__attribute__((weak)) void StubGoTo(void* self, int32 move,
                                    const CVector& target,
                                    float radius, float slow,
                                    bool a, bool b) {
    g_goToMove = move;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToSlow = slow;
    g_goToA = a;
    g_goToB = b;
    Put<uint8>(self, 0x30, 0xFF);
    g_events.push_back("goTo");
}
__attribute__((weak)) void StubFollow(void*, int32,
                                      const CVector&, float,
                                      float, float, bool, int32,
                                      bool)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
__attribute__((weak)) void StubFollow(void*, int32 move,
                                      const CVector& target,
                                      float radius, float slow,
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
                                         const CVector&, float,
                                         float, float, bool)
    asm("_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPed"
        "RK7CVectorfffb");
__attribute__((weak)) void StubSetTarget(void*, const void*,
                                         const CVector& target,
                                         float radius, float slow,
                                         float thresh, bool force) {
    ++g_setTargetCalls;
    g_setTargetPos = target;
    g_setTargetRadius = radius;
    g_setTargetSlow = slow;
    g_setTargetThresh = thresh;
    g_setTargetForce = force;
    g_events.push_back("setTarget");
}
__attribute__((weak)) void StubDriveToPoint(void*, void*,
                                            const CVector&,
                                            float, int32, int32,
                                            float, int32)
    asm("_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVector"
        "fiifi");
__attribute__((weak)) void StubDriveToPoint(void*, void* vehicle,
                                            const CVector& target,
                                            float a, int32 b,
                                            int32 c, float radius,
                                            int32 d) {
    g_driveVehicle = vehicle;
    g_driveTarget = target;
    g_driveA = a;
    g_driveB = b;
    g_driveC = c;
    g_driveRadius = radius;
    g_driveD = d;
    g_events.push_back("driveToPoint");
}
__attribute__((weak)) void StubSetMoveState(void*, int32)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    g_moveState = state;
}
__attribute__((weak)) bool StubSameGroup(const void*, const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
__attribute__((weak)) bool StubSameGroup(const void*,
                                         const void*) {
    return g_sameGroup;
}
__attribute__((weak)) void StubDetach(void*)
    asm("_ZN4CPed20DettachPedFromEntityEv");
__attribute__((weak)) void StubDetach(void*) {
    ++g_detachCalls;
    g_events.push_back("detach");
}
__attribute__((weak)) bool StubFindZ(CVector*)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
__attribute__((weak)) bool StubFindZ(CVector* point) {
    if (g_findZResult)
        point->z = g_findZZ;
    return g_findZResult;
}
__attribute__((weak)) void StubInvert(const void*, void*)
    asm("_Z6InvertRK7CMatrixRS_");
__attribute__((weak)) void StubInvert(const void* matrix,
                                      void* out) {
    g_invertMatrix = matrix;
    std::memset(out, 0, 0x40);
    Put<float>(out, 0x00, 1.0f);
    Put<float>(out, 0x14, 1.0f);
    Put<float>(out, 0x28, 1.0f);
}
__attribute__((weak)) void StubMatrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void StubMatrixDtor(void*) {
    ++g_matrixDtorCalls;
}
__attribute__((weak)) float StubAngle(float, float, float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngle(float, float, float,
                                      float) {
    return g_angle;
}
__attribute__((weak)) float StubLimitAngle(float)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitAngle(float angle) {
    return angle;
}
__attribute__((weak)) void StubAttach(void*, void*, CVector,
                                      uint16, float, int32)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf"
        "11eWeaponType");
__attribute__((weak)) void StubAttach(void*, void* entity,
                                      CVector offset,
                                      uint16 angle, float dist,
                                      int32 weapon) {
    g_attachEntity = entity;
    g_attachOffset = offset;
    g_attachAngle = angle;
    g_attachDist = dist;
    g_attachWeapon = weapon;
    g_events.push_back("attach");
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) bool StubIsMember(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
__attribute__((weak)) bool StubIsMember(const void* self,
                                        const void*) {
    g_membershipThis = self;
    return g_isMember;
}
__attribute__((weak)) void StubSay(void*, uint16, uint32, float,
                                   uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32 delay,
                                   float volume, uint8, uint8,
                                   uint8) {
    ++g_sayCalls;
    g_sayId = id;
    g_sayDelay = delay;
    g_sayVolume = volume;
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
__attribute__((weak)) int32 StubGetPedRef(void*) { return 111; }
__attribute__((weak)) int32 StubGetVehicleRef(void*)
    asm("_ZN6CPools13GetVehicleRefEP8CVehicle");
__attribute__((weak)) int32 StubGetVehicleRef(void*) {
    return 222;
}
__attribute__((weak)) int32 StubGetObjectRef(void*)
    asm("_ZN6CPools12GetObjectRefEP7CObject");
__attribute__((weak)) int32 StubGetObjectRef(void*) {
    return 333;
}
__attribute__((weak)) void StubAddFence() asm("_Z12AddDataFencev");
__attribute__((weak)) void StubAddFence() {
    const uint16 fence = 0x1234;
    const uint8* p = reinterpret_cast<const uint8*>(&fence);
    g_save.insert(g_save.end(), p, p + 2);
}
__attribute__((weak)) void StubSave(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void*, int32)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
__attribute__((weak)) void StubNormalise(CVector* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* self) {
    const float mag = std::sqrt(self->x * self->x +
                                self->y * self->y +
                                self->z * self->z);
    if (mag <= 0.0f) {
        self->x = 1.0f;
        return;
    }
    self->x /= mag;
    self->y /= mag;
    self->z /= mag;
}
__attribute__((weak)) void StubFromMultiply3X3(CVector* self,
                                               const void* matrix,
                                               const CVector& vec)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");
__attribute__((weak)) void StubFromMultiply3X3(
    CVector* self, const void* matrix, const CVector& vec) {
    const CVector right(Get<float>(matrix, 0x00),
                        Get<float>(matrix, 0x04),
                        Get<float>(matrix, 0x08));
    const CVector forward(Get<float>(matrix, 0x10),
                          Get<float>(matrix, 0x14),
                          Get<float>(matrix, 0x18));
    const CVector up(Get<float>(matrix, 0x20),
                     Get<float>(matrix, 0x24),
                     Get<float>(matrix, 0x28));
    *self = CVector(right.x * vec.x + forward.x * vec.y +
                        up.x * vec.z,
                    right.y * vec.x + forward.y * vec.y +
                        up.y * vec.z,
                    right.z * vec.x + forward.z * vec.y +
                        up.z * vec.z);
}
} // extern "C"

int main() {
    // --- ctor defaults / layout / quirks --------------------
    ResetFakes();
    timerStub = 5000;
    {
        auto* task = MakeTask<FixedTask>();
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x70);
        assert(task->m_pEntity == Target());
        assert(task->m_iMaxSeekTime == 50000);
        assert(task->m_iPeriod == 1000);
        assert(Near(task->m_fTargetRadius, 1.0f));
        assert(Near(task->m_fSlowDownDistance, 2.0f));
        assert(Near(task->m_fGoToPointDistance, 0.0f));
        assert(Near(task->m_fFollowNodeThresholdHeightChange,
                    2.0f));
        assert(task->m_iMoveState == 6);
        assert(task->m_bPlayTiredAnim == 1);
        assert(task->m_bFaceEntityWhenDone == 1);
        assert(task->m_bAchievedSeekEntity == 0);
        assert(task->m_bTrackingEntity == 0);
        // High nibble keeps allocation garbage (0xA5 & 0xF0).
        assert(Get<uint8>(task, 0x6C) == 0xA3);
        // Timer pad bytes untouched.
        assert(Get<uint8>(task, 0x42) == 0xA5);
        assert(Get<uint8>(task, 0x4E) == 0xA5);
        assert(task->m_scanTimer.m_bIsActive == 0);
        assert(task->m_seekTimer.m_bIsStopped == 0);
        assert(Near(task->m_entitySeekPosCalculator.m_vecPos.x,
                    0.0f));
        assert(g_registered.size() == 1 &&
               g_registered[0].first == g_target.b &&
               g_registered[0].second ==
                   reinterpret_cast<void**>(&task->m_pEntity));
        assert(task->GetTaskType() == 907);
        assert(task->GetSeekEntity() == Target());
        delete task;
        assert(g_cleaned.size() == 1);
        assert(g_taskDeletes == 1);
    }
    ResetFakes();
    {
        auto* task = new XYTask(nullptr, 10, 20, 3.0f, 4.0f,
                                5.0f, 0, 0);
        assert(g_registered.empty());
        assert(task->m_iMaxSeekTime == 10 &&
               task->m_iPeriod == 20);
        assert(Near(task->m_fTargetRadius, 3.0f));
        assert(Get<uint8>(task, 0x6C) == 0xA0);
        delete task;
        assert(g_cleaned.empty());
    }
    // Accessors.
    ResetFakes();
    {
        auto* task = MakeTask<XYTask>();
        task->SetTargetRadius(9.0f);
        assert(Near(task->m_fTargetRadius, 9.0f));
        task->SetMoveState(7);
        assert(task->m_iMoveState == 7);
        task->SetMaximumMoveState(5);
        assert(task->m_iMoveState == 5);
        task->SetGoToPointDistance(12.0f);
        assert(Near(task->m_fGoToPointDistance, 12.0f));
        assert(Near(task->GetSlowDownDistance(), 2.0f));
        assert(!task->AchievedSeekEntity());
        task->m_bAchievedSeekEntity = 1;
        assert(task->AchievedSeekEntity());
        CEntitySeekPosCalculatorXYOffset calc;
        calc.m_vOffset = CVector(1.0f, 2.0f, 3.0f);
        task->SetEntitySeekPosCalculator(calc);
        assert(Near(task->GetEntitySeekPosCalculator()
                        ->m_vOffset.z,
                    3.0f));
        delete task;
    }
    // --- Clone ----------------------------------------------
    ResetFakes();
    {
        auto* task = MakeTask<FixedTask>();
        task->m_iMaxSeekTime = 123;
        task->m_iPeriod = 45;
        task->m_fTargetRadius = 6.0f;
        task->m_fSlowDownDistance = 7.0f;
        task->m_fGoToPointDistance = 8.0f;
        task->m_fFollowNodeThresholdHeightChange = 9.0f;
        task->m_iMoveState = 4;
        task->m_bPlayTiredAnim = 0;
        task->m_bFaceEntityWhenDone = 0;
        task->m_bAchievedSeekEntity = 1;
        task->m_bTrackingEntity = 1;
        task->m_entitySeekPosCalculator.m_vecPos =
            CVector(1.0f, 2.0f, 3.0f);
        ClearRecords();
        auto* clone = static_cast<FixedTask*>(task->Clone());
        assert(clone != task);
        assert(clone->m_pEntity == Target());
        assert(clone->m_iMaxSeekTime == 123);
        assert(clone->m_iPeriod == 45);
        assert(Near(clone->m_fTargetRadius, 6.0f));
        assert(Near(clone->m_fGoToPointDistance, 8.0f));
        assert(clone->m_iMoveState == 4);
        assert(clone->m_bPlayTiredAnim == 0);
        assert(clone->m_bFaceEntityWhenDone == 1); // forced
        assert(clone->m_bAchievedSeekEntity == 0);
        assert(clone->m_bTrackingEntity == 1);
        assert(Near(clone->m_entitySeekPosCalculator.m_vecPos.y,
                    2.0f));
        assert(g_registered.size() == 1);
        delete clone;
        delete task;
    }
    // --- MakeAbortable --------------------------------------
    ResetFakes();
    timerStub = 10000;
    {
        auto* task = MakeTask<XYTask>();
        task->m_seekTimer.m_bIsStopped = 1;
        assert(task->MakeAbortable(Ped(), 0, nullptr));
        assert(task->m_iMaxSeekTime == -1);
        assert(task->m_seekTimer.m_iStartTime == 10000);
        assert(task->m_seekTimer.m_iDuration == -1);
        assert(task->m_seekTimer.m_bIsActive == 1);
        assert(task->m_seekTimer.m_bIsStopped == 1); // quirk
        assert(task->m_scanTimer.m_iStartTime == 10000);
        assert(task->m_scanTimer.m_iDuration == 0);
        assert(g_subAbortPriority == 0);
        g_subAbortResult = false;
        task->m_scanTimer.m_iStartTime = 1;
        assert(!task->MakeAbortable(Ped(), 2, nullptr));
        assert(task->m_scanTimer.m_iStartTime == 1);
        delete task;
    }
    // --- Serialize / CreateTask -----------------------------
    ResetFakes();
    useDataFenceStub = 0;
    {
        auto* task = MakeTask<FixedTask>();
        SetType(g_target.b, 3);
        task->Serialize();
        assert(g_save.size() == 16);
        assert(ReadSave(0) == 7);   // FixedPos seek type
        assert(ReadSave(4) == 907);
        assert(ReadSave(8) == 3);
        assert(ReadSave(12) == 111);
        ClearRecords();
        SetType(g_target.b, 2);
        task->Serialize();
        assert(ReadSave(8) == 2 && ReadSave(12) == 222);
        ClearRecords();
        SetType(g_target.b, 4);
        task->Serialize();
        assert(ReadSave(8) == 4 && ReadSave(12) == 333);
        ClearRecords();
        SetType(g_target.b, 1); // no reference saved
        task->Serialize();
        assert(g_save.size() == 12 && ReadSave(8) == 1);
        delete task;
        auto* nullTask = MakeTask<XYTask>(nullptr);
        ClearRecords();
        nullTask->Serialize();
        assert(g_save.size() == 12);
        assert(ReadSave(0) == 3); // XYOffset seek type
        assert(ReadSave(8) == 0);
        delete nullTask;
    }
    ResetFakes();
    useDataFenceStub = 1;
    {
        auto* task = MakeTask<XYTask>();
        SetType(g_target.b, 3);
        task->Serialize();
        // Fence uint16 before each int32.
        assert(g_save.size() == 24);
        assert(ReadSave(2) == 3 && ReadSave(8) == 907);
        delete task;
    }
    useDataFenceStub = 0;
    ResetFakes();
    {
        AppendLoad<int32>(3);
        AppendLoad<int32>(42);
        auto* task = static_cast<FixedTask*>(
            FixedTask::CreateTask());
        assert(g_getPedCalls == 1 && g_lastPoolRef == 42);
        assert(task->m_pEntity ==
               reinterpret_cast<CEntity*>(g_poolPed.b));
        assert(task->m_iMaxSeekTime == 50000); // defaults
        assert(task->m_iMoveState == 6);
        delete task;
        ClearRecords();
        AppendLoad<int32>(2);
        AppendLoad<int32>(-1);
        auto* task2 =
            static_cast<XYTask*>(XYTask::CreateTask());
        assert(g_getVehicleCalls == 0);
        assert(task2->m_pEntity == nullptr);
        delete task2;
        ClearRecords();
        AppendLoad<int32>(9); // no reference follows
        auto* task3 =
            static_cast<XYTask*>(XYTask::CreateTask());
        assert(task3->m_pEntity == nullptr);
        assert(g_loadPos == 4);
        delete task3;
    }
    // --- CreateNextSubTask ----------------------------------
    ResetFakes();
    SetPos(g_ped.b, 0, 0, 0);
    {
        auto* task = MakeTask<XYTask>(nullptr);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }
    ResetFakes();
    SetPos(g_ped.b, 0, 0, 0);
    {
        auto* task = MakeTask<XYTask>();
        g_subType = 203;
        Put<void*>(g_ped.b, 0x150, g_vehicle.b);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_standCalls == 1 && g_standTime == 2000);
        assert(Near(g_standRadius, 8.0f));
        FreeSub(sub);
        // No attach entity: falls back to CreateFirstSubTask.
        Put<void*>(g_ped.b, 0x150, nullptr);
        g_seekPos = CVector(100.0f, 0, 0);
        ClearRecords();
        sub = task->CreateNextSubTask(Ped());
        assert(g_followMove == 6);
        FreeSub(sub);
        // 219: stack stand-still processed, then nullptr.
        g_subType = 219;
        ClearRecords();
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_standCalls == 1 && g_standTime == -1);
        assert(g_standProcessCalls == 1);
        assert(g_standDtorCalls == 1);
        assert(g_standSelf == g_standProcessSelf);
        assert(g_standSelf == g_standDtorSelf);
        // 704: in-vehicle flag blocks, else CarDriveTimed.
        g_subType = 704;
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        Put<uint8>(g_ped.b, 0x585, 0);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        ClearRecords();
        sub = task->CreateNextSubTask(Ped());
        assert(g_carDriveVehicle == g_vehicle.b);
        assert(g_carDriveLineUp == nullptr);
        assert(!g_carDriveFlag);
        assert(Get<int32>(sub, 0x74) == 2000);
        assert(Get<uint64>(sub, 0x78) == 0);
        assert(Get<uint16>(sub, 0x80) == 0);
        assert(Get<uint8>(sub, 0x82) == 0xA5); // pad quirk
        FreeSub(sub);
        // 903/906 achieved, face on -> 920, face off -> 1302.
        g_subType = 906;
        g_seekPos = CVector(0.5f, 0, 0);
        ClearRecords();
        sub = task->CreateNextSubTask(Ped());
        assert(task->m_bAchievedSeekEntity == 1);
        assert(g_turnEntity == g_target.b);
        FreeSub(sub);
        task->m_bFaceEntityWhenDone = 0;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        // Go-to distance -> 903, far -> 906.
        task->m_fGoToPointDistance = 10.0f;
        g_seekPos = CVector(5.0f, 0, 0);
        ClearRecords();
        sub = task->CreateNextSubTask(Ped());
        assert(g_goToMove == 6);
        FreeSub(sub);
        g_seekPos = CVector(50.0f, 0, 0);
        ClearRecords();
        sub = task->CreateNextSubTask(Ped());
        assert(g_followMove == 6);
        FreeSub(sub);
        g_subType = 999;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }
    // --- CreateFirstSubTask ---------------------------------
    ResetFakes();
    timerStub = 20000;
    SetPos(g_ped.b, 0, 0, 0);
    {
        auto* task = MakeTask<FixedTask>(nullptr);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_tiredTime == 1000);
        assert(task->m_scanTimer.m_iStartTime == 20000);
        assert(task->m_scanTimer.m_iDuration == 1000);
        assert(task->m_seekTimer.m_iDuration == 50000);
        FreeSub(sub);
        delete task;
        auto* task2 = MakeTask<FixedTask>();
        task2->m_iMaxSeekTime = -1;
        task2->m_seekTimer.m_iDuration = 777;
        Put<uint8>(g_ped.b, 0x585, 1);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        ClearRecords();
        sub = task2->CreateFirstSubTask(Ped());
        assert(g_leaveVehicle == g_vehicle.b);
        assert(g_leaveC && !g_leaveD);
        assert(task2->m_seekTimer.m_iDuration == 777);
        FreeSub(sub);
        // Achieved: sequence with turn + stand, move state 1.
        Put<uint8>(g_ped.b, 0x585, 0);
        g_seekPos = CVector(0.5f, 0, 0);
        ClearRecords();
        sub = task2->CreateFirstSubTask(Ped());
        assert(task2->m_bAchievedSeekEntity == 1);
        assert(g_moveState == 1);
        assert(g_sequenceTasks.size() == 2);
        assert(g_turnEntity == g_target.b);
        assert(g_standTime == 100);
        for (void* t : g_sequenceTasks)
            std::free(t);
        FreeSub(sub);
        // Face off: sequence has only the stand-still.
        task2->m_bFaceEntityWhenDone = 0;
        ClearRecords();
        sub = task2->CreateFirstSubTask(Ped());
        assert(g_sequenceTasks.size() == 1);
        for (void* t : g_sequenceTasks)
            std::free(t);
        FreeSub(sub);
        delete task2;
    }
    // --- CreateSubTask --------------------------------------
    ResetFakes();
    SetPos(g_ped.b, 0, 0, 0);
    {
        auto* task = new TestableXY(Target());
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task->m_bTrackingEntity = 1;
        g_seekPos = CVector(3.0f, 4.0f, 5.0f);
        CTask* sub = task->CreateSubTask(903, Ped());
        assert(g_goToMove == 6);
        assert(Near(g_goToTarget.y, 4.0f));
        assert(Near(g_goToRadius, 1.0f));
        assert(Near(g_goToSlow, 2.0f));
        // Tracking bit copied, other flag bits preserved.
        assert(Get<uint8>(sub, 0x30) == 0xFF);
        task->m_bTrackingEntity = 0;
        FreeSub(sub);
        sub = task->CreateSubTask(903, Ped());
        assert(Get<uint8>(sub, 0x30) == 0xF7);
        FreeSub(sub);
        ClearRecords();
        sub = task->CreateSubTask(906, Ped());
        assert(g_followMove == 6 && g_followTime == -1);
        assert(!g_followKeep && g_followBlend);
        assert(Near(g_followThresh, 2.0f));
        FreeSub(sub);
        sub = task->CreateSubTask(920, Ped());
        assert(Near(g_turnA, 0.5f) && Near(g_turnB, 0.2f));
        FreeSub(sub);
        assert(task->CreateSubTask(1302, Ped()) == nullptr);
        assert(task->CreateSubTask(12345, Ped()) == nullptr);
        delete task;
    }
    // --- ControlSubTask: timers / switching -----------------
    ResetFakes();
    timerStub = 30000;
    SetPos(g_ped.b, 0, 0, 0);
    {
        auto* task = MakeTask<XYTask>();
        g_subType = 999; // keep subtask
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        // Null entity: abort decides.
        auto* nullTask = MakeTask<XYTask>(nullptr);
        g_subType = 906;
        g_subAbortResult = true;
        assert(nullTask->ControlSubTask(Ped()) == nullptr);
        g_subAbortResult = false;
        assert(nullTask->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        delete nullTask;
        g_subType = 906;
        g_subAbortResult = true;
        // Seek timer out of time, tired anim on.
        task->m_seekTimer.m_bIsActive = 1;
        task->m_seekTimer.m_iStartTime = 0;
        task->m_seekTimer.m_iDuration = 1000;
        ClearRecords();
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_tiredTime == 1000);
        FreeSub(sub);
        // Tired off -> nullptr; abort fail -> keep.
        task->m_bPlayTiredAnim = 0;
        assert(task->ControlSubTask(Ped()) == nullptr);
        g_subAbortResult = false;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        g_subAbortResult = true;
        task->m_seekTimer.m_bIsActive = 0;
        // Scan not due -> keep.
        task->m_scanTimer.m_bIsActive = 1;
        task->m_scanTimer.m_iStartTime = 30000;
        task->m_scanTimer.m_iDuration = 1000;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        // Scan due, 906 far: SetTarget in place.
        task->m_scanTimer.m_iStartTime = 0;
        g_seekPos = CVector(50.0f, 0, 0);
        ClearRecords();
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_setTargetCalls == 1);
        assert(Near(g_setTargetPos.x, 50.0f));
        assert(task->m_scanTimer.m_iStartTime == 30000);
        // Scan due, 906 within goTo-1: switch to 903.
        task->m_fGoToPointDistance = 10.0f;
        task->m_scanTimer.m_iStartTime = 0;
        g_seekPos = CVector(5.0f, 0, 0);
        ClearRecords();
        sub = task->ControlSubTask(Ped());
        assert(g_goToMove == 6);
        FreeSub(sub);
        // 903 far beyond goTo+1: switch to 906.
        g_subType = 903;
        task->m_scanTimer.m_iStartTime = 0;
        g_seekPos = CVector(50.0f, 0, 0);
        ClearRecords();
        sub = task->ControlSubTask(Ped());
        assert(g_followMove == 6);
        FreeSub(sub);
        // 903 near: retarget in place.
        task->m_scanTimer.m_iStartTime = 0;
        g_seekPos = CVector(5.0f, 6.0f, 7.0f);
        std::memset(g_sub.b + 0x18, 0, 0x20);
        Put<void*>(g_sub.b, 0, g_subVtable);
        ClearRecords();
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Near(Get<float>(g_sub.b, 0x1C), 5.0f));
        assert(Near(Get<float>(g_sub.b, 0x24), 7.0f));
        assert(Near(Get<float>(g_sub.b, 0x28), 1.0f));
        assert(Get<uint8>(g_sub.b, 0x30) & 0x4);
        // Unchanged target: no flag write.
        Put<uint8>(g_sub.b, 0x30, 0);
        task->m_scanTimer.m_iStartTime = 0;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Get<uint8>(g_sub.b, 0x30) == 0);
        // Bit4 blocks the 903->906 switch.
        Put<uint8>(g_sub.b, 0x30, 0x10);
        task->m_scanTimer.m_iStartTime = 0;
        g_seekPos = CVector(50.0f, 0, 0);
        ClearRecords();
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_events.empty());
        delete task;
    }
    // --- ControlSubTask: attach / detach / say --------------
    ResetFakes();
    timerStub = 40000;
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_target.b, 4.0f, 0, 0);
    SetType(g_target.b, 3);
    SetType(g_vehicle.b, 2);
    Put<int32>(g_vehicle.b, 0x734, 5);
    {
        auto* task = MakeTask<XYTask>();
        g_subType = 906;
        g_sameGroup = true;
        Put<void*>(g_target.b, 0x6D8, g_vehicle.b);
        Put<void*>(g_ped.b, 0x6F8, g_vehicle.b);
        Put<int8>(g_ped.b, 0x8DC, 2);
        Put<int32>(g_ped.b, 0x730 + 2 * 0x20, 38);
        g_angle = 1.9f;
        g_findZResult = true;
        g_findZZ = 2.0f;
        ClearRecords();
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_attachEntity == g_target.b);
        // delta (4,0,0), offset x = 4-0.25, target x = 0.25,
        // attach offset x = 0.25-4, z from FindZ.
        assert(Near(g_attachOffset.x, -3.75f));
        assert(Near(g_attachOffset.z, 2.0f));
        assert(g_attachAngle == 1);
        assert(Near(g_attachDist, 0.2f));
        assert(g_attachWeapon == 38);
        assert(g_standTime == 2000);
        assert(g_matrixDtorCalls == 1);
        FreeSub(sub);
        // Vehicle type != 5: detach instead.
        Put<int32>(g_vehicle.b, 0x734, 0);
        Put<void*>(g_ped.b, 0x150, g_vehicle.b);
        ClearRecords();
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_detachCalls == 1);
        // Say: player target, group member, move state 6,
        // frame counter aligned with the random seed.
        Put<int32>(g_vehicle.b, 0x734, 5);
        g_sameGroup = false;
        g_isPlayer = true;
        g_isMember = true;
        Put<void*>(g_player.b, 0x540, g_playerData.b);
        Put<int32>(g_playerData.b, 0x4C, 2);
        Put<int32>(g_ped.b, 0x550, 6);
        Put<uint16>(g_ped.b, 0x30, 100);
        frameStub = 0x4000 - 100;
        g_subType = 999;
        ClearRecords();
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_sayCalls == 1 && g_sayId == 91);
        assert(Near(g_sayVolume, 1.0f));
        assert(g_membershipThis ==
               pedGroupsStub + 2 * 0x4A0 + 0x10);
        frameStub = 1;
        ClearRecords();
        task->ControlSubTask(Ped());
        assert(g_sayCalls == 0);
        delete task;
    }
    // --- AnyMeans -------------------------------------------
    ResetFakes();
    timerStub = 50000;
    SetPos(g_ped.b, 0, 0, 0);
    {
        auto* task = MakeTask<AnyTask>();
        assert(task->GetTaskType() == 922);
        assert(task->m_iPeriod == 1000);
        assert(Near(task->m_fTargetRadius, 8.0f));
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        task->m_iPeriod = 55;
        task->m_fTargetRadius = 66.0f;
        task->m_entitySeekPosCalculator.m_vOffset =
            CVector(1.0f, 2.0f, 3.0f);
        ClearRecords();
        auto* clone = static_cast<AnyTask*>(task->Clone());
        assert(clone->m_iPeriod == 1000); // reset quirk
        assert(Near(clone->m_fTargetRadius, 8.0f));
        assert(Near(clone->m_entitySeekPosCalculator.m_vOffset.y,
                    2.0f));
        delete clone;
        // CreateFirst: drive to point, scan timer started.
        g_seekPos = CVector(7.0f, 8.0f, 9.0f);
        ClearRecords();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_driveVehicle == nullptr);
        assert(Near(g_driveTarget.x, 7.0f));
        assert(Near(g_driveA, 30.0f));
        assert(g_driveB == 0 && g_driveC == -1 &&
               g_driveD == 0);
        assert(Near(g_driveRadius, 66.0f));
        assert(task->m_scanTimer.m_iStartTime == 50000);
        assert(task->m_scanTimer.m_iDuration == 55);
        FreeSub(sub);
        // Control: not due keeps, due retargets subtask.
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        task->m_scanTimer.m_iStartTime = 0;
        g_seekPos = CVector(1.0f, 2.0f, 3.0f);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Near(Get<float>(g_sub.b, 0x34), 1.0f));
        assert(Near(Get<float>(g_sub.b, 0x3C), 3.0f));
        assert(task->m_scanTimer.m_iStartTime == 50000);
        delete task;
        // Null entity: leave any car.
        auto* nullTask = MakeTask<AnyTask>(nullptr);
        ClearRecords();
        sub = nullTask->ControlSubTask(Ped());
        assert(Get<int32>(sub, 0x18) == 0);
        assert(Get<int16>(sub, 0x1C) == 1);
        assert(Get<uint8>(sub, 0x1E) == 0xA5); // pad quirk
        FreeSub(sub);
        delete nullTask;
    }

    std::printf("test_task_seek_entity_fixed_xy: OK\n");
    return 0;
}
