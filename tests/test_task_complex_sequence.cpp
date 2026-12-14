// Host tests for CTaskComplexSequence
// (source/game/Task/TaskComplexSequence.cpp). Fake subtasks are
// raw buffers with a hand-built vtable (D0 delete slot 1, Clone
// slot 2, GetTaskType slot 5, MakeAbortable slot 7). Every
// external (CTaskComplex base, CTask operator new/delete and the
// inherited virtuals the vtable references) is unmapped in the
// ledger, so all stubs here are strong; the base-class typeinfo
// is provided like the other task tests. No libc/libm/std::
// stubs. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexSequence.h"

namespace {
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

// Fake subtask layout: vtable 0x00, id 0x10, type 0x18.
void* g_fakeVtable[16];
int g_cloneCalls = 0, g_deleteCalls = 0, g_lastCloneId = -1;
int g_lastDeletedId = -1, g_abortCalls = 0, g_abortPriority = -1;
void* g_abortPed = nullptr;
const void* g_abortEvent = nullptr;
bool g_abortResult = true;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;

CTask* MakeFake(int32 id, int32 type) {
    void* p = std::malloc(0x20);
    std::memset(p, 0, 0x20);
    Put<void*>(p, 0, g_fakeVtable);
    Put<int32>(p, 0x10, id);
    Put<int32>(p, 0x18, type);
    return static_cast<CTask*>(p);
}
int32 FakeId(const CTask* task) { return Get<int32>(task, 0x10); }

void FakeD0(void* self) {
    ++g_deleteCalls;
    g_lastDeletedId = Get<int32>(self, 0x10);
    std::free(self);
}
void* FakeClone(const void* self) {
    ++g_cloneCalls;
    g_lastCloneId = Get<int32>(self, 0x10);
    return MakeFake(g_lastCloneId + 100, Get<int32>(self, 0x18));
}
int32 FakeType(const void* self) { return Get<int32>(self, 0x18); }
bool FakeAbort(void*, void* ped, int32 priority, const void* event) {
    ++g_abortCalls;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return g_abortResult;
}

void ResetFakes() {
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[1] = reinterpret_cast<void*>(&FakeD0);
    g_fakeVtable[2] = reinterpret_cast<void*>(&FakeClone);
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_fakeVtable[7] = reinterpret_cast<void*>(&FakeAbort);
    g_cloneCalls = g_deleteCalls = 0;
    g_lastCloneId = g_lastDeletedId = -1;
    g_abortCalls = 0;
    g_abortPriority = -1;
    g_abortPed = nullptr;
    g_abortEvent = nullptr;
    g_abortResult = true;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
}
} // namespace

// --- base typeinfo (pattern of the other task tests) -----------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- strong stubs (none of these are reversed yet) -------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_baseDtorCalls; }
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

int main() {
    using Seq = CTaskComplexSequence;
    ResetFakes();

    // Ctor on 0xAB-filled storage: fields zeroed, pads untouched.
    alignas(8) char raw[0x70];
    std::memset(raw, 0xAB, sizeof(raw));
    Seq* seq = ::new (raw) Seq(); // CTask::operator new hides it
    assert(g_baseCtorCalls == 1);
    assert(seq->m_pSubTask == nullptr);
    assert(seq->m_iProgress == 0 && seq->m_iRepeatMode == 0);
    assert(seq->m_iRepeatProgress == 0 && !seq->m_bCanBeEmptied);
    assert(seq->m_iRefCount == 0);
    for (CTask* task : seq->m_tasks)
        assert(task == nullptr);
    assert(Get<uint8>(raw, 0x1C) == 0xAB); // pad quirk
    assert(Get<uint8>(raw, 0x69) == 0xAB);
    assert(seq->GetTaskType() == 244);
    assert(seq->ControlSubTask(nullptr) == nullptr);
    assert(!seq->Contains(900));
    assert(seq->CreateFirstSubTask(nullptr) == nullptr);

    // AddTask fills slots in order; nullptr is stored as-is and
    // the next AddTask reuses that slot.
    assert(seq->AddTask(nullptr));
    assert(seq->m_tasks[0] == nullptr);
    assert(seq->AddTask(MakeFake(0, 900)));
    assert(seq->AddTask(MakeFake(1, 901)));
    assert(seq->AddTask(MakeFake(2, 902)));
    assert(FakeId(seq->m_tasks[0]) == 0);
    assert(seq->Contains(901) && !seq->Contains(999));

    // CreateFirst clones the prototype at m_iProgress.
    CTask* sub = seq->CreateFirstSubTask(nullptr);
    assert(sub && FakeId(sub) == 100 && g_lastCloneId == 0);
    delete sub;
    seq->m_iProgress = 2;
    sub = seq->CreateFirstSubTask(nullptr);
    assert(sub && FakeId(sub) == 102);
    delete sub;
    int32 progress = 1, repeatProgress = 7;
    sub = seq->CreateFirstSubTask(nullptr, progress, repeatProgress);
    assert(sub && FakeId(sub) == 101);
    assert(progress == 1 && repeatProgress == 7); // untouched
    delete sub;

    // CreateNext, repeatMode 0: advance, clone; null slot and
    // end-of-array return nullptr with progress left advanced.
    seq->m_iProgress = 0;
    sub = seq->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 101 && seq->m_iProgress == 1);
    delete sub;
    sub = seq->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 102 && seq->m_iProgress == 2);
    delete sub;
    assert(seq->CreateNextSubTask(nullptr) == nullptr);
    assert(seq->m_iProgress == 3);
    seq->m_iProgress = 7;
    assert(seq->CreateNextSubTask(nullptr) == nullptr);
    assert(seq->m_iProgress == 8);

    // REPEAT_FOREVER wraps at the null slot and at index 8,
    // counting wraps in m_iRepeatProgress.
    seq->m_iRepeatMode = Seq::REPEAT_FOREVER;
    seq->m_iProgress = 2;
    seq->m_iRepeatProgress = 0;
    sub = seq->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 100);
    assert(seq->m_iProgress == 0 && seq->m_iRepeatProgress == 1);
    delete sub;
    seq->m_iProgress = 7;
    sub = seq->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 100 && seq->m_iRepeatProgress == 2);
    delete sub;
    // Non-wrapping step clones without touching repeatProgress.
    seq->m_iProgress = 0;
    sub = seq->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 101 && seq->m_iRepeatProgress == 2);
    delete sub;

    // RepeatMode 2: first wrap clones slot 0, the wrap reaching
    // 2 returns nullptr (progress already reset to 0).
    seq->m_iRepeatMode = 2;
    seq->m_iRepeatProgress = 0;
    seq->m_iProgress = 2;
    sub = seq->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 100 && seq->m_iRepeatProgress == 1);
    delete sub;
    seq->m_iProgress = 2;
    assert(seq->CreateNextSubTask(nullptr) == nullptr);
    assert(seq->m_iProgress == 0 && seq->m_iRepeatProgress == 2);
    // Quirk: repeatProgress already == mode blocks even a
    // non-wrapping step.
    seq->m_iProgress = 0;
    assert(seq->CreateNextSubTask(nullptr) == nullptr);
    assert(seq->m_iProgress == 1);

    // Ref overload drives caller counters, members untouched.
    seq->m_iRepeatMode = Seq::REPEAT_FOREVER;
    seq->m_iProgress = 5;
    seq->m_iRepeatProgress = 5;
    progress = 2;
    repeatProgress = 0;
    sub = seq->CreateNextSubTask(nullptr, progress, repeatProgress);
    assert(sub && FakeId(sub) == 100);
    assert(progress == 0 && repeatProgress == 1);
    assert(seq->m_iProgress == 5 && seq->m_iRepeatProgress == 5);
    delete sub;

    // Clone: prototypes cloned, progress/repeatMode copied,
    // repeatProgress/canBeEmptied/refCount reset (quirk).
    seq->m_iProgress = 1;
    seq->m_iRepeatMode = 3;
    seq->m_iRepeatProgress = 2;
    seq->m_bCanBeEmptied = true;
    seq->m_iRefCount = 4;
    const int clonesBefore = g_cloneCalls;
    CTask* clonedRaw = seq->Clone();
    assert(g_lastAllocSize == 0x70);
    assert(g_cloneCalls == clonesBefore + 3);
    auto* clone = static_cast<Seq*>(clonedRaw);
    assert(clone->m_iProgress == 1 && clone->m_iRepeatMode == 3);
    assert(clone->m_iRepeatProgress == 0);
    assert(!clone->m_bCanBeEmptied && clone->m_iRefCount == 0);
    assert(FakeId(clone->m_tasks[0]) == 100);
    assert(FakeId(clone->m_tasks[2]) == 102);
    assert(clone->m_tasks[3] == nullptr);
    const int deletesBefore = g_deleteCalls;
    delete clone; // D0: Flush + base dtor + operator delete
    assert(g_deleteCalls == deletesBefore + 3);
    assert(g_taskDeleteCalls == 1);

    // AddTask(int, task): replaces (deleting old), index > 7
    // deletes the passed task instead.
    seq->AddTask(1, MakeFake(11, 911));
    assert(g_lastDeletedId == 1);
    assert(FakeId(seq->m_tasks[1]) == 11);
    seq->AddTask(8, MakeFake(12, 912));
    assert(g_lastDeletedId == 12);
    seq->AddTask(3, nullptr); // clearing an empty slot is fine
    assert(seq->m_tasks[3] == nullptr);

    // MakeAbortable/ControlSubTask forward to m_pSubTask.
    CTask* current = MakeFake(20, 920);
    seq->m_pSubTask = current;
    assert(seq->ControlSubTask(nullptr) == current);
    auto* ped = reinterpret_cast<CPed*>(raw);
    auto* event = reinterpret_cast<const CEvent*>(raw + 8);
    g_abortResult = false;
    assert(!seq->MakeAbortable(ped, 3, event));
    assert(g_abortCalls == 1 && g_abortPriority == 3);
    assert(g_abortPed == ped && g_abortEvent == event);
    seq->m_pSubTask = nullptr;
    delete current;

    // Flush deletes prototypes, zeroes progress/repeat fields,
    // keeps canBeEmptied/refCount (quirk).
    const int flushDeletes = g_deleteCalls;
    seq->Flush();
    assert(g_deleteCalls == flushDeletes + 3);
    for (CTask* task : seq->m_tasks)
        assert(task == nullptr);
    assert(seq->m_iProgress == 0 && seq->m_iRepeatMode == 0);
    assert(seq->m_iRepeatProgress == 0);
    assert(seq->m_bCanBeEmptied && seq->m_iRefCount == 4);

    // Full sequence: AddTask deletes the overflow task (and a
    // nullptr overflow just returns false).
    for (int32 i = 0; i < 8; ++i)
        assert(seq->AddTask(MakeFake(i, 900 + i)));
    assert(!seq->AddTask(MakeFake(99, 999)));
    assert(g_lastDeletedId == 99);
    const int fullDeletes = g_deleteCalls;
    assert(!seq->AddTask(nullptr));
    assert(g_deleteCalls == fullDeletes);

    seq->~Seq(); // Flush again + base dtor
    assert(g_deleteCalls == fullDeletes + 8);
    assert(g_baseDtorCalls == 2); // clone's D0 + this

    std::printf("test_task_complex_sequence OK\n");
    return 0;
}
