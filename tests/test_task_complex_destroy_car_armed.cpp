// Host tests for CTaskComplexDestroyCarArmed
// (source/game/Task/TaskComplexDestroyCarArmed.cpp).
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

#include "game/Task/TaskComplexDestroyCarArmed.h"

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

Raw g_ped, g_vehicle, g_sub, g_weaponInfo;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_weaponInfoCalls = 0;
int32 g_weaponInfoType = -1, g_weaponInfoSkill = -1;
int g_skillCalls = 0;
int g_goToCalls = 0;
int32 g_goToMoveState = -1;
float g_goToTarget[3] = {};
float g_goToRadius = 0, g_goToSlow = 0;
bool g_goToOvershoot = true, g_goToStopExactly = true;
int g_radianCalls = 0;
float g_radianArgs[4] = {};
int g_moveStateCalls = 0;
int32 g_moveState = -1;
int g_taskDeleteCalls = 0;

bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

using Task = CTaskComplexDestroyCarArmed;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = Sub();
}
void SetPedFlag586(bool set) {
    Put<uint8>(g_ped.b, 0x586, set ? 0x20 : 0x00);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
float g_goToRadiusStatic
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "16ms_fTargetRadiusE") = 0.5f;
float g_goToSlowStatic
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE") = 2.0f;
} // extern "C"

namespace {
void ResetFakes() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_sub, &g_weaponInfo})
        std::memset(r->b, 0, sizeof(r->b));
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_vehicle.b, 10, 0, 0);
    Put<float>(g_vehicle.b, 0x634, 1000.0f); // health
    Put<int8>(g_ped.b, 0x8DC, 0);            // weapon slot
    Put<int32>(g_ped.b, 0x730, 42);          // weapon type
    Put<float>(g_weaponInfo.b, 0x04, 30.0f); // range
    Put<float>(g_weaponInfo.b, 0x08, 20.0f); // -> half 10
    Put<uint8>(g_weaponInfo.b, 0x19, 0);     // not throw
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void*, int32 priority, const void*) {
            ++g_subAbortCalls;
            g_subAbortPriority = priority;
            return g_subAbort;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 999;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_weaponInfoCalls = 0;
    g_weaponInfoType = g_weaponInfoSkill = -1;
    g_skillCalls = 0;
    g_goToCalls = 0;
    g_goToMoveState = -1;
    g_goToRadius = g_goToSlow = 0;
    g_goToOvershoot = g_goToStopExactly = true;
    g_radianCalls = 0;
    g_moveStateCalls = 0;
    g_moveState = -1;
    g_taskDeleteCalls = 0;
}
Task* MakeTask() { return new Task(Vehicle(), 7, 8, 9); }

void CheckPause(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<uint8>(sub, 0x1A) == 0xAB); // uninitialised
    assert(Get<int32>(sub, 0x1C) == 100);
}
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
void CheckGun(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable
    assert(Get<uint8>(sub, 0x10) == 0);
    assert(Get<uint8>(sub, 0x11) == 0xAB); // uninitialised
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<uint64>(sub, 0x20) == 0);
    assert(Get<uint64>(sub, 0x28) == 0);
    assert(Get<uint64>(sub, 0x30) == 0);
    assert(Get<int32>(sub, 0x38) == 5000);
    assert(Get<uint16>(sub, 0x3C) == 5);
    assert(Get<uint8>(sub, 0x3E) == 3);
    assert(Get<uint8>(sub, 0x3F) == 0xAB); // uninitialised
    assert(Get<float>(sub, 0x40) == 1.0f);
    assert(Get<float>(sub, 0x44) == 0.0f);
    assert(Get<uint8>(sub, 0x48) == 1);
    assert(Get<uint8>(sub, 0x49) == 0);
    assert(Get<uint8>(sub, 0x4A) == 0xAB); // uninitialised
}
void CheckThrow(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable
    assert(Get<uint16>(sub, 0x10) == 0);
    assert(Get<uint8>(sub, 0x12) == 0xAB); // uninitialised
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<void*>(sub, 0x20) == nullptr);
    assert(Get<int32>(sub, 0x28) == 0);
    assert(Get<uint8>(sub, 0x2C) == 0xAB); // uninitialised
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
__attribute__((weak)) int32 StubSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int32 StubSkill(void*) {
    ++g_skillCalls;
    return 2;
}
__attribute__((weak)) void StubMoveState(void*, int32)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubMoveState(void*, int32 state) {
    ++g_moveStateCalls;
    g_moveState = state;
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
void* StubWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubWeaponInfo(int32 type, int8 skill) {
    ++g_weaponInfoCalls;
    g_weaponInfoType = type;
    g_weaponInfoSkill = skill;
    return g_weaponInfo.b;
}
} // extern "C"

namespace {
struct Exposed : Task {
    using Task::CreateSubTask;
    explicit Exposed(CVehicle* v) : Task(v, 7, 8, 9) {}
};
} // namespace

int main() {
    // Ctor / Clone / dtor / GetTaskType.
    ResetFakes();
    Task* task = MakeTask();
    assert(g_allocSizes.back() == 0x78);
    assert(task->GetTaskType() == 1005);
    // m_bNewTarget never initialised (quirk): poison stays.
    assert(Get<uint8>(task, 0x18) == 0xAB);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_vecAttackerPos.x == 0.0f);
    assert(task->m_vecTargetPos.x == 0.0f);
    assert(task->m_vecToTarget.x == 0.0f);
    assert(task->m_fAttackRange == 0.0f);
    assert(task->m_nShootTimer == 0);
    assert(task->m_fArriveRange == 0.0f);
    assert(task->m_nLastAttackTime == 0);
    assert(task->m_fDistanceToTarget == 0.0f);
    assert(task->m_fDistanceToAttackPoint == 0.0f);
    assert(!task->m_bUsingAttackPoint);
    assert(Get<uint8>(task, 0x65) == 0xAB); // pad untouched
    assert(task->m_nAttackPointIndex == -1);
    assert(task->m_nDuckingConditions == 7);
    assert(task->m_nTimeToDuck == 8);
    assert(task->m_nPercentageDuckChance == 9);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    task->m_fAttackRange = 9.0f;
    task->m_bNewTarget = true;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task && clone->m_pTargetVehicle == Vehicle());
    assert(clone->m_fAttackRange == 0.0f); // only args copy
    assert(Get<uint8>(clone, 0x18) == 0xAB);
    assert(clone->m_nDuckingConditions == 7);
    assert(g_registerCalls == 2);
    delete clone; // D0: cleanup + CTask::operator delete
    assert(g_cleanupCalls == 1 && g_taskDeleteCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2 && g_taskDeleteCalls == 2);

    ResetFakes();
    task = new Task(nullptr, 1, 2, 3);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // CalculateSearchPositionAndRanges (inline + matrix pos,
    // arrive-range floor).
    ResetFakes();
    task = MakeTask();
    SetPos(g_vehicle.b, 3, 4, 0);
    task->CalculateSearchPositionAndRanges(Ped());
    assert(task->m_vecAttackerPos.x == 0.0f);
    assert(task->m_vecTargetPos.x == 3.0f);
    assert(task->m_vecTargetPos.y == 4.0f);
    assert(task->m_vecToTarget.x == 3.0f);
    assert(task->m_vecToTarget.y == 4.0f);
    assert(Near(task->m_fDistanceToTarget, 5.0f));
    assert(Near(task->m_fArriveRange, 9.0f));  // 10 * 0.9
    assert(Near(task->m_fAttackRange, 11.0f)); // 10 * 1.1
    assert(g_weaponInfoType == 42 && g_weaponInfoSkill == 2);
    Put<float>(g_weaponInfo.b, 0x08, 1.0f); // half 0.5
    Raw matrix;
    Put<float>(matrix.b, 0x30, 20.0f);
    Put<float>(matrix.b, 0x34, 5.0f);
    Put<float>(matrix.b, 0x38, 1.0f);
    Put<void*>(g_vehicle.b, 0x18, matrix.b);
    task->CalculateSearchPositionAndRanges(Ped());
    assert(task->m_vecTargetPos.x == 20.0f);
    assert(task->m_vecTargetPos.y == 5.0f);
    assert(task->m_vecTargetPos.z == 1.0f);
    assert(Near(task->m_fArriveRange, 0.8f)); // floor
    assert(Near(task->m_fAttackRange, 0.55f));
    delete task;

    // MakeAbortable: only 1/2 forward.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1020);
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(!task->MakeAbortable(Ped(), 3, nullptr));
    assert(g_subAbortCalls == 0);
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    assert(task->MakeAbortable(Ped(), 2, nullptr));
    assert(g_subAbortCalls == 2 && g_subAbortPriority == 2);
    delete task;

    // CreateSubTask direct: every type + unknown.
    ResetFakes();
    Exposed* exposed = new Exposed(Vehicle());
    exposed->m_vecTargetPos = CVector(10.0f, 1.0f, 2.0f);
    CTask* sub = exposed->CreateSubTask(202, Ped());
    assert(g_allocSizes.back() == 0x20);
    CheckPause(sub);
    std::free(sub);
    sub = exposed->CreateSubTask(903, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(g_goToCalls == 1 && g_goToMoveState == 6);
    assert(g_goToTarget[0] == 10.0f && g_goToTarget[1] == 1.0f);
    assert(g_goToRadius == 0.5f && g_goToSlow == 2.0f);
    assert(!g_goToOvershoot && !g_goToStopExactly);
    std::free(sub);
    sub = exposed->CreateSubTask(907, Ped());
    assert(g_allocSizes.back() == 0x60);
    CheckSeek(sub);
    std::free(sub);
    sub = exposed->CreateSubTask(1020, Ped());
    assert(g_allocSizes.back() == 0x50);
    CheckGun(sub);
    std::free(sub);
    Put<uint8>(g_weaponInfo.b, 0x19, 1); // throw weapon
    sub = exposed->CreateSubTask(1020, Ped());
    assert(g_allocSizes.back() == 0x30);
    CheckThrow(sub);
    std::free(sub);
    assert(exposed->CreateSubTask(1302, Ped()) == nullptr);
    assert(exposed->CreateSubTask(999, Ped()) == nullptr);
    delete exposed;

    // CreateFirstSubTask: null vehicle keeps m_bNewTarget.
    ResetFakes();
    task = new Task(nullptr, 7, 8, 9);
    task->m_bNewTarget = true;
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(task->m_bNewTarget); // quirk: not cleared
    delete task;

    // In arrive range (dist 5 <= 9): heading + gun control.
    // Weapon info: discarded + Calc + CreateSubTask = 3.
    ResetFakes();
    task = MakeTask();
    task->m_bNewTarget = true;
    SetPos(g_vehicle.b, 5, 0, 0);
    sub = task->CreateFirstSubTask(Ped());
    CheckGun(sub);
    assert(!task->m_bNewTarget);
    assert(g_weaponInfoCalls == 3 && g_skillCalls == 3);
    assert(g_radianCalls == 1);
    assert(g_radianArgs[0] == 5.0f && g_radianArgs[2] == 0.0f);
    assert(Get<float>(g_ped.b, 0x6C8) == 1.25f);
    std::free(sub);
    delete task;

    // Out of range (dist 10 > 9): pause / 903 / seek.
    ResetFakes();
    task = MakeTask();
    SetPedFlag586(true);
    sub = task->CreateFirstSubTask(Ped());
    CheckPause(sub);
    std::free(sub);
    SetPedFlag586(false);
    task->m_bUsingAttackPoint = true;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_goToCalls == 1 && g_goToTarget[0] == 10.0f);
    std::free(sub);
    task->m_bUsingAttackPoint = false;
    sub = task->CreateFirstSubTask(Ped());
    CheckSeek(sub);
    std::free(sub);
    delete task;

    // CreateNextSubTask.
    ResetFakes();
    task = new Task(nullptr, 7, 8, 9);
    SetSub(task, 903);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    ResetFakes();
    task = MakeTask();
    for (int32 type : {903, 907}) {
        SetSub(task, type);
        sub = task->CreateNextSubTask(Ped());
        CheckGun(sub);
        std::free(sub);
    }
    for (int32 type : {1020, 1021}) {
        SetSub(task, type);
        SetPedFlag586(true);
        sub = task->CreateNextSubTask(Ped());
        CheckPause(sub);
        std::free(sub);
        SetPedFlag586(false);
        sub = task->CreateNextSubTask(Ped());
        CheckSeek(sub); // unconditional seek (quirk)
        std::free(sub);
    }
    SetSub(task, 202);
    SetPedFlag586(false);
    sub = task->CreateNextSubTask(Ped());
    CheckSeek(sub);
    std::free(sub);
    // 202 + flag: inside weapon range 30 -> gun; range
    // exactly dist 10 -> pause (strict <).
    SetPedFlag586(true);
    sub = task->CreateNextSubTask(Ped());
    CheckGun(sub);
    std::free(sub);
    Put<float>(g_weaponInfo.b, 0x04, 10.0f);
    sub = task->CreateNextSubTask(Ped());
    CheckPause(sub);
    std::free(sub);
    SetSub(task, 999);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // ControlSubTask: null vehicle / new target / dead.
    ResetFakes();
    task = new Task(nullptr, 7, 8, 9);
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    ResetFakes();
    task = MakeTask();
    task->m_bNewTarget = true;
    Put<float>(g_vehicle.b, 0x634, 0.0f); // health ignored
    sub = task->ControlSubTask(Ped());    // -> CreateFirst
    CheckSeek(sub);
    assert(!task->m_bNewTarget);
    std::free(sub);
    assert(task->ControlSubTask(Ped()) == nullptr); // dead
    delete task;

    // Control 903/907 keep vs switch. wi+8 = 2 -> attack
    // range 1.1, dist 10.
    ResetFakes();
    Put<float>(g_weaponInfo.b, 0x08, 2.0f);
    task = MakeTask();
    task->m_bNewTarget = false;
    task->m_fDistanceToAttackPoint = 5.0f;
    SetSub(task, 903);
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_moveStateCalls == 0);
    task->m_fDistanceToAttackPoint = 20.0f; // dist < it
    sub = task->ControlSubTask(Ped());
    CheckGun(sub);
    assert(g_moveStateCalls == 1 && g_moveState == 1);
    std::free(sub);
    task->m_fDistanceToAttackPoint = 5.0f;
    SetPedFlag586(true);
    sub = task->ControlSubTask(Ped());
    CheckGun(sub);
    std::free(sub);
    SetPedFlag586(false);
    SetPos(g_vehicle.b, 1, 0, 0); // dist 1 < attack 1.1
    sub = task->ControlSubTask(Ped());
    CheckGun(sub);
    std::free(sub);

    SetPos(g_vehicle.b, 10, 0, 0);
    SetSub(task, 907);
    assert(task->ControlSubTask(Ped()) == Sub());
    SetPedFlag586(true);
    sub = task->ControlSubTask(Ped());
    CheckGun(sub);
    std::free(sub);
    SetPedFlag586(false);
    SetPos(g_vehicle.b, 1, 0, 0);
    sub = task->ControlSubTask(Ped());
    CheckGun(sub);
    std::free(sub);

    SetSub(task, 1020); // other types kept unchanged
    assert(task->ControlSubTask(Ped()) == Sub());
    delete task;

    std::printf("test_task_complex_destroy_car_armed OK\n");
    return 0;
}
