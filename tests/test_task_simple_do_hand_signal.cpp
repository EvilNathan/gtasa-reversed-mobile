// Host tests for CTaskSimpleDoHandSignal
// (source/game/Task/TaskSimpleDoHandSignal.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (the base-class and
// CTask allocation symbols also have weak inert stubs in
// collision_stubs.cpp, so the strong definitions here win).
// No libc/libm/std:: stubs and no stub for this class's own
// vtable/typeinfo; the base-class typeinfo storage is provided
// like the other task tests, and the vptr is never asserted.
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleDoHandSignal.h"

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

using Task = CTaskSimpleDoHandSignal;

Raw g_ped, g_intel, g_intel2;
uint8 g_onScreen = 1;
void* g_secondary = nullptr;
bool g_swapIntelOnGet = false;
std::vector<int> g_log; // 1 onScreen 2 get 3 new 4 ctor 5 set
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
const void* g_getManager = nullptr;
int32 g_getSlot = -1;
void* g_setManager = nullptr;
void* g_setTask = nullptr;
int32 g_setSlot = -1;
void* g_ctorSelf = nullptr;
int32 g_ctorAnim = 0;
float g_ctorBlend = 0.0f;

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_intel.b, 0, sizeof(g_intel.b));
    std::memset(g_intel2.b, 0, sizeof(g_intel2.b));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    g_onScreen = 1;
    g_secondary = nullptr;
    g_swapIntelOnGet = false;
    g_log.clear();
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_getManager = nullptr;
    g_getSlot = -1;
    g_setManager = nullptr;
    g_setTask = nullptr;
    g_setSlot = -1;
    g_ctorSelf = nullptr;
    g_ctorAnim = 0;
    g_ctorBlend = 0.0f;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
uint8 Initialised(const Task* task) {
    return Get<uint8>(task, 0x10);
}
void AssertPadPoison(const Task* task) {
    for (int i = 0x11; i < 0x18; ++i)
        assert(Get<uint8>(task, i) == 0xAB);
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) uint8 StubGetIsOnScreen(void* entity)
    asm("_ZN7CEntity13GetIsOnScreenEv");
__attribute__((weak)) uint8 StubGetIsOnScreen(void* entity) {
    assert(entity == g_ped.b);
    g_log.push_back(1);
    return g_onScreen;
}
__attribute__((weak)) void* StubGetTaskSecondary(const void* mgr,
                                                 int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetTaskSecondary(const void* mgr,
                                                 int32 slot) {
    g_log.push_back(2);
    g_getManager = mgr;
    g_getSlot = slot;
    if (g_swapIntelOnGet)
        Put<void*>(g_ped.b, 0x538, g_intel2.b);
    return g_secondary;
}
__attribute__((weak)) void StubSetTaskSecondary(void* mgr,
                                                void* task,
                                                int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetTaskSecondary(void* mgr,
                                                void* task,
                                                int32 slot) {
    g_log.push_back(5);
    g_setManager = mgr;
    g_setTask = task;
    g_setSlot = slot;
}
__attribute__((weak)) void StubPlayHandSignalCtor(void* self,
                                                  int32 anim,
                                                  float blend)
    asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
__attribute__((weak)) void StubPlayHandSignalCtor(void* self,
                                                  int32 anim,
                                                  float blend) {
    g_log.push_back(4);
    g_ctorSelf = self;
    g_ctorAnim = anim;
    g_ctorBlend = blend;
}
} // extern "C"

// --- strong stubs (base / not reversed here) --------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_log.push_back(3);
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
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

namespace {
struct FakeSecondary : CTaskSimple {
    int32 type;
    int getTypeCalls = 0;
    int abortCalls = 0;
    CPed* abortPed = nullptr;
    int32 abortPriority = -1;
    const CEvent* abortEvent = nullptr;
    bool abortResult = false;
    explicit FakeSecondary(int32 t) : type(t) {}
    CTask* Clone() const override { return nullptr; }
    bool ProcessPed(CPed*) override { return false; }
    int32 GetTaskType() const override {
        ++const_cast<FakeSecondary*>(this)->getTypeCalls;
        return type;
    }
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override {
        ++abortCalls;
        abortPed = ped;
        abortPriority = priority;
        abortEvent = event;
        return abortResult;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType / MakeAbortable. Poisoned
    // allocation: only m_initialised is cleared, pad survives.
    ResetFakes();
    {
        Task* task = new Task();
        assert(task->GetTaskType() == 1214);
        assert(Initialised(task) == 0);
        AssertPadPoison(task);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        assert(g_baseCtorCalls == 1);
        assert(task->MakeAbortable(Ped(), 7, nullptr) == true);
        assert(task->MakeAbortable(nullptr, -1, nullptr) == true);

        // Clone copies the raw byte, pad is fresh poison.
        Put<uint8>(task, 0x10, 0x5A);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task && clone->GetTaskType() == 1214);
        assert(Initialised(clone) == 0x5A);
        AssertPadPoison(clone);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x18);
        delete clone;
        delete task;
        assert(g_baseDtorCalls == 2 && g_deleteCalls == 2);
    }

    // Off screen: only bit 0 counts; finishes without querying
    // the secondary or touching m_initialised (either value).
    for (uint8 onScreen : {uint8(0), uint8(2), uint8(0xFE)}) {
        ResetFakes();
        Task* task = new Task();
        g_log.clear();
        g_onScreen = onScreen;
        assert(task->ProcessPed(Ped()) == true);
        assert(g_log == std::vector<int>{1});
        assert(Initialised(task) == 0);
        Put<uint8>(task, 0x10, 1);
        assert(task->ProcessPed(Ped()) == true);
        assert(Initialised(task) == 1);
        delete task;
    }

    // Not initialised, no secondary: creates the 426 task
    // (0x28, anim -1, blend 4.0), installs it in slot 4 of
    // intelligence+8, sets m_initialised, keeps running.
    ResetFakes();
    {
        Task* task = new Task();
        g_log.clear();
        g_allocSizes.clear();
        g_onScreen = 3; // bit 0 set: proceeds
        assert(task->ProcessPed(Ped()) == false);
        assert(g_log == std::vector<int>({1, 2, 3, 4, 5}));
        assert(g_getManager == g_intel.b + 8 && g_getSlot == 4);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        assert(g_ctorSelf != nullptr && g_ctorAnim == -1);
        assert(g_ctorBlend == 4.0f);
        assert(g_setManager == g_intel.b + 8 && g_setSlot == 4);
        assert(g_setTask == g_ctorSelf);
        assert(Initialised(task) == 1);
        std::free(g_setTask);

        // Now initialised: 426 secondary keeps running, a
        // missing or other secondary finishes, and the other
        // secondary is NOT made abortable on this path.
        FakeSecondary signal(426), other(203);
        g_secondary = &signal;
        assert(task->ProcessPed(Ped()) == false);
        assert(signal.getTypeCalls == 1 && signal.abortCalls == 0);
        g_secondary = &other;
        assert(task->ProcessPed(Ped()) == true);
        assert(other.getTypeCalls == 1 && other.abortCalls == 0);
        g_secondary = nullptr;
        assert(task->ProcessPed(Ped()) == true);
        assert(Initialised(task) == 1);
        delete task;
    }

    // Intelligence pointer is reloaded for the install: if the
    // query swapped it, SetTaskSecondary uses the new one.
    ResetFakes();
    {
        Task* task = new Task();
        g_swapIntelOnGet = true;
        assert(task->ProcessPed(Ped()) == false);
        assert(g_getManager == g_intel.b + 8);
        assert(g_setManager == g_intel2.b + 8);
        std::free(g_setTask);
        delete task;
    }

    // Not initialised, 426 already in slot 4: finishes, stays
    // uninitialised, creates/aborts nothing.
    ResetFakes();
    {
        Task* task = new Task();
        FakeSecondary signal(426);
        g_secondary = &signal;
        g_log.clear();
        g_allocSizes.clear();
        assert(task->ProcessPed(Ped()) == true);
        assert(Initialised(task) == 0);
        assert(signal.getTypeCalls == 1 && signal.abortCalls == 0);
        assert(g_allocSizes.empty());
        delete task;
    }

    // Not initialised, other secondary: made abortable
    // (ped, 1, nullptr), result ignored, keeps running and
    // stays uninitialised; retried on the next call.
    ResetFakes();
    {
        Task* task = new Task();
        FakeSecondary other(203);
        other.abortResult = true;
        g_secondary = &other;
        g_allocSizes.clear();
        assert(task->ProcessPed(Ped()) == false);
        assert(task->ProcessPed(Ped()) == false);
        assert(other.getTypeCalls == 2 && other.abortCalls == 2);
        assert(other.abortPed == Ped());
        assert(other.abortPriority == 1);
        assert(other.abortEvent == nullptr);
        assert(Initialised(task) == 0);
        assert(g_allocSizes.empty());
        delete task;
    }

    // Any nonzero m_initialised byte counts as initialised.
    ResetFakes();
    {
        Task* task = new Task();
        Put<uint8>(task, 0x10, 0x5A);
        FakeSecondary signal(426);
        g_secondary = &signal;
        assert(task->ProcessPed(Ped()) == false);
        g_secondary = nullptr;
        assert(task->ProcessPed(Ped()) == true);
        assert(Initialised(task) == 0x5A);
        delete task;
    }

    std::printf("test_task_simple_do_hand_signal: OK\n");
    return 0;
}
