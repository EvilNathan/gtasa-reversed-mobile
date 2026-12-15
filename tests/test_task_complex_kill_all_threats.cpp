// Host tests for CTaskComplexKillAllThreats
// (source/game/Task/TaskComplexKillAllThreats.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the not-yet-reversed base/scanner/stand-still stubs are
// strong. No libc/libm/std::/global new/delete stubs; the
// KillPedOnFoot vtable is a weak extern in the .cpp and stays
// null here (or resolves to the weak definition in
// collision_stubs.cpp), so only vptr != nullptr is asserted.
// The base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexKillAllThreats.h"
#include "game/Task/TaskComplexKillPedOnFoot.h"

namespace {
struct Raw {
    alignas(8) char b[0x600];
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

Raw g_ped, g_threat, g_holder, g_sub;
void* g_subVtable[16];
int32 g_subType = 1000;

std::vector<std::size_t> g_allocSizes;
int g_scanCalls = 0;
void* g_scanPed = nullptr;
int32 g_scanType = -1, g_scanMax = -1;
void** g_scanEntities = nullptr;
uint8 g_scanScanner[0x10];
void* g_scanResult = nullptr;
int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0.0f;

void ResetFakes() {
    g_allocSizes.clear();
    g_scanCalls = 0;
    g_scanPed = nullptr;
    g_scanType = g_scanMax = -1;
    g_scanEntities = nullptr;
    std::memset(g_scanScanner, 0xAB, sizeof(g_scanScanner));
    g_scanResult = g_threat.b;
    g_registerCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_standStillCalls = 0;
    g_standStillTime = -1;
    g_standStillA = g_standStillB = true;
    g_standStillRadius = 0.0f;
    g_subType = 1000;
    for (Raw* r : {&g_ped, &g_threat, &g_holder, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x538, g_holder.b);
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Threat() { return reinterpret_cast<CPed*>(g_threat.b); }
using Task = CTaskComplexKillAllThreats;

void CheckScanArgs() {
    assert(g_scanCalls == 1);
    assert(g_scanPed == g_ped.b);
    assert(g_scanType == 4);
    assert(g_scanMax == 16);
    assert(g_scanEntities ==
           reinterpret_cast<void**>(g_holder.b + 0x228));
    // Scanner: zeroed timer, activated everywhere only.
    assert(Get<uint64>(g_scanScanner, 0) == 0);
    assert(Get<uint16>(g_scanScanner, 8) == 0);
    assert(g_scanScanner[0xC] == 1);
    assert(g_scanScanner[0xD] == 0);
    assert(g_scanScanner[0xE] == 0);
}
void CheckKillTask(CTask* sub) {
    assert(sub != nullptr);
    assert(Get<void*>(sub, 0) != nullptr); // vptr, see header
    auto* kill =
        static_cast<CTaskComplexKillPedOnFoot*>(sub);
    // Allocation poison 0xAB: flag bits 0/1/7 survive, bit2
    // set, bits 3/4/5/6 cleared (quirk).
    assert(Get<uint8>(kill, 0x18) == 0x87);
    assert(kill->m_pTargetPed == Threat());
    assert(kill->m_nDuckingConditions == 11);
    assert(kill->m_nTimeToDuck == 22);
    assert(kill->m_nPercentageDuckChance == 33);
    assert(kill->m_nCompetence == 1);
    assert(kill->m_nDuration == -1);
    assert(kill->m_nStartTime == 4242);
    assert(kill->m_RoomToLeaveCarTimer.m_iStartTime == 0);
    assert(kill->m_RoomToLeaveCarTimer.m_iDuration == 0);
    assert(kill->m_RoomToLeaveCarTimer.m_bIsActive == 0);
    assert(kill->m_RoomToLeaveCarTimer.m_bIsStopped == 0);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_threat.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&kill->m_pTargetPed));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    4242;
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
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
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
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubFindClosest(void* scanner, void* ped, int32 type,
                     void** entities, int32 maxEntities,
                     void** outPed, int32* outIndex)
    asm("_ZN23CPedAcquaintanceScanner23FindClosestAcquaintance"
        "ER4CPediPP7CEntityiRPS0_Ri");
void StubFindClosest(void* scanner, void* ped, int32 type,
                     void** entities, int32 maxEntities,
                     void** outPed, int32* outIndex) {
    ++g_scanCalls;
    g_scanPed = ped;
    g_scanType = type;
    g_scanEntities = entities;
    g_scanMax = maxEntities;
    std::memcpy(g_scanScanner, scanner, sizeof(g_scanScanner));
    *outPed = g_scanResult;
    *outIndex = 7;
}
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
} // extern "C"

int main() {
    // Ctor / GetTaskType / Clone / dtor. Padding at 0x24 keeps
    // the allocation poison (never written, quirk).
    ResetFakes();
    Task* task = new Task(11, 22, 33);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
    assert(task->m_nDuckingConditions == 11);
    assert(task->m_nTimeToDuck == 22);
    assert(task->m_nPercentageDuckChance == 33);
    assert(Get<uint32>(task, 0x24) == 0xABABABAB);
    assert(task->m_pSubTask == nullptr);
    assert(task->GetTaskType() == 1014);
    Task* clone = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.back() == 0x28);
    assert(clone->m_nDuckingConditions == 11);
    assert(clone->m_nTimeToDuck == 22);
    assert(clone->m_nPercentageDuckChance == 33);
    assert(clone->GetTaskType() == 1014);
    delete clone;

    // GetNextThreatPed: scan args + result; nullptr passes
    // through. `this` is not consulted (quirk).
    ResetFakes();
    assert(task->GetNextThreatPed(*Ped()) == Threat());
    CheckScanArgs();
    ResetFakes();
    g_scanResult = nullptr;
    assert(task->GetNextThreatPed(*Ped()) == nullptr);
    CheckScanArgs();

    // CreateFirstSubTask with a threat: inline KillPedOnFoot.
    ResetFakes();
    CTask* sub = task->CreateFirstSubTask(Ped());
    CheckScanArgs();
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x50);
    assert(g_standStillCalls == 0);
    CheckKillTask(sub);
    StubTaskDelete(sub);

    // CreateFirstSubTask without a threat: stand still
    // (0, false, false, 8.0f) on a 0x28 allocation.
    ResetFakes();
    g_scanResult = nullptr;
    sub = task->CreateFirstSubTask(Ped());
    CheckScanArgs();
    assert(sub != nullptr);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
    assert(g_standStillCalls == 1);
    assert(g_standStillTime == 0);
    assert(!g_standStillA && !g_standStillB);
    assert(g_standStillRadius == 8.0f);
    assert(g_registerCalls == 0);
    StubTaskDelete(sub);

    // CreateNextSubTask after a KillPedOnFoot (type 1000)
    // chains to the next threat.
    ResetFakes();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    sub = task->CreateNextSubTask(Ped());
    CheckScanArgs();
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x50);
    CheckKillTask(sub);
    StubTaskDelete(sub);

    // CreateNextSubTask with no further threat: nullptr, no
    // allocation, no stand-still fallback.
    ResetFakes();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_scanResult = nullptr;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    CheckScanArgs();
    assert(g_allocSizes.empty());
    assert(g_standStillCalls == 0);

    // CreateNextSubTask after any other subtask type ends the
    // task without scanning.
    ResetFakes();
    g_subType = 203;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_scanCalls == 0);
    assert(g_allocSizes.empty());

    // ControlSubTask returns the subtask, ped ignored.
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    task->m_pSubTask = nullptr;
    assert(task->ControlSubTask(nullptr) == nullptr);

    delete task;
    std::printf("test_task_complex_kill_all_threats: OK\n");
    return 0;
}
