// Host tests for CTaskInteriorShopKeeper
// (source/game/Task/TaskInteriorShopKeeper.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// base / not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: stubs and
// no vtable/typeinfo stub for this class (only the base
// CTaskComplex typeinfo, the pattern of the other task tests);
// the inline subtask's weak vtable reference resolves to null
// here, so its vptr is never asserted.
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

#include "game/Task/TaskInteriorShopKeeper.h"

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
int g_deleteCalls = 0, g_complexCtorCalls = 0,
    g_complexDtorCalls = 0;
// Scripted FindInteriorInfo: each call pops one entry.
struct FindStep {
    void* info;
    void* interior;
};
std::vector<FindStep> g_findScript;
std::vector<int32> g_findTypes;
void* g_findGroup = nullptr;
// Recorded CTaskSimpleRunAnim ctor call.
struct RunAnimCall {
    void* self;
    int32 group;
    int32 anim;
    float blend;
    bool loop;
};
std::vector<RunAnimCall> g_runAnimCalls;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_complexCtorCalls = g_complexDtorCalls = 0;
    g_findScript.clear();
    g_findTypes.clear();
    g_findGroup = nullptr;
    g_runAnimCalls.clear();
    for (Raw* r : {&g_ped, &g_group, &g_interior, &g_info})
        std::memset(r->b, 0, sizeof(r->b));
}
using Task = CTaskInteriorShopKeeper;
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
void CheckUseInfo(CTask* sub, void* info, void* interior,
                  uint8 doInstantly) {
    assert(sub != nullptr);
    assert(Get<void*>(sub, 0x18) == info);
    assert(Get<void*>(sub, 0x20) == interior);
    assert(Get<int32>(sub, 0x28) == 0); // duration always 0
    assert(Get<uint8>(sub, 0x2C) == doInstantly);
    for (int i : {0x2D, 0x2E, 0x2F})
        assert(Get<uint8>(sub, i) == 0xAB); // pad untouched
    std::free(sub); // raw inline allocation, never delete
}
void CheckPads(const void* task) {
    for (int i = 0x19; i < 0x20; ++i)
        assert(Get<uint8>(task, i) == 0xAB);
    for (int i = 0x29; i < 0x30; ++i)
        assert(Get<uint8>(task, i) == 0xAB);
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
// CTaskSimpleRunAnim ctor is not reversed yet (weak inert in
// collision_stubs.cpp): strong here.
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool loop)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool loop) {
    g_runAnimCalls.push_back({self, group, anim, blend, loop});
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / ControlSubTask / dtor.
    ResetFakes();
    {
        Task* task = new Task(Group(), 0);
        assert(task->GetTaskType() == 1405);
        assert(task->m_startServeAnim == 0);
        assert(task->m_pInteriorGroup == Group());
        assert(task->m_isSetup == 0);
        assert(task->m_pInteriorInfo == nullptr);
        assert(task->m_pInterior == nullptr);
        assert(task->m_pSubTask == nullptr);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x40);
        assert(g_complexCtorCalls == 1);
        CheckPads(task);
        // Clone copies group/isSetup/info/interior, resets
        // m_startServeAnim (quirk).
        task->m_startServeAnim = 1;
        task->m_isSetup = 1;
        task->m_pInteriorInfo = Info();
        task->m_pInterior = Interior();
        Put<uint8>(g_info.b, 0x1, 1); // beingUsed
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_startServeAnim == 0);
        assert(clone->m_pInteriorGroup == Group());
        assert(clone->m_isSetup == 1);
        assert(clone->m_pInteriorInfo == Info());
        assert(clone->m_pInterior == Interior());
        assert(clone->m_pSubTask == nullptr);
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[1] == 0x40);
        CheckPads(clone);
        task->m_startServeAnim = 0;
        task->m_pSubTask = clone;
        assert(task->ControlSubTask(Ped()) == clone);
        delete clone; // clears beingUsed
        assert(Get<uint8>(g_info.b, 0x1) == 0);
        Put<uint8>(g_info.b, 0x1, 1);
        delete task; // clears it again, info not nulled first
        assert(Get<uint8>(g_info.b, 0x1) == 0);
        assert(g_deleteCalls == 2);
        assert(g_complexDtorCalls == 2);
    }

    // Dtor with no info is safe.
    ResetFakes();
    {
        Task task(Group(), 1);
        assert(task.m_isSetup == 1);
    }
    assert(g_complexDtorCalls == 1);

    // CreateFirstSubTask, not setup, no info: type-10 search,
    // beingUsed set, m_isSetup flips, doInstantly 1.
    ResetFakes();
    {
        g_findScript = {{g_info.b, g_interior.b}};
        Task task(Group(), 0);
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(g_findTypes == std::vector<int32>{10});
        assert(g_findGroup == g_group.b);
        assert(task.m_pInteriorInfo == Info());
        assert(task.m_pInterior == Interior());
        assert(Get<uint8>(g_info.b, 0x1) == 1);
        assert(task.m_isSetup == 1);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x30);
        CheckUseInfo(sub, g_info.b, g_interior.b, 1);
    }

    // CreateFirstSubTask, already setup, info present: no
    // search, beingUsed set, doInstantly 0.
    ResetFakes();
    {
        Task task(Group(), 1);
        task.m_pInteriorInfo = Info();
        task.m_pInterior = Interior();
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(g_findTypes.empty());
        assert(Get<uint8>(g_info.b, 0x1) == 1);
        assert(task.m_isSetup == 1);
        CheckUseInfo(sub, g_info.b, g_interior.b, 0);
    }

    // CreateFirstSubTask, not setup, info present: no search,
    // m_isSetup flips, doInstantly 1. Any nonzero isSetup byte
    // counts as setup in the original (cbz), pinned next.
    ResetFakes();
    {
        Task task(Group(), 0);
        task.m_pInteriorInfo = Info();
        task.m_pInterior = Interior();
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(g_findTypes.empty());
        assert(task.m_isSetup == 1);
        CheckUseInfo(sub, g_info.b, g_interior.b, 1);

        Task task2(Group(), 0x7F);
        task2.m_pInteriorInfo = Info();
        task2.m_pInterior = Interior();
        CTask* sub2 = task2.CreateFirstSubTask(Ped());
        assert(task2.m_isSetup == 0x7F); // untouched
        CheckUseInfo(sub2, g_info.b, g_interior.b, 0);
    }

    // CreateNextSubTask: no search, no beingUsed write,
    // doInstantly 0 — even with a null info (quirk).
    ResetFakes();
    {
        Task task(Group(), 0);
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(g_findTypes.empty());
        assert(task.m_isSetup == 0); // untouched
        CheckUseInfo(sub, nullptr, nullptr, 0);

        task.m_pInteriorInfo = Info();
        task.m_pInterior = Interior();
        CTask* sub2 = task.CreateNextSubTask(Ped());
        assert(Get<uint8>(g_info.b, 0x1) == 0);
        CheckUseInfo(sub2, g_info.b, g_interior.b, 0);
    }

    // ControlSubTask with m_startServeAnim: flag cleared,
    // RunAnim subtask (86/327/4.0/no loop) returned; the next
    // call falls back to m_pSubTask.
    ResetFakes();
    {
        Task task(Group(), 1);
        task.m_startServeAnim = 1;
        CTask* sub = task.ControlSubTask(Ped());
        assert(task.m_startServeAnim == 0);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x30);
        assert(g_runAnimCalls.size() == 1);
        assert(g_runAnimCalls[0].self == sub);
        assert(g_runAnimCalls[0].group == 86);
        assert(g_runAnimCalls[0].anim == 327);
        assert(g_runAnimCalls[0].blend == 4.0f);
        assert(g_runAnimCalls[0].loop == false);
        std::free(sub); // raw inline allocation, never delete
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_runAnimCalls.size() == 1);
    }

    std::printf("test_task_interior_shop_keeper: OK\n");
    return 0;
}
