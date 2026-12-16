// Host tests for CTaskComplexKillPedOnFootStealth
// (source/game/Task/TaskComplexKillPedOnFootStealth.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the not-yet-reversed base symbols
// (CTaskComplex, CTaskSimpleStandStill, CTaskSimpleRunAnim)
// are strong and live only here. No libc/libm/std::/global
// new/delete stubs; the scratch-head vtable is a weak extern
// in the .cpp and stays null here (its pointer is not
// asserted). The base-class typeinfo is provided like the
// other task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "game/Task/TaskComplexKillPedOnFootStealth.h"

namespace {
struct Raw {
    alignas(8) char b[0xA00];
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

Raw g_ped, g_target, g_pedMatrix, g_targetMatrix, g_sub,
    g_intelligence;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbortable = true;
int g_subTypeCalls = 0, g_subAbortCalls = 0;

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int32 g_baseCtorArgs[5] = {};
int g_baseFirstCalls = 0, g_baseControlCalls = 0;
char g_baseResult[16];
int g_sayCalls = 0;
uint16 g_lastSayId = 0;
uint32 g_lastSayA = 0;
float g_lastSayVolume = 0;
bool g_canTarget = false;
int g_canTargetCalls = 0;
float g_see = 0.0f;
int g_seeCalls = 0;
void* g_seeThis = nullptr;
float g_normaliseIn[3] = {};
int g_normaliseCalls = 0;
int g_investigateCalls = 0;
float g_investigatePos[3] = {};
void* g_investigateEntity = nullptr;
int g_sequenceCtorCalls = 0;
std::vector<void*> g_sequenceTasks;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
float g_standStillRadius = 0;
int g_runAnimCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimBlend = 0;
int g_runAnimNamedCalls = 0;
int32 g_namedGroup = -1, g_namedAnim = -1, g_namedType = -1;
float g_namedBlend = 0;
std::string g_namedName;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseFirstCalls = g_baseControlCalls = 0;
    g_sayCalls = 0;
    g_lastSayId = 0;
    g_canTarget = false;
    g_canTargetCalls = 0;
    g_see = 0.0f;
    g_seeCalls = 0;
    g_seeThis = nullptr;
    g_normaliseCalls = 0;
    g_investigateCalls = 0;
    g_investigateEntity = nullptr;
    g_sequenceCtorCalls = 0;
    g_sequenceTasks.clear();
    g_standStillCalls = 0;
    g_runAnimCalls = 0;
    g_runAnimNamedCalls = 0;
    g_namedName.clear();
    g_subType = 999;
    g_subAbortable = true;
    g_subTypeCalls = g_subAbortCalls = 0;
    for (Raw* r : {&g_ped, &g_target, &g_pedMatrix,
                   &g_targetMatrix, &g_sub, &g_intelligence})
        std::memset(r->b, 0, sizeof(r->b));
    // Ped: matrix with facing +X and position at origin.
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<float>(g_pedMatrix.b, 0x10, 1.0f);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
    Put<int32>(g_ped.b, 0x630, 77);
    // Target: inline position (no matrix), health 100.
    Put<float>(g_target.b, 0x08, 10.0f);
    Put<float>(g_target.b, 0x0C, 20.0f);
    Put<float>(g_target.b, 0x10, 30.0f);
    Put<float>(g_target.b, 0x6AC, 100.0f);
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(+[](const void*) {
        ++g_subTypeCalls;
        return g_subType;
    });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void*, int32 priority, const void* event) {
            ++g_subAbortCalls;
            assert(priority == 1);
            assert(event == nullptr);
            return g_subAbortable;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
using Task = CTaskComplexKillPedOnFootStealth;
Task* MakeTask(CPed* target = Target()) {
    return new Task(target);
}
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
CTask* BaseResult() {
    return reinterpret_cast<CTask*>(g_baseResult);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char baseTypeInfo[32] asm("_ZTI25CTaskComplexKillPedOnFoot");
uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    10000;
float g_threshold
    asm("_ZN23CPedAcquaintanceScanner23ms_fThresholdDotProductE") =
    0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubBaseCtor(void* self, void* target,
                                        int32 duration,
                                        uint32 ducking,
                                        uint32 timeToDuck,
                                        uint32 percentage,
                                        int32 competence)
    asm("_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji");
__attribute__((weak)) void StubBaseCtor(void* self, void* target,
                                        int32 duration,
                                        uint32 ducking,
                                        uint32 timeToDuck,
                                        uint32 percentage,
                                        int32 competence) {
    ++g_baseCtorCalls;
    g_baseCtorArgs[0] = duration;
    g_baseCtorArgs[1] = static_cast<int32>(ducking);
    g_baseCtorArgs[2] = static_cast<int32>(timeToDuck);
    g_baseCtorArgs[3] = static_cast<int32>(percentage);
    g_baseCtorArgs[4] = competence;
    Put<void*>(self, 0x08, nullptr);
    Put<void*>(self, 0x10, nullptr);
    // Mirror the reversed base ctor's flag handling.
    Put<uint8>(self, 0x18,
               static_cast<uint8>(
                   (Get<uint8>(self, 0x18) & 0x8B) | 0x04));
    Put<void*>(self, 0x20, target);
    Put<uint32>(self, 0x28, ducking);
    Put<uint32>(self, 0x2C, timeToDuck);
    Put<uint32>(self, 0x30, percentage);
    Put<int8>(self, 0x34, static_cast<int8>(competence));
    Put<uint32>(self, 0x38, g_timeMs);
    Put<int32>(self, 0x3C, duration);
    Put<uint64>(self, 0x40, 0);
    Put<uint16>(self, 0x48, 0);
    if (target)
        ++g_registerCalls;
    Put<uint8>(self, 0x18,
               static_cast<uint8>(Get<uint8>(self, 0x18) & 0xF7));
}
__attribute__((weak)) void StubBaseDtor(void* self)
    asm("_ZN25CTaskComplexKillPedOnFootD2Ev");
__attribute__((weak)) void StubBaseDtor(void* self) {
    ++g_baseDtorCalls;
    if (Get<void*>(self, 0x20))
        ++g_cleanupCalls;
}
__attribute__((weak)) void* StubBaseFirst(void*, void*)
    asm("_ZN25CTaskComplexKillPedOnFoot18CreateFirstSubTask"
        "EP4CPed");
__attribute__((weak)) void* StubBaseFirst(void*, void*) {
    ++g_baseFirstCalls;
    return g_baseResult;
}
__attribute__((weak)) void* StubBaseControl(void*, void*)
    asm("_ZN25CTaskComplexKillPedOnFoot14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubBaseControl(void*, void*) {
    ++g_baseControlCalls;
    return g_baseResult;
}
__attribute__((weak)) bool StubBaseAbortable(void*, void*, int32,
                                             const void*)
    asm("_ZN25CTaskComplexKillPedOnFoot13MakeAbortableEP4CPed"
        "iPK6CEvent");
__attribute__((weak)) bool StubBaseAbortable(void*, void*, int32,
                                             const void*) {
    return true;
}
__attribute__((weak)) void StubBaseSerialize(void*)
    asm("_ZN25CTaskComplexKillPedOnFoot9SerializeEv");
__attribute__((weak)) void StubBaseSerialize(void*) {}
__attribute__((weak)) void StubSay(void*, uint16 id, uint32 a,
                                   float volume, uint8, uint8,
                                   uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32 a,
                                   float volume, uint8, uint8,
                                   uint8) {
    ++g_sayCalls;
    g_lastSayId = id;
    g_lastSayA = a;
    g_lastSayVolume = volume;
}
__attribute__((weak)) bool StubCanTarget(void* ped, void* target,
                                         bool flag)
    asm("_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b");
__attribute__((weak)) bool StubCanTarget(void* ped, void* target,
                                         bool flag) {
    ++g_canTargetCalls;
    assert(ped == g_ped.b);
    assert(target == g_target.b);
    assert(flag);
    return g_canTarget;
}
__attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* self) {
    ++g_normaliseCalls;
    float v[3] = {Get<float>(self, 0), Get<float>(self, 4),
                  Get<float>(self, 8)};
    g_normaliseIn[0] = v[0];
    g_normaliseIn[1] = v[1];
    g_normaliseIn[2] = v[2];
    const float mag2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    if (mag2 <= 0.0f) {
        Put<float>(self, 0, 1.0f); // original zero quirk
        return;
    }
    const float inv = 1.0f / std::sqrt(mag2);
    Put<float>(self, 0, v[0] * inv);
    Put<float>(self, 4, v[1] * inv);
    Put<float>(self, 8, v[2] * inv);
}
__attribute__((weak)) float StubCanSee(const void* self,
                                       const void* entity,
                                       bool flag)
    asm("_ZNK16CPedIntelligence22CanSeeEntityWithLights"
        "EPK7CEntityb");
__attribute__((weak)) float StubCanSee(const void* self,
                                       const void* entity,
                                       bool flag) {
    ++g_seeCalls;
    g_seeThis = const_cast<void*>(self);
    assert(entity == g_target.b);
    assert(flag);
    return g_see;
}
__attribute__((weak)) void StubInvestigate(void*, const void* pos,
                                           void* entity)
    asm("_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVector"
        "P7CEntity");
__attribute__((weak)) void StubInvestigate(void*, const void* pos,
                                           void* entity) {
    ++g_investigateCalls;
    g_investigatePos[0] = Get<float>(pos, 0);
    g_investigatePos[1] = Get<float>(pos, 4);
    g_investigatePos[2] = Get<float>(pos, 8);
    g_investigateEntity = entity;
}
__attribute__((weak)) void StubSequenceCtor(void*)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void*) {
    ++g_sequenceCtorCalls;
}
__attribute__((weak)) void StubSequenceAdd(void*, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) void StubSequenceAdd(void*, void* task) {
    g_sequenceTasks.push_back(task);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x08, nullptr);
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
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    assert(!a && !b);
    g_standStillRadius = radius;
}
void StubRunAnimCtor(void*, int32 group, int32 anim, float blend,
                     bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationId"
        "fb");
void StubRunAnimCtor(void*, int32 group, int32 anim, float blend,
                     bool flag) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    assert(!flag);
}
void StubRunAnimNamedCtor(void*, int32 group, int32 anim,
                          float blend, int32 type,
                          const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnimNamedCtor(void*, int32 group, int32 anim,
                          float blend, int32 type,
                          const char* name, bool flag) {
    ++g_runAnimNamedCalls;
    g_namedGroup = group;
    g_namedAnim = anim;
    g_namedBlend = blend;
    g_namedType = type;
    g_namedName = name;
    assert(!flag);
}
} // extern "C"

int main() {
    // Ctor with inline-position target / Clone / dtor.
    ResetFakes();
    g_timeMs = 10000;
    Task* task = MakeTask();
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x60);
    assert(g_baseCtorCalls == 1);
    assert(g_baseCtorArgs[0] == -1 && g_baseCtorArgs[1] == 0 &&
           g_baseCtorArgs[2] == 0 && g_baseCtorArgs[3] == 0 &&
           g_baseCtorArgs[4] == 1);
    assert(task->m_pTargetPed == Target());
    assert(task->m_nDuration == -1 && task->m_nCompetence == 1);
    assert(task->m_nStartTime == 10000);
    assert(g_registerCalls == 1);
    // Poison 0xAB: flag bits 0/1/7 survive the base ctor.
    assert(Get<uint8>(task, 0x18) == 0x87);
    assert(task->m_vecLastPositionSeen.x == 10.0f);
    assert(task->m_vecLastPositionSeen.y == 20.0f);
    assert(task->m_vecLastPositionSeen.z == 30.0f);
    assert(task->m_iCantSeePedStartTime == -1);
    assert(task->GetTaskType() == 1028);

    task->m_iCantSeePedStartTime = 1234;
    task->m_vecLastPositionSeen = CVector(1.0f, 2.0f, 3.0f);
    CTask* cloneBase = task->Clone();
    auto* clone = static_cast<Task*>(cloneBase);
    assert(g_allocSizes.back() == 0x60);
    assert(clone->m_pTargetPed == Target());
    assert(clone->m_iCantSeePedStartTime == -1);
    assert(clone->m_vecLastPositionSeen.x == 10.0f);
    assert(clone->m_vecLastPositionSeen.z == 30.0f);
    delete clone;
    assert(g_cleanupCalls == 1 && g_deleteCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2 && g_baseDtorCalls == 2);

    // Ctor: matrix position wins; null target keeps sentinel.
    ResetFakes();
    Put<void*>(g_target.b, 0x18, g_targetMatrix.b);
    Put<float>(g_targetMatrix.b, 0x30, -1.0f);
    Put<float>(g_targetMatrix.b, 0x34, -2.0f);
    Put<float>(g_targetMatrix.b, 0x38, -3.0f);
    task = MakeTask();
    assert(task->m_vecLastPositionSeen.x == -1.0f);
    assert(task->m_vecLastPositionSeen.z == -3.0f);
    delete task;
    ResetFakes();
    task = MakeTask(nullptr);
    assert(g_registerCalls == 0);
    assert(task->m_vecLastPositionSeen.x == 0.0f);
    assert(task->m_vecLastPositionSeen.y == 0.0f);
    assert(task->m_vecLastPositionSeen.z == -9999.9f);
    assert(task->m_iCantSeePedStartTime == -1);
    // ControlSubTask with no target defers to the base.
    assert(task->ControlSubTask(Ped()) == BaseResult());
    assert(g_baseControlCalls == 1 && g_canTargetCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // CreateFirstSubTask: Say 205, then base.
    ResetFakes();
    task = MakeTask();
    assert(task->CreateFirstSubTask(Ped()) == BaseResult());
    assert(g_sayCalls == 1 && g_lastSayId == 205);
    assert(g_lastSayA == 0 && g_lastSayVolume == 1.0f);
    assert(g_baseFirstCalls == 1);
    delete task;

    // CreateNextSubTask matrix.
    ResetFakes();
    task = MakeTask();
    // No subtask: abort IK, nullptr.
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert((Get<uint64>(g_ped.b, 0x58C) & 0x400000) == 0);
    assert(g_baseFirstCalls == 0);
    // Type 244, still seen: base CreateFirst, one type call.
    Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
    SetSub(task, 244);
    assert(task->CreateNextSubTask(Ped()) == BaseResult());
    assert(g_subTypeCalls == 1 && g_baseFirstCalls == 1);
    assert((Get<uint64>(g_ped.b, 0x58C) & 0x400000) != 0);
    // Type 935, still seen: two type calls.
    SetSub(task, 935);
    g_subTypeCalls = 0;
    assert(task->CreateNextSubTask(Ped()) == BaseResult());
    assert(g_subTypeCalls == 2);
    // Type 935 but sight lost: abort IK, nullptr.
    task->m_iCantSeePedStartTime = 5000;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert((Get<uint64>(g_ped.b, 0x58C) & 0x400000) == 0);
    // Other type: nullptr.
    task->m_iCantSeePedStartTime = -1;
    SetSub(task, 999);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // Control: seen, timer -1, subtask handling.
    ResetFakes();
    task = MakeTask();
    g_canTarget = true;
    task->m_vecLastPositionSeen = CVector(0, 0, -9999.9f);
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(task->m_vecLastPositionSeen.x == 10.0f);
    assert(task->m_iCantSeePedStartTime == -1);
    SetSub(task, 999);
    g_subTypeCalls = 0;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subTypeCalls == 2 && g_subAbortCalls == 0);
    SetSub(task, 935);
    g_subAbortable = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1 && g_baseFirstCalls == 0);
    g_subAbortable = true;
    assert(task->ControlSubTask(Ped()) == BaseResult());
    assert(g_baseFirstCalls == 1);
    delete task;

    // Control: first unseen frame stamps the timer.
    ResetFakes();
    g_timeMs = 7000;
    task = MakeTask();
    SetSub(task, 999);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_iCantSeePedStartTime == 7000);
    assert(g_sayCalls == 0);
    delete task;
    // Stamp landing on -1 falls into the restart check.
    ResetFakes();
    g_timeMs = 0xFFFFFFFFu;
    task = MakeTask();
    SetSub(task, 244);
    assert(task->ControlSubTask(Ped()) == BaseResult());
    assert(task->m_iCantSeePedStartTime == -1);
    delete task;

    // Control: unseen, before/at the 5001 ms timeout.
    ResetFakes();
    task = MakeTask();
    task->m_iCantSeePedStartTime = 1000;
    SetSub(task, 999);
    g_timeMs = 6000; // diff 5000
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_sayCalls == 0);
    g_timeMs = 6001; // diff 5001: investigate last position
    CTask* result = task->ControlSubTask(Ped());
    assert(g_sayCalls == 1 && g_lastSayId == 206);
    assert(g_investigateCalls == 1);
    assert(g_investigatePos[0] == 10.0f &&
           g_investigatePos[2] == 30.0f);
    assert(g_investigateEntity == g_target.b);
    assert(g_allocSizes.back() == 0x30);
    std::free(result);
    // Subtask 935 / not abortable / null: keep current.
    SetSub(task, 935);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_investigateCalls == 1);
    SetSub(task, 999);
    g_subAbortable = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    task->m_pSubTask = nullptr;
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    // Control: timeout with no last position -> sequence.
    ResetFakes();
    task = MakeTask();
    task->m_iCantSeePedStartTime = 1000;
    task->m_vecLastPositionSeen = CVector(0, 0, -9999.9f);
    SetSub(task, 999);
    g_timeMs = 9000;
    g_allocSizes.clear();
    result = task->ControlSubTask(Ped());
    assert(g_sayCalls == 1 && g_lastSayId == 206);
    assert(g_allocSizes.size() == 4);
    assert(g_allocSizes[0] == 0x70 && g_allocSizes[1] == 0x28 &&
           g_allocSizes[2] == 0x30 && g_allocSizes[3] == 0x30);
    assert(g_sequenceCtorCalls == 1);
    assert(g_sequenceTasks.size() == 3);
    assert(g_standStillCalls == 1 && g_standStillTime == 1000);
    assert(g_standStillRadius == 8.0f);
    assert(g_runAnimCalls == 1 && g_runAnimGroup == 77);
    assert(g_runAnimAnim == 4 && g_runAnimBlend == 4.0f);
    assert(g_runAnimNamedCalls == 1 && g_namedGroup == 0);
    assert(g_namedAnim == 135 && g_namedType == 421);
    assert(g_namedBlend == 4.0f && g_namedName == "ScratchHead");
    for (void* child : g_sequenceTasks)
        std::free(child);
    std::free(result);
    // Subtask 244 / not abortable / null: keep current.
    SetSub(task, 244);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_sequenceCtorCalls == 1);
    SetSub(task, 999);
    g_subAbortable = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    task->m_pSubTask = nullptr;
    assert(task->ControlSubTask(Ped()) == nullptr);
    // NaN z also takes the sequence branch.
    task->m_vecLastPositionSeen.z =
        std::numeric_limits<float>::quiet_NaN();
    SetSub(task, 999);
    g_subAbortable = true;
    g_sequenceTasks.clear();
    result = task->ControlSubTask(Ped());
    assert(g_sequenceCtorCalls == 2);
    for (void* child : g_sequenceTasks)
        std::free(child);
    std::free(result);
    delete task;

    // Control: seen again after losing sight (direction test).
    ResetFakes();
    g_threshold = 0.5f;
    task = MakeTask();
    task->m_iCantSeePedStartTime = 1000;
    task->m_vecLastPositionSeen = CVector(1, 2, 3);
    SetSub(task, 244);
    g_canTarget = true;
    g_see = 1.0f;
    g_timeMs = 2000;
    // Target at (10,20,30), ped at origin facing +X: the
    // normalised dot is 10/sqrt(1400) ~= 0.267 < 0.5, so this
    // does not count as seen; timeout path returns subtask.
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_normaliseCalls == 1);
    assert(g_normaliseIn[0] == 10.0f &&
           g_normaliseIn[1] == 20.0f &&
           g_normaliseIn[2] == 30.0f);
    assert(g_seeCalls == 1 && g_seeThis == g_intelligence.b);
    assert(task->m_iCantSeePedStartTime == 1000);
    assert(task->m_vecLastPositionSeen.x == 1.0f);
    // Move the target straight ahead: dot 1 > 0.5, seen.
    Put<float>(g_target.b, 0x0C, 0.0f);
    Put<float>(g_target.b, 0x10, 0.0f);
    assert(task->ControlSubTask(Ped()) == BaseResult());
    assert(task->m_iCantSeePedStartTime == -1);
    assert(task->m_vecLastPositionSeen.x == 10.0f);
    assert(task->m_vecLastPositionSeen.z == 0.0f);
    // Lights check failing (0 and NaN) blocks the reset.
    task->m_iCantSeePedStartTime = 1000;
    g_see = 0.0f;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_iCantSeePedStartTime == 1000);
    g_see = std::numeric_limits<float>::quiet_NaN();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_iCantSeePedStartTime == 1000);
    // Seen with no subtask returns nullptr after the reset.
    g_see = 1.0f;
    task->m_pSubTask = nullptr;
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(task->m_iCantSeePedStartTime == -1);
    delete task;

    std::printf("test_task_complex_kill_ped_on_foot_stealth OK\n");
    return 0;
}
