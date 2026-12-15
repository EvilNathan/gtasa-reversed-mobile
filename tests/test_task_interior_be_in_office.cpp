// Host tests for CTaskInteriorBeInOffice
// (source/game/Task/TaskInteriorBeInOffice.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// base / not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: stubs and
// no vtable/typeinfo stub for this class (only the base
// CTaskComplex typeinfo, the pattern of the other task tests);
// the inline subtask's weak vtable reference resolves to null
// here, so its vptr is never asserted. rand/srand are real
// (seeds are searched for the roll bucket under test).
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

#include "game/Task/TaskInteriorBeInOffice.h"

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

Raw g_ped, g_group, g_interior, g_info, g_info2;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_complexCtorCalls = 0,
    g_complexDtorCalls = 0;
// Scripted FindInteriorInfo: each call pops one entry; a null
// info entry simulates "not found" (the real one nulls both
// out-params then, TERAMATI in Interior.cpp).
struct FindStep {
    void* info;
    void* interior;
};
std::vector<FindStep> g_findScript;
std::vector<int32> g_findTypes;
void* g_findGroup = nullptr;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_complexCtorCalls = g_complexDtorCalls = 0;
    g_findScript.clear();
    g_findTypes.clear();
    g_findGroup = nullptr;
    for (Raw* r : {&g_ped, &g_group, &g_interior, &g_info,
                   &g_info2})
        std::memset(r->b, 0, sizeof(r->b));
}
using Task = CTaskInteriorBeInOffice;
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
InteriorInfo_t* Info2() {
    return reinterpret_cast<InteriorInfo_t*>(g_info2.b);
}
void SetInfoType(Raw& raw, uint8 type) {
    Put<uint8>(raw.b, 0x0, type);
}
// Find a seed whose first percent roll lands in the wanted
// bucket; also returns the duration the following roll (or the
// single type-7 roll) must produce. Leaves rand reseeded so
// the code under test replays the same sequence.
int32 SeedFor(bool percentAbove20, bool type7Path) {
    for (unsigned seed = 1; seed < 100000; ++seed) {
        std::srand(seed);
        float frac = static_cast<float>(std::rand() & 0xFFFF) *
                     1.52587890625e-05f;
        int32 expected;
        if (type7Path) {
            expected = static_cast<int32>(5000.0f * frac) + 5000;
        } else if (static_cast<int32>(frac * 100.0f) > 20) {
            if (!percentAbove20)
                continue;
            expected = -1;
        } else {
            if (percentAbove20)
                continue;
            float frac2 = static_cast<float>(std::rand() & 0xFFFF) *
                          1.52587890625e-05f;
            expected =
                static_cast<int32>(25000.0f * frac2) + 5000;
        }
        std::srand(seed);
        return expected;
    }
    assert(false);
    return -1;
}
void CheckSubTask(CTask* sub, void* info, void* interior,
                  int32 duration, uint8 doInstantly) {
    assert(sub != nullptr);
    assert(Get<void*>(sub, 0x18) == info);
    assert(Get<void*>(sub, 0x20) == interior);
    assert(Get<int32>(sub, 0x28) == duration);
    assert(Get<uint8>(sub, 0x2C) == doInstantly);
    for (int i : {0x2D, 0x2E, 0x2F})
        assert(Get<uint8>(sub, i) == 0xAB); // pad untouched
    std::free(sub); // raw inline allocation, never delete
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
__attribute__((weak)) uint8 StubFindInteriorInfo(void* group,
                                                 int32 type,
                                                 void** info,
                                                 void** interior)
    asm("_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_t"
        "PP10Interior_c");
__attribute__((weak)) uint8 StubFindInteriorInfo(void* group,
                                                 int32 type,
                                                 void** info,
                                                 void** interior) {
    g_findGroup = group;
    g_findTypes.push_back(type);
    assert(!g_findScript.empty());
    FindStep step = g_findScript.front();
    g_findScript.erase(g_findScript.begin());
    *info = step.info;
    *interior = step.interior;
    return step.info != nullptr;
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / ControlSubTask / dtor.
    ResetFakes();
    {
        Task* task = new Task(Group());
        assert(task->GetTaskType() == 1403);
        assert(task->m_pInteriorGroup == Group());
        assert(task->m_pCurrInterior == nullptr);
        assert(task->m_pCurrInteriorInfo == nullptr);
        assert(task->m_pSubTask == nullptr);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x30);
        assert(g_complexCtorCalls == 1);
        // Clone copies only the group (curr pointers reset).
        task->m_pCurrInterior = Interior();
        task->m_pCurrInteriorInfo = Info();
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pInteriorGroup == Group());
        assert(clone->m_pCurrInterior == nullptr);
        assert(clone->m_pCurrInteriorInfo == nullptr);
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[1] == 0x30);
        task->m_pSubTask = clone;
        assert(task->ControlSubTask(Ped()) == clone);
        delete clone;
        delete task;
        assert(g_deleteCalls == 2);
        assert(g_complexDtorCalls == 2);
    }

    // CreateFirstSubTask: no current info -> type 6 search,
    // percent <= 20 -> 5000..29999 duration, doInstantly 1,
    // ped flag qword untouched.
    ResetFakes();
    {
        SetInfoType(g_info, 6);
        g_findScript = {{g_info.b, g_interior.b}};
        int32 expected = SeedFor(false, false);
        Task task(Group());
        Put<uint64>(g_ped.b, 0x58C, 0x1234);
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(g_findTypes == std::vector<int32>{6});
        assert(g_findGroup == g_group.b);
        assert(task.m_pCurrInteriorInfo == Info());
        assert(task.m_pCurrInterior == Interior());
        assert(Get<uint64>(g_ped.b, 0x58C) == 0x1234);
        CheckSubTask(sub, g_info.b, g_interior.b, expected, 1);
    }

    // CreateNextSubTask: percent > 20 -> duration -1 (single
    // roll), doInstantly 0, ped+0x58C bit7 set, other bits kept.
    ResetFakes();
    {
        SetInfoType(g_info, 6);
        g_findScript = {{g_info.b, g_interior.b}};
        int32 expected = SeedFor(true, false);
        assert(expected == -1);
        Task task(Group());
        Put<uint64>(g_ped.b, 0x58C, 0x100);
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(g_findTypes == std::vector<int32>{6});
        assert(Get<uint64>(g_ped.b, 0x58C) == 0x180);
        CheckSubTask(sub, g_info.b, g_interior.b, -1, 0);
    }

    // Current info type 6 -> type 7 search, 5000..9999 duration.
    ResetFakes();
    {
        SetInfoType(g_info, 6);
        SetInfoType(g_info2, 7);
        g_findScript = {{g_info2.b, g_interior.b}};
        int32 expected = SeedFor(false, true);
        Task task(Group());
        task.m_pCurrInteriorInfo = Info();
        task.m_pCurrInterior = Interior();
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(g_findTypes == std::vector<int32>{7});
        assert(task.m_pCurrInteriorInfo == Info2());
        CheckSubTask(sub, g_info2.b, g_interior.b, expected, 0);
    }

    // Type-7 search fails -> falls into the type-6 loop; the
    // duration is re-rolled there (percent > 20 -> -1).
    ResetFakes();
    {
        SetInfoType(g_info, 6);
        g_findScript = {{nullptr, nullptr},
                        {g_info2.b, g_interior.b}};
        // First rand is the type-7 duration roll; search a seed
        // whose second roll is a >20 percent.
        unsigned seed = 1;
        for (;; ++seed) {
            std::srand(seed);
            (void)std::rand();
            float frac = static_cast<float>(std::rand() & 0xFFFF) *
                         1.52587890625e-05f;
            if (static_cast<int32>(frac * 100.0f) > 20)
                break;
        }
        std::srand(seed);
        Task task(Group());
        task.m_pCurrInteriorInfo = Info();
        int32 duration = 12345;
        task.GetInfoForPedToUse(&duration);
        assert(g_findTypes == (std::vector<int32>{7, 6}));
        assert(duration == -1);
        assert(task.m_pCurrInteriorInfo == Info2());
    }

    // Retry loop: type 6 not found twice, then found; duration
    // comes from the last iteration only.
    ResetFakes();
    {
        g_findScript = {{nullptr, nullptr},
                        {nullptr, nullptr},
                        {g_info.b, g_interior.b}};
        int32 expected = SeedFor(false, false);
        // SeedFor leaves the sequence at its start; the two
        // failed iterations consume rolls first, so just pin
        // the range and the search pattern here.
        (void)expected;
        Task task(Group());
        int32 duration = 0;
        task.GetInfoForPedToUse(&duration);
        assert(g_findTypes == (std::vector<int32>{6, 6, 6}));
        assert(duration == -1 ||
               (duration >= 5000 && duration < 30000));
        assert(task.m_pCurrInteriorInfo == Info());
    }

    // Current info of another type -> type 6 search (not 7).
    ResetFakes();
    {
        SetInfoType(g_info, 7);
        SetInfoType(g_info2, 6);
        g_findScript = {{g_info2.b, g_interior.b}};
        int32 expected = SeedFor(false, false);
        Task task(Group());
        task.m_pCurrInteriorInfo = Info();
        int32 duration = 0;
        task.GetInfoForPedToUse(&duration);
        assert(g_findTypes == std::vector<int32>{6});
        assert(duration == expected);
        assert(task.m_pCurrInteriorInfo == Info2());
    }

    std::printf("test_task_interior_be_in_office: OK\n");
    return 0;
}
