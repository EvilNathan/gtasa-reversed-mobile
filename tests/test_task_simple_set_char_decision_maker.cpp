// Host tests for CTaskSimpleSetCharDecisionMaker
// (source/game/Task/TaskSimpleSetCharDecisionMaker.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the still-unmapped
// AddDataFence/ClassSerializeError stubs are strong and live
// only here. No libc/libm/std::, global new/delete or
// vtable/typeinfo stubs: malloc/free are real, and the
// standalone build uses -fno-rtti (collision_stubs.cpp
// provides the weak _ZTI11CTaskSimple when linked through
// CMake). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleSetCharDecisionMaker.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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

Raw g_ped;
Raw g_intelligence;
std::size_t g_allocSizes[8];
int g_allocCount = 0;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_stopTimerCalls = 0;
int g_setDmCalls = 0;
void* g_setDmThis = nullptr;
int32 g_setDmArg = 0;
std::vector<char> g_saved;
std::string g_events; // 'F' fence, 'S' save, in call order
int g_serializeError[2] = {-1, -1};
int g_serializeErrorCalls = 0;

void ResetFakes() {
    g_allocCount = 0;
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_stopTimerCalls = 0;
    g_setDmCalls = 0;
    g_setDmThis = nullptr;
    g_setDmArg = 0;
    g_saved.clear();
    g_events.clear();
    g_serializeError[0] = g_serializeError[1] = -1;
    g_serializeErrorCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleSetCharDecisionMaker;
} // namespace

// --- global (data, not a vtable/typeinfo stub) ------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { g_events += 'F'; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    if (g_allocCount < 8)
        g_allocSizes[g_allocCount] = size;
    ++g_allocCount;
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
__attribute__((weak)) void StubTaskSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent, as CTask ctor
}
__attribute__((weak)) void StubTaskSimpleDtor(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubTaskSimpleDtor(void*) {
    ++g_baseDtorCalls;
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
__attribute__((weak)) void StubSetPedDecisionMakerType(void* self,
                                                       int32 type)
    asm("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
__attribute__((weak)) void StubSetPedDecisionMakerType(void* self,
                                                       int32 type) {
    ++g_setDmCalls;
    g_setDmThis = self;
    g_setDmArg = type;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    g_events += 'S';
    const char* p = static_cast<const char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
} // extern "C"

namespace {
// Serialize calls GetTaskType() virtually up to three times
// (quirk): this subclass returns a scripted sequence so the
// saved / compared / reported values can all differ.
struct ScriptedTypeTask : Task {
    mutable int calls = 0;
    int32 seq[3] = {271, 271, 271};
    ScriptedTypeTask() : Task(42) {}
    int32 GetTaskType() const override {
        return seq[calls < 3 ? calls++ : 2];
    }
};
} // namespace

int main() {
    // Ctor / GetTaskType / MakeAbortable / base slots. m_iDM
    // is stored raw, padding untouched (quirk).
    ResetFakes();
    useDataFence = 0;
    {
        Task* task = new Task(-2);
        assert(task->GetTaskType() == 271);
        assert(task->m_iDM == -2);
        assert(task->m_pParent == nullptr);
        assert(g_baseCtorCalls == 1);
        assert(g_allocCount == 1 && g_allocSizes[0] == 0x18);
        for (int i = 0x14; i < 0x18; ++i)
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        // Never abortable, whatever the arguments (quirk).
        for (int32 priority : {-1, 0, 1, 2, 99})
            assert(!task->MakeAbortable(nullptr, priority, nullptr));
        assert(!task->MakeAbortable(Ped(), 0, nullptr));
        // Inherited base slots.
        assert(task->IsSimpleTask());
        assert(task->GetSubTask() == nullptr);
        assert(!task->SetPedPosition(Ped()));
        task->StopTimer(nullptr);
        assert(g_stopTimerCalls == 1);
        delete task; // D0: base dtor + CTask::operator delete
        assert(g_deleteCalls == 1 && g_baseDtorCalls == 1);
    }
    ResetFakes();
    {
        Task task(7);
        assert(task.m_iDM == 7);
        assert(g_baseCtorCalls == 1);
    }
    assert(g_baseDtorCalls == 1); // stack dtor = base only

    // ProcessPed: forwards m_iDM verbatim to the intelligence
    // at ped+0x538 and always returns true; a null
    // intelligence pointer is passed through unchecked
    // (quirk).
    for (int32 dm : {-2, -1, 0, 7, 19, INT32_MAX, INT32_MIN}) {
        ResetFakes();
        Task task(dm);
        assert(task.ProcessPed(Ped()));
        assert(g_setDmCalls == 1);
        assert(g_setDmThis == g_intelligence.b);
        assert(g_setDmArg == dm);
    }
    ResetFakes();
    {
        Task task(3);
        Put<void*>(g_ped.b, 0x538, nullptr);
        assert(task.ProcessPed(Ped())); // no null check (quirk)
        assert(g_setDmCalls == 1 && g_setDmThis == nullptr);
        assert(g_setDmArg == 3);
        // Virtual dispatch through the base interface.
        CTaskSimple* base = &task;
        Put<void*>(g_ped.b, 0x538, g_intelligence.b);
        assert(base->ProcessPed(Ped()));
        assert(g_setDmCalls == 2 && g_setDmArg == 3);
    }

    // Serialize, fence off: [271, m_iDM] as two int32 saves,
    // no fence, no error.
    ResetFakes();
    useDataFence = 0;
    {
        Task task(-1);
        task.Serialize();
        assert(g_events == "SS");
        assert(g_saved.size() == 8);
        assert(Get<int32>(g_saved.data(), 0) == 271);
        assert(Get<int32>(g_saved.data(), 4) == -1);
        assert(g_serializeErrorCalls == 0);
    }
    // Serialize, fence on (any nonzero byte, quirk): a fence
    // before each save.
    ResetFakes();
    useDataFence = 0xAB;
    {
        Task task(INT32_MIN);
        task.Serialize();
        assert(g_events == "FSFS");
        assert(g_saved.size() == 8);
        assert(Get<int32>(g_saved.data(), 0) == 271);
        assert(Get<int32>(g_saved.data(), 4) == INT32_MIN);
        assert(g_serializeErrorCalls == 0);
    }
    useDataFence = 0;

    // Serialize with an overriding GetTaskType (quirk): the
    // saved value is call 1, the compared value call 2, the
    // reported value call 3; on mismatch m_iDM is not saved.
    ResetFakes();
    {
        ScriptedTypeTask task;
        task.seq[0] = 271;
        task.seq[1] = 555;
        task.seq[2] = 777;
        task.Serialize();
        assert(task.calls == 3);
        assert(g_events == "S"); // only the type was saved
        assert(g_saved.size() == 4);
        assert(Get<int32>(g_saved.data(), 0) == 271);
        assert(g_serializeErrorCalls == 1);
        assert(g_serializeError[0] == 271);
        assert(g_serializeError[1] == 777); // third call's value
    }
    // Mismatch already on the saved value: still saved first,
    // then compared, then reported.
    ResetFakes();
    useDataFence = 1;
    {
        ScriptedTypeTask task;
        task.seq[0] = task.seq[1] = task.seq[2] = 999;
        task.Serialize();
        assert(task.calls == 3);
        assert(g_events == "FS");
        assert(Get<int32>(g_saved.data(), 0) == 999);
        assert(g_serializeErrorCalls == 1);
        assert(g_serializeError[0] == 271);
        assert(g_serializeError[1] == 999);
    }
    useDataFence = 0;
    // Matching override: exactly two GetTaskType calls.
    ResetFakes();
    {
        ScriptedTypeTask task;
        task.Serialize();
        assert(task.calls == 2);
        assert(g_events == "SS");
        assert(Get<int32>(g_saved.data(), 4) == 42);
        assert(g_serializeErrorCalls == 0);
    }

    // Clone: same m_iDM, fresh allocation of 0x18, pad poison
    // untouched.
    ResetFakes();
    {
        Task* task = new Task(19);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task && clone->m_iDM == 19);
        assert(clone->GetTaskType() == 271);
        assert(clone->m_pParent == nullptr);
        assert(g_allocCount == 2 && g_allocSizes[1] == 0x18);
        for (int i = 0x14; i < 0x18; ++i)
            assert(Get<uint8>(clone, i) == 0xAB);
        // Clone reads the current m_iDM, not the ctor argument.
        task->m_iDM = -7;
        Task* clone2 = static_cast<Task*>(task->Clone());
        assert(clone2->m_iDM == -7);
        // Virtual dispatch through the base interface.
        CTask* base = clone2;
        assert(base->GetTaskType() == 271);
        assert(!base->MakeAbortable(Ped(), 0, nullptr));
        delete clone2;
        delete clone;
        delete task;
        assert(g_deleteCalls == 3 && g_baseDtorCalls == 3);
        assert(g_baseCtorCalls == 3);
    }

    std::printf("test_task_simple_set_char_decision_maker: OK\n");
    return 0;
}
