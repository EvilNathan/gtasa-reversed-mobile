// Host tests for CTaskSimpleChat
// (source/game/Task/TaskSimpleChat.cpp). Recording fakes
// for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line
// definition), base / not-yet-reversed ones with weak
// inert stubs in tests/collision_stubs.cpp are strong. No
// libc/libm/std:: or global new/delete stubs (malloc/free
// and sprintf are the real ones) and no stub for this
// class's own vtable/typeinfo (only the base
// CTaskSimpleRunTimedAnim/CTaskSimpleAnim typeinfo
// storage, like the other task tests). The vptr is never
// asserted. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG // CHECKs carry side effects; suite builds Release
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "game/Task/TaskSimpleChat.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "CHECK failed %s:%d: %s\n", __FILE__,  \
                         __LINE__, #cond);                              \
            std::abort();                                               \
        }                                                               \
    } while (0)

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

using Task = CTaskSimpleChat;

Raw g_ped, g_anim, g_parent;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
struct CtorCall {
    int32 group, anim, duration, type;
    float blend, blendOut;
    std::string name;
    bool hold;
};
std::vector<CtorCall> g_ctorCalls;
int g_processCalls = 0, g_abortCalls = 0, g_getTypeCalls = 0;
// (size, value) per _SaveDataToWorkBuffer call: 2-byte
// fences and 4-byte values are distinguishable.
std::vector<std::pair<int32, int32>> g_saved;
struct FinishCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<FinishCall> g_finishCalls;

extern "C" {
extern uint8 useDataFence asm("UseDataFence");
extern int32 currentSaveFenceCount asm("currentSaveFenceCount");
extern uint16 dataFence asm("DataFence");
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"

void ResetFakes() {
    g_allocSizes.clear();
    g_ctorCalls.clear();
    g_saved.clear();
    g_finishCalls.clear();
    g_deleteCalls = g_processCalls = g_abortCalls = 0;
    g_getTypeCalls = 0;
    std::memset(g_anim.b, 0, sizeof(g_anim.b));
    useDataFence = 0;
    currentSaveFenceCount = 0;
    dataFence = 0;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
uint8 Flags(Task* task) { return Get<uint8>(task, 0x18); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char runTimedAnimTypeInfo[32] asm("_ZTI23CTaskSimpleRunTimedAnim");
char taskSimpleAnimTypeInfo[32] asm("_ZTI15CTaskSimpleAnim");
char taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
uint8 useDataFenceStorage asm("UseDataFence");
int32 currentSaveFenceCountStorage asm("currentSaveFenceCount");
uint16 dataFenceStorage asm("DataFence");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// CTaskSimpleRunTimedAnim long ctor: records the constants
// and emulates the real ctor's field writes (poisoned flag
// bits 3..7 and pad bytes survive, timer zeroed, task type
// truncated to uint16).
__attribute__((weak)) void StubRunTimedAnimCtor(
    void* self, int32 group, int32 anim, float blend,
    float blendOut, int32 duration, int32 type, const char* name,
    bool hold)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId"
        "11AnimationIdffiiPKcb");
__attribute__((weak)) void StubRunTimedAnimCtor(
    void* self, int32 group, int32 anim, float blend,
    float blendOut, int32 duration, int32 type, const char* name,
    bool hold) {
    g_ctorCalls.push_back({group, anim, duration, type, blend,
                           blendOut, name ? name : "(null)", hold});
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pAnim
    Put<uint8>(self, 0x18,
               static_cast<uint8>((Get<uint8>(self, 0x18) & 0xF8) |
                                  (hold ? 0x4 : 0x0)));
    Put<int32>(self, 0x1C, group);
    Put<int32>(self, 0x20, anim);
    Put<float>(self, 0x24, blend);
    Put<float>(self, 0x28, blendOut);
    Put<int32>(self, 0x2C, duration);
    Put<int32>(self, 0x30, 0); // timer start
    Put<int32>(self, 0x34, 0); // timer duration
    Put<uint8>(self, 0x38, 0); // timer active
    Put<uint8>(self, 0x39, 0); // timer stopped
    Put<uint16>(self, 0x3C, static_cast<uint16>(type));
}
__attribute__((weak)) int32 StubGetTaskType(const void* self)
    asm("_ZNK23CTaskSimpleRunTimedAnim11GetTaskTypeEv");
__attribute__((weak)) int32 StubGetTaskType(const void* self) {
    ++g_getTypeCalls;
    return Get<uint16>(self, 0x3C);
}
__attribute__((weak)) bool StubProcessPed(void*, void*)
    asm("_ZN23CTaskSimpleRunTimedAnim10ProcessPedEP4CPed");
__attribute__((weak)) bool StubProcessPed(void*, void*) {
    ++g_processCalls;
    return true;
}
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                             const void*)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                             const void*) {
    ++g_abortCalls;
    return true;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    if (size == 2)
        g_saved.push_back({size, *static_cast<uint16*>(data)});
    else {
        CHECK(size == 4);
        g_saved.push_back({size, *static_cast<int32*>(data)});
    }
}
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
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) { Put<void*>(self, 0x8, nullptr); }
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSetFinishCallback(void* assoc, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void StubSetFinishCallback(void* assoc, void* callback, void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
} // extern "C"

namespace {
// Foreign task type on every virtual GetTaskType() call,
// with a different value each time: pins the three virtual
// calls in Serialize (save, compare, error argument).
struct BadTask : Task {
    mutable int calls = 0;
    BadTask() : Task(100) {}
    int32 GetTaskType() const override {
        ++calls;
        return calls == 1 ? 416 : (calls == 2 ? 555 : 777);
    }
};
} // namespace

int main() {
    // Ctor: fixed constants forwarded, only duration varies;
    // poisoned flag bits 3..7 survive (0xAB & 0xF8 = 0xA8),
    // hold bit clear, pads untouched, alloc 0x40.
    ResetFakes();
    Task* task = new Task(-2500);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
    CHECK(g_ctorCalls.size() == 1);
    CHECK(g_ctorCalls[0].group == 0 && g_ctorCalls[0].anim == 12);
    CHECK(g_ctorCalls[0].blend == 4.0f &&
          g_ctorCalls[0].blendOut == -4.0f);
    CHECK(g_ctorCalls[0].duration == -2500);
    CHECK(g_ctorCalls[0].type == 416);
    CHECK(g_ctorCalls[0].name == "Chat");
    CHECK(!g_ctorCalls[0].hold);
    CHECK(task->m_pParent == nullptr);
    CHECK(Get<void*>(task, 0x10) == nullptr); // m_pAnim
    CHECK(Flags(task) == 0xA8);
    CHECK(task->m_animGroup == 0 && task->m_animID == 12);
    CHECK(task->m_fBlendDelta == 4.0f &&
          task->m_fBlendOutDelta == -4.0f);
    CHECK(task->m_iDuration == -2500);
    CHECK(task->m_timer.m_iStartTime == 0 &&
          task->m_timer.m_iDuration == 0 &&
          task->m_timer.m_bIsActive == 0 &&
          task->m_timer.m_bIsStopped == 0);
    CHECK(task->m_iTaskType == 416 && task->GetTaskType() == 416);
    CHECK(Get<uint16>(task, 0x3A) == 0xABAB); // timer pad
    CHECK(Get<uint16>(task, 0x3E) == 0xABAB); // tail pad

    // IsInterruptable: always false, ped never touched.
    CHECK(!task->IsInterruptable(nullptr));
    CHECK(!task->IsInterruptable(Ped()));

    // Inherited slots reach the base bodies.
    CHECK(task->ProcessPed(Ped()) && g_processCalls == 1);
    CHECK(task->MakeAbortable(Ped(), 0, nullptr) &&
          g_abortCalls == 1);
    delete task;
    CHECK(g_deleteCalls == 1 && g_finishCalls.empty());

    // Clone: only m_iDuration carries over; parent/anim/
    // group/blends/hold/timer/task type all reset (quirks).
    ResetFakes();
    task = new Task(7777);
    task->m_pParent = reinterpret_cast<CTask*>(g_parent.b);
    Put<void*>(task, 0x10, g_anim.b); // m_pAnim
    Put<uint8>(task, 0x18, static_cast<uint8>(Flags(task) | 0x4));
    task->m_animGroup = static_cast<AssocGroupId>(47);
    task->m_animID = static_cast<AnimationId>(239);
    task->m_fBlendDelta = 1.0f;
    task->m_fBlendOutDelta = -1.0f;
    task->m_timer.m_iStartTime = 111;
    task->m_timer.m_bIsActive = 1;
    task->m_iTaskType = 999;
    Task* clone = static_cast<Task*>(task->Clone());
    CHECK(clone != task);
    CHECK(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x40);
    CHECK(g_ctorCalls.size() == 2 &&
          g_ctorCalls[1].duration == 7777 &&
          g_ctorCalls[1].group == 0 && g_ctorCalls[1].anim == 12 &&
          g_ctorCalls[1].type == 416 &&
          g_ctorCalls[1].name == "Chat" && !g_ctorCalls[1].hold);
    CHECK(clone->m_iDuration == 7777);
    CHECK(clone->m_pParent == nullptr);
    CHECK(Get<void*>(clone, 0x10) == nullptr);
    CHECK(Flags(clone) == 0xA8); // hold reset
    CHECK(clone->m_animGroup == 0 && clone->m_animID == 12);
    CHECK(clone->m_fBlendDelta == 4.0f &&
          clone->m_fBlendOutDelta == -4.0f);
    CHECK(clone->m_timer.m_iStartTime == 0 &&
          clone->m_timer.m_bIsActive == 0);
    CHECK(clone->m_iTaskType == 416); // mutated type not carried
    delete clone;
    Put<void*>(task, 0x10, nullptr); // avoid anim cleanup here
    delete task;

    // Serialize, fence off: type word then duration, nothing
    // else; GetTaskType called twice.
    ResetFakes();
    task = new Task(3000);
    task->Serialize();
    CHECK(g_getTypeCalls == 2);
    CHECK(g_saved.size() == 2);
    CHECK(g_saved[0] == std::make_pair(4, 416));
    CHECK(g_saved[1] == std::make_pair(4, 3000));

    // Serialize, fence on (inlined AddDataFence): a 2-byte
    // fence (uint16)(count + DataFence) before each value,
    // counter incremented per fence, UseDataFence restored
    // to its original byte (any nonzero value, quirk).
    ResetFakes();
    task = new Task(3000);
    useDataFence = 0x5A;
    currentSaveFenceCount = 10;
    dataFence = 0x1234;
    task->Serialize();
    CHECK(g_saved.size() == 4);
    CHECK(g_saved[0] == std::make_pair(2, 10 + 0x1234));
    CHECK(g_saved[1] == std::make_pair(4, 416));
    CHECK(g_saved[2] == std::make_pair(2, 11 + 0x1234));
    CHECK(g_saved[3] == std::make_pair(4, 3000));
    CHECK(currentSaveFenceCount == 12);
    CHECK(useDataFence == 0x5A);
    // Fence value wraps to uint16 (quirk).
    g_saved.clear();
    currentSaveFenceCount = 0x1FFF0;
    dataFence = 0x20;
    task->Serialize();
    CHECK(g_saved.size() == 4);
    CHECK(g_saved[0] == std::make_pair(2, 0x10));
    CHECK(g_saved[2] == std::make_pair(2, 0x11));
    CHECK(currentSaveFenceCount == 0x1FFF2);
    delete task;

    // Serialize with mutated m_iTaskType: only the (fenced)
    // type word is saved, then the inlined error sprintf
    // runs — observable only as the third GetTaskType call,
    // its result discarded (quirk).
    ResetFakes();
    task = new Task(3000);
    task->m_iTaskType = 999;
    useDataFence = 1;
    currentSaveFenceCount = 7;
    dataFence = 0x100;
    task->Serialize();
    CHECK(g_saved.size() == 2);
    CHECK(g_saved[0] == std::make_pair(2, 7 + 0x100));
    CHECK(g_saved[1] == std::make_pair(4, 999));
    CHECK(currentSaveFenceCount == 8);
    CHECK(useDataFence == 1);
    CHECK(g_getTypeCalls == 3);
    delete task;

    // Serialize with an overridden GetTaskType: three
    // virtual calls (416 saved, 555 compared, 777 fed to
    // the discarded sprintf).
    ResetFakes();
    BadTask* bad = new BadTask();
    bad->Serialize();
    CHECK(bad->calls == 3);
    CHECK(g_saved.size() == 1);
    CHECK(g_saved[0] == std::make_pair(4, 416));
    delete bad;

    // Destructor (implicit, base cleanup): finish callback
    // reset to default, assoc flag bit2 set, blend-out
    // forced to -1 when not holding the last frame, then
    // CTask::operator delete.
    ResetFakes();
    task = new Task(5000);
    Put<void*>(task, 0x10, g_anim.b); // m_pAnim
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    delete task;
    CHECK(g_finishCalls.size() == 1);
    CHECK(g_finishCalls[0].assoc == g_anim.b);
    CHECK(g_finishCalls[0].callback ==
          static_cast<void*>(defaultAnimCB));
    CHECK(g_finishCalls[0].data == nullptr);
    CHECK(Get<uint16>(g_anim.b, 0x46) & 4);
    CHECK(Get<float>(g_anim.b, 0x34) == -1.0f);
    CHECK(g_deleteCalls == 1);

    std::printf("test_task_simple_chat OK\n");
    return 0;
}
