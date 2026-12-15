// Host tests for CTaskComplexGetOnBoatSeat
// (source/game/Task/TaskComplexGetOnBoatSeat.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the not-yet-reversed base
// symbols are strong (tests/collision_stubs.cpp carries
// weak inert versions of them). No libc/libm/std:: stubs
// and no vtable/typeinfo stubs for the class under test;
// the base-class typeinfo data is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexGetOnBoatSeat.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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

Raw g_ped, g_vehicle, g_handling, g_sub, g_event;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0, g_deleteCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_runAnimCalls = 0;
void* g_runAnimSelf = nullptr;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimBlend = 0.0f;
bool g_runAnimFlag = true;
int g_stopTimerCalls = 0, g_serializeCalls = 0;
// When set, the allocation fake rewrites the handling
// flags, proving CreateFirstSubTask read them first.
uint32* g_flagsToMutate = nullptr;
uint32 g_flagsMutation = 0;

// Fake current subtask: a hand-built vtable whose slot 7
// (byte offset 0x38, MakeAbortable) records its arguments.
int g_subAbortCalls = 0;
void* g_subAbortSelf = nullptr;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
bool g_subAbortResult = true;
bool FakeSubAbort(void* self, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortSelf = self;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortResult;
}
void* g_fakeVtable[16] = {};

void Reset() {
    for (Raw* r :
         {&g_ped, &g_vehicle, &g_handling, &g_sub, &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    std::memset(g_fakeVtable, 0, sizeof(g_fakeVtable));
    g_fakeVtable[7] =
        reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_fakeVtable);
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = g_deleteCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_cleanupEntity = nullptr;
    g_cleanupRef = nullptr;
    g_runAnimCalls = 0;
    g_runAnimSelf = nullptr;
    g_runAnimGroup = g_runAnimAnim = -1;
    g_runAnimBlend = 0.0f;
    g_runAnimFlag = true;
    g_stopTimerCalls = g_serializeCalls = 0;
    g_flagsToMutate = nullptr;
    g_flagsMutation = 0;
    g_subAbortCalls = 0;
    g_subAbortSelf = g_subAbortPed = nullptr;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_subAbortResult = true;
}

using Task = CTaskComplexGetOnBoatSeat;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
CTask* SubTask() {
    return reinterpret_cast<CTask*>(g_sub.b);
}
Task* MakeTask(bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr);
    task->m_pSubTask = SubTask();
    return task;
}
void SetHandlingFlags(uint32 flags) {
    Put<uint32>(g_handling.b, 0xCC, flags);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    if (g_flagsToMutate)
        *g_flagsToMutate = g_flagsMutation;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*,
                                         const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*,
                                         const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {
    ++g_serializeCalls;
}
} // extern "C"

// --- strong stubs (base not reversed yet) -----------------------
extern "C" {
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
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
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11"
        "AnimationIdfb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool flag) {
    std::memset(self, 0xAB, 0x30);
    ++g_runAnimCalls;
    g_runAnimSelf = self;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimFlag = flag;
}
} // extern "C"

int main() {
    // Ctor / type / dtor, with and without a vehicle.
    Reset();
    Task* task = MakeTask();
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->GetTaskType() == 831);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    // Inherited slots are not overridden.
    assert(task->GetSubTask() == SubTask());
    assert(!task->IsSimpleTask());
    task->SetSubTask(nullptr);
    assert(task->m_pSubTask == nullptr);
    task->SetSubTask(SubTask());
    task->StopTimer(Event());
    assert(g_stopTimerCalls == 1);
    task->Serialize();
    assert(g_serializeCalls == 1);
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntity == g_vehicle.b);
    assert(g_deleteCalls == 1);

    Reset();
    task = MakeTask(false);
    assert(task->m_pTargetVehicle == nullptr);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);
    assert(g_deleteCalls == 1);

    // Deleting through the base pointer runs D0.
    Reset();
    CTask* base = MakeTask();
    delete base;
    assert(g_cleanupCalls == 1);
    assert(g_deleteCalls == 1);

    // Clone: 0x20 allocation, vehicle copied and registered
    // again; null vehicle registers nothing.
    Reset();
    task = MakeTask();
    g_registerCalls = 0;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(clone)) +
               0x18));
    std::free(clone);
    delete task;

    Reset();
    task = MakeTask(false);
    clone = task->Clone();
    assert(Get<void*>(clone, 0x18) == nullptr);
    assert(g_registerCalls == 0);
    std::free(clone);
    delete task;

    // CreateFirstSubTask: handling flags bit 10 clear ->
    // anim 81, set -> anim 60; group 0, blend 1.0, bool
    // false, alloc 0x30. The ped is unused (nullptr ok).
    Reset();
    task = MakeTask();
    SetHandlingFlags(0);
    CTask* sub = task->CreateFirstSubTask(nullptr);
    assert(g_allocSizes.back() == 0x30);
    assert(g_runAnimCalls == 1);
    assert(g_runAnimSelf == static_cast<void*>(sub));
    assert(g_runAnimGroup == 0);
    assert(g_runAnimAnim == 81);
    assert(g_runAnimBlend == 1.0f);
    assert(!g_runAnimFlag);
    std::free(sub);

    SetHandlingFlags(0x400);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_runAnimAnim == 60);
    std::free(sub);

    // Other flag bits do not matter.
    SetHandlingFlags(0xFFFFFBFFu);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_runAnimAnim == 81);
    std::free(sub);
    SetHandlingFlags(0xFFFFFFFFu);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_runAnimAnim == 60);
    std::free(sub);

    // Flags are read before the allocation (quirk order):
    // mutating them inside operator new changes nothing.
    SetHandlingFlags(0);
    g_flagsToMutate =
        reinterpret_cast<uint32*>(g_handling.b + 0xCC);
    g_flagsMutation = 0x400;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_runAnimAnim == 81);
    std::free(sub);
    g_flagsToMutate = nullptr;
    delete task;

    // CreateNextSubTask always nullptr, ped/subtask aside.
    Reset();
    task = MakeTask();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->CreateNextSubTask(nullptr) == nullptr);
    task->m_pSubTask = nullptr;
    assert(task->CreateNextSubTask(Ped()) == nullptr);

    // ControlSubTask returns the current subtask (even
    // null) unchanged.
    assert(task->ControlSubTask(Ped()) == nullptr);
    task->m_pSubTask = SubTask();
    assert(task->ControlSubTask(nullptr) == SubTask());
    delete task;

    // MakeAbortable: only priority exactly 2 forwards to
    // the subtask (same ped/event); anything else is false
    // and never touches the subtask (null subtask safe).
    Reset();
    task = MakeTask();
    for (int32 priority : {-1, 0, 1, 3, 100}) {
        assert(!task->MakeAbortable(Ped(), priority, Event()));
    }
    assert(g_subAbortCalls == 0);
    task->m_pSubTask = nullptr;
    assert(!task->MakeAbortable(Ped(), 1, Event()));
    task->m_pSubTask = SubTask();
    g_subAbortResult = true;
    assert(task->MakeAbortable(Ped(), 2, Event()));
    assert(g_subAbortCalls == 1);
    assert(g_subAbortSelf == g_sub.b);
    assert(g_subAbortPed == g_ped.b);
    assert(g_subAbortPriority == 2);
    assert(g_subAbortEvent == g_event.b);
    g_subAbortResult = false;
    assert(!task->MakeAbortable(nullptr, 2, nullptr));
    assert(g_subAbortCalls == 2);
    assert(g_subAbortPed == nullptr);
    assert(g_subAbortEvent == nullptr);
    delete task;

    std::printf("all tests passed\n");
    return 0;
}
