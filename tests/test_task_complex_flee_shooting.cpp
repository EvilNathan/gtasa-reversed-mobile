// Host tests for CTaskComplexFleeShooting
// (source/game/Task/TaskComplexFleeShooting.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (base-class stubs for
// the not-yet-reversed CTask/CTaskComplex are strong because
// tests/collision_stubs.cpp carries weak inert ones). No
// libc/libm/std::/vtable/typeinfo stubs; the base-class
// typeinfo storage is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Task/TaskComplexFleeShooting.h"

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

Raw g_ped, g_entity, g_intelligence, g_sub, g_secondary,
    g_weaponInfo, g_sentinel;
void* g_subVtable[16];
void* g_secondaryVtable[16];
int g_subType = 910;
int g_subTypeCalls = 0;
int g_secondaryType = 1017;
bool g_subAbortResult = true;
int g_subAbortCalls = 0;
int g_secondaryAbortCalls = 0;
int32 g_abortPriority = -1;
const void* g_abortEvent = nullptr;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
int32 FakeSecondaryType(const void*) { return g_secondaryType; }
bool FakeSubAbort(void*, void*, int32 priority, const void* event) {
    ++g_subAbortCalls;
    g_abortPriority = priority;
    g_abortEvent = event;
    return g_subAbortResult;
}
bool FakeSecondaryAbort(void*, void*, int32 priority,
                        const void* event) {
    ++g_secondaryAbortCalls;
    g_abortPriority = priority;
    g_abortEvent = event;
    return false; // discarded by MakeAbortable
}

int g_registerCalls = 0;
int g_cleanupCalls = 0;
int g_baseFirstCalls = 0;
int g_baseControlCalls = 0;
int g_createSubTaskCalls = 0;
int32 g_createSubTaskType = -1;
void* g_secondaryPtr = nullptr;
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
    g_subType = 910;
    g_subTypeCalls = 0;
    g_secondaryType = 1017;
    g_subAbortResult = true;
    g_subAbortCalls = g_secondaryAbortCalls = 0;
    g_abortPriority = -1;
    g_abortEvent = nullptr;
    g_registerCalls = g_cleanupCalls = 0;
    g_baseFirstCalls = g_baseControlCalls = 0;
    g_createSubTaskCalls = 0;
    g_createSubTaskType = -1;
    g_secondaryPtr = nullptr;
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
    for (Raw* r : {&g_ped, &g_entity, &g_intelligence, &g_sub,
                   &g_secondary, &g_weaponInfo})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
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
CEntity* Entity() { return reinterpret_cast<CEntity*>(g_entity.b); }
using Task = CTaskComplexFleeShooting;
Task* MakeTask(CEntity* entity) {
    return new Task(entity, true, 60.0f, 5000, 111, 222, 1000,
                    1.0f);
}
void SetSubTask(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char smartFleeEntityTypeInfo[32]
    asm("_ZTI27CTaskComplexSmartFleeEntity");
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
// SmartFleeEntity implementation (register/cleanup once).
__attribute__((weak)) void StubBaseCtor(void* self, void* entity,
                                        bool scream,
                                        float safeDistance,
                                        int32 fleeTime, int32 period,
                                        float threshold)
    asm("_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif");
__attribute__((weak)) void StubBaseCtor(void* self, void* entity,
                                        bool scream,
                                        float safeDistance,
                                        int32 fleeTime, int32 period,
                                        float threshold) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<void*>(self, 0x18, entity);
    Put<int32>(self, 0x2C, fleeTime);
    Put<float>(self, 0x30, safeDistance);
    Put<bool>(self, 0x34, scream);
    Put<int32>(self, 0x38, period);
    Put<float>(self, 0x3C, threshold);
    Put<int32>(self, 0x40, 7);
    Put<uint64>(self, 0x44, 0);
    Put<uint16>(self, 0x4C, 0);
    if (entity)
        StubRegister(entity, nullptr);
}
__attribute__((weak)) void StubBaseDtor(void* self)
    asm("_ZN27CTaskComplexSmartFleeEntityD2Ev");
__attribute__((weak)) void StubBaseDtor(void* self) {
    if (Get<void*>(self, 0x18))
        StubCleanup(nullptr, nullptr);
}
__attribute__((weak)) void* StubBaseCreateFirst(void*, void*)
    asm("_ZN27CTaskComplexSmartFleeEntity18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubBaseCreateFirst(void*, void*) {
    ++g_baseFirstCalls;
    return g_sentinel.b;
}
__attribute__((weak)) void* StubBaseControl(void*, void*)
    asm("_ZN27CTaskComplexSmartFleeEntity14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubBaseControl(void*, void*) {
    ++g_baseControlCalls;
    return g_sub.b;
}
__attribute__((weak)) void* StubBaseCreateSubTask(void*, int32 type)
    asm("_ZN27CTaskComplexSmartFleeEntity13CreateSubTaskEi");
__attribute__((weak)) void* StubBaseCreateSubTask(void*,
                                                   int32 type) {
    ++g_createSubTaskCalls;
    g_createSubTaskType = type;
    return type == 1302 ? nullptr : g_sentinel.b;
}
__attribute__((weak)) void StubBaseSerialize(void*)
    asm("_ZN27CTaskComplexSmartFleeEntity9SerializeEv");
__attribute__((weak)) void StubBaseSerialize(void*) {}
__attribute__((weak)) void* StubGetTaskSecondary(const void* tm,
                                                  int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetTaskSecondary(const void* tm,
                                                  int32 slot) {
    assert(tm == g_intelligence.b + 8);
    assert(slot == 0);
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
__attribute__((weak)) void* StubGetWeaponInfo(int32 type, int32 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
__attribute__((weak)) void* StubGetWeaponInfo(int32 type,
                                               int32 skill) {
    ++g_weaponInfoCalls;
    g_weaponInfoType = type;
    g_weaponInfoSkill = skill;
    return g_weaponInfo.b;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
} // extern "C"

int main() {
    ResetFakes();
    timeInMilliseconds = 10000;
    assert(Task::ms_iShootTime == 4000);
    assert(Task::ms_iShootRecoverTime == 4000);

    // Ctor: entity registered twice, gun timer zeroed, flee
    // pos and timer padding untouched (poison survives).
    Task* task = MakeTask(Entity());
    assert(task->GetTaskType() == 928);
    assert(task->m_pFleeEntity == Entity());
    assert(task->m_bScream && task->m_fSafeDistance == 60.0f);
    assert(task->m_iFleeTime == 5000);
    assert(task->m_iShootTime == 111);
    assert(task->m_iShootRecoverTime == 222);
    assert(task->m_iEntityPosCheckPeriod == 1000);
    assert(task->m_fEntityPosChangeThreshold == 1.0f);
    assert(task->m_iMoveState == 7);
    assert(task->m_gunTimer.m_iStartTime == 0);
    assert(task->m_gunTimer.m_iDuration == 0);
    assert(task->m_gunTimer.m_bIsActive == 0);
    assert(task->m_gunTimer.m_bIsStopped == 0);
    assert(Get<uint8>(task, 0x62) == 0xAB); // timer padding
    assert(Get<uint8>(task, 0x20) == 0xAB); // m_vFleePos
    assert(g_registerCalls == 2);

    // Clone: move state and gun timer reset (not copied).
    task->m_iMoveState = 6;
    task->m_gunTimer.m_bIsActive = 1;
    task->m_gunTimer.m_iStartTime = 1234;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(g_allocSize == 0x68);
    assert(clone->m_iMoveState == 7);
    assert(clone->m_gunTimer.m_bIsActive == 0);
    assert(clone->m_gunTimer.m_iStartTime == 0);
    assert(clone->m_iShootTime == 111 && clone->m_bScream);
    delete clone;
    assert(g_cleanupCalls == 2); // double cleanup (quirk)
    g_cleanupCalls = 0;

    // MakeAbortable: no secondary / wrong type / gun task.
    SetSubTask(task);
    const CEvent* event =
        reinterpret_cast<const CEvent*>(g_sentinel.b);
    assert(task->MakeAbortable(Ped(), 3, event));
    assert(g_secondaryAbortCalls == 0 && g_subAbortCalls == 1);
    assert(g_abortPriority == 3 && g_abortEvent == event);
    g_secondaryPtr = g_secondary.b;
    g_secondaryType = 203;
    assert(task->MakeAbortable(Ped(), 3, event));
    assert(g_secondaryAbortCalls == 0 && g_subAbortCalls == 2);
    g_secondaryType = 1017;
    g_subAbortResult = false;
    assert(!task->MakeAbortable(Ped(), 7, event));
    assert(g_secondaryAbortCalls == 1 && g_subAbortCalls == 3);
    assert(g_abortPriority == 7);

    // CreateNextSubTask: double type call, 910->1302 (null),
    // 203->910, anything else null.
    g_subType = 910;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 2);
    assert(g_createSubTaskType == 1302);
    g_subType = 203;
    assert(task->CreateNextSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sentinel.b));
    assert(g_createSubTaskType == 910);
    g_subType = 999;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_createSubTaskCalls == 2);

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

    // ControlSubTask with a non-gun secondary: move state 6,
    // no gun control, base control still runs.
    g_secondaryType = 203;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_iMoveState == 6);
    assert(g_controlGunCalls == 0 && g_baseControlCalls == 1);

    // Gun secondary, timer inactive: command 3.
    g_secondaryType = 1017;
    task->m_gunTimer.m_bIsActive = 0;
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 1 && g_controlGunCommand == 3);
    assert(g_controlGunTarget == g_entity.b);

    // Gun secondary, timer active and not expired: command 3.
    task->m_gunTimer.m_bIsActive = 1;
    task->m_gunTimer.m_iStartTime = 10000;
    task->m_gunTimer.m_iDuration = 111;
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 2 && g_controlGunCommand == 3);

    // Stopped timer is restarted from now before the test.
    task->m_gunTimer.m_bIsStopped = 1;
    task->m_gunTimer.m_iStartTime = 0;
    task->ControlSubTask(Ped());
    assert(task->m_gunTimer.m_bIsStopped == 0);
    assert(task->m_gunTimer.m_iStartTime == 10000);
    assert(g_controlGunCalls == 3 && g_controlGunCommand == 3);

    // Expired, last command 3: recover period + command 6.
    Put<int8>(g_secondary.b, 0x18, 3);
    task->m_gunTimer.m_iStartTime = 9000;
    task->m_gunTimer.m_iDuration = 111; // 9111 <= 10000
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 4 && g_controlGunCommand == 6);
    assert(task->m_gunTimer.m_iStartTime == 10000);
    assert(task->m_gunTimer.m_iDuration == 222);
    assert(task->m_gunTimer.m_bIsActive == 1);

    // Expired, last command not 3: left alone, timer stays
    // expired.
    Put<int8>(g_secondary.b, 0x18, 6);
    task->m_gunTimer.m_iStartTime = 9000;
    task->m_gunTimer.m_iDuration = 222;
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 4);
    assert(task->m_gunTimer.m_iStartTime == 9000);
    delete task;
    assert(g_cleanupCalls == 2);

    // No secondary: move state 7; inactive timer does nothing.
    ResetFakes();
    task = MakeTask(Entity());
    SetSubTask(task);
    task->ControlSubTask(Ped());
    assert(task->m_iMoveState == 7);
    assert(g_weaponInfoCalls == 0 && g_useGunCtorCalls == 0);
    assert(g_baseControlCalls == 1);

    // Active but not expired: still nothing.
    task->m_gunTimer.m_bIsActive = 1;
    task->m_gunTimer.m_iStartTime = 10000;
    task->m_gunTimer.m_iDuration = -1 + 2; // 10001 > 10000
    task->ControlSubTask(Ped());
    assert(g_weaponInfoCalls == 0 && g_useGunCtorCalls == 0);

    // Expired but weapon flags bit 1 clear: no gun task,
    // timer unchanged.
    task->m_gunTimer.m_iStartTime = 9000;
    task->m_gunTimer.m_iDuration = 111;
    Put<uint8>(g_weaponInfo.b, 0x18, 1);
    task->ControlSubTask(Ped());
    assert(g_weaponInfoCalls == 1);
    assert(g_weaponInfoType == 31 && g_weaponInfoSkill == 5);
    assert(g_weaponSkillCalls == 1);
    assert(g_useGunCtorCalls == 0 && g_setSecondaryCalls == 0);
    assert(task->m_gunTimer.m_iStartTime == 9000);

    // Expired and weapon usable: gun task created (command 3,
    // burst 3, no aim-immediate), installed as secondary 0,
    // shoot timer restarted.
    Put<uint8>(g_weaponInfo.b, 0x18, 3);
    task->ControlSubTask(Ped());
    assert(g_allocSize == 0x58);
    assert(g_useGunCtorCalls == 1);
    assert(g_useGunTarget == g_entity.b);
    assert(g_useGunCoords.x == 0.0f && g_useGunCoords.y == 0.0f &&
           g_useGunCoords.z == 0.0f);
    assert(g_useGunCommand == 3 && g_useGunBurst == 3);
    assert(g_useGunAim == 0);
    assert(g_setSecondaryCalls == 1);
    assert(g_setSecondaryTask != nullptr);
    std::free(g_setSecondaryTask);
    assert(task->m_gunTimer.m_iStartTime == 10000);
    assert(task->m_gunTimer.m_iDuration == 111);
    assert(task->m_gunTimer.m_bIsActive == 1);
    delete task;

    // Null entity: no registration, CreateNext null (type
    // still read twice), CreateFirst still arms the timer,
    // no cleanup on delete.
    ResetFakes();
    task = MakeTask(nullptr);
    assert(g_registerCalls == 0);
    SetSubTask(task);
    g_subType = 203;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 2 && g_createSubTaskCalls == 0);
    task->CreateFirstSubTask(Ped());
    assert(task->m_gunTimer.m_bIsActive == 1);
    assert(task->m_gunTimer.m_iDuration == -1);
    delete task;
    assert(g_cleanupCalls == 0);

    std::printf("test_task_complex_flee_shooting: OK\n");
    return 0;
}
