// Host tests for CTaskComplexUseSequence
// (source/game/Task/TaskComplexUseSequence.cpp). The 64-entry
// ms_taskSequence array is raw storage whose CTaskComplexSequence
// fields are set by hand; fake subtasks/events are raw buffers
// with hand-built vtables (Clone slot 2, GetTaskType slot 5,
// MakeAbortable slot 7, event GetEventType slot 2).
// CTaskComplexSequence::Flush is already reversed, so its stub
// here is weak (the real definition wins when linked); every
// other external is unmapped in the ledger and stubbed strong,
// including the CTaskComplex base (weak inert stubs exist in
// tests/collision_stubs.cpp). No libc/libm/std:: stubs.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexUseSequence.h"

// ms_taskSequence storage (symbol provided below).
extern "C" alignas(8) char g_seqStorage[64 * 0x70];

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

using Seq = CTaskComplexSequence;
using UseSeq = CTaskComplexUseSequence;

Seq& SequenceAt(int32 id) {
    return reinterpret_cast<Seq*>(g_seqStorage)[id];
}
void ResetSequence(int32 id) {
    std::memset(static_cast<void*>(&SequenceAt(id)), 0, sizeof(Seq));
}

// Fake subtask layout: vtable 0x00, id 0x10, type 0x18,
// progress fields 0x1C/0x20 (for the nested-275 check).
void* g_fakeVtable[16];
int g_cloneCalls = 0, g_deleteCalls = 0, g_lastCloneId = -1;
int g_abortCalls = 0;
bool g_abortResult = true;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
int g_flushCalls = 0;
void* g_lastFlushed = nullptr;

CTask* MakeFake(int32 id, int32 type) {
    void* p = std::malloc(0x28);
    std::memset(p, 0, 0x28);
    Put<void*>(p, 0, g_fakeVtable);
    Put<int32>(p, 0x10, id);
    Put<int32>(p, 0x18, type);
    Put<int32>(p, 0x1C, 111);
    Put<int32>(p, 0x20, 222);
    return static_cast<CTask*>(p);
}
int32 FakeId(const CTask* task) { return Get<int32>(task, 0x10); }

void FakeD0(void* self) {
    ++g_deleteCalls;
    std::free(self);
}
void* FakeClone(const void* self) {
    ++g_cloneCalls;
    g_lastCloneId = Get<int32>(self, 0x10);
    return MakeFake(g_lastCloneId + 100, Get<int32>(self, 0x18));
}
int32 FakeType(const void* self) { return Get<int32>(self, 0x18); }
bool FakeAbort(void*, void*, int32, const void*) {
    ++g_abortCalls;
    return g_abortResult;
}

// Fake event: vtable 0x00, type 0x10, flag bytes 0x0D/0x48.
void* g_eventVtable[4];
int32 FakeEventType(const void* self) {
    return Get<int32>(self, 0x10);
}
alignas(8) char g_eventRaw[0x50];
const CEvent* MakeEvent(int32 type, uint8 byte48, uint8 byte0D) {
    std::memset(g_eventRaw, 0, sizeof(g_eventRaw));
    Put<void*>(g_eventRaw, 0, g_eventVtable);
    Put<int32>(g_eventRaw, 0x10, type);
    Put<uint8>(g_eventRaw, 0x48, byte48);
    Put<uint8>(g_eventRaw, 0x0D, byte0D);
    return reinterpret_cast<const CEvent*>(g_eventRaw);
}

// Save/load work-buffer fakes.
uint8 g_saved[256];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
uint8 g_loadBuf[256];
int g_loadLen = 0, g_loadPos = 0;
void QueueLoadInt(int32 v) {
    std::memcpy(g_loadBuf + g_loadLen, &v, 4);
    g_loadLen += 4;
}
void QueueLoadFence() {
    const uint16 fence = 0xBEEF;
    std::memcpy(g_loadBuf + g_loadLen, &fence, 2);
    g_loadLen += 2;
}

void ResetFakes() {
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[1] = reinterpret_cast<void*>(&FakeD0);
    g_fakeVtable[2] = reinterpret_cast<void*>(&FakeClone);
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_fakeVtable[7] = reinterpret_cast<void*>(&FakeAbort);
    for (void*& slot : g_eventVtable)
        slot = nullptr;
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    g_cloneCalls = g_deleteCalls = g_abortCalls = 0;
    g_lastCloneId = -1;
    g_abortResult = true;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_flushCalls = 0;
    g_lastFlushed = nullptr;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_loadLen = g_loadPos = 0;
    std::memset(g_seqStorage, 0, sizeof(g_seqStorage));
}
} // namespace

// --- globals the .cpp reaches by asm label (strong) ------------
extern "C" {
alignas(8) char g_seqStorage[64 * 0x70]
    asm("_ZN14CTaskSequences15ms_taskSequenceE");
uint8 g_useDataFence asm("UseDataFence");
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stub: CTaskComplexSequence::Flush is reversed --------
extern "C" __attribute__((weak)) void StubFlush(void* self)
    asm("_ZN20CTaskComplexSequence5FlushEv");
extern "C" __attribute__((weak)) void StubFlush(void* self) {
    ++g_flushCalls;
    g_lastFlushed = self;
}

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
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSaveData(void* data, int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}
void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_loadBuf + g_loadPos, size);
    g_loadPos += size;
}
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    ResetFakes();
    g_useDataFence = 0;

    // Ctor: fields set, sequence refcount bumped.
    ResetSequence(3);
    SequenceAt(3).m_iRefCount = 5;
    alignas(8) char raw[0x28];
    std::memset(raw, 0xAB, sizeof(raw));
    UseSeq* use = ::new (raw) UseSeq(3);
    assert(g_baseCtorCalls == 1);
    assert(use->m_id == 3 && use->m_iProgress1 == 0);
    assert(use->m_iProgress2 == -1 && use->m_iRepeatProgress == 0);
    assert(use->m_pSubTask == nullptr);
    assert(SequenceAt(3).m_iRefCount == 6);
    assert(use->GetTaskType() == 275);
    assert(use->ControlSubTask(nullptr) == nullptr);

    // CreateFirst clones the prototype at m_iProgress1; null
    // slot clones to null. Nested type-275 clone inherits
    // m_iProgress2 (and its own progress2 resets to -1).
    Seq& seq = SequenceAt(3);
    seq.m_tasks[0] = MakeFake(0, 900);
    seq.m_tasks[1] = MakeFake(1, 275);
    seq.m_tasks[2] = MakeFake(2, 902);
    CTask* sub = use->CreateFirstSubTask(nullptr);
    assert(sub && FakeId(sub) == 100);
    assert(Get<int32>(sub, 0x1C) == 111); // untouched: not 275
    delete sub;
    use->m_iProgress1 = 1;
    use->m_iProgress2 = 7;
    sub = use->CreateFirstSubTask(nullptr);
    assert(sub && FakeId(sub) == 101);
    assert(Get<int32>(sub, 0x1C) == 7);
    assert(Get<int32>(sub, 0x20) == -1);
    delete sub;
    // m_iProgress2 == -1: nested fields left alone.
    use->m_iProgress2 = -1;
    sub = use->CreateFirstSubTask(nullptr);
    assert(Get<int32>(sub, 0x1C) == 111);
    delete sub;
    use->m_iProgress1 = 5; // empty slot
    assert(use->CreateFirstSubTask(nullptr) == nullptr);

    // CreateNext, repeatMode 0: advance+clone; empty slot and
    // index 8 return nullptr with progress left advanced.
    seq.m_iRepeatMode = Seq::REPEAT_NOT;
    use->m_iProgress1 = 0;
    sub = use->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 101 && use->m_iProgress1 == 1);
    delete sub;
    sub = use->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 102 && use->m_iProgress1 == 2);
    delete sub;
    assert(use->CreateNextSubTask(nullptr) == nullptr);
    assert(use->m_iProgress1 == 3);
    use->m_iProgress1 = 7;
    assert(use->CreateNextSubTask(nullptr) == nullptr);
    assert(use->m_iProgress1 == 8);

    // REPEAT_FOREVER wraps at the empty slot and at index 8,
    // counting wraps in m_iRepeatProgress (sequence's own
    // repeat counters stay untouched).
    seq.m_iRepeatMode = Seq::REPEAT_FOREVER;
    use->m_iProgress1 = 2;
    use->m_iRepeatProgress = 0;
    sub = use->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 100);
    assert(use->m_iProgress1 == 0 && use->m_iRepeatProgress == 1);
    delete sub;
    use->m_iProgress1 = 7;
    sub = use->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 100 && use->m_iRepeatProgress == 2);
    delete sub;
    assert(seq.m_iProgress == 0 && seq.m_iRepeatProgress == 0);

    // RepeatMode 2: first wrap clones slot 0, wrap reaching 2
    // returns nullptr; already-equal blocks even a plain step.
    seq.m_iRepeatMode = 2;
    use->m_iRepeatProgress = 0;
    use->m_iProgress1 = 2;
    sub = use->CreateNextSubTask(nullptr);
    assert(sub && FakeId(sub) == 100 && use->m_iRepeatProgress == 1);
    delete sub;
    use->m_iProgress1 = 2;
    assert(use->CreateNextSubTask(nullptr) == nullptr);
    assert(use->m_iProgress1 == 0 && use->m_iRepeatProgress == 2);
    use->m_iProgress1 = 0;
    assert(use->CreateNextSubTask(nullptr) == nullptr);
    assert(use->m_iProgress1 == 1);

    // Clone: same id (refcount bumped again), progress1/2
    // copied, repeatProgress reset (quirk).
    use->m_iProgress1 = 2;
    use->m_iProgress2 = 4;
    use->m_iRepeatProgress = 9;
    const int32 refBefore = seq.m_iRefCount;
    CTask* clonedRaw = use->Clone();
    assert(g_lastAllocSize == 0x28);
    auto* clone = static_cast<UseSeq*>(clonedRaw);
    assert(clone->m_id == 3 && clone->m_iProgress1 == 2);
    assert(clone->m_iProgress2 == 4 && clone->m_iRepeatProgress == 0);
    assert(seq.m_iRefCount == refBefore + 1);
    delete clone; // D0: release + base dtor + operator delete
    assert(seq.m_iRefCount == refBefore);
    assert(g_taskDeleteCalls == 1);
    assert(g_flushCalls == 0); // refcount never reached 0

    // MakeAbortable forwards; only a successful abort with a
    // type-9 event carrying both flag bytes releases + id=-1.
    CTask* current = MakeFake(20, 920);
    use->m_pSubTask = current;
    assert(use->ControlSubTask(nullptr) == current);
    seq.m_iRefCount = 2;
    seq.m_bCanBeEmptied = true;
    assert(use->MakeAbortable(nullptr, 1, nullptr));
    assert(use->m_id == 3 && seq.m_iRefCount == 2);
    assert(use->MakeAbortable(nullptr, 1, MakeEvent(9, 1, 0)));
    assert(use->m_id == 3);
    assert(use->MakeAbortable(nullptr, 1, MakeEvent(9, 0, 1)));
    assert(use->m_id == 3);
    assert(use->MakeAbortable(nullptr, 1, MakeEvent(8, 1, 1)));
    assert(use->m_id == 3 && seq.m_iRefCount == 2);
    g_abortResult = false;
    assert(!use->MakeAbortable(nullptr, 1, MakeEvent(9, 1, 1)));
    assert(use->m_id == 3);
    g_abortResult = true;
    assert(use->MakeAbortable(nullptr, 1, MakeEvent(9, 1, 1)));
    assert(use->m_id == -1 && seq.m_iRefCount == 1);
    assert(g_flushCalls == 0 && seq.m_bCanBeEmptied);
    assert(g_abortCalls == 6);
    use->m_pSubTask = nullptr;
    delete current;

    // m_id == -1: CreateFirst/Next return nullptr, progress
    // untouched; dtor releases nothing.
    use->m_iProgress1 = 0;
    assert(use->CreateFirstSubTask(nullptr) == nullptr);
    assert(use->CreateNextSubTask(nullptr) == nullptr);
    assert(use->m_iProgress1 == 0);
    use->~UseSeq();
    assert(seq.m_iRefCount == 1 && g_flushCalls == 0);

    // Dtor dropping the last ref Flushes only when
    // m_bCanBeEmptied, clearing the flag first.
    ResetSequence(4);
    SequenceAt(4).m_bCanBeEmptied = true;
    {
        UseSeq last(4);
        assert(SequenceAt(4).m_iRefCount == 1);
    }
    assert(SequenceAt(4).m_iRefCount == 0);
    assert(g_flushCalls == 1);
    assert(g_lastFlushed == &SequenceAt(4));
    assert(!SequenceAt(4).m_bCanBeEmptied);
    ResetSequence(5); // canBeEmptied false: no flush
    {
        UseSeq last(5);
    }
    assert(SequenceAt(5).m_iRefCount == 0 && g_flushCalls == 1);

    // Serialize: type, id, progress1, progress2 (no
    // repeatProgress), one fence per value when enabled.
    ResetSequence(6);
    UseSeq ser(6);
    ser.m_iProgress1 = 3;
    ser.m_iProgress2 = 5;
    ser.m_iRepeatProgress = 8;
    g_useDataFence = 1;
    ser.Serialize();
    assert(g_savedLen == 16 && g_fenceCalls == 4);
    assert(Get<int32>(g_saved, 0) == 275);
    assert(Get<int32>(g_saved, 4) == 6);
    assert(Get<int32>(g_saved, 8) == 3);
    assert(Get<int32>(g_saved, 12) == 5);
    assert(g_errorCalls == 0);

    // CreateTask: loads id/progress1/progress2 (fence before
    // each), ctor bumps the refcount, repeatProgress stays 0.
    QueueLoadFence();
    QueueLoadInt(6);
    QueueLoadFence();
    QueueLoadInt(2);
    QueueLoadFence();
    QueueLoadInt(7);
    const int32 ref6 = SequenceAt(6).m_iRefCount;
    CTask* madeRaw = UseSeq::CreateTask();
    auto* made = static_cast<UseSeq*>(madeRaw);
    assert(made->m_id == 6 && made->m_iProgress1 == 2);
    assert(made->m_iProgress2 == 7 && made->m_iRepeatProgress == 0);
    assert(SequenceAt(6).m_iRefCount == ref6 + 1);
    assert(g_loadPos == g_loadLen);
    delete made;
    ser.~UseSeq();

    // Free the prototype fakes left in sequence 3.
    for (CTask*& task : SequenceAt(3).m_tasks) {
        delete task;
        task = nullptr;
    }

    std::printf("test_task_complex_use_sequence OK\n");
    return 0;
}
