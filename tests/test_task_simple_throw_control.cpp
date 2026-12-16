// Host tests for CTaskSimpleThrowControl
// (source/game/Task/TaskSimpleThrowControl.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// base/not-yet-reversed ones are strong and live only here.
// No libc/libm/std:: or global new/delete stubs, and no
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

#include "game/Task/TaskSimpleThrowControl.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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

using Task = CTaskSimpleThrowControl;

Raw g_ped, g_intel, g_entity, g_matrix, g_secondary, g_event;
std::vector<std::pair<void*, void**>> g_registerCalls;
std::vector<std::pair<void*, void**>> g_cleanupCalls;
std::vector<std::pair<void*, int32>> g_moveStateCalls;
std::vector<std::size_t> g_allocSizes;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_secondaryTask = nullptr;   // slot 0 contents
void* g_throwTask = nullptr;       // GetTaskThrow result
int g_secondaryCalls = 0, g_throwCalls = 0;
struct SetSecondaryCall {
    void* manager;
    void* task;
    int32 slot;
};
std::vector<SetSecondaryCall> g_setSecondaryCalls;
int32 g_secondaryType = 1018;
int g_secondaryTypeCalls = 0;
struct AbortCall {
    void* task;
    void* ped;
    int32 priority;
    const void* event;
};
std::vector<AbortCall> g_abortCalls;
bool g_abortResult = true;
struct ThrowCtorCall {
    void* self;
    void* target;
    CVector pos;
};
std::vector<ThrowCtorCall> g_throwCtorCalls;

int32 FakeGetTaskType(const void*) {
    ++g_secondaryTypeCalls;
    return g_secondaryType;
}
bool FakeMakeAbortable(void* task, void* ped, int32 priority,
                       const void* event) {
    g_abortCalls.push_back({task, ped, priority, event});
    return g_abortResult;
}
void* g_secondaryVtable[8] = {
    nullptr, nullptr, nullptr, nullptr, nullptr,
    reinterpret_cast<void*>(&FakeGetTaskType), // +0x28
    nullptr,
    reinterpret_cast<void*>(&FakeMakeAbortable), // +0x38
};

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
float Heading() { return Get<float>(g_ped.b, 0x6C8); }

void ResetFakes() {
    g_registerCalls.clear();
    g_cleanupCalls.clear();
    g_moveStateCalls.clear();
    g_allocSizes.clear();
    g_setSecondaryCalls.clear();
    g_abortCalls.clear();
    g_throwCtorCalls.clear();
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_secondaryTask = nullptr;
    g_throwTask = nullptr;
    g_secondaryCalls = g_throwCalls = 0;
    g_secondaryType = 1018;
    g_secondaryTypeCalls = 0;
    g_abortResult = true;
    for (Raw* r : {&g_ped, &g_intel, &g_entity, &g_matrix,
                   &g_secondary, &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<CVector>(g_ped.b, 0x8, CVector(0.0f, 0.0f, 0.0f));
    Put<float>(g_ped.b, 0x6C8, -99.0f);
    Put<void*>(g_secondary.b, 0x0, g_secondaryVtable);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* e, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void** ref) {
    g_registerCalls.emplace_back(e, ref);
}
__attribute__((weak)) void StubCleanup(void* e, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* e, void** ref) {
    g_cleanupCalls.emplace_back(e, ref);
}
__attribute__((weak)) void StubSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void* ped,
                                            int32 state) {
    g_moveStateCalls.emplace_back(ped, state);
}
__attribute__((weak)) void* StubGetTaskThrow(const void* intel)
    asm("_ZNK16CPedIntelligence12GetTaskThrowEv");
__attribute__((weak)) void* StubGetTaskThrow(const void* intel) {
    assert(intel == g_intel.b);
    ++g_throwCalls;
    return g_throwTask;
}
__attribute__((weak)) void* StubGetTaskSecondary(const void* mgr,
                                                 int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetTaskSecondary(const void* mgr,
                                                 int32 slot) {
    assert(mgr == g_intel.b + 0x8 && slot == 0);
    ++g_secondaryCalls;
    return g_secondaryTask;
}
__attribute__((weak)) void StubSetTaskSecondary(void* mgr,
                                                void* task,
                                                int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetTaskSecondary(void* mgr,
                                                void* task,
                                                int32 slot) {
    g_setSecondaryCalls.push_back({mgr, task, slot});
    g_secondaryTask = task;
}
// CTaskSimpleThrowProjectile ctor (reversed): initialise the
// fields ProcessPed later reads, like the real ctor.
__attribute__((weak)) void StubThrowCtor(void* self, void* target,
                                        CVector pos)
    asm("_ZN26CTaskSimpleThrowProjectileC1EP7CEntity7CVector");
__attribute__((weak)) void StubThrowCtor(void* self, void* target,
                                         CVector pos) {
    g_throwCtorCalls.push_back({self, target, pos});
    Put<uint16>(self, 0x10, 0);
    Put<uint8>(self, 0x12, 0);
    Put<void*>(self, 0x18, nullptr);
    Put<void*>(self, 0x20, target);
    Put<CVector>(self, 0x28, pos);
    Put<int32>(self, 0x34, static_cast<int32>(timerMs));
    g_throwTask = self;
}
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
    std::free(p);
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
void StubBaseCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubBaseDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / dtor.
    ResetFakes();
    {
        CVector pos(1.0f, 2.0f, 3.0f);
        Task* task = new Task(Entity(), &pos);
        assert(g_allocSizes.back() == 0x30);
        assert(g_baseCtorCalls == 1);
        assert(task->GetTaskType() == 1021);
        assert(!task->m_bIsFinished && !task->m_bStartedThrowTask);
        assert(task->m_pTargetEntity == Entity());
        assert(task->m_vecTargetPos.x == 1.0f &&
               task->m_vecTargetPos.y == 2.0f &&
               task->m_vecTargetPos.z == 3.0f);
        assert(Get<uint8>(task, 0x12) == 0xAB); // pad untouched
        assert(Get<uint8>(task, 0x17) == 0xAB);
        assert(g_registerCalls.size() == 1 &&
               g_registerCalls[0].first == g_entity.b &&
               g_registerCalls[0].second ==
                   reinterpret_cast<void**>(
                       &task->m_pTargetEntity));
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pTargetEntity == Entity());
        assert(clone->m_vecTargetPos.z == 3.0f);
        assert(!clone->m_bStartedThrowTask);
        assert(g_registerCalls.size() == 2);
        delete clone;
        assert(g_cleanupCalls.size() == 1 &&
               g_cleanupCalls[0].first == g_entity.b);
        delete task;
        assert(g_cleanupCalls.size() == 2);
        assert(g_baseDtorCalls == 2);
        // Null target + null pos: zeroed vec, no register.
        Task bare(nullptr, nullptr);
        assert(bare.m_pTargetEntity == nullptr);
        assert(bare.m_vecTargetPos.x == 0.0f &&
               bare.m_vecTargetPos.y == 0.0f &&
               bare.m_vecTargetPos.z == 0.0f);
        assert(g_registerCalls.size() == 2);
        // Target without pos: registered, vec stays zero.
        Task noPos(Entity(), nullptr);
        assert(g_registerCalls.size() == 3);
        assert(noPos.m_vecTargetPos.x == 0.0f);
    }

    // MakeAbortable: priority ignored, delegate or true.
    ResetFakes();
    {
        Task task(nullptr, nullptr);
        // No throw task: true for any priority, no delegate.
        assert(task.MakeAbortable(Ped(), 0, Event()));
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_abortCalls.empty() && g_throwCalls == 2);
        assert(g_secondaryCalls == 0);
        // Throw task present: secondary MakeAbortable tail
        // call with args forwarded verbatim.
        g_throwTask = g_secondary.b;
        g_secondaryTask = g_secondary.b;
        g_abortResult = false;
        assert(!task.MakeAbortable(Ped(), 7, Event()));
        assert(g_abortCalls.size() == 1 &&
               g_abortCalls[0].task == g_secondary.b &&
               g_abortCalls[0].ped == g_ped.b &&
               g_abortCalls[0].priority == 7 &&
               g_abortCalls[0].event == g_event.b);
        g_abortResult = true;
        assert(task.MakeAbortable(Ped(), 0, nullptr));
        assert(g_abortCalls.size() == 2 &&
               g_abortCalls[1].priority == 0 &&
               g_abortCalls[1].event == nullptr);
    }

    // ProcessPed: finished short-circuits everything.
    ResetFakes();
    {
        Task task(nullptr, nullptr);
        task.m_bIsFinished = true;
        assert(task.ProcessPed(Ped()));
        assert(g_moveStateCalls.empty() && g_secondaryCalls == 0);
    }

    // ProcessPed: creates the throw task once, installs it,
    // turns toward m_vecTargetPos, syncs it back.
    ResetFakes();
    {
        timerMs = 4242;
        CVector pos(0.0f, 10.0f, 5.0f); // straight ahead (+y)
        Task task(nullptr, &pos);
        assert(!task.ProcessPed(Ped()));
        assert(g_moveStateCalls.size() == 1 &&
               g_moveStateCalls[0].first == g_ped.b &&
               g_moveStateCalls[0].second == 1);
        assert(g_allocSizes.back() == 0x38); // throw task
        assert(g_throwCtorCalls.size() == 1 &&
               g_throwCtorCalls[0].target == nullptr &&
               g_throwCtorCalls[0].pos.y == 10.0f);
        assert(g_setSecondaryCalls.size() == 1 &&
               g_setSecondaryCalls[0].manager == g_intel.b + 0x8 &&
               g_setSecondaryCalls[0].task ==
                   g_throwCtorCalls[0].self &&
               g_setSecondaryCalls[0].slot == 0);
        assert(task.m_bStartedThrowTask);
        assert(Heading() == 0.0f); // atan2(-0, 10)
        void* thrown = g_throwTask;
        assert(Get<CVector>(thrown, 0x28).y == 10.0f);
        assert(Get<int32>(thrown, 0x34) == 4242);
        // Second frame: secondary is the throw task (type
        // read through its vtable slot; point the fake
        // vtable at it), position re-synced after a change.
        Put<void*>(thrown, 0x0, g_secondaryVtable);
        task.m_vecTargetPos = CVector(10.0f, 0.0f, 0.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_throwCtorCalls.size() == 1); // not recreated
        assert(g_secondaryTypeCalls == 1);
        assert(std::fabs(Heading() - (-1.5707964f)) < 1e-6f);
        assert(Get<CVector>(thrown, 0x28).x == 10.0f);
        // Throw task finished: ProcessPed finishes.
        Put<uint8>(thrown, 0x10, 1);
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished); // own flag never set here
    }

    // ProcessPed: foreign secondary is aborted (priority 1,
    // null event) and nothing else happens.
    ResetFakes();
    {
        g_secondaryTask = g_secondary.b;
        g_secondaryType = 999;
        CVector pos(1.0f, 1.0f, 1.0f);
        Task task(Entity(), &pos);
        assert(!task.ProcessPed(Ped()));
        assert(g_moveStateCalls.size() == 1);
        assert(g_secondaryCalls == 3); // re-fetched per use
        assert(g_secondaryTypeCalls == 1);
        assert(g_abortCalls.size() == 1 &&
               g_abortCalls[0].task == g_secondary.b &&
               g_abortCalls[0].priority == 1 &&
               g_abortCalls[0].event == nullptr);
        assert(g_throwCtorCalls.empty());
        assert(!task.m_bStartedThrowTask);
        assert(Heading() == -99.0f); // untouched
    }

    // ProcessPed: started but secondary gone -> true, no
    // recreation.
    ResetFakes();
    {
        Task task(nullptr, nullptr);
        task.m_bStartedThrowTask = true;
        assert(task.ProcessPed(Ped()));
        assert(g_throwCtorCalls.empty());
        assert(g_moveStateCalls.size() == 1);
    }

    // ProcessPed: pre-existing throw task without
    // m_bStartedThrowTask: heading updates, no sync, never
    // finishes from it (quirk).
    ResetFakes();
    {
        g_secondaryTask = g_secondary.b;
        g_throwTask = g_secondary.b;
        Put<CVector>(g_secondary.b, 0x28,
                     CVector(7.0f, 7.0f, 7.0f));
        Put<uint8>(g_secondary.b, 0x10, 1); // already finished
        CVector pos(-10.0f, 0.0f, 0.0f);
        Task task(nullptr, &pos);
        assert(!task.ProcessPed(Ped()));
        assert(std::fabs(Heading() - 1.5707964f) < 1e-6f);
        assert(Get<CVector>(g_secondary.b, 0x28).x == 7.0f);
        assert(g_throwCtorCalls.empty());
    }

    // ProcessPed heading/sync source selection.
    ResetFakes();
    {
        // Target entity (matrix position) wins over vec for
        // heading; vec still syncs into the throw task.
        Put<void*>(g_entity.b, 0x18, g_matrix.b);
        Put<CVector>(g_matrix.b, 0x30,
                     CVector(0.0f, -10.0f, 0.0f));
        Put<CVector>(g_entity.b, 0x8,
                     CVector(100.0f, 100.0f, 0.0f));
        CVector pos(10.0f, 0.0f, 0.0f);
        Task task(Entity(), &pos);
        assert(!task.ProcessPed(Ped()));
        assert(std::fabs(std::fabs(Heading()) - 3.1415927f) <
               1e-6f); // atan2(0,-10) = pi
        assert(Get<CVector>(g_throwTask, 0x28).x == 10.0f);
        assert(g_throwCtorCalls[0].target == g_entity.b);
    }
    ResetFakes();
    {
        // Zero vec + target: heading from target (simple
        // transform), but no position sync (quirk).
        Put<CVector>(g_entity.b, 0x8, CVector(10.0f, 0.0f, 0.0f));
        Task task(Entity(), nullptr);
        task.m_bStartedThrowTask = true;
        g_secondaryTask = g_secondary.b;
        g_throwTask = g_secondary.b;
        Put<CVector>(g_secondary.b, 0x28,
                     CVector(7.0f, 7.0f, 7.0f));
        assert(!task.ProcessPed(Ped()));
        assert(std::fabs(Heading() - (-1.5707964f)) < 1e-6f);
        assert(Get<CVector>(g_secondary.b, 0x28).x == 7.0f);
    }
    ResetFakes();
    {
        // Zero vec, no target: heading untouched, no sync.
        Task task(nullptr, nullptr);
        task.m_bStartedThrowTask = true;
        g_secondaryTask = g_secondary.b;
        g_throwTask = g_secondary.b;
        Put<CVector>(g_secondary.b, 0x28,
                     CVector(7.0f, 7.0f, 7.0f));
        assert(!task.ProcessPed(Ped()));
        assert(Heading() == -99.0f);
        assert(Get<CVector>(g_secondary.b, 0x28).x == 7.0f);
        // z-only vec counts as a position (syncs; heading
        // from x/y = atan2(0,0) = 0).
        task.m_vecTargetPos = CVector(0.0f, 0.0f, 3.0f);
        assert(!task.ProcessPed(Ped()));
        assert(Heading() == 0.0f);
        assert(Get<CVector>(g_secondary.b, 0x28).z == 3.0f);
    }
    ResetFakes();
    {
        // Ped matrix position is the heading origin.
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<CVector>(g_matrix.b, 0x30,
                     CVector(10.0f, 10.0f, 0.0f));
        CVector pos(10.0f, 20.0f, 0.0f);
        Task task(nullptr, &pos);
        assert(!task.ProcessPed(Ped()));
        assert(Heading() == 0.0f);
    }

    std::printf("test_task_simple_throw_control: OK\n");
    return 0;
}
