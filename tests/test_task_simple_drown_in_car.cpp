// Host tests for CTaskSimpleDrownInCar
// (source/game/Task/TaskSimpleDrownInCar.cpp). Recording fakes
// for every external; stubs for already-reversed symbols
// (CPed::SetPedState, CStats::IncrementStat, CEventDeath,
// CEventGroup::Add, game storage save) are weak (attribute in
// front, out-of-line), base/unreversed symbols with weak-inert
// entries in tests/collision_stubs.cpp are strong here (same
// split as the sibling task tests). No libc/libm/std::/global
// new/delete stubs; only the base CTaskSimple typeinfo storage
// is provided. No vptr assertions. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleDrownInCar.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_ped, g_vehicle, g_intelligence, g_otherPed;
void* g_playerPed = nullptr; // FindPlayerPed result
std::vector<int> g_order;    // external call order codes
std::vector<int32> g_setPedStates;
std::vector<int32> g_findPlayerArgs;
std::vector<uint16> g_statIds;
std::vector<float> g_statValues;
std::vector<bool> g_eventDeathArgs;
void* g_eventDeathSelf = nullptr;
int g_eventDeathDtorCalls = 0;
void* g_eventGroupSelf = nullptr;
void* g_eventGroupEvent = nullptr;
bool g_eventGroupPersistent = true;
int g_eventGroupAddCalls = 0;
std::vector<char> g_save;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int32 g_lastErrorExpected = -1;
int32 g_lastErrorActual = -1;
int g_taskSimpleCtorCalls = 0;
int g_taskSimpleDtorCalls = 0;
std::vector<std::size_t> g_allocSizes;

void Reset() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    g_playerPed = g_otherPed.b;
    g_order.clear();
    g_setPedStates.clear();
    g_findPlayerArgs.clear();
    g_statIds.clear();
    g_statValues.clear();
    g_eventDeathArgs.clear();
    g_eventDeathSelf = nullptr;
    g_eventDeathDtorCalls = 0;
    g_eventGroupSelf = nullptr;
    g_eventGroupEvent = nullptr;
    g_eventGroupPersistent = true;
    g_eventGroupAddCalls = 0;
    g_save.clear();
    g_fenceCalls = g_serializeErrors = 0;
    g_lastErrorExpected = g_lastErrorActual = -1;
    g_taskSimpleCtorCalls = g_taskSimpleDtorCalls = 0;
    g_allocSizes.clear();
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_save.data() + index * sizeof(int32),
                sizeof(value));
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void*, int32 state) {
    g_order.push_back(1);
    g_setPedStates.push_back(state);
}
__attribute__((weak)) void StubIncrementStat(uint16 stat,
                                             float value)
    asm("_ZN6CStats13IncrementStatEtf");
__attribute__((weak)) void StubIncrementStat(uint16 stat,
                                             float value) {
    g_order.push_back(3);
    g_statIds.push_back(stat);
    g_statValues.push_back(value);
}
__attribute__((weak)) void StubEventDeathCtor(void* self,
                                              bool hasDrowned)
    asm("_ZN11CEventDeathC1Eb");
__attribute__((weak)) void StubEventDeathCtor(void* self,
                                              bool hasDrowned) {
    g_order.push_back(4);
    g_eventDeathSelf = self;
    g_eventDeathArgs.push_back(hasDrowned);
}
__attribute__((weak)) void StubEventDeathDtor(void*)
    asm("_ZN11CEventDeathD1Ev");
__attribute__((weak)) void StubEventDeathDtor(void*) {
    g_order.push_back(6);
    ++g_eventDeathDtorCalls;
}
__attribute__((weak)) void* StubEventGroupAdd(void* group,
                                              void* event,
                                              bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void* StubEventGroupAdd(void* group,
                                              void* event,
                                              bool persistent) {
    g_order.push_back(5);
    ++g_eventGroupAddCalls;
    g_eventGroupSelf = group;
    g_eventGroupEvent = event;
    g_eventGroupPersistent = persistent;
    return nullptr;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (weak-inert in collision_stubs.cpp) -----------
extern "C" {
void* StubFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 id) {
    g_order.push_back(2);
    g_findPlayerArgs.push_back(id);
    return g_playerPed;
}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_taskSimpleDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_lastErrorExpected = expected;
    g_lastErrorActual = actual;
}
} // extern "C"

namespace {
// Forces the Serialize type-mismatch path.
class WrongType : public CTaskSimpleDrownInCar {
public:
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / type / inherited simple-task behaviour.
    Reset();
    useDataFence = 0;
    {
        CTaskSimpleDrownInCar task;
        assert(g_taskSimpleCtorCalls == 1);
        assert(task.m_pParent == nullptr);
        assert(task.GetTaskType() == 216);
        assert(task.IsSimpleTask());
        assert(task.GetSubTask() == nullptr);
        // MakeAbortable always refuses, any priority/event.
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(!task.MakeAbortable(nullptr, 99, nullptr));
    }
    assert(g_taskSimpleDtorCalls == 1);

    // Clone: fresh 0x10 task, parent not carried over.
    Reset();
    {
        CTaskSimpleDrownInCar task;
        task.m_pParent = reinterpret_cast<CTask*>(g_otherPed.b);
        CTask* cloneBase = task.Clone();
        assert(cloneBase != nullptr);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x10);
        auto* clone =
            static_cast<CTaskSimpleDrownInCar*>(cloneBase);
        assert(clone->GetTaskType() == 216);
        assert(clone->m_pParent == nullptr);
        delete cloneBase; // D0 path
        assert(g_taskSimpleDtorCalls == 1);
    }

    // ProcessPed, non-player ped: state 54, flag bit 9 cleared
    // (rest preserved), FindPlayerPed(-1) twice, no stat,
    // vehicle byte untouched, death event added + destroyed,
    // returns true. Call order pinned.
    Reset();
    {
        CTaskSimpleDrownInCar task;
        Put<uint64>(g_ped.b, 0x584, ~uint64(0));
        Put<uint8>(g_vehicle.b, 0x5A, 0xFF);
        assert(task.ProcessPed(Ped()));
        assert(g_setPedStates.size() == 1 &&
               g_setPedStates[0] == 54);
        assert(Get<uint64>(g_ped.b, 0x584) == ~uint64(0x200));
        assert(g_findPlayerArgs.size() == 2 &&
               g_findPlayerArgs[0] == -1 &&
               g_findPlayerArgs[1] == -1);
        assert(g_statIds.empty());
        assert(Get<uint8>(g_vehicle.b, 0x5A) == 0xFF);
        assert(g_eventDeathArgs.size() == 1 &&
               g_eventDeathArgs[0]);
        assert(g_eventGroupAddCalls == 1);
        assert(g_eventGroupSelf == g_intelligence.b + 0xC8);
        assert(g_eventGroupEvent == g_eventDeathSelf);
        assert(!g_eventGroupPersistent);
        assert(g_eventDeathDtorCalls == 1);
        const int expected[] = {1, 2, 2, 4, 5, 6};
        assert(g_order.size() == 6 &&
               std::memcmp(g_order.data(), expected,
                           sizeof(expected)) == 0);
    }

    // ProcessPed, player ped: stat 170 += 1.0f, vehicle byte
    // becomes 0x48 | (old & 7) for several old values.
    const struct {
        uint8 oldByte;
        uint8 newByte;
    } cases[] = {{0xFF, 0x4F}, {0x05, 0x4D}, {0x80, 0x48},
                 {0x00, 0x48}, {0x37, 0x4F}};
    for (const auto& c : cases) {
        Reset();
        g_playerPed = g_ped.b;
        CTaskSimpleDrownInCar task;
        Put<uint64>(g_ped.b, 0x584, 0x200 | 0x100);
        Put<uint8>(g_vehicle.b, 0x5A, c.oldByte);
        assert(task.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) == 0x100);
        assert(g_statIds.size() == 1 && g_statIds[0] == 170);
        assert(g_statValues.size() == 1 &&
               g_statValues[0] == 1.0f);
        assert(Get<uint8>(g_vehicle.b, 0x5A) == c.newByte);
        assert(g_eventGroupAddCalls == 1);
        const int expected[] = {1, 2, 3, 2, 4, 5, 6};
        assert(g_order.size() == 7 &&
               std::memcmp(g_order.data(), expected,
                           sizeof(expected)) == 0);
    }

    // Serialize: type only; fence before the value.
    Reset();
    useDataFence = 1;
    {
        CTaskSimpleDrownInCar task;
        task.Serialize();
        assert(g_save.size() == sizeof(int32));
        assert(SavedInt(0) == 216);
        assert(g_fenceCalls == 1);
        assert(g_serializeErrors == 0);
    }
    Reset();
    useDataFence = 0;
    {
        CTaskSimpleDrownInCar task;
        task.Serialize();
        assert(g_save.size() == sizeof(int32));
        assert(SavedInt(0) == 216);
        assert(g_fenceCalls == 0);
    }
    // Serialize mismatch: value written, then error reported.
    Reset();
    {
        WrongType task;
        task.Serialize();
        assert(g_save.size() == sizeof(int32));
        assert(SavedInt(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_lastErrorExpected == 216);
        assert(g_lastErrorActual == 999);
    }

    std::printf("test_task_simple_drown_in_car OK\n");
    return 0;
}
