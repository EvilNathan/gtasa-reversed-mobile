// Host tests for CTaskInteriorUseInfo
// (source/game/Task/TaskInteriorUseInfo.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition),
// base / not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: stubs and
// no vtable/typeinfo stub for this class (only the base
// CTaskComplex typeinfo, the pattern of the other task tests);
// the inline subtasks' weak vtable references resolve to null
// here, so their vptr is never asserted. Reversed != verified:
// these tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskInteriorUseInfo.h"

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

Raw g_ped, g_info, g_interior, g_group, g_otherPed, g_intel,
    g_entity;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_complexCtorCalls = 0,
    g_complexDtorCalls = 0, g_simpleCtorCalls = 0;
int g_standStillCalls = 0, g_standStillTime = -1;
bool g_standStillA = false, g_standStillB = false;
float g_standStillRadius = 0;
void* g_standStillSelf = nullptr;
int g_runAnimCalls = 0, g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimDelta = 0;
bool g_runAnimFlag = false;
void* g_runAnimSelf = nullptr;
int g_runTimedCalls = 0, g_runTimedGroup = -1,
    g_runTimedAnim = -1, g_runTimedDuration = -1;
float g_runTimedDelta = 0, g_runTimedSpeed = 0;
bool g_runTimedFlag = false;
int g_sequenceCtorCalls = 0, g_addTaskCalls = 0;
void *g_sequenceSelf = nullptr, *g_addTaskSelf = nullptr,
     *g_addTaskArg = nullptr;
int g_animsLoadedCalls = 0, g_animsLoadedArg = -1;
uint8 g_animsLoaded = 1;
void* g_animsLoadedSelf = nullptr;
int g_getPedCalls = 0, g_getPedIndex = -1;
void* g_getPedSelf = nullptr;
int g_sayCalls = 0, g_sayPhrase = -1;
void* g_sayPed = nullptr;
float g_sayVolume = 0;

// Fake subtask: vtable slots 5 (GetTaskType) and 7
// (MakeAbortable), task type stored at +0x10.
void* g_fakeVtable[16] = {};
int g_abortCalls = 0, g_abortPriority = -1;
void *g_abortPed = nullptr, *g_abortSelf = nullptr;
const void* g_abortEvent = nullptr;
bool g_abortResult = true;
int32 FakeGetTaskType(const void* self) {
    return Get<int32>(self, 0x10);
}
bool FakeMakeAbortable(void* self, void* ped, int32 priority,
                       const void* event) {
    ++g_abortCalls;
    g_abortSelf = self;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return g_abortResult;
}
Raw g_fakeSub, g_fakeOther;
CTask* MakeFake(Raw& raw, int32 type) {
    std::memset(raw.b, 0, sizeof(raw.b));
    Put<void*>(raw.b, 0, g_fakeVtable);
    Put<int32>(raw.b, 0x10, type);
    return reinterpret_cast<CTask*>(raw.b);
}

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_complexCtorCalls = g_complexDtorCalls = 0;
    g_simpleCtorCalls = 0;
    g_standStillCalls = 0;
    g_standStillTime = -1;
    g_standStillSelf = nullptr;
    g_runAnimCalls = 0;
    g_runAnimGroup = g_runAnimAnim = -1;
    g_runAnimSelf = nullptr;
    g_runTimedCalls = 0;
    g_runTimedGroup = g_runTimedAnim = g_runTimedDuration = -1;
    g_sequenceCtorCalls = g_addTaskCalls = 0;
    g_sequenceSelf = g_addTaskSelf = g_addTaskArg = nullptr;
    g_animsLoadedCalls = 0;
    g_animsLoadedArg = -1;
    g_animsLoaded = 1;
    g_animsLoadedSelf = nullptr;
    g_getPedCalls = 0;
    g_getPedIndex = -1;
    g_getPedSelf = nullptr;
    g_sayCalls = 0;
    g_sayPhrase = -1;
    g_sayPed = nullptr;
    g_abortCalls = 0;
    g_abortPriority = -1;
    g_abortPed = g_abortSelf = nullptr;
    g_abortEvent = nullptr;
    g_abortResult = true;
    for (Raw* r : {&g_ped, &g_info, &g_interior, &g_group,
                   &g_otherPed, &g_intel, &g_entity})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x180, g_entity.b); // sentinel
    Put<void*>(g_interior.b, 0x18, g_group.b);
    Put<void*>(g_otherPed.b, 0x538, g_intel.b);
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeGetTaskType);
    g_fakeVtable[7] =
        reinterpret_cast<void*>(&FakeMakeAbortable);
}
using Task = CTaskInteriorUseInfo;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
InteriorInfo_t* Info() {
    return reinterpret_cast<InteriorInfo_t*>(g_info.b);
}
Interior_c* Interior() {
    return reinterpret_cast<Interior_c*>(g_interior.b);
}
void SetInfo(uint8 type, bool withEntity) {
    Put<uint8>(g_info.b, 0x0, type);
    Put<uint8>(g_info.b, 0x1, 0);
    Put<void*>(g_info.b, 0x20, withEntity ? g_entity.b : nullptr);
}
// Task on the heap with a fake GoToInfo (1401) subtask.
Task* MakeTask(uint8 type, bool withEntity = true,
               uint8 doInstantly = 1, int32 duration = 7000) {
    SetInfo(type, withEntity);
    Task* task = new Task(Info(), Interior(), duration,
                          doInstantly);
    task->m_pSubTask = MakeFake(g_fakeSub, 1401);
    return task;
}
void FreeSub(CTask* sub) {
    // Inline subtasks are raw allocations: free, never delete
    // (their vtable is the weak null reference here).
    std::free(sub);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
// Not defined in the repo yet (weak inert in collision_stubs):
// strong here.
char interiorMan[64] asm("g_interiorMan");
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
__attribute__((weak)) uint8 StubAreAnimsLoaded(void* self,
                                                int32 arg)
    asm("_ZN17InteriorManager_c14AreAnimsLoadedEi");
__attribute__((weak)) uint8 StubAreAnimsLoaded(void* self,
                                                int32 arg) {
    ++g_animsLoadedCalls;
    g_animsLoadedSelf = self;
    g_animsLoadedArg = arg;
    return g_animsLoaded;
}
__attribute__((weak)) void* StubGetPed(void* self, int32 index)
    asm("_ZN15InteriorGroup_c6GetPedEi");
__attribute__((weak)) void* StubGetPed(void* self, int32 index) {
    ++g_getPedCalls;
    g_getPedSelf = self;
    g_getPedIndex = index;
    return g_otherPed.b;
}
__attribute__((weak)) void StubSay(void* ped, uint16 phrase,
                                   uint32, float volume, uint8,
                                   uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 phrase,
                                   uint32, float volume, uint8,
                                   uint8, uint8) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayPhrase = phrase;
    g_sayVolume = volume;
}
__attribute__((weak)) void StubSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void* self) {
    ++g_sequenceCtorCalls;
    g_sequenceSelf = self;
}
__attribute__((weak)) bool StubAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) bool StubAddTask(void* self, void* task) {
    ++g_addTaskCalls;
    g_addTaskSelf = self;
    g_addTaskArg = task;
    return true;
}
// RunTimedAnim is not reversed yet and has no weak inert stub
// in collision_stubs.cpp: weak here so the real definition
// wins once it lands.
__attribute__((weak)) void StubRunTimedCtor(
    void* self, int32 group, int32 anim, float delta, float speed,
    int32 duration, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId"
        "11AnimationIdffib");
__attribute__((weak)) void StubRunTimedCtor(
    void* self, int32 group, int32 anim, float delta, float speed,
    int32 duration, bool flag) {
    (void)self;
    ++g_runTimedCalls;
    g_runTimedGroup = group;
    g_runTimedAnim = anim;
    g_runTimedDelta = delta;
    g_runTimedSpeed = speed;
    g_runTimedDuration = duration;
    g_runTimedFlag = flag;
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
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubStandStillCtor(void* self, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void* self, int32 time, bool a, bool b,
                        float radius) {
    ++g_standStillCalls;
    g_standStillSelf = self;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float delta, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float delta, bool flag) {
    ++g_runAnimCalls;
    g_runAnimSelf = self;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimDelta = delta;
    g_runAnimFlag = flag;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / untouched padding / dtor.
    ResetFakes();
    {
        SetInfo(1, true);
        Put<uint8>(g_info.b, 0x1, 1); // beingUsed
        Task* task = new Task(Info(), Interior(), 7000, 1);
        assert(task->GetTaskType() == 1400);
        assert(task->m_pInteriorInfo == Info() &&
               task->m_pInterior == Interior() &&
               task->m_duration == 7000 &&
               task->m_doInstantly == 1);
        assert(task->m_pSubTask == nullptr);
        for (int i : {0x2D, 0x2E, 0x2F})
            assert(Get<uint8>(task, i) == 0xAB);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x30);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pInteriorInfo == Info() &&
               clone->m_pInterior == Interior() &&
               clone->m_duration == 7000 &&
               clone->m_doInstantly == 1 &&
               clone->m_pSubTask == nullptr);
        assert(Get<uint8>(clone, 0x2D) == 0xAB);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(Get<uint8>(g_info.b, 0x1) == 0); // dtor cleared
        Put<uint8>(g_info.b, 0x1, 1);
        delete task;
        assert(g_deleteCalls == 2 &&
               Get<uint8>(g_info.b, 0x1) == 0);
        assert(g_complexDtorCalls == 2);
    }
    // Dtor with null info: no clear, no crash.
    ResetFakes();
    {
        Task task(nullptr, nullptr, 0, 0);
        task.~Task();
        assert(g_complexDtorCalls == 1);
    }

    // CreateFirstSubTask: beingUsed set, GoToInfo inline.
    ResetFakes();
    {
        Task* task = MakeTask(1);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(Get<uint8>(g_info.b, 0x1) == 1);
        assert(g_allocSizes.back() == 0x30);
        assert(Get<void*>(sub, 0x10) == nullptr); // m_pSubTask
        assert(Get<void*>(sub, 0x18) == g_info.b);
        assert(Get<void*>(sub, 0x20) == g_interior.b);
        assert(Get<uint8>(sub, 0x28) == 1);
        assert(Get<uint8>(sub, 0x29) == 0xAB); // pad untouched
        FreeSub(sub);
        delete task;
    }
    ResetFakes();
    {
        Task task(nullptr, Interior(), 0, 0);
        assert(task.CreateFirstSubTask(Ped()) == nullptr);
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        // Null-info paths never touch ped+0x180 (quirk).
        assert(Get<void*>(g_ped.b, 0x180) == g_entity.b);
        assert(g_allocSizes.empty());
    }

    // ControlSubTask: entity stored, subtask returned; without
    // an entity the ped slot is left alone.
    for (bool withEntity : {true, false}) {
        ResetFakes();
        Task* task = MakeTask(1, withEntity);
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        assert(Get<void*>(g_ped.b, 0x180) ==
               (withEntity ? g_entity.b : g_entity.b));
        if (!withEntity) {
            Put<void*>(g_ped.b, 0x180, nullptr);
            assert(task->ControlSubTask(Ped()) ==
                   task->m_pSubTask);
            assert(Get<void*>(g_ped.b, 0x180) == nullptr);
        }
        delete task;
    }

    // MakeAbortable: entity present clears ped+0x180, then
    // forwards; absent leaves it.
    for (bool withEntity : {true, false}) {
        ResetFakes();
        Task* task = MakeTask(1, withEntity);
        g_abortResult = false;
        assert(!task->MakeAbortable(Ped(), 3, nullptr));
        assert(g_abortCalls == 1 && g_abortSelf == g_fakeSub.b &&
               g_abortPed == g_ped.b && g_abortPriority == 3);
        assert(Get<void*>(g_ped.b, 0x180) ==
               (withEntity ? nullptr : g_entity.b));
        delete task;
    }

    // CreateNextSubTask failure paths: wrong subtask type and
    // out-of-range info types clear ped+0x180 only when an
    // entity is set.
    for (bool withEntity : {true, false}) {
        ResetFakes();
        Task* task = MakeTask(1, withEntity);
        task->m_pSubTask = MakeFake(g_fakeSub, 1400);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Get<void*>(g_ped.b, 0x180) ==
               (withEntity ? nullptr : g_entity.b));
        delete task;
    }
    for (uint8 type : {uint8(0), uint8(11), uint8(200)}) {
        ResetFakes();
        Task* task = MakeTask(type);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Get<void*>(g_ped.b, 0x180) == nullptr);
        delete task;
    }

    // Type 1: SitInChair inline (0x48, byte +0x20).
    ResetFakes();
    {
        Task* task = MakeTask(1);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_allocSizes.back() == 0x48);
        assert(g_simpleCtorCalls == 1);
        assert(Get<int32>(sub, 0x10) == 7000);
        assert(Get<void*>(sub, 0x18) == g_info.b);
        assert(Get<uint8>(sub, 0x20) == 1);
        assert(Get<uint8>(sub, 0x21) == 0xAB); // pad untouched
        assert(Get<void*>(sub, 0x28) == nullptr);
        assert(Get<int32>(sub, 0x30) == -1);
        assert(Get<uint64>(sub, 0x34) == 0);
        assert(Get<uint16>(sub, 0x3C) == 0);
        assert(Get<uint8>(sub, 0x3E) == 0xAB);
        assert(Get<uint16>(sub, 0x40) == 0);
        assert(Get<uint8>(sub, 0x42) == 0);
        assert(Get<uint8>(sub, 0x43) == 0xAB);
        FreeSub(sub);
        delete task;
    }
    // Types 3/4: LieInBed inline (byte +0x21, anim at +0x44).
    for (auto [type, anim] :
         {std::pair{uint8(3), 0x151}, std::pair{uint8(4), 0x154}}) {
        ResetFakes();
        Task* task = MakeTask(type);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_allocSizes.back() == 0x48);
        assert(Get<int32>(sub, 0x10) == 7000);
        assert(Get<void*>(sub, 0x18) == g_info.b);
        assert(Get<uint8>(sub, 0x20) == 0xAB); // untouched
        assert(Get<uint8>(sub, 0x21) == 1);
        assert(Get<void*>(sub, 0x28) == nullptr);
        assert(Get<int32>(sub, 0x30) == -1);
        assert(Get<uint16>(sub, 0x40) == 0);
        assert(Get<uint8>(sub, 0x42) == 0);
        assert(Get<int32>(sub, 0x44) == anim);
        FreeSub(sub);
        delete task;
    }
    // Type 6: SitAtDesk inline (0x50, zeroed timers/flags).
    ResetFakes();
    {
        Task* task = MakeTask(6);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_allocSizes.back() == 0x50);
        assert(Get<int32>(sub, 0x10) == 7000);
        assert(Get<void*>(sub, 0x18) == g_info.b);
        assert(Get<uint8>(sub, 0x20) == 1);
        assert(Get<void*>(sub, 0x28) == nullptr);
        assert(Get<int32>(sub, 0x30) == -1);
        assert(Get<uint64>(sub, 0x34) == 0);
        assert(Get<uint16>(sub, 0x3C) == 0);
        assert(Get<uint8>(sub, 0x3E) == 0xAB); // timer pad
        assert(Get<uint64>(sub, 0x40) == 0);
        assert(Get<uint16>(sub, 0x48) == 0);
        assert(Get<uint8>(sub, 0x4A) == 0xAB); // timer pad
        assert(Get<uint16>(sub, 0x4C) == 0);
        assert(Get<uint8>(sub, 0x4E) == 0);
        assert(Get<uint8>(sub, 0x4F) == 0xAB);
        FreeSub(sub);
        delete task;
    }
    // Types 2/10: StandStill, no anim check.
    ResetFakes();
    {
        Task* task = MakeTask(2);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_allocSizes.back() == 0x28);
        assert(g_standStillCalls == 1 &&
               g_standStillSelf == sub &&
               g_standStillTime == 9999999 && !g_standStillA &&
               !g_standStillB && g_standStillRadius == 8.0f);
        assert(g_animsLoadedCalls == 0);
        FreeSub(sub);
        delete task;
    }
    ResetFakes();
    {
        Task* task = MakeTask(10);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_standStillTime == 0 && g_standStillA &&
               !g_standStillB && g_standStillRadius == 8.0f);
        FreeSub(sub);
        delete task;
    }
    // Type 5: RunTimedAnim, blend delta by doInstantly.
    for (uint8 instantly : {uint8(0), uint8(1), uint8(7)}) {
        ResetFakes();
        Task* task = MakeTask(5, true, instantly);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_allocSizes.back() == 0x40);
        assert(g_animsLoadedCalls == 1 &&
               g_animsLoadedArg == 0 &&
               g_animsLoadedSelf ==
                   static_cast<void*>(interiorMan));
        assert(g_runTimedCalls == 1 && g_runTimedGroup == 0x54 &&
               g_runTimedAnim == 0x15A &&
               g_runTimedDelta == (instantly ? 1000.0f : 4.0f) &&
               g_runTimedSpeed == 4.0f &&
               g_runTimedDuration == 7000 && !g_runTimedFlag);
        FreeSub(sub);
        delete task;
    }
    // Type 7: StandStill(5000) after AreAnimsLoaded(2).
    ResetFakes();
    {
        Task* task = MakeTask(7);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_animsLoadedArg == 2 &&
               g_standStillTime == 5000 && !g_standStillA);
        FreeSub(sub);
        delete task;
    }
    // Type 8: Say(0xBC) + RunAnim(0x56, 0x145).
    ResetFakes();
    {
        Task* task = MakeTask(8);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_allocSizes.back() == 0x30);
        assert(g_animsLoadedArg == 1 && g_sayCalls == 1 &&
               g_sayPed == g_ped.b && g_sayPhrase == 0xBC &&
               g_sayVolume == 1.0f);
        assert(g_runAnimCalls == 1 && g_runAnimSelf == sub &&
               g_runAnimGroup == 0x56 && g_runAnimAnim == 0x145 &&
               g_runAnimDelta == 4.0f && !g_runAnimFlag);
        FreeSub(sub);
        delete task;
    }
    // Types 5/7/8/9 with anims not loaded: fail path.
    for (uint8 type : {uint8(5), uint8(7), uint8(8), uint8(9)}) {
        ResetFakes();
        g_animsLoaded = 0;
        Task* task = MakeTask(type);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Get<void*>(g_ped.b, 0x180) == nullptr);
        assert(g_sayCalls == 0 && g_getPedCalls == 0 &&
               g_allocSizes.size() == 1); // only the task itself
        delete task;
    }
    // Type 9: group ped task must be type 1405.
    ResetFakes();
    {
        Task* task = MakeTask(9);
        Put<void*>(g_intel.b, 0x28, MakeFake(g_fakeOther, 1404));
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_animsLoadedArg == 1 && g_getPedCalls == 1 &&
               g_getPedSelf == g_group.b && g_getPedIndex == 0);
        assert(g_sayCalls == 0 && g_sequenceCtorCalls == 0);
        assert(Get<void*>(g_ped.b, 0x180) == nullptr);
        delete task;
    }
    ResetFakes();
    {
        Task* task = MakeTask(9);
        CTask* other = MakeFake(g_fakeOther, 1405);
        Put<void*>(g_intel.b, 0x28, other);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && g_sequenceCtorCalls == 1 &&
               g_sequenceSelf == sub);
        assert(Get<uint8>(other, 0x18) == 1);
        assert(g_sayCalls == 1 && g_sayPhrase == 0xBD);
        assert(g_runAnimCalls == 1 && g_runAnimGroup == 0x56 &&
               g_runAnimAnim == 0x146 && g_runAnimDelta == 4.0f);
        assert(g_addTaskCalls == 1 && g_addTaskSelf == sub &&
               g_addTaskArg == g_runAnimSelf);
        assert(g_allocSizes.size() == 3 &&
               g_allocSizes[1] == 0x70 &&
               g_allocSizes[2] == 0x30);
        FreeSub(static_cast<CTask*>(g_runAnimSelf));
        FreeSub(sub);
        delete task;
    }

    std::printf("all tests passed\n");
    return 0;
}
