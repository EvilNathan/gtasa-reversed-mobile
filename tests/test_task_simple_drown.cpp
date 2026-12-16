// Host tests for CTaskSimpleDrown
// (source/game/Task/TaskSimpleDrown.cpp). Recording fakes
// for every external; stubs for already-reversed symbols
// (CTaskSimpleDie base, CPed::SetPedState, CStats::
// IncrementStat, game storage save) are weak (attribute in
// front, out-of-line) and the base stubs mimic the reversed
// bodies, so the assertions also hold if the real bodies
// win at link time. Base symbols with weak-inert entries in
// tests/collision_stubs.cpp are strong here. No
// libc/libm/std::/global new/delete stubs; only the base
// class typeinfo storage is provided, like the other task
// tests. No vptr assertions. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleDrown.h"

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

Raw g_ped, g_otherPed;
void* g_playerPed = nullptr; // FindPlayerPed result
std::vector<int> g_order;    // external call order codes
std::vector<int32> g_setPedStates;
std::vector<int32> g_findPlayerArgs;
std::vector<uint16> g_statIds;
std::vector<float> g_statValues;
std::vector<char> g_save;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int32 g_lastErrorExpected = -1;
int32 g_lastErrorActual = -1;
int g_dieProcessCalls = 0;
bool g_firstTimeAtDieCall = true;
bool g_dieProcessResult = true; // proves the discard quirk
std::vector<std::size_t> g_allocSizes;
constexpr uint64 kPending = uint64(1) << 37;

void Reset() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    g_playerPed = g_otherPed.b;
    g_order.clear();
    g_setPedStates.clear();
    g_findPlayerArgs.clear();
    g_statIds.clear();
    g_statValues.clear();
    g_save.clear();
    g_fenceCalls = g_serializeErrors = 0;
    g_lastErrorExpected = g_lastErrorActual = -1;
    g_dieProcessCalls = 0;
    g_firstTimeAtDieCall = true;
    g_dieProcessResult = true;
    g_allocSizes.clear();
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_save.data() + index * sizeof(int32),
                sizeof(value));
    return value;
}
// Finished+sent state: the reversed CTaskSimpleDie::
// ProcessPed then only sets the ped pending bit, which the
// weak stub below mimics.
void MarkFinishedSent(CTaskSimpleDrown& task) {
    task.m_bIsFinished = 1;
    task.m_bSentDeathEvent = 1;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char dieTypeInfo[32] asm("_ZTI14CTaskSimpleDie");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// CTaskSimpleDie base ctor, mimicking the reversed body.
__attribute__((weak)) void StubDieCtor(void* self, int32 group,
                                       int32 anim, float blend,
                                       float speed)
    asm("_ZN14CTaskSimpleDieC2E12AssocGroupId11AnimationIdff");
__attribute__((weak)) void StubDieCtor(void* self, int32 group,
                                       int32 anim, float blend,
                                       float speed) {
    Put<void*>(self, 0x8, nullptr); // m_pParent
    Put<int32>(self, 0x10, group);
    Put<int32>(self, 0x14, anim);
    Put<void*>(self, 0x18, nullptr);
    Put<int32>(self, 0x20, 0);
    Put<float>(self, 0x24, blend);
    Put<float>(self, 0x28, speed);
    Put<uint8>(self, 0x2C,
               static_cast<uint8>(Get<uint8>(self, 0x2C) & 0xFC));
    Put<void*>(self, 0x30, nullptr);
}
__attribute__((weak)) void StubDieDtor(void*)
    asm("_ZN14CTaskSimpleDieD2Ev");
__attribute__((weak)) void StubDieDtor(void*) {}
// Mimics the finished+sent path of the reversed body (sets
// the ped pending bit); returns true so the test can prove
// CTaskSimpleDrown::ProcessPed discards the result.
__attribute__((weak)) bool StubDieProcess(void* self, void* ped)
    asm("_ZN14CTaskSimpleDie10ProcessPedEP4CPed");
__attribute__((weak)) bool StubDieProcess(void* self, void* ped) {
    ++g_dieProcessCalls;
    g_firstTimeAtDieCall = Get<uint8>(self, 0x38) != 0;
    Put<uint64>(ped, 0x58C, Get<uint64>(ped, 0x58C) | kPending);
    return g_dieProcessResult;
}
// Mimics the reversed body for priority 0 / no event:
// clears the pending bit, refuses.
__attribute__((weak)) bool StubDieAbort(void*, void* ped, int32,
                                        const void*)
    asm("_ZN14CTaskSimpleDie13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubDieAbort(void*, void* ped, int32,
                                        const void*) {
    Put<uint64>(ped, 0x58C, Get<uint64>(ped, 0x58C) & ~kPending);
    return false;
}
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
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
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
class WrongType : public CTaskSimpleDrown {
public:
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor defaults: group 0, anim 140, blend 4.0, speed 0,
    // rest zeroed, m_bFirstTime set; inherited behaviour.
    Reset();
    useDataFence = 0;
    {
        CTaskSimpleDrown task;
        assert(task.GetTaskType() == 213);
        assert(task.IsSimpleTask());
        assert(task.GetSubTask() == nullptr);
        assert(task.m_pParent == nullptr);
        assert(task.m_animGroup == 0);
        assert(task.m_animID == 140);
        assert(task.m_pAnimHierarchy == nullptr);
        assert(task.m_flags == 0);
        assert(task.m_fBlendDelta == 4.0f);
        assert(task.m_fAnimSpeed == 0.0f);
        assert(!task.m_bIsFinished && !task.m_bSentDeathEvent);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bFirstTime);
    }

    // Clone: fresh 0x40 task, nothing carries over — not the
    // cleared m_bFirstTime, mutated fields or the parent.
    // Poisoned allocation shows the ctor leaves padding
    // 0x39..0x3F untouched and only masks bits 0-1 of 0x2C.
    Reset();
    {
        CTaskSimpleDrown task;
        task.m_pParent = reinterpret_cast<CTask*>(g_otherPed.b);
        task.m_animGroup = static_cast<AssocGroupId>(7);
        task.m_animID = static_cast<AnimationId>(187);
        task.m_flags = 9;
        task.m_fBlendDelta = 1.5f;
        task.m_fAnimSpeed = 2.5f;
        task.m_bIsFinished = 1;
        task.m_bSentDeathEvent = 1;
        task.m_bFirstTime = false;
        CTask* cloneBase = task.Clone();
        assert(cloneBase != nullptr);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x40);
        auto* clone = static_cast<CTaskSimpleDrown*>(cloneBase);
        assert(clone->GetTaskType() == 213);
        assert(clone->m_pParent == nullptr);
        assert(clone->m_animGroup == 0);
        assert(clone->m_animID == 140);
        assert(clone->m_pAnimHierarchy == nullptr);
        assert(clone->m_flags == 0);
        assert(clone->m_fBlendDelta == 4.0f);
        assert(clone->m_fAnimSpeed == 0.0f);
        assert(!clone->m_bIsFinished &&
               !clone->m_bSentDeathEvent);
        assert(Get<uint8>(clone, 0x2C) == 0xA8); // 0xAB & 0xFC
        assert(clone->m_pAnim == nullptr);
        assert(clone->m_bFirstTime);
        for (int i = 0x39; i < 0x40; ++i)
            assert(Get<uint8>(clone, i) == 0xAB);
        delete cloneBase; // D0 path
    }

    // ProcessPed first call, non-player ped: state 54, flag
    // bit 9 cleared (rest preserved), one FindPlayerPed(-1),
    // no stat, m_bFirstTime cleared before the base call,
    // base pending bit set, always returns false even when
    // the base result is true (fake). Call order pinned.
    Reset();
    {
        CTaskSimpleDrown task;
        MarkFinishedSent(task);
        Put<uint64>(g_ped.b, 0x584, ~uint64(0));
        assert(!task.ProcessPed(Ped()));
        assert(g_setPedStates.size() == 1 &&
               g_setPedStates[0] == 54);
        assert(Get<uint64>(g_ped.b, 0x584) == ~uint64(0x200));
        assert(g_findPlayerArgs.size() == 1 &&
               g_findPlayerArgs[0] == -1);
        assert(g_statIds.empty());
        assert(!task.m_bFirstTime);
        assert(g_dieProcessCalls == 0 ||
               !g_firstTimeAtDieCall);
        assert((Get<uint64>(g_ped.b, 0x58C) & kPending) != 0);
        const int expected[] = {1, 2};
        assert(g_order.size() == 2 &&
               std::memcmp(g_order.data(), expected,
                           sizeof(expected)) == 0);
        // MakeAbortable is inherited from CTaskSimpleDie.
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert((Get<uint64>(g_ped.b, 0x58C) & kPending) == 0);
    }

    // ProcessPed first call, player ped: stat 170 += 1.0f.
    Reset();
    g_playerPed = g_ped.b;
    {
        CTaskSimpleDrown task;
        MarkFinishedSent(task);
        Put<uint64>(g_ped.b, 0x584, 0x200 | 0x100);
        assert(!task.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) == 0x100);
        assert(g_statIds.size() == 1 && g_statIds[0] == 170);
        assert(g_statValues.size() == 1 &&
               g_statValues[0] == 1.0f);
        assert(!task.m_bFirstTime);
        const int expected[] = {1, 2, 3};
        assert(g_order.size() == 3 &&
               std::memcmp(g_order.data(), expected,
                           sizeof(expected)) == 0);
    }

    // ProcessPed later calls: no first-time side effects at
    // all, but the base still runs (pending bit set again).
    Reset();
    g_playerPed = g_ped.b;
    {
        CTaskSimpleDrown task;
        MarkFinishedSent(task);
        task.m_bFirstTime = false;
        Put<uint64>(g_ped.b, 0x584, ~uint64(0));
        assert(!task.ProcessPed(Ped()));
        assert(g_order.empty());
        assert(g_setPedStates.empty());
        assert(g_findPlayerArgs.empty());
        assert(g_statIds.empty());
        assert(Get<uint64>(g_ped.b, 0x584) == ~uint64(0));
        assert((Get<uint64>(g_ped.b, 0x58C) & kPending) != 0);
    }

    // Serialize: type only (m_bFirstTime never saved); fence
    // before the value.
    Reset();
    useDataFence = 1;
    {
        CTaskSimpleDrown task;
        task.m_bFirstTime = false;
        task.Serialize();
        assert(g_save.size() == sizeof(int32));
        assert(SavedInt(0) == 213);
        assert(g_fenceCalls == 1);
        assert(g_serializeErrors == 0);
    }
    Reset();
    useDataFence = 0;
    {
        CTaskSimpleDrown task;
        task.Serialize();
        assert(g_save.size() == sizeof(int32));
        assert(SavedInt(0) == 213);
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
        assert(g_lastErrorExpected == 213);
        assert(g_lastErrorActual == 999);
    }

    std::printf("test_task_simple_drown OK\n");
    return 0;
}
