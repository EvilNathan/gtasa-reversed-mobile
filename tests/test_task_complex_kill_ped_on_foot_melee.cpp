// Host tests for CTaskComplexKillPedOnFootMelee
// (source/game/Task/TaskComplexKillPedOnFootMelee.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std::/global new/delete stubs;
// subtask vtables are weak externs in the .cpp and stay null
// here, so those vtable pointers read as 0x10. The base-class
// typeinfo is provided like the other task tests. Reversed
// != verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexKillPedOnFootMelee.h"

namespace {
struct Raw {
    alignas(8) char b[0xA00];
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

Raw g_ped, g_target, g_sub, g_intelligence, g_secondary,
    g_info;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbortable = true;

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
std::vector<uint16> g_sayIds;
int g_interestingCalls = 0;
int32 g_interestingType = -1;
void* g_interestingEntity = nullptr;
int g_weaponInfoCalls = 0;
int32 g_weaponInfoType = -1;
int32 g_weaponInfoSkill = -1;
void* g_fightingPtr = nullptr;
void* g_secondaryPtr = nullptr;
int g_standCtor = 0, g_standProcess = 0, g_standDtor = 0;
int32 g_standTime = -1;
float g_standRadius = 0;
int g_sequenceCtor = 0, g_sequenceAdd = 0, g_shakeCtor = 0;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_sayIds.clear();
    g_interestingCalls = 0;
    g_interestingType = -1;
    g_interestingEntity = nullptr;
    g_weaponInfoCalls = 0;
    g_weaponInfoType = g_weaponInfoSkill = -1;
    g_fightingPtr = nullptr;
    g_secondaryPtr = g_secondary.b;
    g_standCtor = g_standProcess = g_standDtor = 0;
    g_standTime = -1;
    g_standRadius = 0;
    g_sequenceCtor = g_sequenceAdd = g_shakeCtor = 0;
    g_turnEntity = nullptr;
    g_turnA = g_turnB = 0;
    g_subType = 999;
    g_subAbortable = true;
    for (Raw* r : {&g_ped, &g_target, &g_sub, &g_intelligence,
                   &g_secondary, &g_info})
        std::memset(r->b, 0, sizeof(r->b));
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_target.b, 10, 0, 0);
    Put<float>(g_target.b, 0x6AC, 100.0f); // health
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<int8>(g_ped.b, 0x8DC, 0);        // weapon slot
    Put<int32>(g_ped.b, 0x730, 42);      // weapon type
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void*, int32, const void*) {
            return g_subAbortable;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
using Task = CTaskComplexKillPedOnFootMelee;
Task* MakeTask() { return new Task(Target()); }
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
float g_headingFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.25f;
float g_headingTol
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE") = 0.5f;
alignas(8) char g_interestingEvents[64]
    asm("g_InterestingEvents");
} // extern "C"

// Combo data is defined in TaskAttack.cpp (already reversed);
// a weak local copy stands in here.
__attribute__((weak)) tMeleeComboSet
    CTaskSimpleFight::m_aComboData[13];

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
__attribute__((weak)) int16 StubSay(void*, uint16 id, uint32,
                                    float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void*, uint16 id, uint32,
                                    float, uint8, uint8,
                                    uint8) {
    g_sayIds.push_back(id);
    return 0;
}
__attribute__((weak)) void* StubGetFighting(const void*)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
__attribute__((weak)) void* StubGetFighting(const void*) {
    return g_fightingPtr;
}
__attribute__((weak)) void* StubGetSecondary(const void*,
                                             int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*,
                                             int32) {
    return g_secondaryPtr;
}
__attribute__((weak)) void StubSequenceCtor(void*)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void*) {
    ++g_sequenceCtor;
}
__attribute__((weak)) bool StubSequenceAdd(void*, void*)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) bool StubSequenceAdd(void*, void*) {
    ++g_sequenceAdd;
    return true;
}
__attribute__((weak)) void StubTurnCtor(void*, void* entity,
                                        float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntity"
        "ff");
__attribute__((weak)) void StubTurnCtor(void*, void* entity,
                                        float a, float b) {
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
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
void StubTaskDelete(void* p) { std::free(p); }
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
void StubShakeCtor(void*) asm("_ZN20CTaskSimpleShakeFistC1Ev");
void StubShakeCtor(void*) { ++g_shakeCtor; }
void StubInterestingAdd(void*, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void*, int32 type, void* entity) {
    ++g_interestingCalls;
    g_interestingType = type;
    g_interestingEntity = entity;
}
void* StubWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubWeaponInfo(int32 type, int8 skill) {
    ++g_weaponInfoCalls;
    g_weaponInfoType = type;
    g_weaponInfoSkill = skill;
    return g_info.b;
}
} // extern "C"

int main() {
    CTaskSimpleFight::m_aComboData[0].fGroupRange = 2.5f;
    CTaskSimpleFight::m_aComboData[2].fGroupRange = 4.0f;

    // Ctor / dtor / Clone / GetTaskType.
    ResetFakes();
    Task* task = MakeTask();
    assert(g_allocSizes.back() == 0x48);
    assert(task->m_pTargetPed == Target());
    assert(task->m_vecTargetPos.x == 0.0f);
    assert(task->m_fArriveRange == 0.0f);
    assert(task->m_fAttackRange == 0.0f);
    assert(task->m_fAttackAngle == 0.0f);
    assert(task->m_nAttackPointIndex == -1);
    assert(task->m_nLastAttackTime == 0xFFFFFFFFu);
    assert(!task->m_bShotFiredByPlayerFlag);
    assert(!task->m_bNewTarget);
    assert(task->m_pauseTimer == -1);
    assert(g_registerCalls == 1);
    assert(task->GetTaskType() == 1001);
    task->m_fAttackRange = 9.0f;
    task->m_bNewTarget = true;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_pTargetPed == Target());
    assert(clone->m_fAttackRange == 0.0f); // only target copies
    assert(!clone->m_bNewTarget);
    delete clone;
    delete task;
    assert(g_cleanupCalls == 2);

    // Null target: no register/cleanup.
    ResetFakes();
    task = new Task(nullptr);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // MakeAbortable forwards to the subtask.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1019);
    g_subAbortable = true;
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    g_subAbortable = false;
    assert(!task->MakeAbortable(Ped(), 1, nullptr));
    delete task;

    // CalculateSearchPositionAndRanges: no fighting task.
    ResetFakes();
    task = MakeTask();
    task->CalculateSearchPositionAndRanges(Ped());
    assert(task->m_fAttackRange == 8.0f);
    assert(task->m_fArriveRange == 2.5f);
    assert(task->m_vecTargetPos.x == 10.0f);
    // Fighting task, combo 6 -> combo data index 2.
    g_fightingPtr = g_secondary.b;
    Put<int8>(g_secondary.b, 0x38, 6);
    task->CalculateSearchPositionAndRanges(Ped());
    assert(task->m_fArriveRange == 4.0f);
    // Combo below 4 clamps to index 0.
    Put<int8>(g_secondary.b, 0x38, 2);
    task->CalculateSearchPositionAndRanges(Ped());
    assert(task->m_fArriveRange == 2.5f);
    delete task;

    // CreateSubTask: 202 pause (timer stamped, stand-still
    // processed on the stack first).
    ResetFakes();
    g_timeMs = 100000;
    task = MakeTask();
    CTask* sub = task->CreateSubTask(202, Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x20);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<int32>(sub, 0x1C) == 100);
    assert(g_standCtor == 1 && g_standTime == 0);
    assert(g_standProcess == 1 && g_standDtor == 1);
    assert(task->m_pauseTimer == 100000);
    std::free(sub);
    // 203 stand still 2000, timer reset.
    sub = task->CreateSubTask(203, Ped());
    assert(g_allocSizes.back() == 0x28);
    assert(g_standTime == 2000 && g_standRadius == 8.0f);
    assert(task->m_pauseTimer == -1);
    std::free(sub);
    // 244 sequence: turn + shake fist.
    sub = task->CreateSubTask(244, Ped());
    assert(g_allocSizes.size() == 6);
    assert(g_allocSizes[3] == 0x70 && g_allocSizes[4] == 0x38);
    assert(g_allocSizes[5] == 0x20);
    assert(g_sequenceCtor == 1 && g_sequenceAdd == 2);
    assert(g_shakeCtor == 1);
    assert(g_turnEntity == Target());
    assert(g_turnA == 0.25f && g_turnB == 0.5f);
    assert(task->m_pauseTimer == -1);
    std::free(sub);
    // 907 seek entity inline fields.
    sub = task->CreateSubTask(907, Ped());
    assert(g_allocSizes.back() == 0x60);
    assert(Get<void*>(sub, 0x18) == Target());
    assert(Get<int32>(sub, 0x20) == 50000);
    assert(Get<int32>(sub, 0x24) == 1000);
    assert(Get<float>(sub, 0x28) == 1.0f);
    assert(Get<float>(sub, 0x2C) == 2.0f);
    assert(Get<float>(sub, 0x30) == 0.0f);
    assert(Get<float>(sub, 0x34) == 2.0f);
    assert(Get<void*>(sub, 0x38) == nullptr);
    assert(Get<int32>(sub, 0x58) == 6);
    assert((Get<uint8>(sub, 0x5C) & 0x0F) == 3);
    assert((Get<uint8>(sub, 0x5C) & 0xF0) == 0xA0); // garbage
    std::free(sub);
    // 1019 fighting control inline fields (angle before range).
    task->m_fAttackAngle = 1.5f;
    task->m_fAttackRange = 8.0f;
    sub = task->CreateSubTask(1019, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(Get<uint8>(sub, 0x10) == 0);
    assert(Get<void*>(sub, 0x18) == Target());
    assert(Get<float>(sub, 0x20) == 1.5f);
    assert(Get<float>(sub, 0x24) == 8.0f);
    assert(Get<float>(sub, 0x28) == 1.0f);
    assert(Get<int32>(sub, 0x30) == 0);
    std::free(sub);
    // 1302 ends, unknown type leaves the timer alone.
    task->m_pauseTimer = 123;
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(task->m_pauseTimer == -1);
    task->m_pauseTimer = 123;
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    assert(task->m_pauseTimer == 123);
    delete task;

    // CreateFirstSubTask: event + discarded weapon info,
    // new-target cleared, close target fights.
    ResetFakes();
    SetPos(g_target.b, 2, 0, 0);
    task = MakeTask();
    task->m_bNewTarget = true;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_interestingCalls == 1 && g_interestingType == 19);
    assert(g_interestingEntity == Ped());
    assert(g_weaponInfoCalls == 1 && g_weaponInfoType == 42);
    assert(g_weaponInfoSkill == 1);
    assert(!task->m_bNewTarget);
    assert(g_allocSizes.back() == 0x38); // fighting control
    std::free(sub);
    delete task;
    // Far: seek when flag clear, pause when set.
    ResetFakes();
    task = MakeTask();
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x60);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x586, 0x20);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    std::free(sub);
    delete task;
    // Null target still registers the event, returns nullptr.
    ResetFakes();
    task = new Task(nullptr);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_interestingCalls == 1 && g_weaponInfoCalls == 1);
    delete task;

    // CreateNextSubTask.
    ResetFakes();
    g_timeMs = 100000;
    task = new Task(nullptr);
    SetSub(task, 907);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;
    ResetFakes();
    task = MakeTask();
    SetSub(task, 999);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    SetSub(task, 907);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    std::free(sub);
    // 203 with target flag: stand still 2000.
    Put<uint8>(g_target.b, 0x65, 1);
    SetSub(task, 203);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x28 && g_standTime == 2000);
    std::free(sub);
    // 203 without flag: CreateFirst (far -> seek).
    Put<uint8>(g_target.b, 0x65, 0);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x60);
    assert(g_interestingCalls == 1);
    std::free(sub);
    // 202 far, flag clear: seek. Flag set: pause + stamp.
    SetSub(task, 202);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x60);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x586, 0x20);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(task->m_pauseTimer == 100000);
    std::free(sub);
    // Still within 3001 ms: pause again, no restamp.
    g_timeMs = 103000;
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(task->m_pauseTimer == 100000);
    std::free(sub);
    // 3001 ms elapsed: task ends.
    g_timeMs = 103001;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->m_pauseTimer == -1);
    // 202 close (exact arrive distance counts): fighting.
    Put<uint8>(g_ped.b, 0x586, 0);
    SetPos(g_target.b, 2.5f, 0, 0);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    std::free(sub);
    // 1019 with flag set pauses even when close.
    SetSub(task, 1019);
    Put<uint8>(g_ped.b, 0x586, 0x20);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x586, 0);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    std::free(sub);
    SetPos(g_target.b, 10, 0, 0);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x60);
    std::free(sub);
    delete task;

    // ControlSubTask: Say(89) always, dead target ends.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1019);
    Put<float>(g_target.b, 0x6AC, 0.0f);
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(g_sayIds.size() == 1 && g_sayIds[0] == 89);
    Put<float>(g_target.b, 0x6AC, 100.0f);
    // New target: CreateFirst (far -> seek).
    task->m_bNewTarget = true;
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x60);
    std::free(sub);
    // Unknown subtask type is kept.
    SetSub(task, 999);
    assert(task->ControlSubTask(Ped()) == Sub());
    // 202 far is kept; exact arrive distance also kept (>=).
    SetSub(task, 202);
    assert(task->ControlSubTask(Ped()) == Sub());
    SetPos(g_target.b, 2.5f, 0, 0);
    assert(task->ControlSubTask(Ped()) == Sub());
    // 202 close: abort + fighting, unless not abortable.
    SetPos(g_target.b, 2, 0, 0);
    g_subAbortable = false;
    assert(task->ControlSubTask(Ped()) == Sub());
    g_subAbortable = true;
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    std::free(sub);
    // 202 with target flag: abort + sequence.
    Put<uint8>(g_target.b, 0x65, 1);
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x20); // shake fist alloc last
    assert(g_sequenceCtor == 1 && g_sequenceAdd == 2);
    std::free(sub);
    // 203 with target flag is kept; without, fighting.
    SetSub(task, 203);
    assert(task->ControlSubTask(Ped()) == Sub());
    Put<uint8>(g_target.b, 0x65, 0);
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    std::free(sub);
    // 1019 within attack range (8) is kept.
    SetSub(task, 1019);
    SetPos(g_target.b, 5, 0, 0);
    assert(task->ControlSubTask(Ped()) == Sub());
    // 1019 far: seek, or pause when the ped flag is set.
    SetPos(g_target.b, 10, 0, 0);
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x60);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x586, 0x20);
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    std::free(sub);
    delete task;

    std::printf("all tests passed\n");
    return 0;
}
