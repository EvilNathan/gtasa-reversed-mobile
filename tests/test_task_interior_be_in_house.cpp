// Host tests for CTaskInteriorBeInHouse
// (source/game/Task/TaskInteriorBeInHouse.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), base / not-yet-reversed ones with weak inert
// stubs in collision_stubs.cpp are strong. No libc/libm/std::
// or vtable/typeinfo stubs for this class: rand/srand are
// real (seeds are searched for the roll bucket under test).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskInteriorBeInHouse.h"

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

Raw g_ped, g_group, g_interior, g_info;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
std::vector<int32> g_findTypes;
std::vector<uint8> g_findResults; // consumed in call order
void* g_findGroup = nullptr;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_findTypes.clear();
    g_findResults.clear();
    g_findGroup = nullptr;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
}
using Task = CTaskInteriorBeInHouse;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
InteriorGroup_c* Group() {
    return reinterpret_cast<InteriorGroup_c*>(g_group.b);
}
Interior_c* Interior() {
    return reinterpret_cast<Interior_c*>(g_interior.b);
}
InteriorInfo_t* Info() {
    return reinterpret_cast<InteriorInfo_t*>(g_info.b);
}
void SetPedType(int32 type) { Put<int32>(g_ped.b, 0x720, type); }

int32 RollOf(int raw) {
    return static_cast<int32>(static_cast<float>(raw & 0xFFFF) *
                              1.52587890625e-05f * 100.0f);
}
// Search a seed whose first percent roll is in [lo, hi] and
// whose second rand() has the given bit0 (-1: any), leaving
// rand() re-seeded so the code under test replays it. Also
// returns the duration a third rand() would produce.
struct SeedInfo {
    int roll;
    int32 thirdDuration;
};
SeedInfo SeedFor(int lo, int hi, int secondBit) {
    for (int seed = 1; seed < 1000000; ++seed) {
        std::srand(seed);
        const int roll = RollOf(std::rand());
        if (roll < lo || roll > hi)
            continue;
        const int bit = std::rand() & 1;
        if (secondBit >= 0 && bit != secondBit)
            continue;
        const int32 duration =
            static_cast<int32>(static_cast<float>(std::rand() &
                                                  0xFFFF) *
                               1.52587890625e-05f * 25000.0f) +
            5000;
        std::srand(seed);
        return {roll, duration};
    }
    assert(false);
    return {-1, -1};
}
bool TypesAre(std::vector<int32> expected) {
    return g_findTypes == expected;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
// Not defined in the repo yet (weak inert in collision_stubs):
// strong here.
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) uint8 StubFindInteriorInfo(
    void* group, int32 type, InteriorInfo_t** info,
    Interior_c** interior)
    asm("_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_t"
        "PP10Interior_c");
__attribute__((weak)) uint8 StubFindInteriorInfo(
    void* group, int32 type, InteriorInfo_t** info,
    Interior_c** interior) {
    g_findGroup = group;
    g_findTypes.push_back(type);
    assert(!g_findResults.empty());
    const uint8 result = g_findResults.front();
    g_findResults.erase(g_findResults.begin());
    // Mirrors the reversed FindInteriorInfo: both outputs are
    // written on success and on failure.
    *info = result ? Info() : nullptr;
    *interior = result ? Interior() : nullptr;
    return result;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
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
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimpleTask(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, int32, const void*) { return true; }
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType: clone copies only the group.
    ResetFakes();
    {
        Task* task = new Task(Group());
        assert(task->GetTaskType() == 1402);
        assert(task->m_pInteriorGroup == Group());
        assert(task->m_pCurrInterior == nullptr &&
               task->m_pCurrInteriorInfo == nullptr);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        task->m_pCurrInterior = Interior();
        task->m_pCurrInteriorInfo = Info();
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pInteriorGroup == Group());
        assert(clone->m_pCurrInterior == nullptr &&
               clone->m_pCurrInteriorInfo == nullptr);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x30);
        delete clone;
        delete task;
        assert(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }

    // ControlSubTask returns m_pSubTask, ped ignored.
    ResetFakes();
    {
        Task task(Group());
        assert(task.ControlSubTask(nullptr) == nullptr);
        CTask* sub = reinterpret_cast<CTask*>(g_info.b);
        task.m_pSubTask = sub;
        assert(task.ControlSubTask(Ped()) == sub);
    }

    // Ped types 7..16: threshold 0, the 3/4 search never runs;
    // type 1 found first, duration -1. Boundaries 7 and 16 in,
    // 6 and 17 out (threshold 90, roll < 90 searches 3/4).
    for (int32 pedType : {7, 16}) {
        ResetFakes();
        SetPedType(pedType);
        SeedFor(0, 89, -1);
        g_findResults = {1};
        Task task(Group());
        int32 duration = 12345;
        task.GetInfoForPedToUse(Ped(), &duration);
        assert(TypesAre({1}) && duration == -1);
        assert(task.m_pCurrInteriorInfo == Info() &&
               task.m_pCurrInterior == Interior());
        assert(g_findGroup == g_group.b);
    }
    for (int32 pedType : {6, 17}) {
        ResetFakes();
        SetPedType(pedType);
        SeedFor(0, 89, 1); // second rand odd: type 3 first
        g_findResults = {1};
        Task task(Group());
        int32 duration = 12345;
        task.GetInfoForPedToUse(Ped(), &duration);
        assert(TypesAre({3}) && duration == -1);
    }

    // Threshold 90 but roll >= 90: 3/4 search skipped.
    ResetFakes();
    SetPedType(0);
    SeedFor(90, 99, -1);
    g_findResults = {1};
    {
        Task task(Group());
        int32 duration = 12345;
        task.GetInfoForPedToUse(Ped(), &duration);
        assert(TypesAre({1}) && duration == -1);
    }

    // Second rand even: type 4 first, type 3 only if 4 fails.
    ResetFakes();
    SetPedType(0);
    SeedFor(0, 89, 0);
    g_findResults = {0, 1};
    {
        Task task(Group());
        int32 duration = 12345;
        task.GetInfoForPedToUse(Ped(), &duration);
        assert(TypesAre({4, 3}) && duration == -1);
        assert(task.m_pCurrInteriorInfo == Info());
    }
    // Second rand odd: type 3 first, type 4 only if 3 fails.
    ResetFakes();
    SetPedType(0);
    SeedFor(0, 89, 1);
    g_findResults = {0, 1};
    {
        Task task(Group());
        int32 duration = 12345;
        task.GetInfoForPedToUse(Ped(), &duration);
        assert(TypesAre({3, 4}) && duration == -1);
    }

    // 3/4 and first type 1 fail, type 5 found: duration is
    // 5000 + the third rand() scaled by 25000.
    ResetFakes();
    SetPedType(0);
    {
        const SeedInfo seed = SeedFor(0, 89, 1);
        g_findResults = {0, 0, 0, 1};
        Task task(Group());
        int32 duration = 12345;
        task.GetInfoForPedToUse(Ped(), &duration);
        assert(TypesAre({3, 4, 1, 5}));
        assert(duration == seed.thirdDuration);
        assert(duration >= 5000 && duration < 30000);
        assert(task.m_pCurrInteriorInfo == Info());
    }

    // Type 5 fails too: type 1 searched again, then type 2;
    // the type-5 duration is overwritten with -1.
    ResetFakes();
    SetPedType(0);
    SeedFor(0, 89, 1);
    g_findResults = {0, 0, 0, 0, 0, 0};
    {
        Task task(Group());
        task.m_pCurrInterior = Interior();
        task.m_pCurrInteriorInfo = Info();
        int32 duration = 12345;
        task.GetInfoForPedToUse(Ped(), &duration);
        assert(TypesAre({3, 4, 1, 5, 1, 2}));
        assert(duration == -1);
        assert(task.m_pCurrInteriorInfo == nullptr &&
               task.m_pCurrInterior == nullptr);
    }
    // Second type 1 succeeds: type 2 not searched.
    ResetFakes();
    SetPedType(7);
    SeedFor(0, 99, -1);
    g_findResults = {0, 0, 1};
    {
        Task task(Group());
        int32 duration = 12345;
        task.GetInfoForPedToUse(Ped(), &duration);
        assert(TypesAre({1, 5, 1}) && duration == -1);
        assert(task.m_pCurrInteriorInfo == Info());
    }

    // CreateFirstSubTask: UseInfo fields, doInstantly=1, tail
    // bytes untouched, ped flag qword unchanged.
    ResetFakes();
    SetPedType(7);
    Put<uint64>(g_ped.b, 0x58C, 0x100);
    SeedFor(0, 99, -1);
    g_findResults = {1};
    {
        Task task(Group());
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        assert(Get<void*>(sub, 0x18) == g_info.b);
        assert(Get<void*>(sub, 0x20) == g_interior.b);
        assert(Get<int32>(sub, 0x28) == -1);
        assert(Get<uint8>(sub, 0x2C) == 1);
        for (int i : {0x2D, 0x2E, 0x2F})
            assert(Get<uint8>(sub, i) == 0xAB);
        assert(Get<uint64>(g_ped.b, 0x58C) == 0x100);
        CTask::operator delete(sub);
    }

    // CreateNextSubTask: sets bit7 of ped+0x58C, doInstantly=0.
    ResetFakes();
    SetPedType(7);
    Put<uint64>(g_ped.b, 0x58C, 0x100);
    SeedFor(0, 99, -1);
    g_findResults = {1};
    {
        Task task(Group());
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub != nullptr);
        assert(Get<uint64>(g_ped.b, 0x58C) == 0x180);
        assert(Get<void*>(sub, 0x18) == g_info.b);
        assert(Get<void*>(sub, 0x20) == g_interior.b);
        assert(Get<int32>(sub, 0x28) == -1);
        assert(Get<uint8>(sub, 0x2C) == 0);
        CTask::operator delete(sub);
    }

    std::printf("test_task_interior_be_in_house: OK\n");
    return 0;
}
