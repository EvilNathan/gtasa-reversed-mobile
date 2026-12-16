// Host tests for CTaskSimpleHailTaxi
// (source/game/Task/TaskSimpleHailTaxi.cpp). Recording fakes
// for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line
// definition), base / not-yet-reversed ones with weak
// inert stubs in collision_stubs.cpp are strong. No
// libc/libm/std:: or global new/delete stubs (malloc/free
// are the real ones) and no stub for this class's own
// vtable/typeinfo (only base CTaskSimpleAnim/
// CTaskSimpleRunAnim vtable+typeinfo storage, like other
// tests). The vptr is never asserted. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG // CHECKs carry side effects; suite builds Release
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "game/Task/TaskSimpleHailTaxi.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "CHECK failed %s:%d: %s\n", __FILE__,  \
                         __LINE__, #cond);                              \
            std::abort();                                               \
        }                                                               \
    } while (0)

namespace {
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

using Task = CTaskSimpleHailTaxi;

struct Raw {
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
Raw g_ped, g_event, g_parent, g_anim;

struct CtorCall {
    int32 group, anim, type;
    float blend;
    std::string name;
    bool hold;
};
std::vector<CtorCall> g_ctorCalls;
std::vector<std::size_t> g_allocSizes;
std::vector<std::pair<int32, int32>> g_saved; // (size, value)
int g_deleteCalls = 0, g_simpleDtorCalls = 0;
int g_stopTimerCalls = 0, g_getTypeCalls = 0;
int g_processCalls = 0, g_abortableCalls = 0;
bool g_processResult = false, g_abortableResult = false;
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<CallbackCall> g_finishCalls;

extern "C" {
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
extern uint8 useDataFence asm("UseDataFence");
extern int32 currentSaveFenceCount asm("currentSaveFenceCount");
extern uint16 dataFence asm("DataFence");
} // extern "C"

void ResetFakes() {
    g_ctorCalls.clear();
    g_allocSizes.clear();
    g_saved.clear();
    g_finishCalls.clear();
    g_deleteCalls = g_simpleDtorCalls = 0;
    g_stopTimerCalls = g_getTypeCalls = 0;
    g_processCalls = g_abortableCalls = 0;
    g_processResult = g_abortableResult = false;
    useDataFence = 0;
    currentSaveFenceCount = 0;
    dataFence = 0;
    for (Raw* raw : {&g_ped, &g_event, &g_parent, &g_anim})
        std::memset(raw->b, 0, sizeof(raw->b));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
} // namespace

// --- base storage (not this class's vtable/typeinfo) ----
extern "C" {
char taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
char taskSimpleRunAnimVtable[128] asm("_ZTV18CTaskSimpleRunAnim");
char taskSimpleRunAnimTypeInfo[32]
    asm("_ZTI18CTaskSimpleRunAnim");
uint8 useDataFenceStorage asm("UseDataFence");
int32 currentSaveFenceCountStorage asm("currentSaveFenceCount");
uint16 dataFenceStorage asm("DataFence");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// Mirrors the reversed long ctor's stores (incl. flag bits
// 3..7 preserved from the allocation, quirk TERAMATI).
__attribute__((weak)) void StubRunAnimCtor(void* self, int32 group,
                                           int32 anim, float blend,
                                           int32 type,
                                           const char* name,
                                           bool hold)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
__attribute__((weak)) void StubRunAnimCtor(void* self, int32 group,
                                           int32 anim, float blend,
                                           int32 type,
                                           const char* name,
                                           bool hold) {
    g_ctorCalls.push_back(
        {group, anim, type, blend, name ? name : "", hold});
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pAnim
    Put<uint8>(self, 0x18,
               static_cast<uint8>((Get<uint8>(self, 0x18) & 0xF8) |
                                  (hold ? 4 : 0)));
    Put<int32>(self, 0x1C, group);
    Put<int32>(self, 0x20, anim);
    Put<float>(self, 0x24, blend);
    Put<uint16>(self, 0x28, static_cast<uint16>(type));
}
__attribute__((weak)) int32 StubGetTaskType(const void* self)
    asm("_ZNK18CTaskSimpleRunAnim11GetTaskTypeEv");
__attribute__((weak)) int32 StubGetTaskType(const void* self) {
    ++g_getTypeCalls;
    return Get<uint16>(self, 0x28);
}
__attribute__((weak)) bool StubProcessPed(void*, void*)
    asm("_ZN18CTaskSimpleRunAnim10ProcessPedEP4CPed");
__attribute__((weak)) bool StubProcessPed(void*, void*) {
    ++g_processCalls;
    return g_processResult;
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
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubSimpleDtor(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubSimpleDtor(void*) {
    ++g_simpleDtorCalls;
}
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void*) {
    return nullptr;
}
__attribute__((weak)) bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimpleTask(const void*) {
    return true;
}
__attribute__((weak)) bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubSetPedPosition(void*, void*) {
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    if (size == 2)
        g_saved.push_back({size, *static_cast<uint16*>(data)});
    else {
        CHECK(size == 4);
        g_saved.push_back({size, *static_cast<int32*>(data)});
    }
}
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
bool StubAnimMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void*, void*, int32, const void*) {
    ++g_abortableCalls;
    return g_abortableResult;
}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
} // extern "C"

int main() {
    // Ctor/layout: 0x30 via CTask::operator new, RunAnim
    // long ctor (0, 13, 4.0f, 229, "HailTaxi", false), flag
    // bits 3..7 survive the poisoned allocation (0xA8),
    // inherited slots wired to the base bodies.
    ResetFakes();
    {
        Task* task = new Task();
        CHECK(sizeof(Task) == 0x30);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        CHECK(g_ctorCalls.size() == 1);
        CHECK(g_ctorCalls[0].group == 0);
        CHECK(g_ctorCalls[0].anim == 13);
        CHECK(g_ctorCalls[0].blend == 4.0f);
        CHECK(g_ctorCalls[0].type == 229);
        CHECK(g_ctorCalls[0].name == "HailTaxi");
        CHECK(!g_ctorCalls[0].hold);
        CHECK(task->m_pParent == nullptr);
        CHECK(Get<uint8>(task, 0x18) == 0xA8);
        CHECK(task->m_animGroup == static_cast<AssocGroupId>(0));
        CHECK(task->m_animID == static_cast<AnimationId>(13));
        CHECK(task->m_fBlendDelta == 4.0f);
        CHECK(task->m_iTaskType == 229);
        CHECK(task->GetTaskType() == 229);
        CTask* asTask = task;
        CHECK(asTask->GetSubTask() == nullptr);
        CHECK(asTask->IsSimpleTask());
        CHECK(!task->SetPedPosition(Ped()));
        asTask->StopTimer(Event());
        CHECK(g_stopTimerCalls == 1);
        g_abortableResult = true;
        CHECK(task->MakeAbortable(Ped(), 1, Event()));
        CHECK(g_abortableCalls == 1);
        g_processResult = true;
        CHECK(task->ProcessPed(Ped()));
        CHECK(g_processCalls == 1);
        // D0 path: no anim, so no finish callback; base dtor
        // + CTask::operator delete once each.
        delete asTask;
        CHECK(g_finishCalls.empty());
        CHECK(g_simpleDtorCalls == 1);
        CHECK(g_deleteCalls == 1);
    }

    // IsInterruptable: always false, ped ignored (null ok),
    // object untouched.
    ResetFakes();
    {
        Task task;
        task.m_pParent = reinterpret_cast<CTask*>(g_parent.b);
        CHECK(!task.IsInterruptable(nullptr));
        CHECK(!task.IsInterruptable(Ped()));
        const Task& constTask = task;
        CHECK(!constTask.IsInterruptable(Ped()));
        CHECK(task.m_pParent ==
              reinterpret_cast<CTask*>(g_parent.b));
    }

    // Clone: fresh default hail_taxi — `this` never read, so
    // mutated fields/parent are NOT carried over (quirk).
    ResetFakes();
    {
        Task task;
        task.m_pParent = reinterpret_cast<CTask*>(g_parent.b);
        task.m_animGroup = static_cast<AssocGroupId>(7);
        task.m_animID = static_cast<AnimationId>(9);
        task.m_fBlendDelta = 1.5f;
        task.m_iTaskType = 999;
        const Task& constTask = task;
        CTask* clone = constTask.Clone();
        CHECK(clone != nullptr);
        CHECK(clone != static_cast<CTask*>(&task));
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        CHECK(g_ctorCalls.size() == 2); // task + clone
        CHECK(g_ctorCalls[1].group == 0 &&
              g_ctorCalls[1].anim == 13 &&
              g_ctorCalls[1].blend == 4.0f &&
              g_ctorCalls[1].type == 229 &&
              g_ctorCalls[1].name == "HailTaxi" &&
              !g_ctorCalls[1].hold);
        CHECK(clone->m_pParent == nullptr);
        CHECK(clone->GetTaskType() == 229);
        Task* cloneTask = static_cast<Task*>(clone);
        CHECK(cloneTask->m_animID ==
              static_cast<AnimationId>(13));
        CHECK(!cloneTask->IsInterruptable(Ped()));
        CHECK(task.m_iTaskType == 999); // source untouched
        delete clone;
        CHECK(g_deleteCalls == 1);
        CHECK(g_simpleDtorCalls == 1);
    }

    // Serialize: fence only when UseDataFence (inlined:
    // (uint16)(count + DataFence) written first, counter
    // incremented, UseDataFence restored), then the virtual
    // type; GetTaskType twice, no error path at 229.
    ResetFakes();
    {
        Task task;
        task.Serialize();
        CHECK(g_saved.size() == 1);
        CHECK(g_saved[0] == std::make_pair(4, 229));
        CHECK(g_getTypeCalls == 2);
        useDataFence = 1;
        currentSaveFenceCount = 10;
        dataFence = 0x1234;
        task.Serialize();
        CHECK(g_saved.size() == 3);
        CHECK(g_saved[1] == std::make_pair(2, 10 + 0x1234));
        CHECK(g_saved[2] == std::make_pair(4, 229));
        CHECK(currentSaveFenceCount == 11);
        CHECK(useDataFence == 1);
        // Fence value wraps to uint16 (quirk).
        currentSaveFenceCount = 0x1FFF0;
        dataFence = 0x20;
        task.Serialize();
        CHECK(g_saved.size() == 5);
        CHECK(g_saved[3] == std::make_pair(2, 0x10));
        CHECK(currentSaveFenceCount == 0x1FFF1);
        // UseDataFence is restored to its original byte,
        // not just to 1 (quirk).
        useDataFence = 7;
        task.Serialize();
        CHECK(useDataFence == 7);
    }

    // Serialize with a mutated type: the mutated value is
    // what gets written, then the inlined error sprintf
    // runs (result discarded; observable only as the third
    // GetTaskType call, quirk).
    ResetFakes();
    {
        Task task;
        task.m_iTaskType = 999;
        task.Serialize();
        CHECK(g_saved.size() == 1);
        CHECK(g_saved[0] == std::make_pair(4, 999));
        CHECK(g_getTypeCalls == 3);
    }

    // Deleting with a live anim: inline Anim dtor arms the
    // default finish callback, sets anim flag bit2 (+0x46),
    // blends out (+0x34 = -1 when +0x30 > 0, +0x34 >= 0,
    // no hold), then base dtor + operator delete.
    ResetFakes();
    {
        Task* task = new Task();
        Put<float>(g_anim.b, 0x30, 1.0f);
        Put<float>(g_anim.b, 0x34, 0.5f);
        Put<void*>(task, 0x10, g_anim.b); // m_pAnim
        delete task;
        CHECK(g_finishCalls.size() == 1);
        CHECK(g_finishCalls[0].assoc == g_anim.b);
        CHECK(g_finishCalls[0].callback ==
              static_cast<void*>(defaultAnimCB));
        CHECK(g_finishCalls[0].data == nullptr);
        CHECK(Get<uint16>(g_anim.b, 0x46) & 4);
        CHECK(Get<float>(g_anim.b, 0x34) == -1.0f);
        CHECK(g_simpleDtorCalls == 1);
        CHECK(g_deleteCalls == 1);
    }

    std::printf("test_task_simple_hail_taxi: OK\n");
    return 0;
}
