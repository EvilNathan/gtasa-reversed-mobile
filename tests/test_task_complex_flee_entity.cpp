// Host tests for CTaskComplexFleeEntity
// (source/game/Task/TaskComplexFleeEntity.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (base-class stubs are
// strong because tests/collision_stubs.cpp carries weak inert
// ones). No libc/libm/std:: stubs; the 908 subtask vtable is a
// weak extern in the .cpp and stays null here. The base-class
// typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexFleeEntity.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_entity, g_matrix, g_sub, g_group;
void* g_subVtable[16];
int g_subType = 908;
int g_subTypeCalls = 0;
bool g_abortResult = true;
int g_abortCalls = 0;
int32 g_abortPriority = -99;
const void* g_abortEvent = nullptr;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(void*, void*, int32 priority, const void* event) {
    ++g_abortCalls;
    g_abortPriority = priority;
    g_abortEvent = event;
    return g_abortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0;
int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_cleanupCalls = 0;
int g_interestingCalls = 0;
int32 g_interestingType = -1;
void* g_interestingEntity = nullptr;
bool g_isLooking = false;
int g_isLookingCalls = 0;
int g_lookAtCalls = 0;
const char* g_lookAtName = nullptr;
void* g_lookAtEntity = nullptr;
int32 g_lookAtArgs[4] = {};
uint8 g_lookAtFlag = 0;
float g_lookAtBlend = 0;
int g_eventCtorCalls = 0;
void* g_eventPed = nullptr;
int g_eventDtorCalls = 0;
int g_groupAddCalls = 0;
void* g_groupAddGroup = nullptr;
bool g_groupAddFlag = true;

void ResetFakes() {
    g_subType = 908;
    g_subTypeCalls = 0;
    g_abortResult = true;
    g_abortCalls = 0;
    g_allocSizes.clear();
    g_complexCtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_interestingCalls = 0;
    g_isLooking = false;
    g_isLookingCalls = 0;
    g_lookAtCalls = 0;
    g_eventCtorCalls = g_eventDtorCalls = 0;
    g_groupAddCalls = 0;
    for (Raw* r : {&g_ped, &g_entity, &g_matrix, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_entity.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(10, 20, 30));
    Put<uint8>(g_entity.b, 0x5A, 3); // ped type
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() { return reinterpret_cast<CEntity*>(g_entity.b); }
using Task = CTaskComplexFleeEntity;
Task* MakeTask(CEntity* entity, int32 fleeTime = 5000) {
    return new Task(entity, true, 60.0f, fleeTime, 1000, 1.0f);
}
void SetEntityPos(CVector pos) {
    Put<CVector>(g_matrix.b, 0x30, pos);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char ikChainMan[64] asm("g_ikChainMan");
char interestingEvents[64] asm("g_InterestingEvents");
int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1000;
} // extern "C"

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
__attribute__((weak)) bool StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) bool StubIsLooking(void*, void*) {
    ++g_isLookingCalls;
    return g_isLooking;
}
__attribute__((weak)) void StubLookAt(void*, const char* name, void*,
                                      void* entity, int32 a, int32 b,
                                      CVector*, uint8 flag,
                                      float blend, int32 e, int32 f,
                                      uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, const char* name, void*,
                                      void* entity, int32 a, int32 b,
                                      CVector*, uint8 flag,
                                      float blend, int32 e, int32 f,
                                      uint8) {
    ++g_lookAtCalls;
    g_lookAtName = name;
    g_lookAtEntity = entity;
    g_lookAtArgs[0] = a;
    g_lookAtArgs[1] = b;
    g_lookAtArgs[2] = e;
    g_lookAtArgs[3] = f;
    g_lookAtFlag = flag;
    g_lookAtBlend = blend;
}
__attribute__((weak)) void StubGroupAdd(void* group, void*, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubGroupAdd(void* group, void*, bool flag) {
    ++g_groupAddCalls;
    g_groupAddGroup = group;
    g_groupAddFlag = flag;
}
__attribute__((weak)) void StubEventCtor(void*, void* ped)
    asm("_ZN21CEventSeenPanickedPedC1EP4CPed");
__attribute__((weak)) void StubEventCtor(void*, void* ped) {
    ++g_eventCtorCalls;
    g_eventPed = ped;
}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN21CEventSeenPanickedPedD1Ev");
__attribute__((weak)) void StubEventDtor(void*) { ++g_eventDtorCalls; }
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
// Inherited vtable slots (CTask/CTaskComplex not yet reversed).
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubInterestingAdd(void*, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void*, int32 type, void* entity) {
    ++g_interestingCalls;
    g_interestingType = type;
    g_interestingEntity = entity;
}
void* StubGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGetEventGlobalGroup() { return g_group.b; }
} // extern "C"

int main() {
    ResetFakes();
    assert(Task::ms_fSafeDistance == 60.0f);
    assert(Task::ms_iFleeTime == 1000000);
    assert(Task::ms_iEntityPosCheckPeriod == 1000);
    assert(Task::ms_fEntityPosChangeThreshold == 1.0f);

    // Ctor: fields, inactive timer, flee pos and padding left
    // poisoned (quirk), entity registered.
    Task* task = MakeTask(Entity());
    assert(task->GetTaskType() == 909);
    assert(task->GetFleeEntity() == Entity());
    assert(task->m_bScream && task->m_iFleeTime == 5000);
    assert(task->m_fSafeDistance == 60.0f);
    assert(task->m_iEntityPosCheckPeriod == 1000);
    assert(task->m_fEntityPosChangeThreshold == 1.0f);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(task, 0x20) == 0xAB); // m_vFleePos untouched
    assert(Get<uint8>(task, 0x41) == 0xAB); // padding untouched
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x50);
    assert(g_registerCalls == 1 && g_registerEntity == g_entity.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pFleeEntity));

    // Clone: same fields, fresh timer/pos.
    task->m_timer.m_bIsActive = 1;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_bScream && clone->m_iFleeTime == 5000);
    assert(clone->m_timer.m_bIsActive == 0);
    assert(Get<uint8>(clone, 0x20) == 0xAB);
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    task->m_timer.m_bIsActive = 0;

    // CreateSubTask 908: cached flee pos (entity moved since,
    // not refreshed), own timer untouched, inline flee-point
    // fields, target pos left poisoned.
    task->m_vFleePos = CVector(1, 2, 3);
    task->m_timer.m_bIsStopped = 1;
    timeInMilliseconds = 2000;
    CTask* sub = task->CreateSubTask(908);
    assert(sub != nullptr && g_allocSizes.back() == 0x48);
    assert(task->m_vFleePos.x == 1); // not refreshed (quirk)
    assert(task->m_timer.m_bIsActive == 0); // not restarted
    assert(task->m_timer.m_bIsStopped == 1);
    assert(Get<float>(sub, 0x18) == 1);
    assert(Get<float>(sub, 0x1C) == 2);
    assert(Get<float>(sub, 0x20) == 3);
    assert(Get<uint8>(sub, 0x24) == 0xAB); // target pos untouched
    assert(Get<int32>(sub, 0x30) == 5000); // flee time
    assert(Get<int32>(sub, 0x34) == 2000); // subtask timer start
    assert(Get<int32>(sub, 0x38) == 5000); // subtask timer duration
    assert(Get<uint8>(sub, 0x3C) == 1);    // subtask timer active
    assert(Get<uint8>(sub, 0x3D) == 0);    // not stopped
    assert(Get<float>(sub, 0x40) == 60.0f);
    assert(Get<uint8>(sub, 0x44) == 1); // scream
    assert(Get<uint8>(sub, 0x45) == 0); // new flee point
    assert(Get<uint8>(sub, 0x46) == 0xAB); // padding untouched
    std::free(sub);
    task->m_timer.m_bIsStopped = 0;

    // fleeTime -1: subtask timer stays inactive.
    Task* noTimer = MakeTask(Entity(), -1);
    noTimer->m_vFleePos = CVector(0, 0, 0);
    sub = noTimer->CreateSubTask(908);
    assert(Get<uint8>(sub, 0x3C) == 0);
    assert(Get<int32>(sub, 0x34) == 0);
    assert(Get<int32>(sub, 0x38) == 0);
    std::free(sub);
    delete noTimer;

    // Unknown subtask types yield nullptr.
    assert(task->CreateSubTask(909) == nullptr);
    assert(task->CreateSubTask(1302) == nullptr);

    // CreateFirstSubTask: interesting event + look-at (ped
    // entity -> arg 5), check timer restarted (stopped flag
    // kept), flee pos snapshot, then a 908 subtask.
    ResetFakes();
    task->m_timer.m_bIsStopped = 1;
    timeInMilliseconds = 2000;
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x48);
    assert(g_interestingCalls == 1 && g_interestingType == 13);
    assert(g_interestingEntity == g_ped.b);
    assert(g_lookAtCalls == 1);
    assert(std::strcmp(g_lookAtName, "TaskFleeEntity") == 0);
    assert(g_lookAtEntity == g_entity.b);
    assert(g_lookAtArgs[0] == 3000 && g_lookAtArgs[1] == 5);
    assert(g_lookAtArgs[2] == 500 && g_lookAtArgs[3] == 3);
    assert(g_lookAtFlag == 1 && Near(g_lookAtBlend, 0.25f));
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_iStartTime == 2000);
    assert(task->m_timer.m_iDuration == 1000);
    assert(task->m_timer.m_bIsStopped == 1); // not cleared (quirk)
    assert(task->m_vFleePos.x == 10 && task->m_vFleePos.z == 30);
    assert(Get<float>(sub, 0x18) == 10);
    std::free(sub);
    task->m_timer.m_bIsStopped = 0;
    // Non-ped entity -> look-at arg -1.
    Put<uint8>(g_entity.b, 0x5A, 2);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_lookAtArgs[1] == -1);
    std::free(sub);
    Put<uint8>(g_entity.b, 0x5A, 3);
    // Already looking: no look-at. In a vehicle: look-at
    // still happens (no vehicle check — quirk).
    g_isLooking = true;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_lookAtCalls == 2);
    std::free(sub);
    g_isLooking = false;
    Put<uint8>(g_ped.b, 0x585, 1);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_lookAtCalls == 3);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x585, 0);

    // Entity without matrix: position read from entity+0x8.
    Put<void*>(g_entity.b, 0x18, nullptr);
    Put<CVector>(g_entity.b, 0x8, CVector(1, 2, 3));
    sub = task->CreateFirstSubTask(Ped());
    assert(task->m_vFleePos.y == 2);
    std::free(sub);
    Put<void*>(g_entity.b, 0x18, g_matrix.b);
    SetEntityPos(CVector(10, 20, 30));
    task->m_vFleePos = CVector(10, 20, 30);

    // CreateNextSubTask: always nullptr; one discarded
    // GetTaskType with an entity, none without.
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 1);
    Task* nullTask = MakeTask(nullptr);
    assert(g_registerCalls == 0);
    nullTask->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    assert(nullTask->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 1);

    // ControlSubTask, null entity: subtask made abortable.
    assert(nullTask->ControlSubTask(Ped()) == nullTask->m_pSubTask);
    assert(g_abortCalls == 1 && g_abortPriority == 0);
    assert(g_abortEvent == nullptr);
    delete nullTask;
    assert(g_cleanupCalls == 0); // null entity: no cleanup

    // ControlSubTask, subtask not 908: kept as-is.
    ResetFakes();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_vFleePos = CVector(10, 20, 30);
    task->m_timer.m_bIsActive = 1;
    g_subType = 900;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_eventCtorCalls == 0);

    // 908 + inactive timer: nothing happens.
    g_subType = 908;
    task->m_timer.m_bIsActive = 0;
    SetEntityPos(CVector(100, 20, 30));
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_vFleePos.x == 10);

    // Timer not out of time yet.
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 0;
    task->m_timer.m_iStartTime = 2000;
    task->m_timer.m_iDuration = 1000;
    timeInMilliseconds = 2500;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_vFleePos.x == 10);

    // Out of time but entity within threshold: no update.
    timeInMilliseconds = 3000;
    SetEntityPos(CVector(10.5f, 20, 30));
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_vFleePos.x == 10);
    assert(g_eventCtorCalls == 0);

    // Stopped timer restarts from now instead of expiring.
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    SetEntityPos(CVector(100, 20, 30));
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 3000);
    assert(task->m_vFleePos.x == 10);

    // Out of time and entity moved past threshold: timer
    // restarted, flee pos updated, subtask retargeted +
    // scream copied, panicked-ped event raised.
    task->m_timer.m_iStartTime = 2000;
    Put<CVector>(g_sub.b, 0x18, CVector(10, 20, 30));
    Put<float>(g_sub.b, 0x40, 60.0f);
    Put<uint8>(g_sub.b, 0x44, 0);
    Put<uint8>(g_sub.b, 0x45, 0);
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_timer.m_iStartTime == 3000);
    assert(task->m_timer.m_iDuration == 1000);
    assert(task->m_vFleePos.x == 100);
    assert(Get<float>(g_sub.b, 0x18) == 100);
    assert(Get<uint8>(g_sub.b, 0x45) == 1); // new flee point
    assert(Get<uint8>(g_sub.b, 0x44) == 1); // scream copied
    assert(g_eventCtorCalls == 1 && g_eventPed == g_ped.b);
    assert(g_groupAddCalls == 1 && g_groupAddGroup == g_group.b);
    assert(!g_groupAddFlag && g_eventDtorCalls == 1);

    // Subtask already at the new flee pos/safe distance: no
    // new-flee-point flag, scream still copied, event still
    // raised unconditionally.
    task->m_timer.m_iStartTime = 2000;
    SetEntityPos(CVector(200, 20, 30));
    Put<CVector>(g_sub.b, 0x18, CVector(200, 20, 30));
    Put<uint8>(g_sub.b, 0x45, 0);
    Put<uint8>(g_sub.b, 0x44, 0);
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_vFleePos.x == 200);
    assert(Get<uint8>(g_sub.b, 0x45) == 0);
    assert(Get<uint8>(g_sub.b, 0x44) == 1);
    assert(g_eventCtorCalls == 2);

    delete task;
    std::printf("test_task_complex_flee_entity: OK\n");
    return 0;
}
