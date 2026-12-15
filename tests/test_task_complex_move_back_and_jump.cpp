// Host tests for CTaskComplexMoveBackAndJump
// (source/game/Task/TaskComplexMoveBackAndJump.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), the rest are strong and live only here.
// No libc/libm/std:: stubs (malloc/free are the real
// ones); the inline subtask vtable is a weak extern in
// the .cpp and stays null here, so that vtable pointer
// reads as 0x10. The base-class typeinfo is provided like
// the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexMoveBackAndJump.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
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

Raw g_ped, g_sub;
void* g_subVtable[16];
int g_subType = 411;

int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_taskDeleteCalls = 0;
int g_runAnimCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimId = -1;
int32 g_runAnimTaskType = -1;
float g_runAnimBlend = 0.0f;
const char* g_runAnimName = nullptr;
bool g_runAnimArg6 = true;
int g_jumpCalls = 0;
int32 g_jumpArg = -1;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
std::vector<char> g_save;

void ResetFakes() {
    g_subType = 411;
    g_allocSizes.clear();
    g_taskDeleteCalls = 0;
    g_runAnimCalls = 0;
    g_runAnimGroup = g_runAnimId = g_runAnimTaskType = -1;
    g_runAnimBlend = 0.0f;
    g_runAnimName = nullptr;
    g_runAnimArg6 = true;
    g_jumpCalls = 0;
    g_jumpArg = -1;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = -1;
    g_save.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexMoveBackAndJump;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}

// Pins Serialize's repeated virtual GetTaskType calls:
// each call returns the next value.
struct OddTypeTask : Task {
    mutable int calls = 0;
    int32 GetTaskType() const override {
        return 999 - calls++;
    }
};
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
__attribute__((weak)) void StubJumpCtor(void* self, int32 arg)
    asm("_ZN16CTaskComplexJumpC1Ei");
__attribute__((weak)) void StubJumpCtor(void* self, int32 arg) {
    ++g_jumpCalls;
    g_jumpArg = arg;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubTaskComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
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
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubRunAnimCtor(void* self, int32 group, int32 animId,
                     float blend, int32 taskType,
                     const char* name, bool arg6)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void StubRunAnimCtor(void* self, int32 group, int32 animId,
                     float blend, int32 taskType,
                     const char* name, bool arg6) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimId = animId;
    g_runAnimBlend = blend;
    g_runAnimTaskType = taskType;
    g_runAnimName = name;
    g_runAnimArg6 = arg6;
    Put<void*>(self, 0x8, nullptr);
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / deleting dtor.
    ResetFakes();
    {
        Task* task = new Task();
        assert(task->GetTaskType() == 511);
        assert(task->m_pSubTask == nullptr &&
               task->m_pParent == nullptr);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x18);

        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task && clone->GetTaskType() == 511);
        assert(clone->m_pSubTask == nullptr);
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[1] == 0x18);
        delete clone;
        delete task;
        assert(g_taskDeleteCalls == 2);
    }

    // CreateFirstSubTask (411 direct) + CreateSubTask.
    ResetFakes();
    {
        Task task;
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub != nullptr && g_allocSizes.back() == 0x30);
        assert(g_runAnimCalls == 1);
        assert(g_runAnimGroup == 0 && g_runAnimId == 38);
        assert(g_runAnimBlend == 4.0f);
        assert(g_runAnimTaskType == 411);
        assert(g_runAnimName != nullptr &&
               std::strcmp(g_runAnimName, "HitWall") == 0);
        assert(g_runAnimArg6 == false);
        // Weak HitWall vtable is null on host: +0x10.
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        std::free(sub);

        sub = task.CreateSubTask(411); // same construction
        assert(sub != nullptr && g_allocSizes.back() == 0x30);
        assert(g_runAnimCalls == 2);
        std::free(sub);

        sub = task.CreateSubTask(211); // CTaskComplexJump(0)
        assert(sub != nullptr && g_allocSizes.back() == 0x20);
        assert(g_jumpCalls == 1 && g_jumpArg == 0);
        std::free(sub);

        assert(task.CreateSubTask(511) == nullptr);
        assert(task.CreateSubTask(1302) == nullptr);
        assert(task.CreateSubTask(0) == nullptr);
        assert(task.CreateSubTask(-1) == nullptr);
    }

    // CreateNextSubTask chain + ControlSubTask.
    ResetFakes();
    {
        Task task;
        assert(task.ControlSubTask(Ped()) == nullptr);
        SetSub(&task);
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        g_subType = 411; // HitWall -> Jump, built directly
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub != nullptr && g_allocSizes.back() == 0x20);
        assert(g_jumpCalls == 1 && g_jumpArg == 0);
        std::free(sub);
        g_subType = 211;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        g_subType = 511;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        assert(g_jumpCalls == 1);
    }

    // Serialize: only the type, fence honoured.
    ResetFakes();
    {
        Task task;
        task.Serialize();
        assert(g_fenceCalls == 0 && g_serializeErrors == 0);
        assert(g_save.size() == sizeof(int32));
        int32 saved;
        std::memcpy(&saved, g_save.data(), sizeof(saved));
        assert(saved == 511);

        g_save.clear();
        useDataFence = 1;
        task.Serialize();
        assert(g_fenceCalls == 1 && g_serializeErrors == 0);
        assert(g_save.size() == sizeof(int32));
        useDataFence = 0;
    }
    ResetFakes();
    {
        // Virtual GetTaskType is called three times on the
        // error path: saved value, compare, error argument.
        OddTypeTask task;
        task.Serialize();
        int32 saved;
        std::memcpy(&saved, g_save.data(), sizeof(saved));
        assert(saved == 999);
        assert(task.calls == 3);
        assert(g_serializeErrors == 1);
        assert(g_errorExpected == 511 && g_errorActual == 997);
    }

    std::printf("all tests passed\n");
    return 0;
}
