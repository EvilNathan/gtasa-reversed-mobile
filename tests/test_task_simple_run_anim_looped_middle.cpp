// Host tests for CTaskSimpleRunAnimLoopedMiddle
// (source/game/Task/TaskSimpleRunAnimLoopedMiddle.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), base/not-yet-reversed ones are strong and
// live only here. No libc/libm/std:: or global new/delete
// stubs, and no stub for this class's own vtable/typeinfo;
// the base class CTaskSimpleAnim vtable/typeinfo storage is
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleRunAnimLoopedMiddle.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

using Task = CTaskSimpleRunAnimLoopedMiddle;

Raw g_ped, g_anim, g_found, g_hierarchy, g_block;
void* g_foundResult = nullptr;
void* g_blendResult = nullptr;
void* g_blockResult = nullptr;
void* g_hierarchyResult = nullptr;

std::vector<std::size_t> g_taskAllocSizes;
std::vector<void*> g_taskDeletes;
struct BlendCall {
    void* clump;
    void* hierarchy; // nullptr for the group flavour
    int32 groupOrFlags;
    int32 anim; // -1 for the hierarchy flavour
    float blend;
};
std::vector<BlendCall> g_blends;
struct AssocQuery {
    void* clump;
    uint32 anim;
};
std::vector<AssocQuery> g_assocQueries;
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<CallbackCall> g_finishCalls;
std::vector<const char*> g_blockQueries;
struct AnimQuery {
    const char* name;
    const void* block;
};
std::vector<AnimQuery> g_animQueries;
struct SetTimeCall {
    void* assoc;
    float time;
};
std::vector<SetTimeCall> g_setTimeCalls;

extern "C" {
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

void ResetFakes() {
    g_taskAllocSizes.clear();
    g_taskDeletes.clear();
    g_blends.clear();
    g_assocQueries.clear();
    g_finishCalls.clear();
    g_blockQueries.clear();
    g_animQueries.clear();
    g_setTimeCalls.clear();
    for (Raw* raw : {&g_ped, &g_anim, &g_found, &g_hierarchy,
                     &g_block})
        std::memset(raw->b, 0, sizeof(raw->b));
    Put<void*>(g_ped.b, 0x20, g_ped.b + 0x80); // clump
    Put<void*>(g_anim.b, 0x28, g_hierarchy.b);
    Put<float>(g_hierarchy.b, 0x18, 2.0f); // total time
    g_foundResult = nullptr;
    g_blendResult = g_anim.b;
    g_blockResult = g_block.b;
    g_hierarchyResult = g_hierarchy.b;
    timerMs = 100000;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
AssocGroupId Group(int32 v) { return static_cast<AssocGroupId>(v); }
AnimationId Anim(int32 v) { return static_cast<AnimationId>(v); }
uint8 Flags(Task* task) { return Get<uint8>(task, 0x18); }
void SetFlags(Task* task, uint8 flags) {
    Put<uint8>(task, 0x18, flags);
}
void* AnimOf(Task* task) { return Get<void*>(task, 0x10); }
void SetAnim(Task* task, void* anim) { Put<void*>(task, 0x10, anim); }
} // namespace

// --- base class storage (not this class's vtable/typeinfo) ----
extern "C" {
char taskSimpleAnimTypeInfo[32] asm("_ZTI15CTaskSimpleAnim");
char taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
uint32 timerMsStorage asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubGetAnimationBlock(const char* name) {
    g_blockQueries.push_back(name);
    return g_blockResult;
}
__attribute__((weak)) void* StubGetAnimation(const char* name,
                                             const void* block)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
__attribute__((weak)) void* StubGetAnimation(const char* name,
                                             const void* block) {
    g_animQueries.push_back({name, block});
    return g_hierarchyResult;
}
__attribute__((weak)) void* StubBlendGroup(void* clump, int32 group,
                                           int32 anim, float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendGroup(void* clump, int32 group,
                                           int32 anim, float blend) {
    g_blends.push_back({clump, nullptr, group, anim, blend});
    return g_blendResult;
}
__attribute__((weak)) void* StubBlendHierarchy(void* clump,
                                               void* hierarchy,
                                               int32 flags,
                                               float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "P19CAnimBlendHierarchyif");
__attribute__((weak)) void* StubBlendHierarchy(void* clump,
                                               void* hierarchy,
                                               int32 flags,
                                               float blend) {
    g_blends.push_back({clump, hierarchy, flags, -1, blend});
    return g_blendResult;
}
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 anim) {
    g_assocQueries.push_back({clump, anim});
    return g_foundResult;
}
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackE"
        "PFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void StubSetCurrentTime(void* assoc, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
__attribute__((weak)) void StubSetCurrentTime(void* assoc, float time) {
    g_setTimeCalls.push_back({assoc, time});
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_taskAllocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    g_taskDeletes.push_back(p);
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
bool StubAnimMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubFinishRunAnimCB(void*, void*)
    asm("_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv");
void StubFinishRunAnimCB(void*, void*) {}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
} // extern "C"

int main() {
    // Group ctor: poisoned allocation, flag bits 3/5/7 survive
    // (0xAB & 0xF8 = 0xA8), bit2 = bHoldLastFrame, bits 0/1
    // cleared; name buffers, loop times and pad bytes
    // untouched; task type 424, timer zeroed.
    ResetFakes();
    Task* task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f,
                          3000, false);
    assert(g_taskAllocSizes.size() == 1 &&
           g_taskAllocSizes[0] == 0x80);
    assert(Flags(task) == 0xA8);
    assert(AnimOf(task) == nullptr);
    assert(task->m_animGroup == Group(7));
    assert(task->m_animID == Anim(143));
    assert(task->m_flags == 0);
    assert(task->m_pAnimHierarchy == nullptr);
    assert(task->m_fBlendDelta == 4.0f);
    assert(task->m_loopStartRatio == 0.25f);
    assert(task->m_loopEndRatio == 0.75f);
    assert(task->m_loopTime == 3000);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_iTaskType == 424);
    assert(task->GetTaskType() == 424);
    for (int off : {0x19, 0x1A, 0x1B, 0x28, 0x3F, 0x40, 0x4F,
                    0x64, 0x68, 0x7A, 0x7B, 0x7E, 0x7F})
        assert(Get<uint8>(task, off) == 0xAB);
    delete task;
    assert(g_taskDeletes.size() == 1);

    ResetFakes();
    task = new Task(Group(0), Anim(1), 8.0f, 0.0f, 1.0f, -1, true);
    assert(Flags(task) == 0xAC); // hold bit2 set
    assert(task->m_loopTime == -1);
    delete task;

    // Named ctor: names copied, hierarchy resolved by group
    // name then anim name, group/id sentinel 0/191, flags kept.
    ResetFakes();
    task = new Task("idle_stance", "ped", 0x15, 2.5f, 0.1f, 0.9f,
                    5000, true);
    assert(Flags(task) == 0xAC);
    assert(std::strcmp(task->m_animName, "idle_stance") == 0);
    assert(std::strcmp(task->m_animGroupName, "ped") == 0);
    assert(task->m_animGroup == Group(0));
    assert(task->m_animID == Anim(191));
    assert(task->m_flags == 0x15);
    assert(g_blockQueries.size() == 1);
    assert(std::strcmp(g_blockQueries[0], "ped") == 0);
    assert(g_animQueries.size() == 1);
    assert(std::strcmp(g_animQueries[0].name, "idle_stance") == 0);
    assert(g_animQueries[0].block == g_block.b);
    assert(task->m_pAnimHierarchy ==
           reinterpret_cast<CAnimBlendHierarchy*>(g_hierarchy.b));
    assert(task->m_iTaskType == 424);
    for (int off : {0x64, 0x68, 0x7A, 0x7B, 0x7E, 0x7F})
        assert(Get<uint8>(task, off) == 0xAB);
    delete task;

    // Named ctor with a missing block: GetAnimation still
    // called with the null block (no null check).
    ResetFakes();
    g_blockResult = nullptr;
    g_hierarchyResult = nullptr;
    task = new Task("a", "missing", 0, 1.0f, 0.0f, 1.0f, 0, false);
    assert(g_animQueries.size() == 1);
    assert(g_animQueries[0].block == nullptr);
    assert(task->m_pAnimHierarchy == nullptr);
    delete task;

    // Clone of a group task goes through the group ctor.
    ResetFakes();
    task = new Task(Group(32), Anim(224), 4.0f, 0.2f, 0.8f, 1234,
                    true);
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(g_taskAllocSizes.back() == 0x80);
    assert(clone->m_animGroup == Group(32));
    assert(clone->m_animID == Anim(224));
    assert(clone->m_flags == 0);
    assert(clone->m_pAnimHierarchy == nullptr);
    assert(clone->m_fBlendDelta == 4.0f);
    assert(clone->m_loopStartRatio == 0.2f);
    assert(clone->m_loopEndRatio == 0.8f);
    assert(clone->m_loopTime == 1234);
    assert(Flags(clone) == 0xAC);
    assert(g_blockQueries.empty());
    delete clone;
    delete task;

    // Clone of a named task re-resolves the hierarchy by name
    // through the named ctor (sentinel group/id again).
    ResetFakes();
    task = new Task("idle_stance", "ped", 0x15, 2.5f, 0.1f, 0.9f,
                    5000, false);
    g_blockQueries.clear();
    g_animQueries.clear();
    clone = static_cast<Task*>(task->Clone());
    assert(std::strcmp(clone->m_animName, "idle_stance") == 0);
    assert(std::strcmp(clone->m_animGroupName, "ped") == 0);
    assert(clone->m_animGroup == Group(0));
    assert(clone->m_animID == Anim(191));
    assert(clone->m_flags == 0x15);
    assert(g_blockQueries.size() == 1);
    assert(g_animQueries.size() == 1);
    assert(clone->m_pAnimHierarchy ==
           reinterpret_cast<CAnimBlendHierarchy*>(g_hierarchy.b));
    delete clone;
    delete task;

    // Named task whose hierarchy did not resolve clones
    // through the GROUP ctor with the 0/191 sentinel (the
    // flavour is chosen by the hierarchy pointer).
    ResetFakes();
    g_hierarchyResult = nullptr;
    task = new Task("a", "b", 0x15, 1.0f, 0.0f, 1.0f, 7, false);
    g_blockQueries.clear();
    clone = static_cast<Task*>(task->Clone());
    assert(g_blockQueries.empty());
    assert(clone->m_animGroup == Group(0));
    assert(clone->m_animID == Anim(191));
    assert(clone->m_flags == 0); // group ctor zeroes flags
    delete clone;
    delete task;

    // ProcessPed finished: true at once, no query/blend.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetFlags(task, Flags(task) | 0x1);
    assert(task->ProcessPed(Ped()));
    assert(g_assocQueries.empty() && g_blends.empty() &&
           g_finishCalls.empty());
    delete task;

    // ProcessPed first start (group flavour): blends, arms
    // the finish callback, loop times = ratio * total time,
    // timer armed for m_loopTime, stopped flag untouched.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    task->m_timer.m_bIsStopped = 1;
    assert(!task->ProcessPed(Ped()));
    assert(g_assocQueries.empty()); // no m_pAnim yet, no query
    assert(g_blends.size() == 1);
    assert(g_blends[0].clump == g_ped.b + 0x80);
    assert(g_blends[0].hierarchy == nullptr);
    assert(g_blends[0].groupOrFlags == 7);
    assert(g_blends[0].anim == 143);
    assert(g_blends[0].blend == 4.0f);
    assert(AnimOf(task) == g_anim.b);
    assert(g_finishCalls.size() == 1);
    assert(g_finishCalls[0].assoc == g_anim.b);
    assert(g_finishCalls[0].callback ==
           reinterpret_cast<void*>(
               &CTaskSimpleAnim::FinishRunAnimCB));
    assert(g_finishCalls[0].data == task);
    assert(task->m_loopStartTime == 0.5f); // 0.25 * 2.0
    assert(task->m_loopEndTime == 1.5f);   // 0.75 * 2.0
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 3000);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 1); // untouched quirk
    delete task;

    // ProcessPed first start (named flavour): hierarchy blend
    // with m_flags.
    ResetFakes();
    task = new Task("idle_stance", "ped", 0x15, 2.5f, 0.1f, 0.9f,
                    5000, false);
    assert(!task->ProcessPed(Ped()));
    assert(g_blends.size() == 1);
    assert(g_blends[0].hierarchy == g_hierarchy.b);
    assert(g_blends[0].groupOrFlags == 0x15);
    assert(g_blends[0].blend == 2.5f);
    delete task;

    // m_pAnim set and the association query finds something:
    // the anim is restarted inline (blend + callback + timer
    // re-armed). The query id is (m_animID == 0), here 0.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetAnim(task, g_found.b);
    g_foundResult = g_found.b;
    timerMs = 200000;
    assert(!task->ProcessPed(Ped()));
    assert(g_assocQueries.size() == 1);
    assert(g_assocQueries[0].clump == g_ped.b + 0x80);
    assert(g_assocQueries[0].anim == 0u);
    assert(g_blends.size() == 1);
    assert(AnimOf(task) == g_anim.b);
    assert(task->m_timer.m_iStartTime == 200000);
    delete task;

    // Same with m_animID == 0: the query id becomes 1.
    ResetFakes();
    task = new Task(Group(7), Anim(0), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetAnim(task, g_found.b);
    g_foundResult = g_found.b;
    assert(!task->ProcessPed(Ped()));
    assert(g_assocQueries.size() == 1);
    assert(g_assocQueries[0].anim == 1u);
    delete task;

    // Loop logic: m_pAnim set, query finds nothing, timer
    // running, current time past loop end within one step:
    // jump back to loop start and set association flag bit0.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetAnim(task, g_anim.b);
    task->m_loopStartTime = 0.5f;
    task->m_loopEndTime = 1.5f;
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 99000;
    task->m_timer.m_iDuration = 3000; // expires 102000 > now
    Put<float>(g_anim.b, 0x38, 1.6f);  // current time
    Put<float>(g_anim.b, 0x40, 0.2f);  // time step
    assert(!task->ProcessPed(Ped()));
    assert(g_blends.empty());
    assert(g_setTimeCalls.size() == 1);
    assert(g_setTimeCalls[0].assoc == g_anim.b);
    assert(g_setTimeCalls[0].time == 0.5f);
    assert(Get<uint16>(g_anim.b, 0x46) & 1);
    delete task;

    // Current time not yet past loop end: no jump.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetAnim(task, g_anim.b);
    task->m_loopStartTime = 0.5f;
    task->m_loopEndTime = 1.5f;
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 99000;
    task->m_timer.m_iDuration = 3000;
    Put<float>(g_anim.b, 0x38, 1.5f); // == loop end, not past
    Put<float>(g_anim.b, 0x40, 0.2f);
    assert(!task->ProcessPed(Ped()));
    assert(g_setTimeCalls.empty());
    delete task;

    // Overshoot bigger than one time step: no jump.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetAnim(task, g_anim.b);
    task->m_loopStartTime = 0.5f;
    task->m_loopEndTime = 1.5f;
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 99000;
    task->m_timer.m_iDuration = 3000;
    Put<float>(g_anim.b, 0x38, 1.9f);
    Put<float>(g_anim.b, 0x40, 0.2f); // 1.9-0.2=1.7 > 1.5
    assert(!task->ProcessPed(Ped()));
    assert(g_setTimeCalls.empty());
    delete task;

    // Timer expired (start+duration == now, unsigned <=):
    // looping stops, no jump even past loop end.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetAnim(task, g_anim.b);
    task->m_loopStartTime = 0.5f;
    task->m_loopEndTime = 1.5f;
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 97000;
    task->m_timer.m_iDuration = 3000; // expires exactly now
    Put<float>(g_anim.b, 0x38, 1.6f);
    Put<float>(g_anim.b, 0x40, 0.2f);
    assert(!task->ProcessPed(Ped()));
    assert(g_setTimeCalls.empty());
    delete task;

    // Stopped timer: restarted from now, then the loop check
    // runs (duration 3000 from now has not expired).
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetAnim(task, g_anim.b);
    task->m_loopStartTime = 0.5f;
    task->m_loopEndTime = 1.5f;
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 1;
    task->m_timer.m_iDuration = 3000;
    Put<float>(g_anim.b, 0x38, 1.6f);
    Put<float>(g_anim.b, 0x40, 0.2f);
    assert(!task->ProcessPed(Ped()));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(g_setTimeCalls.size() == 1);
    delete task;

    // Inactive timer: expiry check skipped, loop jump still
    // happens.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, 0.25f, 0.75f, 3000,
                    false);
    SetAnim(task, g_anim.b);
    task->m_loopStartTime = 0.5f;
    task->m_loopEndTime = 1.5f;
    Put<float>(g_anim.b, 0x38, 1.6f);
    Put<float>(g_anim.b, 0x40, 0.2f);
    assert(!task->ProcessPed(Ped()));
    assert(g_setTimeCalls.size() == 1);
    delete task;

    // StartAnim: blends + callback only; loop times and timer
    // untouched, no association query.
    ResetFakes();
    task = new Task(Group(32), Anim(224), 4.0f, 0.25f, 0.75f,
                    3000, true);
    SetAnim(task, g_found.b);
    task->StartAnim(Ped());
    assert(g_assocQueries.empty());
    assert(g_blends.size() == 1);
    assert(g_blends[0].groupOrFlags == 32);
    assert(g_blends[0].anim == 224);
    assert(AnimOf(task) == g_anim.b);
    assert(g_finishCalls.size() == 1);
    assert(g_finishCalls[0].data == task);
    assert(Get<uint8>(task, 0x64) == 0xAB); // loop times poison
    assert(task->m_timer.m_bIsActive == 0);
    delete task;

    // StartAnim named flavour uses the hierarchy blend.
    ResetFakes();
    task = new Task("idle_stance", "ped", 0x15, 2.5f, 0.1f, 0.9f,
                    5000, false);
    task->StartAnim(Ped());
    assert(g_blends.size() == 1);
    assert(g_blends[0].hierarchy == g_hierarchy.b);
    assert(g_blends[0].groupOrFlags == 0x15);
    delete task;

    // Destructor (implicit, base cleanup): finish callback
    // reset to DefaultAnimCB with null data, assoc flag bit2
    // set, blend-out forced to -1 when not holding last frame.
    ResetFakes();
    task = new Task(Group(0), Anim(1), 1.0f, 0.0f, 1.0f, 0, false);
    SetAnim(task, g_anim.b);
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    void* taskPtr = task;
    delete task;
    assert(g_finishCalls.size() == 1);
    assert(g_finishCalls[0].assoc == g_anim.b);
    assert(g_finishCalls[0].callback ==
           static_cast<void*>(defaultAnimCB));
    assert(g_finishCalls[0].data == nullptr);
    assert(Get<uint16>(g_anim.b, 0x46) & 4);
    assert(Get<float>(g_anim.b, 0x34) == -1.0f);
    assert(g_taskDeletes.size() == 1 &&
           g_taskDeletes[0] == taskPtr);

    // Holding the last frame: no forced blend-out.
    ResetFakes();
    task = new Task(Group(0), Anim(1), 1.0f, 0.0f, 1.0f, 0, true);
    SetAnim(task, g_anim.b);
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    delete task;
    assert(Get<uint16>(g_anim.b, 0x46) & 4);
    assert(Get<float>(g_anim.b, 0x34) == 0.5f);

    std::printf("test_task_simple_run_anim_looped_middle OK\n");
    return 0;
}
