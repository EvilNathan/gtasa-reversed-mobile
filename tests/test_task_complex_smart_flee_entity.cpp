// Host tests for CTaskComplexSmartFleeEntity
// (source/game/Task/TaskComplexSmartFleeEntity.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (base-class stubs are
// strong because tests/collision_stubs.cpp carries weak inert
// ones). No libc/libm/std:: stubs (rand is driven via srand);
// the 910 subtask vtable is a weak extern in the .cpp and
// stays null here, so that vtable pointer reads as 0x10. The
// base-class typeinfo is provided like the other task tests.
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

#include "game/Task/TaskComplexSmartFleeEntity.h"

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

Raw g_ped, g_entity, g_matrix, g_sub, g_poolEntity, g_group;
void* g_subVtable[16];
int g_subType = 910;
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
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillFlags[2] = {};
float g_standStillBlend = 0;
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
int g_fenceCalls = 0;
int g_serializeErrorCalls = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<int32> g_saved;
std::vector<int32> g_loadQueue;
std::size_t g_loadIndex = 0;
int g_poolCalls[3] = {}; // ped, vehicle, object
int32 g_poolRefs[3] = {};

void ResetFakes() {
    g_subType = 910;
    g_subTypeCalls = 0;
    g_abortResult = true;
    g_abortCalls = 0;
    g_allocSizes.clear();
    g_complexCtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_standStillCalls = 0;
    g_interestingCalls = 0;
    g_isLooking = false;
    g_isLookingCalls = 0;
    g_lookAtCalls = 0;
    g_eventCtorCalls = g_eventDtorCalls = 0;
    g_groupAddCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrorCalls = 0;
    g_saved.clear();
    g_loadQueue.clear();
    g_loadIndex = 0;
    g_poolCalls[0] = g_poolCalls[1] = g_poolCalls[2] = 0;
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
using Task = CTaskComplexSmartFleeEntity;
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
uint8 useDataFence asm("UseDataFence") = 0;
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
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_poolCalls[0];
    g_poolRefs[0] = ref;
    return g_poolEntity.b;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_poolCalls[1];
    g_poolRefs[1] = ref;
    return g_poolEntity.b;
}
__attribute__((weak)) void* StubGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    ++g_poolCalls[2];
    g_poolRefs[2] = ref;
    return g_poolEntity.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    assert(size == 4);
    g_saved.push_back(*static_cast<int32*>(data));
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    if (size == 2) { // data fence
        *static_cast<uint16*>(data) = 0;
        return;
    }
    assert(size == 4 && g_loadIndex < g_loadQueue.size());
    *static_cast<int32*>(data) = g_loadQueue[g_loadIndex++];
}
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
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float blend) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillFlags[0] = a;
    g_standStillFlags[1] = b;
    g_standStillBlend = blend;
}
void StubInterestingAdd(void*, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void*, int32 type, void* entity) {
    ++g_interestingCalls;
    g_interestingType = type;
    g_interestingEntity = entity;
}
void StubEventCtor(void*, void* ped)
    asm("_ZN21CEventSeenPanickedPedC1EP4CPed");
void StubEventCtor(void*, void* ped) {
    ++g_eventCtorCalls;
    g_eventPed = ped;
}
void StubEventDtor(void*) asm("_ZN21CEventSeenPanickedPedD1Ev");
void StubEventDtor(void*) { ++g_eventDtorCalls; }
void* StubGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGetEventGlobalGroup() { return g_group.b; }
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return 71; }
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return 72; }
int32 StubGetObjectRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubGetObjectRef(void*) { return 74; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    ResetFakes();
    assert(Task::ms_fSafeDistance == 60.0f);
    assert(Task::ms_iFleeTime == 1000000);
    assert(Task::ms_iEntityPosCheckPeriod == 1000);
    assert(Task::ms_fEntityPosChangeThreshold == 1.0f);

    // Ctor: fields, move state 7, inactive timer, flee pos and
    // padding left poisoned (quirk), entity registered.
    Task* task = MakeTask(Entity());
    assert(task->GetTaskType() == 911);
    assert(task->GetFleeEntity() == Entity());
    assert(task->m_bScream && task->m_iFleeTime == 5000);
    assert(task->m_fSafeDistance == 60.0f);
    assert(task->m_iEntityPosCheckPeriod == 1000);
    assert(task->m_fEntityPosChangeThreshold == 1.0f);
    assert(task->m_iMoveState == 7);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(task, 0x20) == 0xAB); // m_vFleePos untouched
    assert(Get<uint8>(task, 0x35) == 0xAB); // padding untouched
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x50);
    assert(g_registerCalls == 1 && g_registerEntity == g_entity.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pFleeEntity));

    // Clone: same fields, move state copied, fresh timer/pos.
    task->SetMoveState(6);
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_iMoveState == 6 && clone->m_bScream);
    assert(clone->m_timer.m_bIsActive == 0);
    assert(Get<uint8>(clone, 0x20) == 0xAB);
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    task->SetMoveState(7);

    // CreateSubTask 910: check timer restarted (stopped flag
    // kept), flee pos snapshot, inline flee-point fields.
    task->m_timer.m_bIsStopped = 1;
    timeInMilliseconds = 2000;
    CTask* sub = task->CreateSubTask(910);
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_iStartTime == 2000);
    assert(task->m_timer.m_iDuration == 1000);
    assert(task->m_timer.m_bIsStopped == 1); // not cleared (quirk)
    assert(task->m_vFleePos.x == 10 && task->m_vFleePos.z == 30);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
    assert(Get<uint8>(sub, 0x18) == 0xAB); // start pos untouched
    assert(Get<float>(sub, 0x24) == 10);
    assert(Get<float>(sub, 0x28) == 20);
    assert(Get<float>(sub, 0x2C) == 30);
    assert(Get<uint8>(sub, 0x30) == 1);    // scream
    assert(Get<int32>(sub, 0x34) == 5000); // flee time
    assert(Get<float>(sub, 0x38) == 60.0f);
    assert(Get<int32>(sub, 0x3C) == 7); // move state forced
    assert(Get<int32>(sub, 0x40) == 2000);
    assert(Get<int32>(sub, 0x44) == 5000);
    assert(Get<uint8>(sub, 0x48) == 1); // subtask timer active
    assert(Get<uint16>(sub, 0x4C) == 0);
    std::free(sub);
    task->m_timer.m_bIsStopped = 0;

    // fleeTime -1: subtask timer stays inactive.
    Task* noTimer = MakeTask(Entity(), -1);
    sub = noTimer->CreateSubTask(910);
    assert(Get<uint8>(sub, 0x48) == 0);
    assert(Get<int32>(sub, 0x40) == 0);
    std::free(sub);
    delete noTimer;

    // Entity without matrix: position read from entity+0x8.
    Put<void*>(g_entity.b, 0x18, nullptr);
    Put<CVector>(g_entity.b, 0x8, CVector(1, 2, 3));
    sub = task->CreateSubTask(910);
    assert(task->m_vFleePos.y == 2);
    std::free(sub);
    Put<void*>(g_entity.b, 0x18, g_matrix.b);
    SetEntityPos(CVector(10, 20, 30));

    // CreateSubTask 203: random stand-still time; unknown and
    // 1302 yield nullptr.
    std::srand(42);
    const int32 expectedTime = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 50.0f);
    std::srand(42);
    sub = task->CreateSubTask(203);
    assert(sub != nullptr && g_allocSizes.back() == 0x28);
    assert(g_standStillCalls == 1);
    assert(g_standStillTime == expectedTime);
    assert(!g_standStillFlags[0] && !g_standStillFlags[1]);
    assert(Near(g_standStillBlend, 8.0f));
    std::free(sub);
    assert(task->CreateSubTask(1302) == nullptr);
    assert(task->CreateSubTask(999) == nullptr);

    // CreateFirstSubTask: interesting event + look-at (ped
    // entity -> arg 5), then a 910 subtask.
    ResetFakes();
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    assert(g_interestingCalls == 1 && g_interestingType == 13);
    assert(g_interestingEntity == g_ped.b);
    assert(g_lookAtCalls == 1);
    assert(std::strcmp(g_lookAtName, "TaskSmartFleeEntity") == 0);
    assert(g_lookAtEntity == g_entity.b);
    assert(g_lookAtArgs[0] == 3000 && g_lookAtArgs[1] == 5);
    assert(g_lookAtArgs[2] == 500 && g_lookAtArgs[3] == 3);
    assert(g_lookAtFlag == 1 && Near(g_lookAtBlend, 0.25f));
    std::free(sub);
    // Non-ped entity -> look-at arg -1.
    Put<uint8>(g_entity.b, 0x5A, 2);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_lookAtArgs[1] == -1);
    std::free(sub);
    Put<uint8>(g_entity.b, 0x5A, 3);
    // In vehicle or already looking: no look-at.
    Put<uint8>(g_ped.b, 0x585, 1);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_lookAtCalls == 2 && g_isLookingCalls == 2);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x585, 0);
    g_isLooking = true;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_lookAtCalls == 2);
    std::free(sub);
    g_isLooking = false;
    // Null entity: nullptr, no side effects.
    Task* nullTask = MakeTask(nullptr);
    assert(g_registerCalls == 0);
    assert(nullTask->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_interestingCalls == 4);

    // CreateNextSubTask: double GetTaskType, mappings, and the
    // null-entity early-out.
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 910;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 2);
    g_subType = 203;
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    std::free(sub);
    g_subType = 100;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    nullTask->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 203;
    assert(nullTask->CreateNextSubTask(Ped()) == nullptr);

    // ControlSubTask, null entity: subtask made abortable.
    assert(nullTask->ControlSubTask(Ped()) == nullTask->m_pSubTask);
    assert(g_abortCalls == 1 && g_abortPriority == 0);
    assert(g_abortEvent == nullptr);
    delete nullTask;
    assert(g_cleanupCalls == 0); // null entity: no cleanup

    // ControlSubTask, subtask not 910: kept, move state not
    // copied.
    ResetFakes();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_vFleePos = CVector(10, 20, 30);
    g_subType = 203;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(Get<int32>(g_sub.b, 0x3C) == 0);

    // 910 + inactive timer: move state copied, nothing else.
    g_subType = 910;
    task->m_timer.m_bIsActive = 0;
    task->SetMoveState(6);
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(Get<int32>(g_sub.b, 0x3C) == 6);
    task->SetMoveState(7);

    // Timer not out of time yet.
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 0;
    task->m_timer.m_iStartTime = 2000;
    task->m_timer.m_iDuration = 1000;
    timeInMilliseconds = 2500;
    SetEntityPos(CVector(100, 20, 30)); // moved far, not checked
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
    // scream copied, panicked-ped event (move state 7 >= 5).
    task->m_timer.m_iStartTime = 2000;
    Put<CVector>(g_sub.b, 0x24, CVector(10, 20, 30));
    Put<float>(g_sub.b, 0x38, 60.0f);
    Put<uint8>(g_sub.b, 0x30, 0);
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_timer.m_iStartTime == 3000);
    assert(task->m_timer.m_iDuration == 1000);
    assert(task->m_vFleePos.x == 100);
    assert(Get<float>(g_sub.b, 0x24) == 100);
    assert(Get<uint8>(g_sub.b, 0x4D) == 1); // new flee point
    assert(Get<uint8>(g_sub.b, 0x30) == 1); // scream copied
    assert(g_eventCtorCalls == 1 && g_eventPed == g_ped.b);
    assert(g_groupAddCalls == 1 && g_groupAddGroup == g_group.b);
    assert(!g_groupAddFlag && g_eventDtorCalls == 1);

    // Subtask already at the new flee pos/safe distance: no
    // new-flee-point flag, scream still copied; move state
    // below 5: no event.
    task->m_timer.m_iStartTime = 2000;
    SetEntityPos(CVector(200, 20, 30));
    Put<CVector>(g_sub.b, 0x24, CVector(200, 20, 30));
    Put<uint8>(g_sub.b, 0x4D, 0);
    Put<uint8>(g_sub.b, 0x30, 0);
    task->SetMoveState(4);
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_vFleePos.x == 200);
    assert(Get<uint8>(g_sub.b, 0x4D) == 0);
    assert(Get<uint8>(g_sub.b, 0x30) == 1);
    assert(g_eventCtorCalls == 1);
    task->SetMoveState(7);
    SetEntityPos(CVector(10, 20, 30));

    // Serialize: type + entity type + pool ref per entity
    // type; other types save no ref; null entity saves 0.
    ResetFakes();
    useDataFence = 1;
    task->Serialize(); // ped entity (type 3)
    assert(g_saved.size() == 3 && g_saved[0] == 911);
    assert(g_saved[1] == 3 && g_saved[2] == 71);
    assert(g_fenceCalls == 3);
    useDataFence = 0;
    Put<uint8>(g_entity.b, 0x5A, 2);
    task->Serialize();
    assert(g_saved[4] == 2 && g_saved[5] == 72);
    Put<uint8>(g_entity.b, 0x5A, 4);
    task->Serialize();
    assert(g_saved[7] == 4 && g_saved[8] == 74);
    Put<uint8>(g_entity.b, 0x5A, 1);
    task->Serialize();
    assert(g_saved.size() == 11 && g_saved[10] == 1);
    Put<uint8>(g_entity.b, 0x5A, 3);
    Task* serNull = MakeTask(nullptr);
    serNull->Serialize();
    assert(g_saved.size() == 13 && g_saved[12] == 0);
    delete serNull;
    assert(g_serializeErrorCalls == 0);

    // CreateTask: entity rebuilt per type, defaults applied,
    // scream false; ref -1 and unknown type give null entity
    // (unknown type loads no ref).
    g_loadQueue = {3, 71};
    g_loadIndex = 0;
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(g_poolCalls[0] == 1 && g_poolRefs[0] == 71);
    assert(created->GetFleeEntity() ==
           reinterpret_cast<CEntity*>(g_poolEntity.b));
    assert(!created->m_bScream);
    assert(created->m_fSafeDistance == 60.0f);
    assert(created->m_iFleeTime == 1000000);
    assert(created->m_iEntityPosCheckPeriod == 1000);
    assert(created->m_fEntityPosChangeThreshold == 1.0f);
    delete created;
    g_loadQueue = {2, 72};
    g_loadIndex = 0;
    created = static_cast<Task*>(Task::CreateTask());
    assert(g_poolCalls[1] == 1 && g_poolRefs[1] == 72);
    delete created;
    g_loadQueue = {4, 74};
    g_loadIndex = 0;
    created = static_cast<Task*>(Task::CreateTask());
    assert(g_poolCalls[2] == 1 && g_poolRefs[2] == 74);
    delete created;
    g_loadQueue = {3, -1};
    g_loadIndex = 0;
    created = static_cast<Task*>(Task::CreateTask());
    assert(created->GetFleeEntity() == nullptr);
    assert(g_poolCalls[0] == 1);
    delete created;
    g_loadQueue = {0};
    g_loadIndex = 0;
    useDataFence = 1;
    created = static_cast<Task*>(Task::CreateTask());
    assert(created->GetFleeEntity() == nullptr);
    assert(g_loadIndex == 1);
    useDataFence = 0;
    delete created;

    delete task;
    std::printf("test_task_complex_smart_flee_entity: OK\n");
    return 0;
}
