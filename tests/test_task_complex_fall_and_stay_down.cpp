// Host tests for CTaskComplexFallAndStayDown
// (source/game/Task/TaskComplexFallAndStayDown.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front), the rest are strong and live
// only here. No libc/libm/std:: stubs (malloc/free are the real
// ones); the subtask vtable is a weak extern in the .cpp and
// stays null here, so that vtable pointer reads as 0x10. The
// base-class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexFallAndStayDown.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_ped, g_sub;
void* g_subVtable[16];
int g_subType = 207;
int g_subTypeCalls = 0;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
void* g_subAbortPed = nullptr;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_subType = 207;
    g_subTypeCalls = 0;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = nullptr;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexFallAndStayDown;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
void CheckFall(CTask* sub, int32 animID, int32 animGroup) {
    assert(sub != nullptr);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10))); // weak vt
    assert(Get<uint8>(sub, 0x10) == 0);
    assert(Get<uint8>(sub, 0x11) == 0xAB); // untouched (quirk)
    assert(Get<int32>(sub, 0x14) == animID);
    assert(Get<int32>(sub, 0x18) == animGroup);
    assert(Get<uint8>(sub, 0x1C) == 0xAB); // untouched (quirk)
    assert(Get<void*>(sub, 0x20) == nullptr);
    assert(Get<int32>(sub, 0x28) == 99999999);
    assert(Get<int32>(sub, 0x2C) == 99999999);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    // Ctors / Clone / GetTaskType.
    ResetFakes();
    {
        Task* task = new Task(static_cast<AnimationId>(30),
                              static_cast<AssocGroupId>(7));
        assert(task->GetTaskType() == 209);
        assert(task->m_animID == 30 && task->m_animGroup == 7);
        assert(task->m_pSubTask == nullptr && task->m_pParent == nullptr);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_animID == 30 && clone->m_animGroup == 7);
        assert(clone->m_pSubTask == nullptr);
        delete clone;
        delete task;
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[0] == 0x20 && g_allocSizes[1] == 0x20);
    }
    ResetFakes();
    for (int32 dir = 0; dir <= 3; ++dir) {
        Task* task = new Task(dir);
        assert(task->m_animID == 24 + dir);
        assert(task->m_animGroup == 0);
        delete task;
    }
    ResetFakes();
    for (int32 dir : {4, -1, 100}) {
        // m_animID untouched: poisoned allocation shows through.
        Task* task = new Task(dir);
        assert(Get<uint8>(task, 0x18) == 0xAB);
        assert(task->m_animGroup == 0);
        delete task;
    }

    // CreateFirstSubTask / CreateSubTask / CreateNextSubTask /
    // ControlSubTask.
    ResetFakes();
    {
        Task* task = new Task(static_cast<AnimationId>(30),
                              static_cast<AssocGroupId>(7));
        CTask* sub = task->CreateFirstSubTask(Ped());
        CheckFall(sub, 30, 7);
        assert(g_allocSizes.back() == 0x30);
        assert(g_taskSimpleCtorCalls == 1);
        std::free(sub);

        sub = task->CreateSubTask(207);
        CheckFall(sub, 30, 7);
        std::free(sub);
        assert(task->CreateSubTask(205) == nullptr);
        assert(task->CreateSubTask(209) == nullptr);
        assert(task->CreateSubTask(0) == nullptr);

        assert(task->ControlSubTask(Ped()) == nullptr);
        SetSub(task);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        // CreateNextSubTask: always nullptr, but still queries
        // the subtask type (quirk), whatever it is.
        for (int32 type : {207, 205, 0}) {
            g_subType = type;
            g_subTypeCalls = 0;
            assert(task->CreateNextSubTask(Ped()) == nullptr);
            assert(g_subTypeCalls == 1);
        }
        delete task;
    }

    // MakeAbortable.
    ResetFakes();
    {
        const CEvent* event =
            reinterpret_cast<const CEvent*>(std::size_t(0x1234));
        Task* task = new Task(0);
        SetSub(task);
        // Priority 2: straight to subtask, no type query, even
        // when the subtask is a Fall.
        g_subType = 207;
        g_subAbort = true;
        assert(task->MakeAbortable(Ped(), 2, event));
        assert(g_subTypeCalls == 0);
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 2);
        assert(g_subAbortPed == g_ped.b && g_subAbortEvent == event);
        g_subAbort = false;
        assert(!task->MakeAbortable(Ped(), 2, event));
        // Priority 1: Fall subtask refuses outright.
        g_subAbortCalls = 0;
        assert(!task->MakeAbortable(Ped(), 1, event));
        assert(g_subAbortCalls == 0);
        // Priority 1, non-Fall: subtask result returned.
        g_subType = 205;
        g_subAbort = true;
        assert(task->MakeAbortable(Ped(), 1, event));
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
        g_subAbort = false;
        assert(!task->MakeAbortable(Ped(), 1, event));
        // Other priorities: Fall refuses outright.
        g_subType = 207;
        g_subAbortCalls = 0;
        assert(!task->MakeAbortable(Ped(), 0, event));
        assert(g_subAbortCalls == 0);
        // Other priorities, non-Fall: subtask aborted but the
        // result is discarded and false returned (quirk).
        g_subType = 205;
        g_subAbort = true;
        assert(!task->MakeAbortable(Ped(), 3, event));
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 3);
        assert(!task->MakeAbortable(Ped(), -1, event));
        assert(g_subAbortCalls == 2 && g_subAbortPriority == -1);
        delete task;
    }

    // Serialize / CreateTask round trip.
    ResetFakes();
    {
        Task* task = new Task(static_cast<AnimationId>(30),
                              static_cast<AssocGroupId>(7));
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 3);
        assert(g_save.size() == 12);
        int32 saved[3];
        std::memcpy(saved, g_save.data(), sizeof(saved));
        assert(saved[0] == 209 && saved[1] == 30 && saved[2] == 7);
        assert(g_serializeErrors == 0);
        delete task;

        const uint16 fence = 0;
        PushLoad(fence);
        PushLoad<int32>(26);
        PushLoad(fence);
        PushLoad<int32>(9);
        CTask* created = Task::CreateTask();
        Task* createdTask = static_cast<Task*>(created);
        assert(createdTask->m_animID == 26);
        assert(createdTask->m_animGroup == 9);
        delete created;
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
