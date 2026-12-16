// Host tests for CTaskSimpleTogglePedThreatScanner
// (source/game/Task/TaskSimpleTogglePedThreatScanner.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), the base/unmapped ones with weak-inert
// entries in collision_stubs.cpp are strong. No
// libc/libm/std:: or global new/delete stubs: malloc/free
// are real. The base class typeinfo storage is provided
// like the other task tests; this class's own
// vtable/typeinfo come from the compiler. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleTogglePedThreatScanner.h"

#define CHECK(x) assert(x)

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

alignas(16) char g_pedBuf[0x600];
alignas(16) char g_intelligenceBuf[0x500];
CPed* Ped() { return reinterpret_cast<CPed*>(g_pedBuf); }

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0,
    g_baseDtorCalls = 0;
int g_fenceCalls = 0;
std::vector<char> g_save;
std::vector<char> g_load;
std::size_t g_loadPos = 0;
std::vector<int32> g_loadSizes;
int g_serializeErrorExpected = -1,
    g_serializeErrorActual = -1;

void ResetFakes() {
    std::memset(g_pedBuf, 0, sizeof(g_pedBuf));
    std::memset(g_intelligenceBuf, 0x5A,
                sizeof(g_intelligenceBuf));
    Put<void*>(g_pedBuf, 0x538, g_intelligenceBuf);
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_serializeErrorExpected = g_serializeErrorActual = -1;
}

using Task = CTaskSimpleTogglePedThreatScanner;

// Derived probe: pin the virtual GetTaskType dispatch in
// Serialize (saved id, check, and error argument).
struct TypeProbe : Task {
    mutable int calls = 0;
    int32 type = 1301;
    TypeProbe() : Task(true, false, true) {}
    int32 GetTaskType() const override {
        ++calls;
        return type;
    }
};
} // namespace

// --- globals --------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ----------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    g_loadSizes.push_back(size);
    CHECK(g_loadPos + static_cast<std::size_t>(size) <=
          g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) -------------------
extern "C" {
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
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / dtor. Tail padding
    // 0x13..0x17 untouched (quirk).
    ResetFakes();
    useDataFence = 0;
    {
        Task* task = new Task(true, false, true);
        CHECK(task->GetTaskType() == 1301);
        CHECK(task->m_bActivatedEverywhere);
        CHECK(!task->m_bActivatedInVehicle);
        CHECK(task->m_bActivatedDuringScriptCommands);
        CHECK(task->m_pParent == nullptr);
        for (int i = 0x13; i < 0x18; ++i)
            CHECK(Get<uint8>(task, i) == 0xAB);
        CHECK(g_baseCtorCalls == 1);
        CHECK(g_allocSizes.size() == 1 &&
              g_allocSizes[0] == 0x18);
        Task* clone = static_cast<Task*>(task->Clone());
        CHECK(clone != task);
        CHECK(clone->m_bActivatedEverywhere &&
              !clone->m_bActivatedInVehicle &&
              clone->m_bActivatedDuringScriptCommands);
        for (int i = 0x13; i < 0x18; ++i)
            CHECK(Get<uint8>(clone, i) == 0xAB);
        CHECK(g_allocSizes.size() == 2 &&
              g_allocSizes[1] == 0x18);
        delete clone;
        delete task;
        CHECK(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }

    // MakeAbortable: always false, nothing dereferenced
    // (null ped/event are safe here precisely because the
    // original ignores them).
    ResetFakes();
    {
        Task task(false, true, false);
        for (int32 priority : {0, 1, 2, 3, -1})
            CHECK(!task.MakeAbortable(nullptr, priority,
                                      nullptr));
    }

    // ProcessPed: writes all three bools into the
    // intelligence at +0x3E4..0x3E6, neighbours untouched,
    // always true. Every combination round-trips.
    for (int bits = 0; bits < 8; ++bits) {
        ResetFakes();
        Task task(bits & 1, bits & 2, bits & 4);
        CHECK(task.ProcessPed(Ped()));
        CHECK(Get<uint8>(g_intelligenceBuf, 0x3E3) == 0x5A);
        CHECK(Get<uint8>(g_intelligenceBuf, 0x3E4) ==
              ((bits & 1) ? 1 : 0));
        CHECK(Get<uint8>(g_intelligenceBuf, 0x3E5) ==
              ((bits & 2) ? 1 : 0));
        CHECK(Get<uint8>(g_intelligenceBuf, 0x3E6) ==
              ((bits & 4) ? 1 : 0));
        CHECK(Get<uint8>(g_intelligenceBuf, 0x3E7) == 0x5A);
    }

    // Serialize without fence: int32 type then 3 bools.
    ResetFakes();
    useDataFence = 0;
    {
        Task task(true, false, true);
        task.Serialize();
        CHECK(g_fenceCalls == 0);
        CHECK(g_save.size() == 7);
        int32 type;
        std::memcpy(&type, g_save.data(), 4);
        CHECK(type == 1301);
        CHECK(g_save[4] == 1 && g_save[5] == 0 &&
              g_save[6] == 1);
        CHECK(g_serializeErrorExpected == -1);
    }

    // Serialize with fence: one fence before the type and
    // one before each bool (4 total).
    ResetFakes();
    useDataFence = 1;
    {
        Task task(false, true, false);
        task.Serialize();
        CHECK(g_fenceCalls == 4);
        CHECK(g_save.size() == 7);
        CHECK(g_save[4] == 0 && g_save[5] == 1 &&
              g_save[6] == 0);
    }
    useDataFence = 0;

    // Serialize type mismatch (virtual dispatch): only
    // the id is written, error gets (1301, actual), and
    // GetTaskType is called 3 times.
    ResetFakes();
    {
        TypeProbe probe;
        probe.type = 999;
        probe.Serialize();
        CHECK(probe.calls == 3);
        CHECK(g_save.size() == 4);
        int32 type;
        std::memcpy(&type, g_save.data(), 4);
        CHECK(type == 999);
        CHECK(g_serializeErrorExpected == 1301);
        CHECK(g_serializeErrorActual == 999);
    }
    // Matching probe: 2 calls, bools written.
    ResetFakes();
    {
        TypeProbe probe;
        probe.Serialize();
        CHECK(probe.calls == 2);
        CHECK(g_save.size() == 7);
        CHECK(g_save[4] == 1 && g_save[5] == 0 &&
              g_save[6] == 1);
    }

    // CreateTask without fence: 3 one-byte loads in
    // member order, then construction.
    ResetFakes();
    useDataFence = 0;
    {
        g_load = {0, 1, 1};
        Task* task =
            static_cast<Task*>(Task::CreateTask());
        CHECK(g_loadSizes ==
              std::vector<int32>({1, 1, 1}));
        CHECK(!task->m_bActivatedEverywhere);
        CHECK(task->m_bActivatedInVehicle);
        CHECK(task->m_bActivatedDuringScriptCommands);
        CHECK(g_allocSizes.size() == 1 &&
              g_allocSizes[0] == 0x18);
        delete task;
        CHECK(g_deleteCalls == 1 && g_baseDtorCalls == 1);
    }

    // CreateTask with fence: a 2-byte fence load (with
    // UseDataFence temporarily cleared, restored after)
    // precedes each bool load.
    ResetFakes();
    useDataFence = 1;
    {
        g_load = {0x34, 0x12, 1, 0x34, 0x12, 0,
                  0x34, 0x12, 1};
        Task* task =
            static_cast<Task*>(Task::CreateTask());
        CHECK(g_loadSizes ==
              std::vector<int32>({2, 1, 2, 1, 2, 1}));
        CHECK(useDataFence == 1); // restored
        CHECK(task->m_bActivatedEverywhere);
        CHECK(!task->m_bActivatedInVehicle);
        CHECK(task->m_bActivatedDuringScriptCommands);
        delete task;
    }
    useDataFence = 0;

    std::printf("test_task_simple_toggle_ped_threat_scanner:"
                " all checks passed\n");
    return 0;
}
