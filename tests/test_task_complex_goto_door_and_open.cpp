// Host tests for CTaskComplexGotoDoorAndOpen
// (source/game/Task/TaskComplexGotoDoorAndOpen.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// the rest are strong and live only here. No
// libc/libm/std:: stubs and no vtable/typeinfo stub for
// this class; the base-class typeinfo is provided like
// the other task tests. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexGotoDoorAndOpen.h"

namespace {
using Task = CTaskComplexGotoDoorAndOpen;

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}
uint8 Flags(const void* p) { return Get<uint8>(p, 0x44); }

Raw g_ped, g_door, g_matrix, g_intel, g_pad, g_sub, g_clump;
void* g_subVtable[16];
int g_subType = 900;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0, g_simpleCtorCalls = 0;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_isPlayer = false;
int g_getPadCalls = 0, g_getPadArg = -1;
int g_eventCtorCalls = 0, g_eventDtorCalls = 0, g_addCalls = 0;
void* g_eventPed = nullptr;
void* g_addGroup = nullptr;
void* g_addEvent = nullptr;
bool g_addFlag = true;
char g_group[8];
void* g_assocResult = nullptr;
int g_assocCalls = 0;
uint32 g_assocId = 0;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
float g_blendValue = 0;
void* g_secondary = nullptr;
int g_getSecondaryCalls = 0, g_setSecondaryCalls = 0;
const void* g_secondaryMgr = nullptr;
int g_secondarySlot = -1;
void* g_setTask = nullptr;
int g_runAnimCalls = 0, g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimBlend = 0;
bool g_runAnimFlag = true;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CObject* Door() { return reinterpret_cast<CObject*>(g_door.b); }

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_door.b, 0, sizeof(g_door.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_intel.b, 0, sizeof(g_intel.b));
    std::memset(g_pad.b, 0, sizeof(g_pad.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (auto& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 900;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_taskDeletes = 0;
    g_simpleCtorCalls = 0;
    g_registerCalls = 0;
    g_cleanUpCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_isPlayer = false;
    g_getPadCalls = 0;
    g_getPadArg = -1;
    g_eventCtorCalls = 0;
    g_eventDtorCalls = 0;
    g_addCalls = 0;
    g_eventPed = nullptr;
    g_addGroup = nullptr;
    g_addEvent = nullptr;
    g_addFlag = true;
    g_assocResult = nullptr;
    g_assocCalls = 0;
    g_assocId = 0;
    g_blendCalls = 0;
    g_blendGroup = -1;
    g_blendAnim = -1;
    g_blendValue = 0;
    g_secondary = nullptr;
    g_getSecondaryCalls = 0;
    g_setSecondaryCalls = 0;
    g_secondaryMgr = nullptr;
    g_secondarySlot = -1;
    g_setTask = nullptr;
    g_runAnimCalls = 0;
    g_runAnimGroup = -1;
    g_runAnimAnim = -1;
    g_runAnimBlend = 0;
    g_runAnimFlag = true;
    // Ped: clump, intelligence, anim group, inline position.
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<int32>(g_ped.b, 0x630, 7);
    Put<CVector>(g_ped.b, 0x8, CVector(0, 0, 0));
    // Door matrix: right +X, forward +Y, pos (10, 0, 0).
    Put<void*>(g_door.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x00, CVector(1, 0, 0));
    Put<CVector>(g_matrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_matrix.b, 0x30, CVector(10, 0, 0));
}
} // namespace

// Base-class typeinfo, like the other task tests.
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");

// --- weak stubs (already reversed) -------------------------
extern "C" {
__attribute__((weak)) uint32 timerStub
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubGetPad(int32 pad)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32 pad) {
    ++g_getPadCalls;
    g_getPadArg = pad;
    return g_pad.b;
}
__attribute__((weak)) void* StubGetAssociation(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void*, uint32 id) {
    ++g_assocCalls;
    g_assocId = id;
    return g_assocResult;
}
__attribute__((weak)) void* StubBlend(void*, int32 group,
                                      int32 anim, float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int32 group,
                                      int32 anim, float blend) {
    ++g_blendCalls;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendValue = blend;
    return nullptr;
}
__attribute__((weak)) void* StubGetSecondary(const void* mgr,
                                             int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void* mgr,
                                             int32 slot) {
    ++g_getSecondaryCalls;
    g_secondaryMgr = mgr;
    g_secondarySlot = slot;
    return g_secondary;
}
__attribute__((weak)) void StubSetSecondary(void* mgr, void* task,
                                            int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void* mgr, void* task,
                                            int32 slot) {
    ++g_setSecondaryCalls;
    g_secondaryMgr = mgr;
    g_setTask = task;
    g_secondarySlot = slot;
}
} // extern "C"

// --- strong stubs (not yet reversed) -----------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
void StubSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void*) { ++g_simpleCtorCalls; }
void StubEventCtor(void* self, void* ped)
    asm("_ZN15CEventAreaCodesC1EP4CPed");
void StubEventCtor(void* self, void* ped) {
    ++g_eventCtorCalls;
    g_eventPed = ped;
    std::memset(self, 0, 0x18);
}
void StubEventDtor(void*) asm("_ZN15CEventAreaCodesD1Ev");
void StubEventDtor(void*) { ++g_eventDtorCalls; }
void* StubGetGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGetGroup() { return g_group; }
void StubAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubAdd(void* group, void* event, bool flag) {
    ++g_addCalls;
    g_addGroup = group;
    g_addEvent = event;
    g_addFlag = flag;
}
void StubRunAnim(void*, int32 group, int32 anim, float blend,
                 bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId"
        "11AnimationIdfb");
void StubRunAnim(void*, int32 group, int32 anim, float blend,
                 bool flag) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimFlag = flag;
}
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

namespace {

void CheckGoToPoint(CTask* sub, const CVector& target,
                    float radius) {
    assert(sub != nullptr);
    assert(Get<int32>(sub, 0x10) == 4);
    CVector stored;
    std::memcpy(&stored, static_cast<char*>(static_cast<void*>(sub)) + 0x14,
                sizeof(stored));
    assert(VecNear(stored, target.x, target.y, target.z));
    assert(Near(Get<float>(sub, 0x20), radius));
    // Fresh allocation was 0xAB: flag bytes masked only.
    assert(Get<uint8>(sub, 0x24) == (0xAB & 0xC0));
    assert(Get<uint8>(sub, 0x25) == (0xAB & 0xE0));
    assert(Get<uint8>(sub, 0x26) == 0xAB);
}

void TestCtorsCloneDtor() {
    ResetFakes();
    timerStub = 5000;
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(Door());
    assert(task->GetTaskType() == 932);
    assert(task->m_pDoor == Door());
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_door.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pDoor));
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Flags(task) == 0xF1); // upper nibble preserved
    task->~Task();
    assert(g_cleanUpCalls == 1);

    // Null door: no register/cleanup.
    ResetFakes();
    std::memset(buf, 0xFF, sizeof(buf));
    task = ::new (buf) Task(nullptr);
    assert(g_registerCalls == 0);
    assert(Flags(task) == 0xF1);
    task->~Task();
    assert(g_cleanUpCalls == 0);

    // Point ctor: bit2 and upper nibble preserved (quirk).
    ResetFakes();
    std::memset(buf, 0xFF, sizeof(buf));
    task = ::new (buf) Task(CVector(1, 2, 3), CVector(4, 5, 6));
    assert(task->m_pDoor == nullptr);
    assert(VecNear(task->m_vecApproach, 1, 2, 3));
    assert(VecNear(task->m_vecThrough, 4, 5, 6));
    assert(Flags(task) == 0xF4);
    assert(g_registerCalls == 0);

    // Point clone keeps only the points; fresh flags 0xAB&0xF4.
    CTask* clone = task->Clone();
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x48);
    auto* cloneTask = static_cast<Task*>(clone);
    assert(VecNear(cloneTask->m_vecApproach, 1, 2, 3));
    assert(VecNear(cloneTask->m_vecThrough, 4, 5, 6));
    assert(Flags(cloneTask) == (0xAB & 0xF4));
    delete cloneTask;
    assert(g_taskDeletes == 1);
    task->~Task();

    // Door clone re-runs door ctor: registers again, timer and
    // flag bits1-3 reset.
    ResetFakes();
    std::memset(buf, 0, sizeof(buf));
    task = ::new (buf) Task(Door());
    Put<uint8>(task, 0x44, 0x0F);
    task->m_timer.m_iStartTime = 123;
    clone = task->Clone();
    cloneTask = static_cast<Task*>(clone);
    assert(cloneTask->m_pDoor == Door());
    assert(g_registerCalls == 2);
    assert(cloneTask->m_timer.m_iStartTime == 0);
    assert(Flags(cloneTask) == (0xAB & 0xF0) + 1);
    delete cloneTask;
    task->~Task();
}

void TestCreateFirstDoor() {
    ResetFakes();
    timerStub = 2000;
    g_isPlayer = true;
    g_assocResult = g_clump.b;
    Put<uint32>(g_door.b, 0x64, 0xFF);
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(Door());
    task->m_timer.m_bIsStopped = 1; // not cleared (quirk)
    // Ped at origin, door pos (10,0,0), forward +Y:
    // dot = 0 -> else branch. Centre (10.75,0,0).
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(Get<uint16>(g_pad.b, 0x110) == 0x8);
    assert(g_getPadArg == 0);
    assert(Flags(task) == (0x1 | 0x4 | 0x8));
    assert(g_eventCtorCalls == 1 && g_eventPed == g_ped.b);
    assert(g_addCalls == 1 && g_addGroup == g_group);
    assert(g_addEvent != nullptr && !g_addFlag);
    assert(g_eventDtorCalls == 1);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_iStartTime == 2000);
    assert(task->m_timer.m_iDuration == 1000);
    assert(task->m_timer.m_bIsStopped == 1);
    assert(VecNear(task->m_vecApproach, 10.75f, 0.5f, 0));
    assert(VecNear(task->m_vecThrough, 10.75f, -2.0f, 0));
    assert(Get<uint32>(g_door.b, 0x64) == (0xFFu & ~0xCu));
    assert(g_assocCalls == 1 && g_assocId == 2);
    assert(g_blendCalls == 1 && g_blendGroup == 7);
    assert(g_blendAnim == 0 && Near(g_blendValue, 1000.0f));
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
    assert(g_simpleCtorCalls == 1);
    CheckGoToPoint(sub, task->m_vecApproach, 0.35f);
    std::free(sub);
    task->~Task();

    // Ped on the other side (dot > 0), no player, door flag
    // bit3 clear, no association: no blend, no bit2.
    ResetFakes();
    timerStub = 3000;
    Put<CVector>(g_ped.b, 0x8, CVector(10, -5, 0));
    Put<uint32>(g_door.b, 0x64, 0x4);
    std::memset(buf, 0, sizeof(buf));
    task = ::new (buf) Task(Door());
    sub = task->CreateFirstSubTask(Ped());
    assert(Flags(task) == 0x1);
    assert(VecNear(task->m_vecApproach, 10.75f, -0.5f, 0));
    assert(VecNear(task->m_vecThrough, 10.75f, 2.0f, 0));
    assert(Get<uint32>(g_door.b, 0x64) == 0x4);
    assert(g_blendCalls == 0);
    CheckGoToPoint(sub, task->m_vecApproach, 0.35f);
    std::free(sub);
    task->~Task();
}

void TestCreateFirstNoDoor() {
    ResetFakes();
    timerStub = 4000;
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(CVector(1, 2, 3),
                                  CVector(4, 5, 6));
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(Flags(task) == 0x2);
    assert(task->m_timer.m_iStartTime == 4000);
    assert(g_assocCalls == 0);
    CheckGoToPoint(sub, CVector(4, 5, 6), 0.5f);
    std::free(sub);
    task->~Task();

    // Door form with the reference cleaned up: nullptr, but
    // timer/event still happen.
    ResetFakes();
    std::memset(buf, 0, sizeof(buf));
    task = ::new (buf) Task(Door());
    task->m_pDoor = nullptr;
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_eventCtorCalls == 1 && g_eventDtorCalls == 1);
    assert(task->m_timer.m_bIsActive == 1);
    assert(g_allocSizes.empty());
    task->~Task();
}

void TestCreateNext() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(CVector(1, 2, 3),
                                  CVector(4, 5, 6));
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);

    // Wrong subtask type.
    g_subType = 203;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_getSecondaryCalls == 0);

    // Type 900, slot 4 free: run-anim queued, go through.
    g_subType = 900;
    CTask* sub = task->CreateNextSubTask(Ped());
    assert(g_getSecondaryCalls == 1);
    assert(g_secondaryMgr == g_intel.b + 0x8);
    assert(g_secondarySlot == 4);
    assert(g_runAnimCalls == 1 && g_runAnimGroup == 0);
    assert(g_runAnimAnim == 153 && Near(g_runAnimBlend, 8.0f));
    assert(!g_runAnimFlag);
    assert(g_setSecondaryCalls == 1 && g_setTask != nullptr);
    assert(g_allocSizes.size() == 2);
    assert(g_allocSizes[0] == 0x30 && g_allocSizes[1] == 0x38);
    CheckGoToPoint(sub, CVector(4, 5, 6), 0.2f);
    assert(Flags(task) == 0x2);
    std::free(g_setTask);
    std::free(sub);

    // Bit1 now set: finishes; player pad flag, no flag bit3.
    g_isPlayer = true;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(Get<uint16>(g_pad.b, 0x110) == 0x8);
    assert(Flags(task) == 0x2);
    task->~Task();

    // Slot 4 occupied: no run-anim.
    ResetFakes();
    g_secondary = g_sub.b;
    std::memset(buf, 0, sizeof(buf));
    task = ::new (buf) Task(CVector(1, 2, 3), CVector(4, 5, 6));
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    sub = task->CreateNextSubTask(Ped());
    assert(g_runAnimCalls == 0 && g_setSecondaryCalls == 0);
    CheckGoToPoint(sub, CVector(4, 5, 6), 0.2f);
    std::free(sub);
    task->~Task();
}

void TestMakeAbortableAndControl() {
    ResetFakes();
    timerStub = 10000;
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0, sizeof(buf));
    Task* task = ::new (buf) Task(Door());
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    char event[8];

    assert(!task->MakeAbortable(Ped(), 1, nullptr));
    assert(g_subAbortCalls == 0);
    assert(task->MakeAbortable(Ped(), 2,
                               reinterpret_cast<CEvent*>(event)));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 2);
    assert(g_subAbortEvent == event);

    // Timer inactive, door present: keep subtask.
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1);

    // Timer running, not expired: keep subtask.
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 9500;
    task->m_timer.m_iDuration = 1000;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));

    // Expired (start + duration <= now): abort, player pad.
    g_isPlayer = true;
    task->m_timer.m_iStartTime = 9000;
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(g_subAbortCalls == 2 && g_subAbortPriority == 1);
    assert(g_subAbortEvent == nullptr);
    assert(Get<uint16>(g_pad.b, 0x110) == 0x8);

    // Expired but subtask refuses: keep it.
    g_subAbort = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    g_subAbort = true;

    // Stopped timer restarts from now, then not expired.
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 10000);
    task->~Task();

    // Door cleaned up (null + bit0), timer inactive: abort.
    ResetFakes();
    std::memset(buf, 0, sizeof(buf));
    task = ::new (buf) Task(Door());
    task->m_pDoor = nullptr;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(g_subAbortCalls == 1);
    task->~Task();

    // Point form, no door, bit0 clear: keep subtask.
    ResetFakes();
    std::memset(buf, 0, sizeof(buf));
    task = ::new (buf) Task(CVector(1, 2, 3), CVector(4, 5, 6));
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    task->~Task();
}

} // namespace

int main() {
    TestCtorsCloneDtor();
    TestCreateFirstDoor();
    TestCreateFirstNoDoor();
    TestCreateNext();
    TestMakeAbortableAndControl();
    std::printf("test_task_complex_goto_door_and_open: OK\n");
    return 0;
}
