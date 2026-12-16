// Host tests for CTaskComplexFollowNodeRouteShooting
// (source/game/Task/TaskComplexFollowNodeRouteShooting.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the CTask/CTaskComplex base
// stubs are strong because tests/collision_stubs.cpp carries
// weak inert ones. No libc/libm/std::/vtable stubs; the base
// class typeinfo storage is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Task/TaskComplexFollowNodeRouteShooting.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_ped, g_target, g_intelligence, g_sub, g_secondary,
    g_weaponInfo, g_sentinel;
void* g_secondaryVtable[16];
int g_secondaryType = 1017;
int g_secondaryAbortCalls = 0;
void* g_abortPed = nullptr;
int32 g_abortPriority = -1;
const void* g_abortEvent = reinterpret_cast<const void*>(1);
int32 FakeSecondaryType(const void*) { return g_secondaryType; }
bool FakeSecondaryAbort(void*, void* ped, int32 priority,
                        const void* event) {
    ++g_secondaryAbortCalls;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return true; // discarded by CreateNextSubTask
}

int g_registerCalls = 0;
int g_cleanupCalls = 0;
int g_baseCtorCalls = 0;
bool g_baseCtorBlending = false;
bool g_baseCtorKeep = false;
int g_baseNextCalls = 0;
int g_baseFirstCalls = 0;
int g_baseControlCalls = 0;
void* g_baseNextResult = nullptr;
void* g_secondaryPtr = nullptr;
int g_getSecondaryCalls = 0;
int g_setSecondaryCalls = 0;
void* g_setSecondaryTask = nullptr;
int g_controlGunCalls = 0;
int8 g_controlGunCommand = -1;
void* g_controlGunTarget = nullptr;
int g_useGunCtorCalls = 0;
void* g_useGunTarget = nullptr;
CVector g_useGunCoords;
int8 g_useGunCommand = -1;
int16 g_useGunBurst = -1;
uint8 g_useGunAim = 0xFF;
std::size_t g_allocSize = 0;
int g_weaponSkillCalls = 0;
int g_weaponInfoCalls = 0;
int32 g_weaponInfoType = -1;
int32 g_weaponInfoSkill = -1;

void ResetFakes() {
    g_secondaryType = 1017;
    g_secondaryAbortCalls = 0;
    g_abortPed = nullptr;
    g_abortPriority = -1;
    g_abortEvent = reinterpret_cast<const void*>(1);
    g_registerCalls = g_cleanupCalls = 0;
    g_baseCtorCalls = 0;
    g_baseCtorBlending = g_baseCtorKeep = false;
    g_baseNextCalls = g_baseFirstCalls = g_baseControlCalls = 0;
    g_baseNextResult = nullptr;
    g_secondaryPtr = nullptr;
    g_getSecondaryCalls = 0;
    g_setSecondaryCalls = 0;
    g_setSecondaryTask = nullptr;
    g_controlGunCalls = 0;
    g_controlGunCommand = -1;
    g_controlGunTarget = nullptr;
    g_useGunCtorCalls = 0;
    g_useGunTarget = nullptr;
    g_useGunCommand = -1;
    g_useGunBurst = -1;
    g_useGunAim = 0xFF;
    g_allocSize = 0;
    g_weaponSkillCalls = g_weaponInfoCalls = 0;
    g_weaponInfoType = g_weaponInfoSkill = -1;
    for (Raw* r : {&g_ped, &g_target, &g_intelligence, &g_sub,
                   &g_secondary, &g_weaponInfo})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_secondaryVtable)
        slot = nullptr;
    g_secondaryVtable[5] =
        reinterpret_cast<void*>(&FakeSecondaryType);
    g_secondaryVtable[7] =
        reinterpret_cast<void*>(&FakeSecondaryAbort);
    Put<void*>(g_secondary.b, 0, g_secondaryVtable);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<int8>(g_ped.b, 0x8DC, 2);          // weapon slot
    Put<int32>(g_ped.b, 0x730 + 2 * 0x20, 31); // weapon type
    Put<uint8>(g_weaponInfo.b, 0x18, 2);   // flags bit 1
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
using Task = CTaskComplexFollowNodeRouteShooting;
Task* MakeTask(CPed* target, int32 moveState = 7) {
    return new Task(moveState, CVector(1.0f, 2.0f, 3.0f),
                    target, 0.5f, 3.0f, 2.0f, true, 50000);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char followNodeRouteTypeInfo[32]
    asm("_ZTI27CTaskComplexFollowNodeRoute");
int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 10000;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
// Base ctor/dtor: minimal field init mirroring the reversed
// FollowNodeRoute implementation.
__attribute__((weak)) void StubBaseCtor(void* self, int32 moveState,
                                        const CVector& target,
                                        float targetRadius,
                                        float slowDownDistance,
                                        float threshold, bool keep,
                                        int32 time, bool blending)
    asm("_ZN27CTaskComplexFollowNodeRouteC2EiRK7CVectorfffbib");
__attribute__((weak)) void StubBaseCtor(void* self, int32 moveState,
                                        const CVector& target,
                                        float targetRadius,
                                        float slowDownDistance,
                                        float threshold, bool keep,
                                        int32 time, bool blending) {
    ++g_baseCtorCalls;
    g_baseCtorKeep = keep;
    g_baseCtorBlending = blending;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<CVector>(self, 0x18, target);
    Put<int32>(self, 0x24, moveState);
    Put<float>(self, 0x28, targetRadius);
    Put<float>(self, 0x2C, slowDownDistance);
    Put<float>(self, 0x30, threshold);
    Put<uint16>(self, 0x34, 0xFFFF);
    Put<uint16>(self, 0x36, 0xFFFF);
    Put<void*>(self, 0x38, nullptr);
    Put<void*>(self, 0x40, nullptr);
    Put<uint16>(self, 0x48, 0xFFFF);
    Put<int32>(self, 0x4C, 0);
    Put<int32>(self, 0x50, time);
    Put<uint64>(self, 0x54, 0);
    Put<uint16>(self, 0x5C, 0);
    uint8 flags = Get<uint8>(self, 0x60) & ~0x09;
    if (keep)
        flags |= 0x01;
    if (blending) {
        flags = (flags & ~0x60) | 0x08;
        Put<uint64>(self, 0x64, 0);
        Put<uint64>(self, 0x6C, 0);
    }
    Put<uint8>(self, 0x60, flags);
}
__attribute__((weak)) void StubBaseDtor(void*)
    asm("_ZN27CTaskComplexFollowNodeRouteD2Ev");
__attribute__((weak)) void StubBaseDtor(void*) {}
__attribute__((weak)) void* StubBaseCreateNext(void*, void*)
    asm("_ZN27CTaskComplexFollowNodeRoute17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubBaseCreateNext(void*, void*) {
    ++g_baseNextCalls;
    return g_baseNextResult;
}
__attribute__((weak)) void* StubBaseCreateFirst(void*, void*)
    asm("_ZN27CTaskComplexFollowNodeRoute18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubBaseCreateFirst(void*, void*) {
    ++g_baseFirstCalls;
    return g_sentinel.b;
}
__attribute__((weak)) void* StubBaseControl(void*, void*)
    asm("_ZN27CTaskComplexFollowNodeRoute14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubBaseControl(void*, void*) {
    ++g_baseControlCalls;
    return g_sub.b;
}
__attribute__((weak)) bool StubBaseMakeAbortable(void*, void*,
                                                 int32,
                                                 const void*)
    asm("_ZN27CTaskComplexFollowNodeRoute13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubBaseMakeAbortable(void*, void*,
                                                 int32,
                                                 const void*) {
    return false;
}
__attribute__((weak)) void StubBaseStopTimer(void*, const void*)
    asm("_ZN27CTaskComplexFollowNodeRoute9StopTimerEPK6CEvent");
__attribute__((weak)) void StubBaseStopTimer(void*, const void*) {}
__attribute__((weak)) void StubBaseSerialize(void*)
    asm("_ZN27CTaskComplexFollowNodeRoute9SerializeEv");
__attribute__((weak)) void StubBaseSerialize(void*) {}
__attribute__((weak)) void* StubGetTaskSecondary(const void* tm,
                                                  int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetTaskSecondary(const void* tm,
                                                  int32 slot) {
    assert(tm == g_intelligence.b + 8);
    assert(slot == 0);
    ++g_getSecondaryCalls;
    return g_secondaryPtr;
}
__attribute__((weak)) void StubSetTaskSecondary(void* tm, void* task,
                                                int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetTaskSecondary(void* tm, void* task,
                                                int32 slot) {
    assert(tm == g_intelligence.b + 8);
    assert(slot == 0);
    ++g_setSecondaryCalls;
    g_setSecondaryTask = task;
}
__attribute__((weak)) void StubUseGunCtor(void*, void* target,
                                          CVector coords,
                                          int8 command,
                                          int16 burst, uint8 aim)
    asm("_ZN17CTaskSimpleUseGunC1EP7CEntity7CVectorash");
__attribute__((weak)) void StubUseGunCtor(void*, void* target,
                                          CVector coords,
                                          int8 command,
                                          int16 burst, uint8 aim) {
    ++g_useGunCtorCalls;
    g_useGunTarget = target;
    g_useGunCoords = coords;
    g_useGunCommand = command;
    g_useGunBurst = burst;
    g_useGunAim = aim;
}
__attribute__((weak)) bool StubControlGun(void*, void*, void* target,
                                          int8 command)
    asm("_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya");
__attribute__((weak)) bool StubControlGun(void*, void*, void* target,
                                          int8 command) {
    ++g_controlGunCalls;
    g_controlGunTarget = target;
    g_controlGunCommand = command;
    return true;
}
__attribute__((weak)) int32 StubGetWeaponSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int32 StubGetWeaponSkill(void*) {
    ++g_weaponSkillCalls;
    return 5;
}
__attribute__((weak)) void* StubGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
__attribute__((weak)) void* StubGetWeaponInfo(int32 type,
                                               int8 skill) {
    ++g_weaponInfoCalls;
    g_weaponInfoType = type;
    g_weaponInfoSkill = skill;
    return g_weaponInfo.b;
}
} // extern "C"

// --- strong stubs (base with weak inert collision stubs) -------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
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
} // extern "C"

int main() {
    ResetFakes();
    timeInMilliseconds = 10000;
    assert(Task::ms_iShootTime == 6000);
    assert(Task::ms_iShootRecoverTime == 1500);

    // Ctor: blending forced on, target registered once, gun
    // timer zeroed, its padding untouched (poison survives).
    Task* task = MakeTask(Target());
    assert(task->GetTaskType() == 937);
    assert(g_allocSize == 0x90);
    assert(g_baseCtorCalls == 1 && g_baseCtorBlending);
    assert(g_baseCtorKeep);
    assert(task->m_pTargetPed == Target());
    assert(task->m_iMoveState == 7 && task->m_iTime == 50000);
    assert(task->m_vTarget.x == 1.0f && task->m_vTarget.z == 3.0f);
    assert(task->m_gunTimer.m_iStartTime == 0);
    assert(task->m_gunTimer.m_iDuration == 0);
    assert(task->m_gunTimer.m_bIsActive == 0);
    assert(task->m_gunTimer.m_bIsStopped == 0);
    assert(Get<uint8>(task, 0x8A) == 0xAB); // timer padding
    assert(g_registerCalls == 1);

    // Clone: move state 7 clamped to 6, start node copied,
    // gun timer zeroed (not copied), target re-registered.
    task->m_startNode.Region = 3;
    task->m_startNode.Index = 9;
    task->m_gunTimer.m_bIsActive = 1;
    task->m_gunTimer.m_iStartTime = 1234;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(g_allocSize == 0x90);
    assert(clone->m_iMoveState == 6);
    assert(clone->m_startNode.Region == 3);
    assert(clone->m_startNode.Index == 9);
    assert(clone->m_gunTimer.m_bIsActive == 0);
    assert(clone->m_gunTimer.m_iStartTime == 0);
    assert(clone->m_pTargetPed == Target());
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    g_cleanupCalls = 0;
    task->m_iMoveState = 6;
    clone = static_cast<Task*>(task->Clone());
    assert(clone->m_iMoveState == 6); // below 7: unchanged
    delete clone;
    g_cleanupCalls = 0;
    task->m_gunTimer.m_bIsActive = 0;
    task->m_gunTimer.m_iStartTime = 0;

    // CreateNextSubTask: base result returned as-is, no
    // secondary lookup.
    g_baseNextResult = g_sentinel.b;
    assert(task->CreateNextSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sentinel.b));
    assert(g_baseNextCalls == 1 && g_getSecondaryCalls == 0);

    // Base null, no secondary / non-gun secondary: null, no
    // abort.
    g_baseNextResult = nullptr;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_getSecondaryCalls == 1);
    assert(g_secondaryAbortCalls == 0);
    g_secondaryPtr = g_secondary.b;
    g_secondaryType = 203;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_secondaryAbortCalls == 0);

    // Base null, gun secondary: aborted (ped, 1, nullptr),
    // result discarded, still null (quirk).
    g_secondaryType = 1017;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_secondaryAbortCalls == 1);
    assert(g_abortPed == g_ped.b && g_abortPriority == 1);
    assert(g_abortEvent == nullptr);

    // CreateFirstSubTask: gun timer armed (duration -1),
    // stopped flag preserved, base result returned.
    task->m_gunTimer.m_bIsStopped = 1;
    assert(task->CreateFirstSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sentinel.b));
    assert(g_baseFirstCalls == 1);
    assert(task->m_gunTimer.m_bIsActive == 1);
    assert(task->m_gunTimer.m_iStartTime == 10000);
    assert(task->m_gunTimer.m_iDuration == -1);
    assert(task->m_gunTimer.m_bIsStopped == 1); // quirk
    task->m_gunTimer.m_bIsStopped = 0;

    // ControlSubTask, gun secondary, timer just armed by
    // CreateFirst (start-1 <= now): expired, last command 3
    // switches to the recover period + command 6.
    Put<int8>(g_secondary.b, 0x18, 3);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_baseControlCalls == 1);
    assert(g_controlGunCalls == 1 && g_controlGunCommand == 6);
    assert(g_controlGunTarget == g_target.b);
    assert(task->m_gunTimer.m_iStartTime == 10000);
    assert(task->m_gunTimer.m_iDuration == 1500);
    assert(task->m_gunTimer.m_bIsActive == 1);

    // Gun secondary, timer inactive: command 3.
    task->m_gunTimer.m_bIsActive = 0;
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 2 && g_controlGunCommand == 3);

    // Gun secondary, timer active and not expired: command 3.
    task->m_gunTimer.m_bIsActive = 1;
    task->m_gunTimer.m_iStartTime = 10000;
    task->m_gunTimer.m_iDuration = 6000;
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 3 && g_controlGunCommand == 3);

    // Stopped timer is restarted from now before the test.
    task->m_gunTimer.m_bIsStopped = 1;
    task->m_gunTimer.m_iStartTime = 0;
    task->ControlSubTask(Ped());
    assert(task->m_gunTimer.m_bIsStopped == 0);
    assert(task->m_gunTimer.m_iStartTime == 10000);
    assert(g_controlGunCalls == 4 && g_controlGunCommand == 3);

    // Expired, last command not 3: left alone, timer stays
    // expired.
    Put<int8>(g_secondary.b, 0x18, 6);
    task->m_gunTimer.m_iStartTime = 1000;
    task->m_gunTimer.m_iDuration = 1500;
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 4);
    assert(task->m_gunTimer.m_iStartTime == 1000);

    // Non-gun secondary: no gun control, timer untouched,
    // base control still runs.
    g_secondaryType = 203;
    const int baseControlBefore = g_baseControlCalls;
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 4);
    assert(g_baseControlCalls == baseControlBefore + 1);
    assert(task->m_gunTimer.m_iStartTime == 1000);
    delete task;
    assert(g_cleanupCalls == 1);

    // No secondary: inactive timer does nothing.
    ResetFakes();
    task = MakeTask(Target());
    task->ControlSubTask(Ped());
    assert(g_weaponInfoCalls == 0 && g_useGunCtorCalls == 0);
    assert(g_baseControlCalls == 1);

    // Active but not expired: still nothing.
    task->m_gunTimer.m_bIsActive = 1;
    task->m_gunTimer.m_iStartTime = 10000;
    task->m_gunTimer.m_iDuration = 6000;
    task->ControlSubTask(Ped());
    assert(g_weaponInfoCalls == 0 && g_useGunCtorCalls == 0);

    // Expired but weapon flags bit 1 clear: no gun task,
    // timer unchanged.
    task->m_gunTimer.m_iStartTime = 1000;
    Put<uint8>(g_weaponInfo.b, 0x18, 1);
    task->ControlSubTask(Ped());
    assert(g_weaponInfoCalls == 1);
    assert(g_weaponInfoType == 31 && g_weaponInfoSkill == 5);
    assert(g_weaponSkillCalls == 1);
    assert(g_useGunCtorCalls == 0 && g_setSecondaryCalls == 0);
    assert(task->m_gunTimer.m_iStartTime == 1000);

    // Expired and weapon usable: gun task created (command 3,
    // burst 3, no aim-immediate), installed as secondary 0,
    // shoot timer restarted with ms_iShootTime.
    Put<uint8>(g_weaponInfo.b, 0x18, 3);
    task->ControlSubTask(Ped());
    assert(g_allocSize == 0x58);
    assert(g_useGunCtorCalls == 1);
    assert(g_useGunTarget == g_target.b);
    assert(g_useGunCoords.x == 0.0f && g_useGunCoords.y == 0.0f &&
           g_useGunCoords.z == 0.0f);
    assert(g_useGunCommand == 3 && g_useGunBurst == 3);
    assert(g_useGunAim == 0);
    assert(g_setSecondaryCalls == 1);
    assert(g_setSecondaryTask != nullptr);
    std::free(g_setSecondaryTask);
    assert(task->m_gunTimer.m_iStartTime == 10000);
    assert(task->m_gunTimer.m_iDuration == 6000);
    assert(task->m_gunTimer.m_bIsActive == 1);
    delete task;

    // Null target: no registration, ControlSubTask goes
    // straight to the base (no secondary lookup), no cleanup
    // on delete.
    ResetFakes();
    task = MakeTask(nullptr);
    assert(g_registerCalls == 0);
    g_secondaryPtr = g_secondary.b;
    task->m_gunTimer.m_bIsActive = 1;
    task->ControlSubTask(Ped());
    assert(g_getSecondaryCalls == 0 && g_controlGunCalls == 0);
    assert(g_baseControlCalls == 1);
    delete task;
    assert(g_cleanupCalls == 0);

    // Statics are non-const in the original (TERAMATI).
    Task::ms_iShootTime = 6001;
    assert(Task::ms_iShootTime == 6001);
    Task::ms_iShootTime = 6000;

    std::printf(
        "test_task_complex_follow_node_route_shooting: OK\n");
    return 0;
}
