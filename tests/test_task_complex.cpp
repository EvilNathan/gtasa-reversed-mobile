// Host tests for CTaskComplex
// (source/game/Task/TaskComplex.cpp). The subtask is a raw
// object with a hand-built vtable in CTask slot order, so its
// deleting destructor (slot 1) and MakeAbortable (slot 7) are
// recorded without a real derived task. Stubs for the
// already-reversed CTask base symbols are weak (attribute in
// front of the definition); only the base typeinfo storage is
// provided strong, like the other task tests. No libc/libm/
// std:: or global new/delete stubs, and no stub for
// CTaskComplex's own vtable/typeinfo. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <new>

#include "game/Task/TaskComplex.h"

namespace {

template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
__attribute__((noinline)) T Get(const volatile void* p, int offset) {
    T value;
    std::memcpy(&value,
                const_cast<const char*>(
                    static_cast<const volatile char*>(p)) +
                    offset,
                sizeof(T));
    return value;
}

// Concrete subclass: implements only the pure slots.
class Derived : public CTaskComplex {
public:
    CTask* Clone() const override { return nullptr; }
    int32 GetTaskType() const override { return 999; }
    CTask* CreateNextSubTask(CPed*) override { return nullptr; }
    CTask* CreateFirstSubTask(CPed*) override { return nullptr; }
    CTask* ControlSubTask(CPed*) override { return nullptr; }
};

// Raw fake subtask: vptr at 0x00, m_pParent at 0x08.
struct FakeSub {
    void** vptr;    // 0x00
    CTask* parent;  // 0x08, CTask::m_pParent
    void* vtbl[13];
    int id;
    int deletes = 0;
    int abortCalls = 0;
    void* abortPed = nullptr;
    int32 abortPriority = 0;
    const void* abortEvent = nullptr;
    bool abortResult = true;
};

void FakeD0(void* self) {
    // The fake lives in static storage; only record.
    ++static_cast<FakeSub*>(self)->deletes;
}
bool FakeAbort(void* self, void* ped, int32 priority,
               const void* event) {
    FakeSub* fake = static_cast<FakeSub*>(self);
    ++fake->abortCalls;
    fake->abortPed = ped;
    fake->abortPriority = priority;
    fake->abortEvent = event;
    return fake->abortResult;
}

FakeSub g_subs[3];

void ResetSubs() {
    for (int i = 0; i < 3; ++i) {
        FakeSub& sub = g_subs[i];
        std::memset(sub.vtbl, 0, sizeof(sub.vtbl));
        sub.vptr = sub.vtbl;
        sub.vtbl[1] = reinterpret_cast<void*>(&FakeD0);
        sub.vtbl[7] = reinterpret_cast<void*>(&FakeAbort);
        sub.parent = nullptr;
        sub.id = i;
        sub.deletes = 0;
        sub.abortCalls = 0;
        sub.abortPed = nullptr;
        sub.abortPriority = 0;
        sub.abortEvent = nullptr;
        sub.abortResult = true;
    }
}
CTask* AsTask(FakeSub& sub) {
    return reinterpret_cast<CTask*>(&sub);
}

alignas(8) char g_storage[sizeof(Derived)] = {};
Derived* Construct() {
    std::memset(g_storage, 0xAB, sizeof(g_storage));
    return ::new (g_storage) Derived();
}

} // namespace

// --- base typeinfo storage (strong) -----------------------------
extern "C" {
char taskTypeInfo[32] asm("_ZTI5CTask");
} // extern "C"

// --- weak stubs (CTask base, already reversed in Task.cpp) ------
// Inert replicas of the reversed bodies, only so this test
// links standalone; the real bodies live in Task.cpp.
extern "C" {
__attribute__((weak)) void StubTaskCtor(void* self)
    asm("_ZN5CTaskC2Ev");
__attribute__((weak)) void StubTaskCtor(void* self) {
    Put<CTask*>(self, 0x8, nullptr); // m_pParent
}
__attribute__((weak)) void StubTaskDtor(void*)
    asm("_ZN5CTaskD2Ev");
__attribute__((weak)) void StubTaskDtor(void*) {}
__attribute__((weak)) void StubTaskStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubTaskStopTimer(void*, const void*) {}
__attribute__((weak)) void StubTaskSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubTaskSerialize(void*) {}
__attribute__((weak)) void StubTaskDelete(void*)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void*) {}
} // extern "C"

int main() {
    // Constructor: parent and subtask start null.
    ResetSubs();
    Derived* task = Construct();
    CTaskComplex* complex = task;
    assert(task->m_pParent == nullptr);
    assert(task->m_pSubTask == nullptr);
    assert(complex->GetSubTask() == nullptr);
    assert(!complex->IsSimpleTask());

    // SetSubTask adopts and sets the parent.
    complex->SetSubTask(AsTask(g_subs[0]));
    assert(complex->GetSubTask() == AsTask(g_subs[0]));
    assert(g_subs[0].parent == static_cast<CTask*>(task));
    assert(g_subs[0].deletes == 0);

    // Same-pointer SetSubTask is a complete no-op (quirk):
    // no delete, and m_pParent is not re-set.
    g_subs[0].parent = nullptr;
    complex->SetSubTask(AsTask(g_subs[0]));
    assert(g_subs[0].deletes == 0);
    assert(g_subs[0].parent == nullptr);
    assert(complex->GetSubTask() == AsTask(g_subs[0]));

    // MakeAbortable forwards ped/priority/event to the
    // subtask and returns its answer.
    int pedStorage = 0;
    int eventStorage = 0;
    CPed* ped = reinterpret_cast<CPed*>(&pedStorage);
    const CEvent* event =
        reinterpret_cast<const CEvent*>(&eventStorage);
    g_subs[0].abortResult = false;
    assert(!complex->MakeAbortable(ped, 7, event));
    assert(g_subs[0].abortCalls == 1);
    assert(g_subs[0].abortPed == &pedStorage);
    assert(g_subs[0].abortPriority == 7);
    assert(g_subs[0].abortEvent == &eventStorage);
    g_subs[0].abortResult = true;
    assert(complex->MakeAbortable(nullptr, -1, nullptr));
    assert(g_subs[0].abortCalls == 2);
    assert(g_subs[0].abortPed == nullptr);
    assert(g_subs[0].abortPriority == -1);
    assert(g_subs[0].abortEvent == nullptr);

    // Replacing the subtask deletes the old one exactly once
    // and parents the new one.
    complex->SetSubTask(AsTask(g_subs[1]));
    assert(g_subs[0].deletes == 1);
    assert(complex->GetSubTask() == AsTask(g_subs[1]));
    assert(g_subs[1].parent == static_cast<CTask*>(task));

    // SetSubTask(nullptr) deletes and clears.
    complex->SetSubTask(nullptr);
    assert(g_subs[1].deletes == 1);
    assert(complex->GetSubTask() == nullptr);

    // SetSubTask(nullptr) again: same-pointer no-op.
    complex->SetSubTask(nullptr);
    assert(g_subs[1].deletes == 1);

    // Destructor deletes the subtask and nulls m_pSubTask.
    complex->SetSubTask(AsTask(g_subs[2]));
    task->~Derived();
    assert(g_subs[2].deletes == 1);
    assert(Get<CTask*>(static_cast<const volatile void*>(g_storage), 0x10) == nullptr);

    // Destructor with no subtask: nothing deleted.
    ResetSubs();
    task = Construct();
    task->~Derived();
    for (const FakeSub& sub : g_subs)
        assert(sub.deletes == 0);
    assert(Get<CTask*>(static_cast<const volatile void*>(g_storage), 0x10) == nullptr);

    std::printf("test_task_complex: OK\n");
    return 0;
}
