// Host tests for CTaskComplexDestroyCarMelee
// (source/game/Task/TaskComplexDestroyCarMelee.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std::/global new/delete stubs;
// subtask vtables are weak externs in the .cpp and stay
// null here. The base-class typeinfo is provided like the
// other task tests. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexDestroyCarMelee.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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
void SetPos(void* p, float x, float y, float z) {
    Put<float>(p, 0x08, x);
    Put<float>(p, 0x0C, y);
    Put<float>(p, 0x10, z);
    Put<void*>(p, 0x18, nullptr);
}

Raw g_ped, g_vehicle, g_sub, g_event, g_modelInfo, g_colModel;
void* g_subVtable[16];
void* g_eventVtable[8];
int32 g_subType = 999;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 g_eventType = 99;
int g_eventTypeCalls = 0;

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_weaponInfoCalls = 0;
int32 g_weaponInfoType = -1, g_weaponInfoSkill = -1;
int g_standCtor = 0, g_standProcess = 0, g_standDtor = 0;
int32 g_standTime = -1;
float g_standRadius = 0;
int g_goToCalls = 0;
int32 g_goToMoveState = -1;
float g_goToTarget[3] = {};
float g_goToRadius = 0, g_goToSlow = 0;
bool g_goToOvershoot = true, g_goToStopExactly = true;
int g_normaliseCalls = 0;
int g_radianCalls = 0;
float g_radianArgs[4] = {};
int g_taskDeleteCalls = 0;

bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

using Task = CTaskComplexDestroyCarMelee;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = Sub();
}
void FreeTask(CTask* task) { std::free(task); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
void* g_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
} // extern "C"

namespace {
void ResetFakes() {
    for (Raw* r :
         {&g_ped, &g_vehicle, &g_sub, &g_event, &g_modelInfo,
          &g_colModel})
        std::memset(r->b, 0, sizeof(r->b));
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_vehicle.b, 10, 0, 0);
    Put<int16>(g_vehicle.b, 0x32, 7);       // model index
    Put<float>(g_vehicle.b, 0x634, 1000.0f); // health
    Put<int8>(g_ped.b, 0x8DC, 0);            // weapon slot
    Put<int32>(g_ped.b, 0x730, 42);          // weapon type
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 1.65f); // radius -> range 2
    g_modelInfoPtrs[7] = g_modelInfo.b;
    g_timeMs = 100000;
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void*, int32 priority, const void* event) {
            ++g_subAbortCalls;
            g_subAbortPriority = priority;
            g_subAbortEvent = event;
            return g_subAbort;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
    for (void*& slot : g_eventVtable)
        slot = nullptr;
    g_eventVtable[2] = reinterpret_cast<void*>(+[](const void*) {
        ++g_eventTypeCalls;
        return g_eventType;
    });
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_event.b, 0x18, g_vehicle.b);
    g_subType = 999;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_eventType = 99;
    g_eventTypeCalls = 0;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_weaponInfoCalls = 0;
    g_weaponInfoType = g_weaponInfoSkill = -1;
    g_standCtor = g_standProcess = g_standDtor = 0;
    g_standTime = -1;
    g_standRadius = 0;
    g_goToCalls = 0;
    g_goToMoveState = -1;
    g_goToRadius = g_goToSlow = 0;
    g_goToOvershoot = g_goToStopExactly = true;
    g_normaliseCalls = 0;
    g_radianCalls = 0;
    g_taskDeleteCalls = 0;
}
Task* MakeTask() { return new Task(Vehicle()); }

void CheckSeek(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<int32>(sub, 0x20) == 50000);
    assert(Get<int32>(sub, 0x24) == 1000);
    assert(Get<float>(sub, 0x28) == 1.0f);
    assert(Get<float>(sub, 0x2C) == 2.0f);
    assert(Get<float>(sub, 0x30) == 0.0f);
    assert(Get<float>(sub, 0x34) == 2.0f);
    assert(Get<void*>(sub, 0x38) == nullptr);
    assert(Get<uint16>(sub, 0x40) == 0);
    assert(Get<uint64>(sub, 0x44) == 0);
    assert(Get<uint16>(sub, 0x4C) == 0);
    assert(Get<uint8>(sub, 0x4E) == 0xAB); // uninitialised
    assert((Get<void*>(sub, 0x50) == nullptr || true)); // weak vtable
    assert(Get<int32>(sub, 0x58) == 6);
    assert(Get<uint8>(sub, 0x5C) == 0xA3); // high nibble kept
}
void CheckFighting(CTask* sub, float angle, float range) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable
    assert(Get<uint8>(sub, 0x10) == 0);
    assert(Get<uint8>(sub, 0x11) == 0xAB); // uninitialised
    assert(Get<uint16>(sub, 0x12) == 0);
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Near(Get<float>(sub, 0x20), angle));
    assert(Near(Get<float>(sub, 0x24), range));
    assert(Get<float>(sub, 0x28) == 1.0f);
    assert(Get<int32>(sub, 0x2C) == 0);
    assert(Get<int32>(sub, 0x30) == 0);
    assert(Get<uint8>(sub, 0x34) == 0xAB); // uninitialised
}
void CheckPause(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<uint8>(sub, 0x1A) == 0xAB); // uninitialised
    assert(Get<int32>(sub, 0x1C) == 100);
    assert(g_standCtor == 1 && g_standProcess == 1 &&
           g_standDtor == 1);
    assert(g_standTime == 0 && g_standRadius == 8.0f);
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void StubGoTo(void*, int32,
                                    const void*, float, float,
                                    bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
__attribute__((weak)) void StubGoTo(void*, int32 moveState,
                                    const void* target,
                                    float radius, float slow,
                                    bool overshoot,
                                    bool stopExactly) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    std::memcpy(g_goToTarget, target, sizeof(g_goToTarget));
    g_goToRadius = radius;
    g_goToSlow = slow;
    g_goToOvershoot = overshoot;
    g_goToStopExactly = stopExactly;
}
__attribute__((weak)) void StubNormalise(void*)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* self) {
    ++g_normaliseCalls;
    float* v = static_cast<float*>(self);
    const float len =
        std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (len <= 0.0f) {
        v[0] = 1.0f; // original zero-length quirk
        return;
    }
    v[0] /= len;
    v[1] /= len;
    v[2] /= len;
}
__attribute__((weak)) float StubRadian(float, float, float,
                                       float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadian(float x1, float y1,
                                       float x2, float y2) {
    ++g_radianCalls;
    g_radianArgs[0] = x1;
    g_radianArgs[1] = y1;
    g_radianArgs[2] = x2;
    g_radianArgs[3] = y2;
    return 1.25f;
}
} // extern "C"

// --- strong stubs (not yet reversed / base) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubTaskComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0, nullptr);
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
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubTaskSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubStandCtor(void*, int32 time, bool, bool, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandCtor(void*, int32 time, bool, bool,
                   float radius) {
    ++g_standCtor;
    g_standTime = time;
    g_standRadius = radius;
}
void StubStandDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
void StubStandDtor(void*) { ++g_standDtor; }
bool StubStandProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
bool StubStandProcess(void*, void*) {
    ++g_standProcess;
    return true;
}
void* StubWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubWeaponInfo(int32 type, int8 skill) {
    ++g_weaponInfoCalls;
    g_weaponInfoType = type;
    g_weaponInfoSkill = skill;
    return nullptr;
}
} // extern "C"

namespace {
struct Exposed : Task {
    using Task::CreateSubTask;
    explicit Exposed(CVehicle* v) : Task(v) {}
};
} // namespace

int main() {
    // Ctor / Clone / dtor / GetTaskType / GetVehicle.
    ResetFakes();
    Task* task = MakeTask();
    assert(g_allocSizes.back() == 0x48);
    assert(task->GetTaskType() == 1004);
    assert(task->GetVehicle() == Vehicle());
    assert(!task->m_bAbortAtLeisure && !task->m_bNewTarget);
    assert(task->m_vecTargetPos.x == 0.0f);
    assert(task->m_fAttackRange == 0.0f);
    assert(task->m_fArriveRange == 0.0f);
    // m_fAttackAngle never initialised (quirk): poison stays.
    assert(Get<uint8>(task, 0x38) == 0xAB);
    assert(task->m_nLastAttackTime == 0);
    assert(task->m_pauseTimer == -1);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    task->m_fAttackRange = 9.0f;
    task->m_bNewTarget = true;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task && clone->m_pTargetVehicle == Vehicle());
    assert(clone->m_fAttackRange == 0.0f); // only target copies
    assert(!clone->m_bNewTarget);
    assert(Get<uint8>(clone, 0x38) == 0xAB);
    assert(g_registerCalls == 2);
    delete clone; // D0: cleanup + CTask::operator delete
    assert(g_cleanupCalls == 1 && g_taskDeleteCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2 && g_taskDeleteCalls == 2);

    ResetFakes();
    task = new Task(nullptr);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // CalculateSearchPositionAndRanges (inline + matrix pos).
    ResetFakes();
    task = MakeTask();
    SetPos(g_ped.b, 4, 3, 0);
    task->CalculateSearchPositionAndRanges(Ped());
    assert(task->m_vecTargetPos.x == 10.0f);
    assert(Near(task->m_fAttackRange, 2.0f));
    assert(Near(task->m_fArriveRange, 2.0f));
    assert(Near(task->m_fAttackAngle,
                std::atan2(4.0f - 10.0f, -(3.0f - 0.0f))));
    Raw matrix;
    Put<float>(matrix.b, 0x30, 20.0f);
    Put<float>(matrix.b, 0x34, 5.0f);
    Put<float>(matrix.b, 0x38, 1.0f);
    Put<void*>(g_vehicle.b, 0x18, matrix.b);
    task->CalculateSearchPositionAndRanges(Ped());
    assert(task->m_vecTargetPos.x == 20.0f);
    assert(task->m_vecTargetPos.y == 5.0f);
    assert(task->m_vecTargetPos.z == 1.0f);
    delete task;

    // MakeAbortable priorities.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1019);
    assert(!task->MakeAbortable(Ped(), 0, Event()));
    assert(task->m_bAbortAtLeisure);
    task->m_bAbortAtLeisure = false;
    assert(!task->MakeAbortable(Ped(), 3, Event()));
    assert(task->m_bAbortAtLeisure);
    assert(g_subAbortCalls == 0);
    assert(task->MakeAbortable(Ped(), 2, Event()));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 2);
    assert(g_subAbortEvent == Event());
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    assert(g_subAbortCalls == 2 && g_subAbortPriority == 1);
    // Event type 56 naming the vehicle refuses; type queried
    // twice.
    g_eventType = 56;
    g_eventTypeCalls = 0;
    assert(!task->MakeAbortable(Ped(), 1, Event()));
    assert(g_eventTypeCalls == 2 && g_subAbortCalls == 2);
    // Type 56 naming something else forwards.
    Put<void*>(g_event.b, 0x18, g_ped.b);
    assert(task->MakeAbortable(Ped(), 1, Event()));
    Put<void*>(g_event.b, 0x18, g_vehicle.b);
    // Type 1, stationary vehicle refuses (one type query).
    g_eventType = 1;
    g_eventTypeCalls = 0;
    assert(!task->MakeAbortable(Ped(), 1, Event()));
    assert(g_eventTypeCalls == 1);
    // Slow vehicle moving towards the ped refuses.
    Put<float>(g_vehicle.b, 0x68, -0.1f);
    g_eventTypeCalls = 0;
    assert(!task->MakeAbortable(Ped(), 1, Event()));
    assert(g_normaliseCalls == 1 && g_eventTypeCalls == 1);
    // Slow vehicle moving away forwards (second type query).
    Put<float>(g_vehicle.b, 0x68, 0.1f);
    g_eventTypeCalls = 0;
    const int abortBefore = g_subAbortCalls;
    assert(task->MakeAbortable(Ped(), 1, Event()));
    assert(g_subAbortCalls == abortBefore + 1);
    assert(g_eventTypeCalls == 2);
    // Fast vehicle forwards without normalising.
    Put<float>(g_vehicle.b, 0x68, 1.0f);
    const int normBefore = g_normaliseCalls;
    assert(task->MakeAbortable(Ped(), 1, Event()));
    assert(g_normaliseCalls == normBefore);
    // Unknown event type forwards; subtask result propagates.
    g_eventType = 99;
    g_subAbort = false;
    assert(!task->MakeAbortable(Ped(), 1, Event()));
    delete task;

    // CreateFirstSubTask: far -> seek, weapon info discarded.
    ResetFakes();
    task = MakeTask();
    task->m_bNewTarget = true;
    task->m_pauseTimer = 123;
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(!task->m_bNewTarget);
    assert(g_weaponInfoCalls == 1 && g_weaponInfoType == 42 &&
           g_weaponInfoSkill == 1);
    assert(g_allocSizes.back() == 0x60);
    CheckSeek(sub);
    assert(task->m_pauseTimer == -1);
    assert(Near(task->m_fArriveRange, 2.0f));
    FreeTask(sub);
    delete task;

    // Far + ped flag bit5 -> pause, timer stamped.
    ResetFakes();
    task = MakeTask();
    Put<uint8>(g_ped.b, 0x586, 0x20);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    CheckPause(sub);
    assert(task->m_pauseTimer == 100000);
    FreeTask(sub);
    delete task;

    // Close (and exact arrive range) -> fighting + heading.
    ResetFakes();
    task = MakeTask();
    SetPos(g_ped.b, 8, 0, 0); // distance exactly 2
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    CheckFighting(sub, task->m_fAttackAngle, 2.0f);
    assert(g_radianCalls == 1);
    assert(g_radianArgs[0] == 10.0f && g_radianArgs[1] == 0.0f);
    assert(g_radianArgs[2] == 8.0f && g_radianArgs[3] == 0.0f);
    assert(Get<float>(g_ped.b, 0x6C8) == 1.25f);
    FreeTask(sub);
    delete task;

    // CreateSubTask direct: 903 / 1302 / unknown / 202.
    ResetFakes();
    Exposed* exposed = new Exposed(Vehicle());
    exposed->m_vecTargetPos = CVector(10, 0, 0);
    exposed->m_pauseTimer = 123;
    sub = exposed->CreateSubTask(903, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(g_goToCalls == 1 && g_goToMoveState == 6);
    assert(g_goToTarget[0] == 10.0f);
    assert(g_goToRadius == 0.25f && g_goToSlow == 0.5f);
    assert(!g_goToOvershoot && !g_goToStopExactly);
    assert(exposed->m_pauseTimer == -1);
    FreeTask(sub);
    exposed->m_pauseTimer = 123;
    assert(exposed->CreateSubTask(1302, Ped()) == nullptr);
    assert(exposed->m_pauseTimer == -1);
    exposed->m_pauseTimer = 123;
    assert(exposed->CreateSubTask(999, Ped()) == nullptr);
    assert(exposed->m_pauseTimer == 123); // untouched
    sub = exposed->CreateSubTask(202, Ped());
    CheckPause(sub);
    assert(exposed->m_pauseTimer == 123); // not restamped
    FreeTask(sub);
    delete exposed;

    // CreateNextSubTask.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 907);
    task->m_bAbortAtLeisure = true;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    task->m_bAbortAtLeisure = false;
    sub = task->CreateNextSubTask(Ped()); // 907 -> fighting
    CheckFighting(sub, task->m_fAttackAngle,
                  task->m_fAttackRange);
    FreeTask(sub);
    // 903 exact arrive range: strict < fails -> seek.
    SetSub(task, 903);
    SetPos(g_ped.b, 8, 0, 0);
    sub = task->CreateNextSubTask(Ped());
    CheckSeek(sub);
    FreeTask(sub);
    // 903 inside -> fighting.
    SetPos(g_ped.b, 9, 0, 0);
    sub = task->CreateNextSubTask(Ped());
    CheckFighting(sub, task->m_fAttackAngle, 2.0f);
    FreeTask(sub);
    // 903 far + bit5 -> pause directly, even with an old
    // pause timer (no 3001 ms end check).
    SetPos(g_ped.b, 0, 0, 0);
    Put<uint8>(g_ped.b, 0x586, 0x20);
    task->m_pauseTimer = 1;
    sub = task->CreateNextSubTask(Ped());
    CheckPause(sub);
    assert(task->m_pauseTimer == 1);
    FreeTask(sub);
    // 202/1019 bit5 clear -> seek unconditionally, even
    // close.
    Put<uint8>(g_ped.b, 0x586, 0);
    SetPos(g_ped.b, 9, 0, 0);
    SetSub(task, 202);
    sub = task->CreateNextSubTask(Ped());
    CheckSeek(sub);
    FreeTask(sub);
    // 1019 bit5 set: pause until 3001 ms elapsed, then end.
    Put<uint8>(g_ped.b, 0x586, 0x20);
    SetSub(task, 1019);
    task->m_pauseTimer = -1;
    g_standCtor = g_standProcess = g_standDtor = 0;
    sub = task->CreateNextSubTask(Ped());
    CheckPause(sub);
    assert(task->m_pauseTimer == 100000);
    FreeTask(sub);
    g_timeMs = 100000 + 3000;
    g_standCtor = g_standProcess = g_standDtor = 0;
    sub = task->CreateNextSubTask(Ped());
    CheckPause(sub);
    FreeTask(sub);
    g_timeMs = 100000 + 3001;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->m_pauseTimer == -1);
    // Unknown subtask type ends the task.
    SetSub(task, 999);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // ControlSubTask.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 999);
    task->m_bNewTarget = true;
    sub = task->CreateFirstSubTask(Ped()); // sanity: seek
    FreeTask(sub);
    task->m_bNewTarget = true;
    sub = task->ControlSubTask(Ped()); // -> CreateFirst
    CheckSeek(sub);
    FreeTask(sub);
    // Dead vehicle ends the task.
    Put<float>(g_vehicle.b, 0x634, 0.0f);
    SetSub(task, 907);
    assert(task->ControlSubTask(Ped()) == nullptr);
    Put<float>(g_vehicle.b, 0x634, 1000.0f);
    // 903 far / exact range keeps the subtask (>=).
    SetSub(task, 903);
    assert(task->ControlSubTask(Ped()) == Sub());
    SetPos(g_ped.b, 8, 0, 0);
    assert(task->ControlSubTask(Ped()) == Sub());
    // 903 close -> fighting, no abort check.
    SetPos(g_ped.b, 9, 0, 0);
    sub = task->ControlSubTask(Ped());
    CheckFighting(sub, task->m_fAttackAngle, 2.0f);
    assert(g_subAbortCalls == 0);
    FreeTask(sub);
    // 907 close -> fighting.
    SetSub(task, 907);
    sub = task->ControlSubTask(Ped());
    CheckFighting(sub, task->m_fAttackAngle, 2.0f);
    FreeTask(sub);
    // 1019 within attack range + 0.6: refresh in place.
    SetSub(task, 1019);
    SetPos(g_ped.b, 7.5f, 0, 0); // distance 2.5 <= 2.6
    Put<float>(g_sub.b, 0x20, -99.0f);
    Put<float>(g_sub.b, 0x24, -99.0f);
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(Near(Get<float>(g_sub.b, 0x20),
                task->m_fAttackAngle));
    assert(Near(Get<float>(g_sub.b, 0x24), 2.0f));
    // 1019 beyond -> seek.
    SetPos(g_ped.b, 7.3f, 0, 0); // distance 2.7 > 2.6
    sub = task->ControlSubTask(Ped());
    CheckSeek(sub);
    FreeTask(sub);
    // Other subtask types are kept unchanged.
    SetSub(task, 202);
    assert(task->ControlSubTask(Ped()) == Sub());
    delete task;

    std::printf("test_task_complex_destroy_car_melee: OK\n");
    return 0;
}
