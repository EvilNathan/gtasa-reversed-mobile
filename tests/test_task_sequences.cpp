// Host tests for CTaskSequences
// (source/game/Task/TaskSequences.cpp). Fake subtasks are raw
// buffers with a hand-built vtable (D0 delete slot 1, GetTaskType
// slot 5, Serialize slot 8). Every external is already reversed
// elsewhere (CTaskComplexSequence ctor/dtor/Flush,
// CGenericGameStorage::_Save/_LoadDataFromWorkBuffer,
// CTask::CreateTask, CTheScripts::ScriptSequenceTaskArray data),
// so all stubs here are weak and stand in front of the real
// out-of-line definitions. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSequences.h"

#define CHECK(cond) assert(cond)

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
int g_deleteCalls = 0, g_lastDeletedId = -1;
int g_serializeCalls = 0;
int g_serializeOrder[8];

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
int32 FakeType(const void* self) { return Get<int32>(self, 0x18); }
void FakeSerialize(void* self) {
    if (g_serializeCalls < 8)
        g_serializeOrder[g_serializeCalls] = Get<int32>(self, 0x10);
    ++g_serializeCalls;
}

// Save/load work-buffer capture.
std::vector<uint8> g_saved;
std::vector<uint8> g_loadStream;
std::size_t g_loadPos = 0;

// CTask::CreateTask queue.
CTask* g_createQueue[4];
int g_createQueueLen = 0, g_createCalls = 0;

int g_flushCalls = 0, g_ctorCalls = 0;

// Hand-built vtable buffer for the sequence objects themselves
// (not a _ZTV stub): host GCC destroys the static array through
// virtual-dtor slot 0, so the ctor stub below must leave a
// callable slot 0 behind. Slot 0 is inert; nothing asserts on
// the vptr value.
void InertDtor(void*) {}
void* g_sequenceVtable[4] = {
    reinterpret_cast<void*>(&InertDtor), nullptr, nullptr, nullptr};
} // namespace

// --- weak stubs (all reversed elsewhere) ------------------------
extern "C" {
__attribute__((weak)) alignas(4) uint8
    stub_scriptSequenceTaskArray[0x100] asm(
        "_ZN11CTheScripts23ScriptSequenceTaskArrayE");

__attribute__((weak)) bool StubSaveData(void* data, int32 size) asm(
    "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) bool StubSaveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), bytes, bytes + size);
    return true;
}
__attribute__((weak)) bool StubLoadData(void* data, int32 size) asm(
    "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) bool StubLoadData(void* data, int32 size) {
    CHECK(g_loadPos + static_cast<std::size_t>(size) <=
          g_loadStream.size());
    std::memcpy(data, g_loadStream.data() + g_loadPos, size);
    g_loadPos += size;
    return true;
}
__attribute__((weak)) void* StubCreateTask() asm(
    "_ZN5CTask10CreateTaskEv");
__attribute__((weak)) void* StubCreateTask() {
    CHECK(g_createCalls < g_createQueueLen);
    return g_createQueue[g_createCalls++];
}
__attribute__((weak)) void StubSequenceCtorC1(void* self) asm(
    "_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtorC1(void* self) {
    ++g_ctorCalls;
    std::memset(self, 0, 0x70);
    Put<void*>(self, 0, g_sequenceVtable);
}
__attribute__((weak)) void StubSequenceCtorC2(void* self) asm(
    "_ZN20CTaskComplexSequenceC2Ev");
__attribute__((weak)) void StubSequenceCtorC2(void* self) {
    StubSequenceCtorC1(self);
}
__attribute__((weak)) void StubSequenceDtorD1(void*) asm(
    "_ZN20CTaskComplexSequenceD1Ev");
__attribute__((weak)) void StubSequenceDtorD1(void*) {}
__attribute__((weak)) void StubSequenceDtorD2(void*) asm(
    "_ZN20CTaskComplexSequenceD2Ev");
__attribute__((weak)) void StubSequenceDtorD2(void*) {}
// Mimics the documented Flush: delete + null every prototype,
// zero progress/repeat counters.
__attribute__((weak)) void StubFlush(void* self) asm(
    "_ZN20CTaskComplexSequence5FlushEv");
__attribute__((weak)) void StubFlush(void* self) {
    ++g_flushCalls;
    auto* sequence = static_cast<CTaskComplexSequence*>(self);
    for (CTask*& task : sequence->m_tasks) {
        if (task)
            delete task;
        task = nullptr;
    }
    sequence->m_iProgress = 0;
    sequence->m_iRepeatMode = 0;
    sequence->m_iRepeatProgress = 0;
}
} // extern "C"

int main() {
    using Seq = CTaskSequences;
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[1] = reinterpret_cast<void*>(&FakeD0);
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_fakeVtable[8] = reinterpret_cast<void*>(&FakeSerialize);

    // Static initial state: active sequence -1 (TERAMATI .data).
    CHECK(Seq::ms_iActiveSequence == -1);
    CHECK(g_ctorCalls == 64);

    // GetAvailableSlot: halves [0,32) / [32,64).
    CHECK(Seq::GetAvailableSlot(0) == 0);
    CHECK(Seq::GetAvailableSlot(1) == 32);
    CHECK(Seq::GetAvailableSlot(255) == 32); // any nonzero
    Seq::ms_bIsOpened[0] = true;
    CHECK(Seq::GetAvailableSlot(0) == 1);
    Seq::ms_taskSequence[1].m_tasks[0] = MakeFake(1, 900);
    CHECK(Seq::GetAvailableSlot(0) == 2); // occupied first slot
    // Opened flag alone blocks even with an empty sequence, and
    // a non-first subtask does not block.
    Seq::ms_taskSequence[2].m_tasks[3] = MakeFake(2, 901);
    CHECK(Seq::GetAvailableSlot(0) == 2);
    for (int32 i = 32; i < 64; ++i)
        Seq::ms_bIsOpened[i] = true;
    CHECK(Seq::GetAvailableSlot(1) == -1); // mission half full
    CHECK(Seq::GetAvailableSlot(0) == 2);  // other half unaffected

    // Init: active reset, opened cleared, all 64 flushed.
    Seq::ms_iActiveSequence = 5;
    g_flushCalls = 0;
    g_deleteCalls = 0;
    Seq::Init();
    CHECK(Seq::ms_iActiveSequence == -1);
    CHECK(g_flushCalls == 64);
    CHECK(g_deleteCalls == 2);
    for (bool opened : Seq::ms_bIsOpened)
        CHECK(!opened);
    CHECK(Seq::ms_taskSequence[1].m_tasks[0] == nullptr);
    CHECK(Seq::GetAvailableSlot(0) == 0);
    CHECK(Seq::GetAvailableSlot(1) == 32);

    // CleanUpForShutdown: same, but active sequence kept.
    Seq::ms_iActiveSequence = 7;
    Seq::ms_bIsOpened[40] = true;
    Seq::ms_taskSequence[40].m_tasks[0] = MakeFake(3, 902);
    g_flushCalls = 0;
    Seq::CleanUpForShutdown();
    CHECK(Seq::ms_iActiveSequence == 7); // quirk
    CHECK(g_flushCalls == 64);
    CHECK(!Seq::ms_bIsOpened[40]);
    CHECK(Seq::ms_taskSequence[40].m_tasks[0] == nullptr);
    Seq::ms_iActiveSequence = -1;

    // Save: script array (0x100) + opened (0x40) + 64*8 type
    // ints, Serialize after each present subtask's type.
    for (int32 i = 0; i < 0x100; ++i)
        stub_scriptSequenceTaskArray[i] = static_cast<uint8>(i);
    Seq::ms_bIsOpened[0] = true;
    Seq::ms_bIsOpened[63] = true;
    Seq::ms_taskSequence[0].m_tasks[0] = MakeFake(10, 900);
    Seq::ms_taskSequence[0].m_tasks[2] = MakeFake(11, 901);
    Seq::ms_taskSequence[63].m_tasks[7] = MakeFake(12, 902);
    g_saved.clear();
    g_serializeCalls = 0;
    Seq::Save();
    CHECK(g_saved.size() == 0x100 + 0x40 + 64 * 8 * 4);
    CHECK(std::memcmp(g_saved.data(), stub_scriptSequenceTaskArray,
                      0x100) == 0);
    CHECK(g_saved[0x100] == 1 && g_saved[0x101] == 0);
    CHECK(g_saved[0x100 + 63] == 1);
    auto savedType = [](int32 seq, int32 slot) {
        int32 value;
        std::memcpy(&value,
                    g_saved.data() + 0x140 + (seq * 8 + slot) * 4, 4);
        return value;
    };
    CHECK(savedType(0, 0) == 900);
    CHECK(savedType(0, 1) == -1);
    CHECK(savedType(0, 2) == 901);
    CHECK(savedType(1, 0) == -1);
    CHECK(savedType(63, 7) == 902);
    CHECK(g_serializeCalls == 3);
    CHECK(g_serializeOrder[0] == 10 && g_serializeOrder[1] == 11 &&
          g_serializeOrder[2] == 12);
    Seq::Init(); // deletes the three fakes, clears opened

    // Load: script array + opened restored; -1 keeps the old
    // subtask, a nullptr from CreateTask keeps it too, a real
    // task deletes and replaces the old one.
    CTask* oldKeptByMinusOne = MakeFake(20, 910);
    CTask* oldKeptByNull = MakeFake(21, 911);
    CTask* oldReplaced = MakeFake(22, 912);
    Seq::ms_taskSequence[0].m_tasks[0] = oldReplaced;
    Seq::ms_taskSequence[0].m_tasks[1] = oldKeptByMinusOne;
    Seq::ms_taskSequence[0].m_tasks[2] = oldKeptByNull;
    CTask* created = MakeFake(23, 900);
    g_createQueue[0] = created;
    g_createQueue[1] = nullptr;
    g_createQueueLen = 2;
    g_createCalls = 0;

    g_loadStream.assign(0x100 + 0x40 + 64 * 8 * 4, 0);
    for (int32 i = 0; i < 0x100; ++i)
        g_loadStream[i] = static_cast<uint8>(0xFF - i);
    g_loadStream[0x100 + 5] = 1;
    auto putType = [](int32 seq, int32 slot, int32 value) {
        std::memcpy(g_loadStream.data() + 0x140 +
                        (seq * 8 + slot) * 4,
                    &value, 4);
    };
    for (int32 seq = 0; seq < 64; ++seq)
        for (int32 slot = 0; slot < 8; ++slot)
            putType(seq, slot, -1);
    putType(0, 0, 900); // -> created, replaces oldReplaced
    putType(0, 2, 901); // -> nullptr, old kept
    g_loadPos = 0;
    g_deleteCalls = 0;
    Seq::Load();
    CHECK(g_loadPos == g_loadStream.size());
    CHECK(stub_scriptSequenceTaskArray[0] == 0xFF);
    CHECK(stub_scriptSequenceTaskArray[0xFF] == 0);
    CHECK(Seq::ms_bIsOpened[5] && !Seq::ms_bIsOpened[0]);
    CHECK(g_createCalls == 2); // -1 slots never call CreateTask
    CHECK(Seq::ms_taskSequence[0].m_tasks[0] == created);
    CHECK(g_deleteCalls == 1 && g_lastDeletedId == 22);
    CHECK(Seq::ms_taskSequence[0].m_tasks[1] == oldKeptByMinusOne);
    CHECK(Seq::ms_taskSequence[0].m_tasks[2] == oldKeptByNull);
    CHECK(FakeId(Seq::ms_taskSequence[0].m_tasks[1]) == 20);

    Seq::Init(); // clean up remaining fakes
    std::printf("test_task_sequences: all checks passed\n");
    return 0;
}
