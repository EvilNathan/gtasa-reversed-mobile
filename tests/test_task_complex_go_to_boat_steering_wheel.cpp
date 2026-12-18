// Host tests for CTaskComplexGoToBoatSteeringWheel
// (source/game/Task/TaskComplexGoToBoatSteeringWheel.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here (base-class stubs are strong because
// tests/collision_stubs.cpp carries weak inert versions).
// No libc/libm/std:: stubs and no vtable/typeinfo stubs
// for the class under test; the base-class typeinfo
// placeholders follow the other task tests. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexGoToBoatSteeringWheel.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
    Raw() { std::memset(b, 0, sizeof(b)); }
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

// Fake current subtask: configurable type/sub-subtask, raw
// target fields at +0x1C..+0x30 inside pad.
struct FakeSubTask : CTask {
    char pad[0x28]; // 0x10..0x37
    int32 type = 0;
    CTask* subSub = nullptr;
    mutable int getSubCalls = 0;
    CTask* Clone() const override { return nullptr; }
    bool IsSimpleTask() const override { return false; }
    int32 GetTaskType() const override { return type; }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
    CTask* GetSubTask() const override {
        ++getSubCalls;
        return subSub;
    }
};

Raw g_ped, g_vehicle, g_matrix, g_modelInfo, g_dummy;
FakeSubTask g_sub, g_subSub;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0, g_deleteCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_goToPointCalls = 0, g_standStillCalls = 0;
int32 g_ctorMoveState = 0, g_ctorTime = 0;
CVector g_ctorTarget;
float g_ctorRadius = 0, g_ctorSlow = 0, g_ctorValue = 0;
bool g_ctorBoolA = true, g_ctorBoolB = true;
int g_multiplyCalls = 0;
const void* g_multiplyMatrix = nullptr;
CVector g_multiplyVec;
bool g_isPlayer = false, g_quit = false;
int g_isPlayerCalls = 0, g_quitCalls = 0;
const void* g_quitPed = nullptr;
const void* g_quitVehicle = nullptr;
int32 g_quitStartTime = 0;
void* g_quitTask = nullptr;

void Reset() {
    for (Raw* r :
         {&g_ped, &g_vehicle, &g_matrix, &g_modelInfo, &g_dummy})
        std::memset(r->b, 0, sizeof(r->b));
    for (FakeSubTask* s : {&g_sub, &g_subSub}) {
        std::memset(s->pad, 0, sizeof(s->pad));
        s->type = 0;
        s->subSub = nullptr;
        s->getSubCalls = 0;
    }
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = g_deleteCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_goToPointCalls = g_standStillCalls = 0;
    g_ctorMoveState = g_ctorTime = 0;
    g_ctorTarget = CVector();
    g_ctorRadius = g_ctorSlow = g_ctorValue = 0;
    g_ctorBoolA = g_ctorBoolB = true;
    g_multiplyCalls = 0;
    g_multiplyMatrix = nullptr;
    g_multiplyVec = CVector();
    g_isPlayer = g_quit = false;
    g_isPlayerCalls = g_quitCalls = 0;
    g_quitPed = g_quitVehicle = nullptr;
    g_quitStartTime = 0;
    g_quitTask = nullptr;

    // Vehicle: model id 7, matrix with position (10,20,30),
    // fallback position (1,2,3) at +0x08.
    Put<int16>(g_vehicle.b, 0x32, 7);
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<float>(g_vehicle.b, 0x8, 1.0f);
    Put<float>(g_vehicle.b, 0xC, 2.0f);
    Put<float>(g_vehicle.b, 0x10, 3.0f);
    Put<float>(g_matrix.b, 0x30, 10.0f);
    Put<float>(g_matrix.b, 0x34, 20.0f);
    Put<float>(g_matrix.b, 0x38, 30.0f);
    // Model info: type 0 (dummy entry +0x30), table with
    // (1,0,0) at +0 and (0,2,0) at +0x30.
    Put<int32>(g_modelInfo.b, 0x6C, 0);
    Put<void*>(g_modelInfo.b, 0x90, g_dummy.b);
    Put<float>(g_dummy.b, 0x0, 1.0f);
    Put<float>(g_dummy.b, 0x34, 2.0f);
}

using Task = CTaskComplexGoToBoatSteeringWheel;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr);
    task->m_pSubTask = &g_sub;
    return task;
}
void SetSubTarget(float x, float y, float z) {
    Put<float>(&g_sub, 0x1C, x);
    Put<float>(&g_sub, 0x20, y);
    Put<float>(&g_sub, 0x24, z);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskTypeInfo[32] asm("_ZTI5CTask");
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
// Strong, full-size: not reversed yet, weak inert versions
// live in tests/collision_stubs.cpp.
void* stubModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
alignas(16) char stubTimer[0x1000]
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

namespace {
uint32& TimerMs() {
    return *reinterpret_cast<uint32*>(stubTimer);
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void
StubGoToPointCtor(void* self, int32 moveState,
                  const CVector& target, float radius,
                  float slow, bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
__attribute__((weak)) void
StubGoToPointCtor(void* self, int32 moveState,
                  const CVector& target, float radius,
                  float slow, bool a, bool b) {
    std::memset(self, 0xAB, 0x38);
    ++g_goToPointCalls;
    g_ctorMoveState = moveState;
    g_ctorTarget = target;
    g_ctorRadius = radius;
    g_ctorSlow = slow;
    g_ctorBoolA = a;
    g_ctorBoolB = b;
}
__attribute__((weak)) extern const float stubTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "16ms_fTargetRadiusE") = 0.5f;
__attribute__((weak)) extern const float stubSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE") = 2.0f;
__attribute__((weak)) CVector
StubMultiply3x3(const void* matrix, const CVector& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
__attribute__((weak)) CVector
StubMultiply3x3(const void* matrix, const CVector& vec) {
    ++g_multiplyCalls;
    g_multiplyMatrix = matrix;
    g_multiplyVec = vec;
    return CVector(vec.x + 100.0f, vec.y + 200.0f,
                   vec.z + 300.0f);
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) bool
StubQuit(const void* ped, const void* vehicle, int32 startTime,
         void* task)
    asm("_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPed"
        "RK8CVehicleiP5CTask");
__attribute__((weak)) bool
StubQuit(const void* ped, const void* vehicle, int32 startTime,
         void* task) {
    ++g_quitCalls;
    g_quitPed = ped;
    g_quitVehicle = vehicle;
    g_quitStartTime = startTime;
    g_quitTask = task;
    return g_quit;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubTaskCtor(void* self) asm("_ZN5CTaskC2Ev");
void StubTaskCtor(void* self) { Put<void*>(self, 0x8, nullptr); }
void StubTaskDtor(void*) asm("_ZN5CTaskD2Ev");
void StubTaskDtor(void*) {}
void* StubTaskClone(const void*) asm("_ZNK5CTask5CloneEv");
void* StubTaskClone(const void*) { return nullptr; }
void StubTaskSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubTaskSerialize(void*) {}
void* StubTaskGetSubTask(const void*)
    asm("_ZNK5CTask10GetSubTaskEv");
void* StubTaskGetSubTask(const void*) { return nullptr; }
bool StubTaskIsSimple(const void*)
    asm("_ZNK5CTask12IsSimpleTaskEv");
bool StubTaskIsSimple(const void*) { return true; }
int32 StubTaskGetType(const void*)
    asm("_ZNK5CTask11GetTaskTypeEv");
int32 StubTaskGetType(const void*) { return 0; }
bool StubTaskAbort(void*, void*, int32, const void*)
    asm("_ZN5CTask13MakeAbortableEP4CPediPK6CEvent");
bool StubTaskAbort(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void* StubComplexNext(void*, void*)
    asm("_ZN12CTaskComplex17CreateNextSubTaskEP4CPed");
void* StubComplexNext(void*, void*) { return nullptr; }
void* StubComplexFirst(void*, void*)
    asm("_ZN12CTaskComplex18CreateFirstSubTaskEP4CPed");
void* StubComplexFirst(void*, void*) { return nullptr; }
void* StubComplexControl(void*, void*)
    asm("_ZN12CTaskComplex14ControlSubTaskEP4CPed");
void* StubComplexControl(void*, void*) { return nullptr; }
void StubStandStillCtor(void* self, int32 time, bool a, bool b,
                        float value)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void* self, int32 time, bool a, bool b,
                        float value) {
    std::memset(self, 0xAB, 0x28);
    ++g_standStillCalls;
    g_ctorTime = time;
    g_ctorBoolA = a;
    g_ctorBoolB = b;
    g_ctorValue = value;
}
} // extern "C"

int main() {
    stubModelInfoPtrs[7] = g_modelInfo.b;
    TimerMs() = 123456;

    // Ctor / type / dtor, with and without a vehicle. The
    // target position is left as the allocation contained
    // it (0xAB fill), achieved/start time are zeroed.
    Reset();
    Task* task = MakeTask();
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->GetTaskType() == 830);
    assert(!task->m_bAchievedPoint);
    assert(!task->GetAchievedSteeringWheel());
    assert(task->m_iStartTime == 0);
    assert(Get<uint32>(task, 0x18) == 0xABABABABu);
    assert(Get<uint32>(task, 0x20) == 0xABABABABu);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_deleteCalls == 1);

    Reset();
    task = MakeTask(false);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: 0x38 allocation, vehicle copied and registered
    // again, but target/achieved/start time NOT copied.
    Reset();
    task = MakeTask();
    task->m_vTargetPos = CVector(1.0f, 2.0f, 3.0f);
    task->m_bAchievedPoint = true;
    task->m_iStartTime = 999;
    g_registerCalls = 0;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x38);
    assert(Get<void*>(clone, 0x28) == g_vehicle.b);
    assert(Get<uint8>(clone, 0x30) == 0);
    assert(Get<int32>(clone, 0x34) == 0);
    assert(Get<uint32>(clone, 0x18) == 0xABABABABu);
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    // ComputeTargetPos: dummy entry +0x30 (model type 0),
    // rotated, plus matrix position.
    Reset();
    task = MakeTask();
    task->ComputeTargetPos();
    assert(g_multiplyCalls == 1);
    assert(g_multiplyMatrix == g_matrix.b);
    assert(g_multiplyVec.x == 0.0f && g_multiplyVec.y == 2.0f &&
           g_multiplyVec.z == 0.0f);
    assert(task->m_vTargetPos.x == 110.0f);
    assert(task->m_vTargetPos.y == 222.0f);
    assert(task->m_vTargetPos.z == 330.0f);

    // Model type 5 reads the dummy entry at +0 instead.
    Put<int32>(g_modelInfo.b, 0x6C, 5);
    task->ComputeTargetPos();
    assert(g_multiplyVec.x == 1.0f && g_multiplyVec.y == 0.0f);
    assert(task->m_vTargetPos.x == 111.0f);
    assert(task->m_vTargetPos.y == 220.0f);
    assert(task->m_vTargetPos.z == 330.0f);

    // No matrix: position falls back to vehicle+0x08 and
    // Multiply3x3 still gets the null matrix pointer.
    Put<void*>(g_vehicle.b, 0x18, nullptr);
    task->ComputeTargetPos();
    assert(g_multiplyMatrix == nullptr);
    assert(task->m_vTargetPos.x == 102.0f);
    assert(task->m_vTargetPos.y == 202.0f);
    assert(task->m_vTargetPos.z == 303.0f);
    delete task;

    // CreateFirstSubTask: stamps the start time, computes
    // the target, creates 903 (move state 4, statics, both
    // bools false).
    Reset();
    task = MakeTask();
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(task->m_iStartTime == 123456);
    assert(g_allocSizes.back() == 0x38);
    assert(g_goToPointCalls == 1);
    assert(g_ctorMoveState == 4);
    assert(g_ctorTarget.x == 110.0f && g_ctorTarget.y == 222.0f &&
           g_ctorTarget.z == 330.0f);
    assert(g_ctorRadius == 0.5f && g_ctorSlow == 2.0f);
    assert(!g_ctorBoolA && !g_ctorBoolB);
    std::free(sub);

    // CreateSubTask: 203 stand still (-1/false/false/8),
    // 903 recomputes, anything else nullptr, no allocation.
    sub = task->CreateSubTask(203);
    assert(g_allocSizes.back() == 0x28);
    assert(g_standStillCalls == 1);
    assert(g_ctorTime == -1 && !g_ctorBoolA && !g_ctorBoolB);
    assert(g_ctorValue == 8.0f);
    std::free(sub);
    const std::size_t allocs = g_allocSizes.size();
    assert(task->CreateSubTask(830) == nullptr);
    assert(task->CreateSubTask(1302) == nullptr);
    assert(g_allocSizes.size() == allocs);
    delete task;

    // CreateNextSubTask: always nullptr; only a finished
    // 903 sets m_bAchievedPoint.
    Reset();
    task = MakeTask();
    g_sub.type = 903;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->m_bAchievedPoint);
    assert(task->GetAchievedSteeringWheel());
    task->m_bAchievedPoint = false;
    g_sub.type = 203;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(!task->m_bAchievedPoint);
    delete task;

    // ControlSubTask quit path: player + vehicle + quit
    // check true -> fresh 203, arguments passed through.
    Reset();
    task = MakeTask();
    task->m_iStartTime = 555;
    g_isPlayer = true;
    g_quit = true;
    sub = task->ControlSubTask(Ped());
    assert(g_quitCalls == 1);
    assert(g_quitPed == g_ped.b);
    assert(g_quitVehicle == g_vehicle.b);
    assert(g_quitStartTime == 555);
    assert(g_quitTask == &g_sub);
    assert(g_standStillCalls == 1);
    assert(g_allocSizes.back() == 0x28);
    std::free(sub);
    delete task;

    // Not a player: quit check is not even called; no
    // sub-subtask -> subtask returned unchanged.
    Reset();
    task = MakeTask();
    g_isPlayer = false;
    g_quit = true;
    assert(task->ControlSubTask(Ped()) == &g_sub);
    assert(g_isPlayerCalls == 1);
    assert(g_quitCalls == 0);
    assert(g_sub.getSubCalls == 1);
    assert(g_multiplyCalls == 0);
    delete task;

    // Player but null vehicle: quit check skipped.
    Reset();
    task = MakeTask(false);
    g_isPlayer = true;
    g_quit = true;
    assert(task->ControlSubTask(Ped()) == &g_sub);
    assert(g_quitCalls == 0);
    delete task;

    // Player, quit check false, sub-subtask is 203: no
    // retarget, GetSubTask called twice.
    Reset();
    task = MakeTask();
    g_isPlayer = true;
    g_quit = false;
    g_sub.subSub = &g_subSub;
    g_subSub.type = 203;
    SetSubTarget(0.0f, 0.0f, 0.0f);
    assert(task->ControlSubTask(Ped()) == &g_sub);
    assert(g_quitCalls == 1);
    assert(g_sub.getSubCalls == 2);
    assert(g_multiplyCalls == 0);
    assert(Get<float>(&g_sub, 0x1C) == 0.0f);
    delete task;

    // Retarget: sub-subtask not 203 and target moved far
    // -> subtask fields rewritten, flags bit2 set (other
    // bits kept), radius/slow-down from the statics.
    Reset();
    task = MakeTask();
    g_sub.subSub = &g_subSub;
    g_subSub.type = 900;
    SetSubTarget(0.0f, 0.0f, 0.0f);
    Put<float>(&g_sub, 0x28, 9.0f);
    Put<float>(&g_sub, 0x2C, 9.0f);
    Put<uint8>(&g_sub, 0x30, 0x01);
    assert(task->ControlSubTask(Ped()) == &g_sub);
    assert(g_multiplyCalls == 1);
    assert(Get<float>(&g_sub, 0x1C) == 110.0f);
    assert(Get<float>(&g_sub, 0x20) == 222.0f);
    assert(Get<float>(&g_sub, 0x24) == 330.0f);
    assert(Get<float>(&g_sub, 0x28) == 0.5f);
    assert(Get<float>(&g_sub, 0x2C) == 2.0f);
    assert(Get<uint8>(&g_sub, 0x30) == 0x05);
    delete task;

    // Near target (squared distance <= 0.04): recomputed
    // but not pushed.
    Reset();
    task = MakeTask();
    g_sub.subSub = &g_subSub;
    g_subSub.type = 900;
    SetSubTarget(110.1f, 222.0f, 330.0f);
    Put<float>(&g_sub, 0x28, 9.0f);
    Put<uint8>(&g_sub, 0x30, 0x01);
    assert(task->ControlSubTask(Ped()) == &g_sub);
    assert(g_multiplyCalls == 1);
    assert(Get<float>(&g_sub, 0x1C) == 110.1f);
    assert(Get<float>(&g_sub, 0x28) == 9.0f);
    assert(Get<uint8>(&g_sub, 0x30) == 0x01);
    delete task;

    // NaN subtask target: distance comparison takes the
    // no-update branch, as in the original.
    Reset();
    task = MakeTask();
    g_sub.subSub = &g_subSub;
    g_subSub.type = 900;
    SetSubTarget(std::nanf(""), 222.0f, 330.0f);
    Put<uint8>(&g_sub, 0x30, 0x01);
    assert(task->ControlSubTask(Ped()) == &g_sub);
    assert(Get<uint8>(&g_sub, 0x30) == 0x01);
    delete task;

    std::printf("all tests passed\n");
    return 0;
}
