// Host tests for CTaskSimpleGunControl
// (source/game/Task/TaskSimpleGunControl.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the rest are strong and live only here. No libc/libm/std::
// stubs (malloc/free/rand/atan2f are the real ones), and no
// stub for this class's own vtable/typeinfo. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "game/Task/TaskSimpleGunControl.h"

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

using Task = CTaskSimpleGunControl;

Raw g_ped, g_intel, g_target, g_other, g_weapon, g_assoc,
    g_duck, g_secondaryRaw;
alignas(8) char g_useGunBuf[0x58];
void* g_useGun = nullptr;
void* g_secondary = nullptr;
bool g_hasAssoc = false;
bool g_pistolWhip = false;
int g_registerCalls = 0, g_cleanupCalls = 0;
int g_setMoveStateCalls = 0, g_lastMoveState = -1;
int g_getSecondaryCalls = 0, g_setSecondaryCalls = 0;
int g_getDuckCalls = 0, g_forceStopCalls = 0;
int g_abortIkCalls = 0, g_pistolCalls = 0;
int g_blendCalls = 0, g_assocCalls = 0;
int g_taskSimpleCtorCalls = 0, g_taskSimpleDtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<std::size_t> g_allocSizes;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_eventTypeCalls = 0, g_eventPrioCalls = 0;
int g_secondaryAbortCalls = 0;
int32 g_fakeTaskType = 1017;

// Fake vtables: CEvent slots 2/3, CTask slots 5/7.
struct FakeEvent {
    void** vt;
    int32 type;
    int32 prio;
};
int32 FakeEventType(const FakeEvent* e) {
    ++g_eventTypeCalls;
    return e->type;
}
int32 FakeEventPrio(const FakeEvent* e) {
    ++g_eventPrioCalls;
    return e->prio;
}
void* g_eventVt[8] = {};
int32 FakeGetTaskType(const void*) { return g_fakeTaskType; }
bool FakeMakeAbortable(void*, void*, int32, const void*) {
    ++g_secondaryAbortCalls;
    return true;
}
void* g_taskVt[16] = {};

CTaskSimpleUseGun* UseGun() {
    return static_cast<CTaskSimpleUseGun*>(g_useGun);
}
void InitUseGun() {
    std::memset(g_useGunBuf, 0, sizeof(g_useGunBuf));
    Put<void*>(g_useGunBuf, 0, g_taskVt);
    Put<uint8>(g_useGunBuf, 0x11, 1); // in control
    Put<int8>(g_useGunBuf, 0x17, 1);  // next command
    Put<int8>(g_useGunBuf, 0x18, -1); // last command
    Put<void*>(g_useGunBuf, 0x48, g_weapon.b);
    g_useGun = g_useGunBuf;
    g_secondary = g_useGunBuf;
    g_fakeTaskType = 1017;
}

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_intel.b, 0, sizeof(g_intel.b));
    std::memset(g_target.b, 0, sizeof(g_target.b));
    std::memset(g_other.b, 0, sizeof(g_other.b));
    std::memset(g_weapon.b, 0, sizeof(g_weapon.b));
    std::memset(g_assoc.b, 0, sizeof(g_assoc.b));
    g_useGun = nullptr;
    g_secondary = nullptr;
    g_hasAssoc = false;
    g_pistolWhip = false;
    g_registerCalls = g_cleanupCalls = 0;
    g_setMoveStateCalls = 0;
    g_lastMoveState = -1;
    g_getSecondaryCalls = g_setSecondaryCalls = 0;
    g_getDuckCalls = g_forceStopCalls = 0;
    g_abortIkCalls = g_pistolCalls = 0;
    g_blendCalls = g_assocCalls = 0;
    g_taskSimpleCtorCalls = g_taskSimpleDtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_allocSizes.clear();
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_eventTypeCalls = g_eventPrioCalls = 0;
    g_secondaryAbortCalls = 0;
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x20, reinterpret_cast<void*>(0xC10));
    Put<int32>(g_ped.b, 0x720, 0);    // model
    Put<uint8>(g_ped.b, 0x8DD, 25);   // accuracy
    Put<int8>(g_ped.b, 0x8DC, 0);     // weapon slot
    Put<int32>(g_ped.b, 0x730, 22);   // weapon type in slot
    Put<float>(g_target.b, 0x8, 10.0f); // target pos x
    Put<int32>(g_weapon.b, 0, 1);     // weapon info type
    Put<float>(g_weapon.b, 0x8, 100.0f); // range
    Put<int16>(g_weapon.b, 0x20, 20); // burst
    std::srand(12345);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Target() {
    return reinterpret_cast<CEntity*>(g_target.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
uint8 useDataFence asm("UseDataFence") = 0;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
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
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    ++g_setMoveStateCalls;
    g_lastMoveState = state;
}
__attribute__((weak)) int8 StubGetWeaponSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int8 StubGetWeaponSkill(void*) { return 1; }
__attribute__((weak)) void* StubGetTaskUseGun(const void*)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
__attribute__((weak)) void* StubGetTaskUseGun(const void*) {
    return g_useGun;
}
__attribute__((weak)) void* StubGetTaskDuck(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
__attribute__((weak)) void* StubGetTaskDuck(const void*, bool) {
    ++g_getDuckCalls;
    return g_duck.b;
}
__attribute__((weak)) void StubForceStopMove(void*)
    asm("_ZN15CTaskSimpleDuck13ForceStopMoveEv");
__attribute__((weak)) void StubForceStopMove(void*) {
    ++g_forceStopCalls;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*, int32) {
    ++g_getSecondaryCalls;
    return g_secondary;
}
__attribute__((weak)) void StubSetSecondary(void*, void* task,
                                            int32)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void*, void* task,
                                            int32) {
    ++g_setSecondaryCalls;
    g_secondary = task;
    g_useGun = task;
}
__attribute__((weak)) void* StubGetAssociation(void*, uint32)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void*, uint32) {
    ++g_assocCalls;
    return g_hasAssoc ? static_cast<void*>(g_assoc.b) : nullptr;
}
__attribute__((weak)) void* StubBlend(void*, int32, int32, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int32, int32, float) {
    ++g_blendCalls;
    return g_assoc.b;
}
__attribute__((weak)) void StubUseGunCtor(void* self, void* target,
                                          CVector coords,
                                          int8 command,
                                          int16 burst, uint8 aim)
    asm("_ZN17CTaskSimpleUseGunC1EP7CEntity7CVectorash");
__attribute__((weak)) void StubUseGunCtor(void* self, void* target,
                                          CVector coords,
                                          int8 command,
                                          int16 burst, uint8 aim) {
    std::memset(self, 0, 0x58);
    Put<void*>(self, 0, g_taskVt);
    Put<uint8>(self, 0x11, 1);
    Put<int8>(self, 0x17, command);
    Put<int8>(self, 0x18, -1);
    Put<void*>(self, 0x28, target);
    Put<CVector>(self, 0x30, coords);
    Put<int16>(self, 0x50, burst);
    Put<uint8>(self, 0x54, 0xFF);
    Put<uint8>(self, 0x57, aim);
    if (target)
        ++g_registerCalls;
}
__attribute__((weak)) void StubAbortIK(void*, void*)
    asm("_ZN17CTaskSimpleUseGun7AbortIKEP4CPed");
__attribute__((weak)) void StubAbortIK(void*, void*) {
    ++g_abortIkCalls;
}
__attribute__((weak)) bool StubRequirePistolWhip(void*, void*)
    asm("_ZN17CTaskSimpleUseGun17RequirePistolWhipEP4CPedP7CEntity");
__attribute__((weak)) bool StubRequirePistolWhip(void*, void*) {
    ++g_pistolCalls;
    return g_pistolWhip;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
__attribute__((weak)) int32 StubPoolPedRef(void*)
    asm("_Z14GettPoolPedRefP4CPed");
__attribute__((weak)) int32 StubPoolPedRef(void*) { return 42; }
__attribute__((weak)) int32 StubPoolVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
__attribute__((weak)) int32 StubPoolVehicleRef(void*) { return 7; }
__attribute__((weak)) void* StubPoolsGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubPoolsGetPed(int32 ref) {
    return ref == 42 ? static_cast<void*>(g_target.b) : nullptr;
}
__attribute__((weak)) void* StubPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubPoolsGetVehicle(int32 ref) {
    return ref == 7 ? static_cast<void*>(g_other.b) : nullptr;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_taskSimpleDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubGetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32, int8) { return g_weapon.b; }
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    g_eventVt[2] = reinterpret_cast<void*>(&FakeEventType);
    g_eventVt[3] = reinterpret_cast<void*>(&FakeEventPrio);
    g_taskVt[5] = reinterpret_cast<void*>(&FakeGetTaskType);
    g_taskVt[7] = reinterpret_cast<void*>(&FakeMakeAbortable);
    assert(Task::DEFAULT_GUN_ATTACK_PERIOD == 2000);

    // Ctor / Clone / ChangeFiringTask / dtor.
    ResetFakes();
    {
        CVector pos(1, 2, 3), move(4, 5, 6);
        Task* task = new Task(Target(), &pos, &move, 3, 9, 5000);
        assert(g_allocSizes.back() == 0x50);
        assert(task->GetTaskType() == 1020);
        assert(!task->m_bIsFinished && task->m_bFirstTime &&
               !task->m_bBlockedLOS);
        assert(task->m_fAttackFreq == 1.0f &&
               task->m_nNextAttackTime == 0);
        assert(task->m_vecTargetPos.x == 1 &&
               task->m_vecMoveTarget.z == 6);
        assert(g_registerCalls == 1);
        // Ctor leaves aim-immediate and pads untouched.
        assert(Get<uint8>(task, 0x4A) == 0xAB);
        assert(Get<uint8>(task, 0x11) == 0xAB);
        task->m_bAimImmediate = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_bAimImmediate == 1);
        assert(clone->m_nFiringTask == 3 &&
               clone->m_nBurstLength == 9 &&
               clone->m_nDuration == 5000);
        assert(!clone->m_bFirstTime == false);
        delete clone;
        assert(g_cleanupCalls == 1);

        // Same firing task keeps the schedule; same entity
        // re-registers without cleanup.
        task->m_nNextAttackTime = 777;
        task->ChangeFiringTask(3, Target(), nullptr, nullptr);
        assert(task->m_nNextAttackTime == 777);
        assert(g_cleanupCalls == 1 && g_registerCalls == 3);
        CVector pos2(9, 9, 9);
        task->ChangeFiringTask(
            1, reinterpret_cast<CEntity*>(g_other.b), &pos2,
            nullptr);
        assert(task->m_nNextAttackTime == 0);
        assert(g_cleanupCalls == 2);
        assert(task->m_vecTargetPos.x == 9);
        assert(task->m_vecMoveTarget.x == 4); // null kept
        delete task;
        assert(g_cleanupCalls == 3);
    }
    // Null vectors stay zero.
    ResetFakes();
    {
        Task task(nullptr, nullptr, nullptr, 1, 1, -1);
        assert(task.m_vecTargetPos.x == 0 &&
               task.m_vecMoveTarget.y == 0);
        assert(g_registerCalls == 0);
    }

    // MakeAbortable event gates and secondary writes.
    ResetFakes();
    InitUseGun();
    {
        Task task(Target(), nullptr, nullptr, 1, 1, 1000);
        FakeEvent ev{g_eventVt, 3, 10};
        assert(!task.MakeAbortable(
            Ped(), 1, reinterpret_cast<const CEvent*>(&ev)));
        assert(g_eventPrioCalls == 1 && g_eventTypeCalls == 0);
        ev.prio = 30;
        assert(!task.MakeAbortable(
            Ped(), 1, reinterpret_cast<const CEvent*>(&ev)));
        assert(g_eventTypeCalls == 2); // called twice
        ev.type = 0;
        UseGun()->m_nCountDownFrames = 99;
        UseGun()->m_bFiredGun = true;
        assert(task.MakeAbortable(
            Ped(), 1, reinterpret_cast<const CEvent*>(&ev)));
        assert(UseGun()->m_nCountDownFrames == 2);
        assert(!UseGun()->m_bFiredGun);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(UseGun()->m_nCountDownFrames == 10);
        // Ducking: double GetTaskDuck + ForceStopMove.
        Put<uint8>(g_ped.b, 0x587, 0x4);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_getDuckCalls == 2 && g_forceStopCalls == 1);
    }

    // ProcessPed finished at entry: clamp countdown, duck.
    ResetFakes();
    InitUseGun();
    {
        Task task(Target(), nullptr, nullptr, 1, 1, 1000);
        task.m_bIsFinished = true;
        UseGun()->m_nCountDownFrames = 99;
        UseGun()->m_bFiredGun = true;
        Put<uint8>(g_ped.b, 0x587, 0x4);
        assert(task.ProcessPed(Ped()));
        assert(UseGun()->m_nCountDownFrames == 4);
        assert(!UseGun()->m_bFiredGun);
        assert(g_setMoveStateCalls == 0);
        assert(g_forceStopCalls == 1);
    }

    // ProcessPed creates the UseGun task on the first frame.
    ResetFakes();
    timerMs = 1000;
    timerTimeStep = 1.0f;
    {
        CVector pos(10, 0, 0);
        Task task(Target(), &pos, nullptr, 1, 9, 100000);
        task.m_bAimImmediate = 1;
        assert(!task.ProcessPed(Ped()));
        assert(g_setMoveStateCalls == 1 && g_lastMoveState == 1);
        assert(g_setSecondaryCalls == 1);
        assert(UseGun()->m_nNextCommand == 4); // firing 1, due
        assert(UseGun()->m_nBurstLength == 9);
        assert(UseGun()->m_bAimImmediate == 1);
        assert(task.m_bAimImmediate == 0); // cleared after create
        assert(!task.m_bFirstTime);
        assert(task.m_nDuration == 100000 - 20);
        // Period: (0.75..1.25)*2000/(1*25/25) past timerMs.
        assert(task.m_nNextAttackTime >= 1000 + 1500);
        assert(task.m_nNextAttackTime <= 1000 + 2500);
        assert(std::fabs(Get<float>(g_ped.b, 0x6C8) +
                         1.5707963f) < 0.001f);
        std::free(g_useGun);
    }

    // First frame resets an existing UseGun secondary.
    ResetFakes();
    InitUseGun();
    timerMs = 0;
    {
        CVector pos(10, 0, 0);
        Task task(Target(), &pos, nullptr, 2, 7, 100000);
        UseGun()->m_nBurstShots = 5;
        UseGun()->m_nCountDownFrames = 3;
        UseGun()->m_bBlockedLOS = true;
        UseGun()->m_armIkInUse = 1;
        assert(!task.ProcessPed(Ped()));
        assert(g_getSecondaryCalls == 3);
        assert(UseGun()->m_nBurstShots == 0);
        assert(UseGun()->m_nCountDownFrames == 0xFF);
        assert(UseGun()->m_nBurstLength == 7);
        assert(!UseGun()->m_bBlockedLOS);
        assert(UseGun()->m_armIkInUse == 0);
        assert(g_abortIkCalls >= 1);
        assert(!task.m_bBlockedLOS);
    }

    // Wrong secondary type: abort it, return false.
    ResetFakes();
    InitUseGun();
    g_fakeTaskType = 999;
    {
        Task task(Target(), nullptr, nullptr, 1, 1, 1000);
        assert(!task.ProcessPed(Ped()));
        assert(g_secondaryAbortCalls == 1);
        assert(g_getSecondaryCalls == 3);
    }

    // Firing task >= 6 with no UseGun: weapon info from ped,
    // zero-x/y target vector returns false after heading skip.
    ResetFakes();
    timerMs = 0;
    {
        Task task(nullptr, nullptr, nullptr, 7, 1, 100000);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 999999;
        assert(!task.ProcessPed(Ped()));
        assert(g_setSecondaryCalls == 0);
    }

    // Reloading forces command 4 even for firing task 6.
    ResetFakes();
    InitUseGun();
    timerMs = 0;
    {
        Task task(Target(), nullptr, nullptr, 6, 1, 100000);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 999999;
        Put<int32>(g_ped.b, 0x734, 2);      // weapon state
        Put<uint8>(g_weapon.b, 0x19, 0x10); // reload flag
        UseGun()->m_nNextCommand = 1;
        assert(!task.ProcessPed(Ped()));
        assert(UseGun()->m_nNextCommand == 4);
        assert(!task.m_bIsFinished);
    }

    // Firing task 3 burst recalculation at the attack time.
    ResetFakes();
    InitUseGun();
    timerMs = 1000;
    {
        Task task(Target(), nullptr, nullptr, 3, 1, 100000);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 100;
        Put<uint8>(g_ped.b, 0x8DD, 75); // scaled = 10
        assert(!task.ProcessPed(Ped()));
        assert(task.m_nNextAttackTime == 0xFFFFFFFFu);
        assert(task.m_nBurstLength >= 8 &&
               task.m_nBurstLength <= 10);
        assert(UseGun()->m_nBurstLength == task.m_nBurstLength);
        assert(UseGun()->m_nNextCommand == 3);
        assert(g_pistolCalls == 1);
    }
    // Pistol whip upgrades command 3 to 5.
    ResetFakes();
    InitUseGun();
    timerMs = 1000;
    g_pistolWhip = true;
    {
        Task task(Target(), nullptr, nullptr, 3, 1, 100000);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 100;
        assert(!task.ProcessPed(Ped()));
        assert(UseGun()->m_nNextCommand == 5);
    }

    // Duration expiry finishes the firing task (command 6).
    ResetFakes();
    InitUseGun();
    timerMs = 0;
    timerTimeStep = 1.0f;
    {
        Task task(Target(), nullptr, nullptr, 2, 1, 10);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 999999;
        UseGun()->m_nNextCommand = 1;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_nDuration == 0);
        assert(task.m_nFiringTask == 6);
        assert(UseGun()->m_nNextCommand == 6);
    }

    // Move control eases toward (0, 1) at close range.
    ResetFakes();
    InitUseGun();
    timerMs = 0;
    timerTimeStep = 1.0f;
    {
        Put<float>(g_target.b, 0x8, 1.0f); // distSq 1 < 6
        Task task(Target(), nullptr, nullptr, 2, 1, 100000);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 999999;
        UseGun()->m_nLastCommand = 3;
        Put<uint8>(g_weapon.b, 0x18, 0x20);
        UseGun()->m_vecMoveCommand.x = 0.5f;
        UseGun()->m_vecMoveCommand.y = 0.0f;
        assert(!task.ProcessPed(Ped()));
        assert(UseGun()->m_bMoveControl);
        assert(std::fabs(UseGun()->m_vecMoveCommand.y - 0.07f) <
               0.0001f);
        assert(std::fabs(UseGun()->m_vecMoveCommand.x - 0.43f) <
               0.0001f);
    }

    // Out of weapon range zeroes the duration.
    ResetFakes();
    InitUseGun();
    timerMs = 0;
    {
        Put<float>(g_weapon.b, 0x8, 1.0f); // range 1, dist 10
        Task task(Target(), nullptr, nullptr, 2, 1, 100000);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 999999;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_nDuration == 0);
    }

    // Anim 190 stance blend for model 10 without association.
    ResetFakes();
    InitUseGun();
    timerMs = 0;
    {
        Put<int32>(g_ped.b, 0x720, 10);
        Task task(Target(), nullptr, nullptr, 2, 1, 100000);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 999999;
        assert(!task.ProcessPed(Ped()));
        assert(g_assocCalls == 1 && g_blendCalls == 1);
        // Association already blended in: no re-blend.
        ResetFakes();
        InitUseGun();
        Put<int32>(g_ped.b, 0x720, 10);
        g_hasAssoc = true;
        Put<float>(g_assoc.b, 0x30, 1.0f);
        Task task2(Target(), nullptr, nullptr, 2, 1, 100000);
        task2.m_bFirstTime = false;
        task2.m_nNextAttackTime = 999999;
        assert(!task2.ProcessPed(Ped()));
        assert(g_blendCalls == 0);
    }

    // Model 6 with no UseGun weapon info: no stance blend.
    ResetFakes();
    InitUseGun();
    timerMs = 0;
    {
        Put<int32>(g_ped.b, 0x720, 6);
        Put<int32>(g_ped.b, 0x550, 1);
        Put<int32>(g_ped.b, 0x6A4, 1);
        UseGun()->m_pWeaponInfo = nullptr;
        Task task(Target(), nullptr, nullptr, 2, 1, 100000);
        task.m_bFirstTime = false;
        task.m_nNextAttackTime = 999999;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0 && g_assocCalls == 0);
    }

    // Serialize / CreateTask round trips.
    ResetFakes();
    useDataFence = 0;
    {
        CVector pos(1, 2, 3), move(4, 5, 6);
        Put<uint8>(g_target.b, 0x5A, 3); // ped
        Task task(Target(), &pos, &move, 5, 9, 1234);
        task.Serialize();
        assert(g_save.size() == 4 + 4 + 4 + 12 + 12);
        // CreateTask does not load the task type word.
        g_load.assign(g_save.begin() + 4, g_save.end());
        g_loadPos = 0;
        Task* loaded = static_cast<Task*>(Task::CreateTask());
        assert(loaded->m_pTargetEntity == Target());
        assert(loaded->m_vecTargetPos.z == 3);
        assert(loaded->m_vecMoveTarget.x == 4);
        assert(loaded->m_nFiringTask == 1); // not saved
        assert(loaded->m_nBurstLength == 1);
        assert(loaded->m_nDuration == -1);
        delete loaded;
    }
    ResetFakes();
    {
        // Vehicle target, fence on.
        useDataFence = 1;
        CVector pos(1, 0, 0), move(0, 1, 0);
        Put<uint8>(g_other.b, 0x5A, 2);
        Task task(reinterpret_cast<CEntity*>(g_other.b), &pos,
                  &move, 1, 1, 1);
        task.Serialize();
        assert(g_fenceCalls == 5);
        // Rebuild the load stream with fence words interleaved.
        g_load.clear();
        for (std::size_t i = 0; i < g_save.size();) {
            const uint16 fence = 0x1234;
            const char* fp = reinterpret_cast<const char*>(&fence);
            g_load.insert(g_load.end(), fp, fp + 2);
            const std::size_t chunk =
                (i == 0 || i == 4 || i == 8) ? 4 : 12;
            g_load.insert(g_load.end(), g_save.begin() + i,
                          g_save.begin() + i + chunk);
            i += chunk;
        }
        // CreateTask does not load the task type word.
        g_load.erase(g_load.begin(), g_load.begin() + 6);
        g_loadPos = 0;
        Task* loaded = static_cast<Task*>(Task::CreateTask());
        assert(loaded->m_pTargetEntity ==
               reinterpret_cast<CEntity*>(g_other.b));
        delete loaded;
        useDataFence = 0;
    }
    ResetFakes();
    {
        // Other entity type saves no ref; null saves type 0.
        Put<uint8>(g_target.b, 0x5A, 4);
        Task task(Target(), nullptr, nullptr, 1, 1, 1);
        task.Serialize();
        assert(g_save.size() == 4 + 4 + 12 + 12);
        g_save.clear();
        Task task2(nullptr, nullptr, nullptr, 1, 1, 1);
        task2.Serialize();
        assert(g_save.size() == 4 + 4 + 12 + 12);
        assert(Get<int32>(g_save.data(), 4) == 0);
    }

    std::printf("test_task_simple_gun_control: all passed\n");
    return 0;
}
