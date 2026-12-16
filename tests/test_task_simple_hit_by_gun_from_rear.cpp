// Host tests for CTaskSimpleHitByGunFromRear
// (source/game/Task/TaskSimpleHitByGunFromRear.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the one not-yet-reversed base symbol
// (CDefaultAnimCallback::DefaultAnimCB, ledger unmapped)
// is strong. No libc/libm/std:: or global new/delete stubs
// (malloc/free/sprintf are the real ones — Serialize's
// inlined AddDataFence/ClassSerializeError call neither
// external) and no stub for this class's own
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
#include <vector>

#include "game/Task/TaskSimpleHitByGunFromRear.h"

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

using Task = CTaskSimpleHitByGunFromRear;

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
struct SaveCall {
    int32 size;
    uint32 value;          // zero-extended payload
    uint8 useFenceDuring;  // UseDataFence seen by the save
    int32 fenceCountDuring;
};
std::vector<CtorCall> g_ctorCalls;
std::vector<std::size_t> g_allocSizes;
std::vector<SaveCall> g_saved;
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
extern uint16 dataFence asm("DataFence");
extern int32 currentSaveFenceCount asm("currentSaveFenceCount");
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
    dataFence = 0;
    currentSaveFenceCount = 0;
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
uint16 dataFenceStorage asm("DataFence");
int32 currentSaveFenceCountStorage asm("currentSaveFenceCount");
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
__attribute__((weak)) bool StubAnimMakeAbortable(void*, void*,
                                                 int32,
                                                 const void*)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubAnimMakeAbortable(void*, void*,
                                                 int32,
                                                 const void*) {
    ++g_abortableCalls;
    return g_abortableResult;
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
    uint32 value = 0;
    std::memcpy(&value, data,
                size == 2 ? sizeof(uint16) : sizeof(uint32));
    g_saved.push_back(
        {size, value, useDataFence, currentSaveFenceCount});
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

// --- strong stub (base / not yet reversed) ----------------------
extern "C" {
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
} // extern "C"

int main() {
    // Ctor/layout: 0x30 via CTask::operator new, RunAnim
    // long ctor (0, 30, 4.0f, 407, "HitByGunFromRear", false),
    // flag bits 3..7 survive the poisoned allocation
    // (0xA8), inherited slots wired to the base bodies.
    ResetFakes();
    {
        Task* task = new Task();
        CHECK(sizeof(Task) == 0x30);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        CHECK(g_ctorCalls.size() == 1);
        CHECK(g_ctorCalls[0].group == 0);
        CHECK(g_ctorCalls[0].anim == 30);
        CHECK(g_ctorCalls[0].blend == 4.0f);
        CHECK(g_ctorCalls[0].type == 407);
        CHECK(g_ctorCalls[0].name == "HitByGunFromRear");
        CHECK(!g_ctorCalls[0].hold);
        CHECK(task->m_pParent == nullptr);
        CHECK(Get<uint8>(task, 0x18) == 0xA8);
        CHECK(task->m_animGroup == static_cast<AssocGroupId>(0));
        CHECK(task->m_animID == static_cast<AnimationId>(30));
        CHECK(task->m_fBlendDelta == 4.0f);
        CHECK(task->m_iTaskType == 407);
        CHECK(task->GetTaskType() == 407);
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

    // Clone: fresh default task — `this` never read, so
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
              g_ctorCalls[1].anim == 30 &&
              g_ctorCalls[1].blend == 4.0f &&
              g_ctorCalls[1].type == 407 &&
              g_ctorCalls[1].name == "HitByGunFromRear" &&
              !g_ctorCalls[1].hold);
        CHECK(clone->m_pParent == nullptr);
        CHECK(clone->GetTaskType() == 407);
        Task* cloneTask = static_cast<Task*>(clone);
        CHECK(cloneTask->m_animID ==
              static_cast<AnimationId>(30));
        CHECK(!cloneTask->IsInterruptable(Ped()));
        CHECK(task.m_iTaskType == 999); // source untouched
        delete clone;
        CHECK(g_deleteCalls == 1);
        CHECK(g_simpleDtorCalls == 1);
    }

    // Serialize, fence off: only the 4-byte virtual type,
    // GetTaskType twice, fence globals untouched.
    ResetFakes();
    {
        Task task;
        dataFence = 0x1234;
        currentSaveFenceCount = 5;
        task.Serialize();
        CHECK(g_saved.size() == 1);
        CHECK(g_saved[0].size == 4 && g_saved[0].value == 407);
        CHECK(g_getTypeCalls == 2);
        CHECK(useDataFence == 0);
        CHECK(currentSaveFenceCount == 5);
    }

    // Serialize, fence on (inlined AddDataFence): 2-byte
    // (uint16)(count + DataFence) first, counter already
    // incremented and UseDataFence zeroed during that
    // write, old byte (7, not just 1) restored after; then
    // the type, with UseDataFence back on.
    ResetFakes();
    {
        Task task;
        useDataFence = 7;
        dataFence = 0x1234;
        currentSaveFenceCount = 5;
        task.Serialize();
        CHECK(g_saved.size() == 2);
        CHECK(g_saved[0].size == 2);
        CHECK(g_saved[0].value == 0x1239);
        CHECK(g_saved[0].useFenceDuring == 0);
        CHECK(g_saved[0].fenceCountDuring == 6);
        CHECK(g_saved[1].size == 4 && g_saved[1].value == 407);
        CHECK(g_saved[1].useFenceDuring == 7);
        CHECK(useDataFence == 7);
        CHECK(currentSaveFenceCount == 6);
        CHECK(g_getTypeCalls == 2);
    }

    // Fence arithmetic wraps at 32 bits like the original
    // w-register add: count -1 + DataFence 2 -> fence 1,
    // counter wraps to 0.
    ResetFakes();
    {
        Task task;
        useDataFence = 1;
        dataFence = 2;
        currentSaveFenceCount = -1;
        task.Serialize();
        CHECK(g_saved.size() == 2);
        CHECK(g_saved[0].size == 2 && g_saved[0].value == 1);
        CHECK(currentSaveFenceCount == 0);
        CHECK(useDataFence == 1);
    }

    // Serialize with a mutated type: the mutated value is
    // what gets written, then the inlined
    // ClassSerializeError sprintf runs (discarded — no
    // observable output) after a third GetTaskType call.
    ResetFakes();
    {
        Task task;
        task.m_iTaskType = 999;
        task.Serialize();
        CHECK(g_saved.size() == 1);
        CHECK(g_saved[0].size == 4 && g_saved[0].value == 999);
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

    std::printf("test_task_simple_hit_by_gun_from_rear: OK\n");
    return 0;
}
