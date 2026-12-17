// Host tests for CTaskComplexSeekEntity<
// CEntitySeekPosCalculatorVehicleId> and <
// CEntitySeekPosCalculatorDriving>
// (source/game/Task/TaskSeekEntityVehDrv.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak, FindPlayerPed (not yet reversed) is
// strong and lives only here. No libc/libm/std::/vtable/
// typeinfo stubs (compile with -fno-rtti; the timed
// car-drive vtable is a weak extern in the .cpp and stays
// null here) and no vptr asserts. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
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

#include "game/Task/TaskSeekEntityVehDrv.h"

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

Raw g_ped, g_entity, g_sub, g_vehicle, g_attached, g_player,
    g_playerInfo, g_poolPed, g_poolVehicle, g_poolObject;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbortResult = true;
int g_subAbortCalls = 0;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;

std::vector<void*> g_allocs;
std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0;
std::vector<std::pair<void*, void**>> g_registered, g_cleaned;
CVector g_seekPos;
int g_computeCalls = 0;
const void* g_computeThis = nullptr;
const void* g_computePed = nullptr;
const void* g_computeEntity = nullptr;
struct CtorRecord {
    std::string name;
    void* self = nullptr;
    void* ptr = nullptr;
    int32 i1 = 0, i2 = 0;
    float f1 = 0, f2 = 0, f3 = 0;
    bool b1 = false, b2 = false;
    CVector vec;
};
std::vector<CtorRecord> g_ctors;
std::vector<std::pair<void*, void*>> g_sequenceAdds;
int g_standDtorCalls = 0, g_standProcessCalls = 0;
void* g_standProcessSelf = nullptr;
int g_setTargetCalls = 0;
void* g_setTargetSelf = nullptr;
const void* g_setTargetPed = nullptr;
CVector g_setTargetPos;
float g_setTargetF[3] = {0, 0, 0};
bool g_setTargetForce = true;
int g_setMoveStateCalls = 0;
int32 g_setMoveStateValue = -1;
bool g_sameGroup = false;
int g_dettachCalls = 0;
int g_attachCalls = 0;
void* g_attachEntity = nullptr;
CVector g_attachOffset;
uint16 g_attachDir = 0;
float g_attachAngle = 0;
int32 g_attachWeapon = -1;
bool g_findZResult = false;
CVector g_findZWrite;
int g_invertCalls = 0;
const void* g_invertMatrix = nullptr;
CVector g_fromMultiplyResult;
float g_angleResult = 0.5f;
int g_matrixDtorCalls = 0;
bool g_isPlayer = false;
bool g_isMember = false;
const void* g_memberMembership = nullptr;
int g_sayCalls = 0;
uint16 g_sayEvent = 0;
float g_sayVolume = 0;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;
int g_getPedCalls = 0, g_getVehicleCalls = 0,
    g_getObjectCalls = 0;
int32 g_lastPoolRef = -1;

void FreeAllocs() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
}
void ClearRecords() {
    g_allocSizes.clear();
    g_registered.clear();
    g_cleaned.clear();
    g_computeCalls = 0;
    g_ctors.clear();
    g_sequenceAdds.clear();
    g_standDtorCalls = g_standProcessCalls = 0;
    g_setTargetCalls = 0;
    g_setMoveStateCalls = 0;
    g_dettachCalls = g_attachCalls = 0;
    g_invertCalls = g_matrixDtorCalls = 0;
    g_sayCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_getPedCalls = g_getVehicleCalls = g_getObjectCalls = 0;
    g_taskDeletes = 0;
    g_subAbortCalls = 0;
}
void ResetFakes() {
    FreeAllocs();
    ClearRecords();
    for (Raw* r : {&g_ped, &g_entity, &g_sub, &g_vehicle,
                   &g_attached, &g_player, &g_playerInfo,
                   &g_poolPed, &g_poolVehicle, &g_poolObject})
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
            return g_subAbortResult;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 999;
    g_subAbortResult = true;
    g_seekPos = CVector(0, 0, 0);
    g_sameGroup = false;
    g_findZResult = false;
    g_isPlayer = false;
    g_isMember = false;
    g_angleResult = 0.5f;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
void SetPos(void* entity, float x, float y, float z) {
    Put<void*>(entity, 0x18, nullptr);
    Put<float>(entity, 0x08, x);
    Put<float>(entity, 0x0C, y);
    Put<float>(entity, 0x10, z);
}
void SetType(void* entity, uint8 type) {
    Put<uint8>(entity, 0x5A, type);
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
template <typename T>
T ReadSave(std::size_t pos) {
    T value;
    std::memcpy(&value, g_save.data() + pos, sizeof(T));
    return value;
}
const CtorRecord* FindCtor(const char* name) {
    for (const auto& r : g_ctors)
        if (r.name == name)
            return &r;
    return nullptr;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFenceStub asm("UseDataFence") = 0;
uint16 dataFenceStub asm("DataFence") = 0;
int32 saveFenceCountStub asm("currentSaveFenceCount") = 0;
int32 timeStub asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
uint32 frameStub asm("_ZN6CTimer14m_FrameCounterE") = 0;
char pedGroupsStub[0x10000] asm("_ZN10CPedGroups9ms_groupsE");
float headingFracStub asm(
    "_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRate"
    "FracE") = 0.11f;
float headingTolStub asm(
    "_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
    0.22f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
#define WEAK __attribute__((weak))
extern "C" {
WEAK void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
WEAK void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison untouched bytes
    g_allocs.push_back(p);
    return p;
}
WEAK void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
WEAK void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    for (auto it = g_allocs.begin(); it != g_allocs.end(); ++it)
        if (*it == p) {
            g_allocs.erase(it);
            break;
        }
    std::free(p);
}
WEAK void StubTaskComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
WEAK void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
WEAK void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
WEAK void StubTaskComplexDtor(void*) {}
WEAK void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
WEAK void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
WEAK bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
WEAK bool StubIsSimple(const void*) { return false; }
WEAK bool StubBaseAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
WEAK bool StubBaseAbortable(void*, void*, int32, const void*) {
    return true;
}
WEAK void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
WEAK void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
WEAK void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
WEAK void StubStopTimer(void*, const void*) {}
WEAK void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void StubRegister(void* entity, void** ref) {
    g_registered.emplace_back(entity, ref);
}
WEAK void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK void StubCleanup(void* entity, void** ref) {
    g_cleaned.emplace_back(entity, ref);
}
WEAK void StubStandStillCtor(void* self, int32 time, bool a,
                             bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
WEAK void StubStandStillCtor(void* self, int32 time, bool a,
                             bool b, float radius) {
    CtorRecord r;
    r.name = "stand";
    r.self = self;
    r.i1 = time;
    r.b1 = a;
    r.b2 = b;
    r.f1 = radius;
    g_ctors.push_back(r);
}
WEAK void StubStandStillDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
WEAK void StubStandStillDtor(void*) { ++g_standDtorCalls; }
WEAK bool StubStandStillProcess(void* self, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
WEAK bool StubStandStillProcess(void* self, void*) {
    ++g_standProcessCalls;
    g_standProcessSelf = self;
    return true;
}
WEAK void StubTiredCtor(void* self, int32 time)
    asm("_ZN16CTaskSimpleTiredC1Ei");
WEAK void StubTiredCtor(void* self, int32 time) {
    CtorRecord r;
    r.name = "tired";
    r.self = self;
    r.i1 = time;
    g_ctors.push_back(r);
}
WEAK void StubLeaveCarCtor(void* self, void* vehicle, int32 a,
                           int32 b, bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
WEAK void StubLeaveCarCtor(void* self, void* vehicle, int32 a,
                           int32 b, bool c, bool d) {
    CtorRecord r;
    r.name = "leavecar";
    r.self = self;
    r.ptr = vehicle;
    r.i1 = a;
    r.i2 = b;
    r.b1 = c;
    r.b2 = d;
    g_ctors.push_back(r);
}
WEAK void StubCarDriveCtor(void* self, void* vehicle,
                           void* lineUp, bool a)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtility"
        "LineUpPedWithCarb");
WEAK void StubCarDriveCtor(void* self, void* vehicle,
                           void* lineUp, bool a) {
    CtorRecord r;
    r.name = "cardrive";
    r.self = self;
    r.ptr = vehicle;
    r.i1 = lineUp ? 1 : 0;
    r.b1 = a;
    g_ctors.push_back(r);
}
WEAK void StubGoToCtor(void* self, int32 moveState,
                       const CVector& target, float radius,
                       float slow, bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
WEAK void StubGoToCtor(void* self, int32 moveState,
                       const CVector& target, float radius,
                       float slow, bool a, bool b) {
    CtorRecord r;
    r.name = "goto";
    r.self = self;
    r.i1 = moveState;
    r.vec = target;
    r.f1 = radius;
    r.f2 = slow;
    r.b1 = a;
    r.b2 = b;
    g_ctors.push_back(r);
    Put<uint8>(self, 0x30, 0xAB); // flag byte poison
}
WEAK void StubTurnCtor(void* self, void* entity, float a,
                       float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntity"
        "ff");
WEAK void StubTurnCtor(void* self, void* entity, float a,
                       float b) {
    CtorRecord r;
    r.name = "turn";
    r.self = self;
    r.ptr = entity;
    r.f1 = a;
    r.f2 = b;
    g_ctors.push_back(r);
}
WEAK void StubSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
WEAK void StubSequenceCtor(void* self) {
    CtorRecord r;
    r.name = "sequence";
    r.self = self;
    g_ctors.push_back(r);
}
WEAK void StubSequenceAdd(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
WEAK void StubSequenceAdd(void* self, void* task) {
    g_sequenceAdds.emplace_back(self, task);
}
WEAK void StubFollowCtor(void* self, int32 moveState,
                         const CVector& target, float radius,
                         float slow, float follow, bool keep,
                         int32 time, bool blending)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
WEAK void StubFollowCtor(void* self, int32 moveState,
                         const CVector& target, float radius,
                         float slow, float follow, bool keep,
                         int32 time, bool blending) {
    CtorRecord r;
    r.name = "follow";
    r.self = self;
    r.i1 = moveState;
    r.i2 = time;
    r.vec = target;
    r.f1 = radius;
    r.f2 = slow;
    r.f3 = follow;
    r.b1 = keep;
    r.b2 = blending;
    g_ctors.push_back(r);
}
WEAK void StubFollowSetTarget(void* self, const void* ped,
                              const CVector& target,
                              float radius, float slow,
                              float follow, bool force)
    asm("_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPed"
        "RK7CVectorfffb");
WEAK void StubFollowSetTarget(void* self, const void* ped,
                              const CVector& target,
                              float radius, float slow,
                              float follow, bool force) {
    ++g_setTargetCalls;
    g_setTargetSelf = self;
    g_setTargetPed = ped;
    g_setTargetPos = target;
    g_setTargetF[0] = radius;
    g_setTargetF[1] = slow;
    g_setTargetF[2] = follow;
    g_setTargetForce = force;
}
WEAK void StubSetMoveState(void*, int32 moveState)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
WEAK void StubSetMoveState(void*, int32 moveState) {
    ++g_setMoveStateCalls;
    g_setMoveStateValue = moveState;
}
WEAK bool StubSameGroup(const void*, const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
WEAK bool StubSameGroup(const void*, const void*) {
    return g_sameGroup;
}
WEAK void StubDettach(void*)
    asm("_ZN4CPed20DettachPedFromEntityEv");
WEAK void StubDettach(void*) { ++g_dettachCalls; }
WEAK void StubAttach(void*, void* entity, CVector offset,
                     uint16 dir, float angle, int32 weapon)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf"
        "11eWeaponType");
WEAK void StubAttach(void*, void* entity, CVector offset,
                     uint16 dir, float angle, int32 weapon) {
    ++g_attachCalls;
    g_attachEntity = entity;
    g_attachOffset = offset;
    g_attachDir = dir;
    g_attachAngle = angle;
    g_attachWeapon = weapon;
}
WEAK bool StubFindZ(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
WEAK bool StubFindZ(CVector* pos) {
    if (g_findZResult)
        *pos = g_findZWrite;
    return g_findZResult;
}
WEAK void StubInvert(const void* matrix, void*)
    asm("_Z6InvertRK7CMatrixRS_");
WEAK void StubInvert(const void* matrix, void*) {
    ++g_invertCalls;
    g_invertMatrix = matrix;
}
WEAK void StubFromMultiply(void* out, const void*,
                           const CVector&)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");
WEAK void StubFromMultiply(void* out, const void*,
                           const CVector&) {
    *static_cast<CVector*>(out) = g_fromMultiplyResult;
}
WEAK float StubAngle(float, float, float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
WEAK float StubAngle(float, float, float, float) {
    return g_angleResult;
}
WEAK float StubLimitAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
WEAK float StubLimitAngle(float angle) { return angle; }
WEAK void StubMatrixDtor(void*) asm("_ZN7CMatrixD1Ev");
WEAK void StubMatrixDtor(void*) { ++g_matrixDtorCalls; }
WEAK bool StubIsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
WEAK bool StubIsPlayer(const void*) { return g_isPlayer; }
WEAK bool StubIsMember(const void* membership, const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
WEAK bool StubIsMember(const void* membership, const void*) {
    g_memberMembership = membership;
    return g_isMember;
}
WEAK void StubSay(void*, uint16 event, float volume, uint8,
                  uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
WEAK void StubSay(void*, uint16 event, float volume, uint8,
                  uint8, uint8, uint8) {
    ++g_sayCalls;
    g_sayEvent = event;
    g_sayVolume = volume;
}
WEAK void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
WEAK void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
WEAK void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
WEAK void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
WEAK int32 StubGetPedRef(void*) asm("_ZN6CPools9GetPedRefEP4CPed");
WEAK int32 StubGetPedRef(void*) { return 111; }
WEAK int32 StubGetVehicleRef(void*)
    asm("_ZN6CPools13GetVehicleRefEP8CVehicle");
WEAK int32 StubGetVehicleRef(void*) { return 222; }
WEAK int32 StubGetObjectRef(void*)
    asm("_ZN6CPools12GetObjectRefEP7CObject");
WEAK int32 StubGetObjectRef(void*) { return 333; }
WEAK void* StubGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
WEAK void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_lastPoolRef = ref;
    return g_poolPed.b;
}
WEAK void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
WEAK void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_lastPoolRef = ref;
    return g_poolVehicle.b;
}
WEAK void* StubGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
WEAK void* StubGetObject(int32 ref) {
    ++g_getObjectCalls;
    g_lastPoolRef = ref;
    return g_poolObject.b;
}
} // extern "C"

// Calculator Compute stubs (reversed, weak): record and hand
// back the scripted seek position.
WEAK void CEntitySeekPosCalculator::ComputeEntitySeekPos(
    const CPed&, const CEntity&, CVector&) const {}
WEAK void
CEntitySeekPosCalculatorVehicleId::ComputeEntitySeekPos(
    const CPed& ped, const CEntity& entity,
    CVector& out) const {
    ++g_computeCalls;
    g_computeThis = this;
    g_computePed = &ped;
    g_computeEntity = &entity;
    out = g_seekPos;
}
WEAK void
CEntitySeekPosCalculatorDriving::ComputeEntitySeekPos(
    const CPed& ped, const CEntity& entity,
    CVector& out) const {
    ++g_computeCalls;
    g_computeThis = this;
    g_computePed = &ped;
    g_computeEntity = &entity;
    out = g_seekPos;
}
WEAK void CVector::Normalise() {
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0) {
        x /= mag;
        y /= mag;
        z /= mag;
    }
}

// --- strong stub (not yet reversed) -----------------------------
extern "C" {
void* StubFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 index) {
    assert(index == -1);
    return g_player.b;
}
} // extern "C"

namespace {
using VehTask = CTaskComplexSeekEntityVehicleId;
using DrvTask = CTaskComplexSeekEntityDriving;

template <typename Task>
Task* MakeTask(CEntity* entity = Entity()) {
    auto* task = new Task(entity, 40000, 500, 2.0f, 3.0f,
                          4.0f, 1, 1);
    task->m_pSubTask = Sub();
    return task;
}
void SetTimersActive(CTaskTimer& scan, CTaskTimer& seek,
                     int32 now) {
    scan.m_iStartTime = now;
    scan.m_iDuration = 100000;
    scan.m_bIsActive = 1;
    scan.m_bIsStopped = 0;
    seek.m_iStartTime = now;
    seek.m_iDuration = 100000;
    seek.m_bIsActive = 1;
    seek.m_bIsStopped = 0;
}
} // namespace

int main() {
    assert(sizeof(VehTask) == 0x68);
    assert(sizeof(DrvTask) == 0x70);

    // Ctor / dtor / Clone (VehicleId).
    ResetFakes();
    timeStub = 1234;
    VehTask* task = MakeTask<VehTask>();
    assert(g_allocSizes == std::vector<std::size_t>{0x68});
    assert(task->m_pEntity == Entity());
    assert(task->m_iMaxSeekTime == 40000);
    assert(task->m_iPeriod == 500);
    assert(task->m_fTargetRadius == 2.0f);
    assert(task->m_fSlowDownDistance == 3.0f);
    assert(task->m_fGoToPointDistance == 0.0f);
    assert(task->m_fFollowNodeThresholdHeightChange == 4.0f);
    assert(task->m_iMoveState == 6);
    assert(task->m_entitySeekPosCalculator.m_posId == 0);
    assert(Get<uint8>(task, 0x64) == 0xA3); // poison nibble
    assert(task->GetTaskType() == 907);
    assert(g_registered.size() == 1);
    assert(g_registered[0].second ==
           reinterpret_cast<void**>(&task->m_pEntity));
    task->m_entitySeekPosCalculator.m_posId = 4;
    task->m_iMoveState = 5;
    task->m_bFaceEntityWhenDone = 0;
    task->m_bAchievedSeekEntity = 1;
    task->m_bTrackingEntity = 1;
    task->m_fGoToPointDistance = 9.0f;
    ClearRecords();
    auto* clone = static_cast<VehTask*>(task->Clone());
    assert(clone->m_entitySeekPosCalculator.m_posId == 4);
    assert(clone->m_iMoveState == 5);
    assert(clone->m_bPlayTiredAnim == 1);
    assert(clone->m_bFaceEntityWhenDone == 1); // forced
    assert(clone->m_bAchievedSeekEntity == 0);
    assert(clone->m_bTrackingEntity == 1);
    assert(clone->m_fGoToPointDistance == 9.0f);
    assert(Get<uint8>(clone, 0x64) == 0xAB);
    delete clone;
    assert(g_cleaned.size() == 1 && g_taskDeletes == 1);
    delete task;

    // Driving ctor/Clone: calculator offset copied.
    ResetFakes();
    auto* drv = MakeTask<DrvTask>();
    assert(g_allocSizes == std::vector<std::size_t>{0x70});
    drv->m_entitySeekPosCalculator.m_vOffset =
        CVector(1, 2, 3);
    auto* drvClone = static_cast<DrvTask*>(drv->Clone());
    assert(drvClone->m_entitySeekPosCalculator.m_vOffset.x ==
           1.0f);
    assert(drvClone->m_entitySeekPosCalculator.m_vOffset.z ==
           3.0f);
    assert(Get<uint8>(drvClone, 0x6C) == 0xA3);
    delete drvClone;
    delete drv;

    // Null entity: no register/cleanup.
    ResetFakes();
    task = MakeTask<VehTask>(nullptr);
    assert(g_registered.empty());
    delete task;
    assert(g_cleaned.empty());

    // MakeAbortable.
    ResetFakes();
    timeStub = 7000;
    task = MakeTask<VehTask>();
    task->m_seekTimer.m_bIsStopped = 0x55;
    task->m_scanTimer.m_bIsStopped = 0x66;
    g_subAbortResult = true;
    assert(task->MakeAbortable(Ped(), 0, nullptr));
    assert(task->m_iMaxSeekTime == -1);
    assert(task->m_seekTimer.m_iStartTime == 7000);
    assert(task->m_seekTimer.m_iDuration == -1);
    assert(task->m_seekTimer.m_bIsActive == 1);
    assert(task->m_seekTimer.m_bIsStopped == 0x55); // quirk
    assert(task->m_scanTimer.m_iStartTime == 7000);
    assert(task->m_scanTimer.m_iDuration == 0);
    assert(task->m_scanTimer.m_bIsStopped == 0x66);
    assert(g_subAbortPriority == 0);
    ClearRecords();
    g_subAbortResult = false;
    task->m_scanTimer.m_iStartTime = 1;
    assert(!task->MakeAbortable(Ped(), 3, nullptr));
    assert(task->m_iMaxSeekTime == -1); // untouched (was -1)
    assert(task->m_scanTimer.m_iStartTime == 1);
    delete task;

    // Serialize: seek ids, entity types, fences.
    ResetFakes();
    useDataFenceStub = 0;
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 2);
    task->Serialize();
    assert(g_save.size() == 16);
    assert(ReadSave<int32>(0) == 5);
    assert(ReadSave<int32>(4) == 907);
    assert(ReadSave<int32>(8) == 2);
    assert(ReadSave<int32>(12) == 222);
    SetType(g_entity.b, 3);
    ClearRecords();
    task->Serialize();
    assert(ReadSave<int32>(8) == 3);
    assert(ReadSave<int32>(12) == 111);
    SetType(g_entity.b, 4);
    ClearRecords();
    task->Serialize();
    assert(ReadSave<int32>(12) == 333);
    SetType(g_entity.b, 1); // no pool reference (quirk)
    ClearRecords();
    task->Serialize();
    assert(g_save.size() == 12);
    delete task;
    task = MakeTask<VehTask>(nullptr);
    ClearRecords();
    task->Serialize();
    assert(g_save.size() == 12);
    assert(ReadSave<int32>(8) == 0);
    delete task;
    drv = MakeTask<DrvTask>();
    SetType(g_entity.b, 2);
    useDataFenceStub = 1;
    dataFenceStub = 100;
    saveFenceCountStub = 7;
    ClearRecords();
    drv->Serialize();
    // fence+int four times: (2+4)*4 = 24, fences 107..110.
    assert(g_save.size() == 24);
    assert(ReadSave<uint16>(0) == 107);
    assert(ReadSave<int32>(2) == 6);
    assert(ReadSave<uint16>(6) == 108);
    assert(ReadSave<int32>(8) == 907);
    assert(saveFenceCountStub == 11);
    useDataFenceStub = 0;
    delete drv;

    // Serialize with a wrong task type stops after the type.
    struct WrongType : VehTask {
        WrongType() : VehTask(Entity()) {}
        int32 GetTaskType() const override { return 999; }
    };
    ResetFakes();
    auto* wrong = new WrongType();
    wrong->Serialize();
    assert(g_save.size() == 8);
    assert(ReadSave<int32>(0) == 5);
    assert(ReadSave<int32>(4) == 999);
    delete wrong;

    // CreateTask: pool types, -1 ref, unknown type, fence.
    ResetFakes();
    AppendLoad<int32>(2);
    AppendLoad<int32>(42);
    auto* created =
        static_cast<VehTask*>(VehTask::CreateTask());
    assert(g_getVehicleCalls == 1 && g_lastPoolRef == 42);
    assert(created->m_pEntity ==
           reinterpret_cast<CEntity*>(g_poolVehicle.b));
    assert(created->m_iMaxSeekTime == 50000);
    assert(created->m_iPeriod == 1000);
    assert(created->m_fTargetRadius == 1.0f);
    assert(created->m_fSlowDownDistance == 2.0f);
    assert(created->m_fGoToPointDistance == 0.0f);
    assert(created->m_fFollowNodeThresholdHeightChange ==
           2.0f);
    assert(created->m_iMoveState == 6);
    assert(Get<uint8>(created, 0x64) == 0xA3);
    assert(g_registered.size() == 1);
    delete created;
    ClearRecords();
    AppendLoad<int32>(3);
    AppendLoad<int32>(-1);
    created = static_cast<VehTask*>(VehTask::CreateTask());
    assert(g_getPedCalls == 0);
    assert(created->m_pEntity == nullptr);
    delete created;
    ClearRecords();
    useDataFenceStub = 1;
    AppendLoad<int32>(4, true);
    AppendLoad<int32>(9, true);
    auto* createdDrv =
        static_cast<DrvTask*>(DrvTask::CreateTask());
    assert(g_getObjectCalls == 1 && g_lastPoolRef == 9);
    assert(createdDrv->m_pEntity ==
           reinterpret_cast<CEntity*>(g_poolObject.b));
    useDataFenceStub = 0;
    delete createdDrv;
    ClearRecords();
    AppendLoad<int32>(7); // unknown: no ref consumed
    created = static_cast<VehTask*>(VehTask::CreateTask());
    assert(created->m_pEntity == nullptr);
    assert(g_loadPos == 4);
    delete created;

    // CreateFirstSubTask branches.
    ResetFakes();
    timeStub = 2000;
    task = MakeTask<VehTask>(nullptr);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(FindCtor("tired") && FindCtor("tired")->i1 == 1000);
    assert(task->m_scanTimer.m_iStartTime == 2000);
    assert(task->m_scanTimer.m_iDuration == 500);
    assert(task->m_seekTimer.m_iDuration == 40000);
    (void)sub;
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    task->CreateFirstSubTask(Ped());
    const CtorRecord* leave = FindCtor("leavecar");
    assert(leave && leave->ptr == g_vehicle.b);
    assert(leave->i1 == 0 && leave->i2 == 0);
    assert(leave->b1 && !leave->b2);
    assert(g_allocSizes.back() == 0x50);
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    SetPos(g_ped.b, 0, 0, 0);
    g_seekPos = CVector(1, 0, 100); // z ignored
    sub = task->CreateFirstSubTask(Ped());
    assert(task->m_bAchievedSeekEntity == 1);
    assert(g_setMoveStateCalls == 1 &&
           g_setMoveStateValue == 1);
    assert(FindCtor("sequence"));
    assert(g_sequenceAdds.size() == 2); // turn + stand
    assert(FindCtor("turn")->ptr == g_entity.b);
    assert(FindCtor("turn")->f1 == 0.11f);
    assert(FindCtor("turn")->f2 == 0.22f);
    assert(FindCtor("stand")->i1 == 100);
    assert(g_computeThis ==
           static_cast<const void*>(
               &task->m_entitySeekPosCalculator));
    (void)sub;
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    task->m_bFaceEntityWhenDone = 0;
    SetPos(g_ped.b, 0, 0, 0);
    g_seekPos = CVector(0, 0, 0);
    task->CreateFirstSubTask(Ped());
    assert(g_sequenceAdds.size() == 1); // stand only
    assert(!FindCtor("turn"));
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    task->m_iMoveState = 4;
    SetPos(g_ped.b, 0, 0, 0);
    g_seekPos = CVector(10, 0, 0); // far, goTo = 0 -> 906
    task->CreateFirstSubTask(Ped());
    const CtorRecord* follow = FindCtor("follow");
    assert(follow && follow->i1 == 4 && follow->i2 == -1);
    assert(follow->vec.x == 10.0f);
    assert(follow->f1 == 2.0f && follow->f2 == 3.0f);
    assert(follow->f3 == 4.0f);
    assert(!follow->b1 && follow->b2);
    assert(g_allocSizes.back() == 0x78);
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    task->m_fGoToPointDistance = 20.0f;
    task->m_bTrackingEntity = 1;
    SetPos(g_ped.b, 0, 0, 0);
    g_seekPos = CVector(10, 0, 0); // within goTo -> 903
    sub = task->CreateFirstSubTask(Ped());
    const CtorRecord* go = FindCtor("goto");
    assert(go && go->vec.x == 10.0f);
    assert(go->f1 == 2.0f && go->f2 == 3.0f);
    assert(Get<uint8>(sub, 0x30) == 0xAB); // tracking bit3 set
    delete task;

    // CreateNextSubTask branches.
    ResetFakes();
    task = MakeTask<VehTask>(nullptr);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    g_subType = 704;
    Put<uint8>(g_ped.b, 0x585, 1);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    Put<uint8>(g_ped.b, 0x585, 0);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    sub = task->CreateNextSubTask(Ped());
    assert(FindCtor("cardrive")->ptr == g_vehicle.b);
    assert(Get<int32>(sub, 0x74) == 2000);
    assert(Get<void*>(sub, 0x78) == nullptr);
    assert(Get<uint16>(sub, 0x80) == 0);
    assert(g_allocSizes.back() == 0x88);
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    g_subType = 203;
    Put<void*>(g_ped.b, 0x150, g_attached.b);
    task->CreateNextSubTask(Ped());
    assert(FindCtor("stand")->i1 == 2000);
    assert(FindCtor("stand")->f1 == 8.0f);
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    g_subType = 219;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(FindCtor("stand")->i1 == -1);
    assert(g_standProcessCalls == 1);
    assert(g_standDtorCalls == 1);
    delete task;

    ResetFakes();
    task = MakeTask<VehTask>();
    SetPos(g_ped.b, 0, 0, 0);
    g_subType = 906;
    g_seekPos = CVector(1, 0, 0); // close, face on -> 920
    task->CreateNextSubTask(Ped());
    assert(task->m_bAchievedSeekEntity == 1);
    assert(FindCtor("turn"));
    task->m_bFaceEntityWhenDone = 0;
    ClearRecords();
    assert(task->CreateNextSubTask(Ped()) == nullptr); // 1302
    g_seekPos = CVector(10, 0, 0);
    task->m_fGoToPointDistance = 20.0f;
    ClearRecords();
    task->CreateNextSubTask(Ped());
    assert(FindCtor("goto"));
    task->m_fGoToPointDistance = 0.0f;
    ClearRecords();
    task->CreateNextSubTask(Ped());
    assert(FindCtor("follow"));
    g_subType = 999;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // ControlSubTask: plain subtask, no say (vehicle entity).
    ResetFakes();
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 2);
    g_subType = 999;
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_sayCalls == 0);
    delete task;

    // Control: seek timer expired.
    ResetFakes();
    timeStub = 10000;
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 2);
    g_subType = 906;
    SetTimersActive(task->m_scanTimer, task->m_seekTimer,
                    timeStub);
    task->m_seekTimer.m_iStartTime = 0;
    task->m_seekTimer.m_iDuration = 5000;
    sub = task->ControlSubTask(Ped());
    assert(FindCtor("tired")); // playTired on
    assert(sub != Sub());
    task->m_bPlayTiredAnim = 0;
    ClearRecords();
    assert(task->ControlSubTask(Ped()) == nullptr);
    g_subAbortResult = false;
    assert(task->ControlSubTask(Ped()) == Sub());
    delete task;

    // Control: stopped seek timer restarts (quirk).
    ResetFakes();
    timeStub = 10000;
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 2);
    g_subType = 906;
    SetTimersActive(task->m_scanTimer, task->m_seekTimer,
                    timeStub);
    task->m_seekTimer.m_iStartTime = 0;
    task->m_seekTimer.m_iDuration = 5000;
    task->m_seekTimer.m_bIsStopped = 1;
    task->m_scanTimer.m_bIsActive = 0;
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(task->m_seekTimer.m_bIsStopped == 0);
    assert(task->m_seekTimer.m_iStartTime == 10000);
    assert(g_subAbortCalls == 0);
    delete task;

    // Control: scan expired, 906 retargets via SetTarget.
    ResetFakes();
    timeStub = 10000;
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 2);
    g_subType = 906;
    SetPos(g_ped.b, 0, 0, 0);
    g_seekPos = CVector(10, 0, 0);
    SetTimersActive(task->m_scanTimer, task->m_seekTimer,
                    timeStub);
    task->m_scanTimer.m_iStartTime = 0;
    task->m_scanTimer.m_iDuration = 100;
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_setTargetCalls == 1);
    assert(g_setTargetSelf == g_sub.b);
    assert(g_setTargetPos.x == 10.0f);
    assert(g_setTargetF[0] == 2.0f &&
           g_setTargetF[1] == 3.0f &&
           g_setTargetF[2] == 4.0f);
    assert(!g_setTargetForce);
    assert(task->m_scanTimer.m_iStartTime == 10000);
    assert(task->m_scanTimer.m_iDuration == 500);
    delete task;

    // Control: scan expired, 906 too close -> switch to 903.
    ResetFakes();
    timeStub = 10000;
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 2);
    g_subType = 906;
    task->m_fGoToPointDistance = 20.0f;
    SetPos(g_ped.b, 0, 0, 0);
    g_seekPos = CVector(10, 0, 0); // < (20-1)^2
    SetTimersActive(task->m_scanTimer, task->m_seekTimer,
                    timeStub);
    task->m_scanTimer.m_iStartTime = 0;
    task->m_scanTimer.m_iDuration = 100;
    sub = task->ControlSubTask(Ped());
    assert(FindCtor("goto"));
    assert(sub != Sub());
    assert(g_computeCalls == 2); // recomputed for the ctor
    delete task;

    // Control: scan expired, 903 target update / switch.
    ResetFakes();
    timeStub = 10000;
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 2);
    g_subType = 903;
    SetPos(g_ped.b, 0, 0, 0);
    g_seekPos = CVector(10, 1, 2);
    SetTimersActive(task->m_scanTimer, task->m_seekTimer,
                    timeStub);
    task->m_scanTimer.m_iStartTime = 0;
    task->m_scanTimer.m_iDuration = 100;
    Put<uint8>(g_sub.b, 0x30, 0);
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(Get<float>(g_sub.b, 0x1C) == 10.0f);
    assert(Get<float>(g_sub.b, 0x20) == 1.0f);
    assert(Get<float>(g_sub.b, 0x24) == 2.0f);
    assert(Get<float>(g_sub.b, 0x28) == 2.0f);
    assert(Get<float>(g_sub.b, 0x2C) == 3.0f);
    assert(Get<uint8>(g_sub.b, 0x30) == 0x04);
    // Unchanged target: flag not set again.
    Put<uint8>(g_sub.b, 0x30, 0);
    task->m_scanTimer.m_iStartTime = 0;
    task->ControlSubTask(Ped());
    assert(Get<uint8>(g_sub.b, 0x30) == 0);
    // Bit4 blocks retargeting entirely.
    Put<uint8>(g_sub.b, 0x30, 0x10);
    Put<float>(g_sub.b, 0x1C, 99.0f);
    task->m_scanTimer.m_iStartTime = 0;
    task->ControlSubTask(Ped());
    assert(Get<float>(g_sub.b, 0x1C) == 99.0f);
    // Too far for go-to: switch to 906.
    Put<uint8>(g_sub.b, 0x30, 0);
    task->m_fGoToPointDistance = 5.0f;
    task->m_scanTimer.m_iStartTime = 0;
    ClearRecords();
    sub = task->ControlSubTask(Ped());
    assert(FindCtor("follow"));
    assert(sub != Sub());
    delete task;

    // Control: null entity aborts the seek subtask.
    ResetFakes();
    task = MakeTask<VehTask>(nullptr);
    g_subType = 906;
    assert(task->ControlSubTask(Ped()) == nullptr);
    g_subAbortResult = false;
    assert(task->ControlSubTask(Ped()) == Sub());
    delete task;

    // Control: group attach phase.
    ResetFakes();
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 3);
    g_sameGroup = true;
    SetType(g_vehicle.b, 2);
    Put<int32>(g_vehicle.b, 0x734, 5);
    Put<void*>(g_entity.b, 0x6D8, g_vehicle.b);
    Put<void*>(g_ped.b, 0x6F8, g_vehicle.b);
    SetPos(g_vehicle.b, 10, 0, 0);
    SetPos(g_ped.b, 0, 0, 0);
    Put<int8>(g_ped.b, 0x8DC, 1);
    Put<int32>(g_ped.b, 0x20 + 0x730, 77);
    g_fromMultiplyResult = CVector(1, 2, 3);
    g_angleResult = 0.5f;
    g_subType = 906;
    sub = task->ControlSubTask(Ped());
    assert(g_attachCalls == 1);
    assert(g_attachEntity == g_vehicle.b);
    assert(g_attachOffset.x == 1.0f &&
           g_attachOffset.z == 3.0f);
    assert(g_attachDir == 0); // (uint16)(int)0.5f
    assert(g_attachAngle == 0.2f);
    assert(g_attachWeapon == 77);
    assert(g_invertCalls == 1);
    assert(g_matrixDtorCalls == 1);
    assert(FindCtor("stand")->i1 == 2000);
    assert(sub != Sub());
    assert(g_dettachCalls == 0);
    delete task;

    // Control: same group, no shared vehicle -> dettach.
    ResetFakes();
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 3);
    g_sameGroup = true;
    Put<void*>(g_ped.b, 0x150, g_attached.b);
    g_subType = 999;
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_dettachCalls == 1);
    delete task;

    // Control: tired-say phase.
    ResetFakes();
    task = MakeTask<VehTask>();
    SetType(g_entity.b, 3);
    g_isPlayer = true;
    g_isMember = true;
    Put<void*>(g_player.b, 0x540, g_playerInfo.b);
    Put<int32>(g_playerInfo.b, 0x4C, 2);
    Put<int32>(g_ped.b, 0x550, 6);
    Put<uint16>(g_ped.b, 0x30, 4);
    frameStub = 0x4000 - 4;
    g_subType = 999;
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_sayCalls == 1);
    assert(g_sayEvent == 0x5B);
    assert(g_sayVolume == 1.0f);
    assert(g_memberMembership ==
           pedGroupsStub + 2 * 0x4A0 + 0x10);
    Put<int32>(g_ped.b, 0x550, 9); // state out of 5..7
    task->ControlSubTask(Ped());
    assert(g_sayCalls == 1);
    delete task;

    FreeAllocs();
    std::printf("test_task_seek_entity_veh_drv: OK\n");
    return 0;
}
