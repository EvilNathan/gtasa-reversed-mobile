// Host tests for CTaskSimpleRunAnim
// (source/game/Task/TaskSimpleRunAnim.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), base/not-yet-
// reversed ones are strong and live only here. No libc/libm/
// std:: or global new/delete stubs, and no stub for this
// class's own vtable/typeinfo; the base class CTaskSimpleAnim
// vtable/typeinfo storage is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleRunAnim.h"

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

using Task = CTaskSimpleRunAnim;

Raw g_ped, g_anim, g_found;
void* g_foundResult = nullptr;
void* g_blendResult = nullptr;
bool g_finishSetsFinished = false;

std::vector<std::size_t> g_taskAllocSizes;
std::vector<void*> g_taskDeletes;
struct BlendCall {
    void* clump;
    int32 group;
    int32 anim;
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

extern "C" {
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"

void ResetFakes() {
    g_taskAllocSizes.clear();
    g_taskDeletes.clear();
    g_blends.clear();
    g_assocQueries.clear();
    g_finishCalls.clear();
    g_finishSetsFinished = false;
    for (Raw* raw : {&g_ped, &g_anim, &g_found})
        std::memset(raw->b, 0, sizeof(raw->b));
    Put<void*>(g_ped.b, 0x20, g_ped.b + 0x80); // clump
    g_foundResult = nullptr;
    g_blendResult = g_anim.b;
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
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend) {
    g_blends.push_back({clump, group, anim, blend});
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
    if (g_finishSetsFinished && data)
        Put<uint8>(data, 0x18,
                   static_cast<uint8>(Get<uint8>(data, 0x18) | 1));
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
    // Short ctor: poisoned allocation, flag bits 3/5/7 survive
    // (0xAB & 0xF8 = 0xA8), bit2 = bHoldLastFrame, bits 0/1
    // cleared; pad bytes untouched; task type 400.
    ResetFakes();
    Task* task = new Task(Group(7), Anim(143), 4.0f, false);
    assert(g_taskAllocSizes.size() == 1 &&
           g_taskAllocSizes[0] == 0x30);
    assert(Flags(task) == 0xA8);
    assert(AnimOf(task) == nullptr);
    assert(task->m_animGroup == Group(7));
    assert(task->m_animID == Anim(143));
    assert(task->m_fBlendDelta == 4.0f);
    assert(task->m_iTaskType == 400);
    assert(task->GetTaskType() == 400);
    for (int off : {0x19, 0x1A, 0x1B, 0x2A, 0x2B, 0x2C, 0x2D,
                    0x2E, 0x2F})
        assert(Get<uint8>(task, off) == 0xAB);
    delete task;
    assert(g_taskDeletes.size() == 1);

    ResetFakes();
    task = new Task(Group(0), Anim(1), 8.0f, true);
    assert(Flags(task) == 0xAC); // hold bit2 set
    delete task;

    // Long ctor: iTaskType truncated to uint16, pTaskName
    // never read (nullptr is fine).
    ResetFakes();
    task = new Task(Group(0), Anim(143), 4.0f, 0x12345, nullptr,
                    false);
    assert(task->m_iTaskType == 0x2345);
    assert(task->GetTaskType() == 0x2345);
    delete task;

    task = new Task(Group(0), Anim(143), 4.0f, -1, "Cower",
                    true);
    assert(task->m_iTaskType == 0xFFFF);
    assert(task->GetTaskType() == 65535); // zero-extended

    // Clone goes through the short ctor: custom type resets
    // to 400, group/anim/blend/hold carried over.
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(g_taskAllocSizes.back() == 0x30);
    assert(clone->m_iTaskType == 400);
    assert(clone->GetTaskType() == 400);
    assert(clone->m_animGroup == Group(0));
    assert(clone->m_animID == Anim(143));
    assert(clone->m_fBlendDelta == 4.0f);
    assert(Flags(clone) == 0xAC);
    delete clone;
    delete task;

    // ProcessPed finished: true at once, no query/blend.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, false);
    SetFlags(task, Flags(task) | 0x1);
    assert(task->ProcessPed(Ped()));
    assert(g_assocQueries.empty() && g_blends.empty() &&
           g_finishCalls.empty());
    delete task;

    // ProcessPed with m_pAnim set: returns m_bIsFinished, no
    // association query.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, false);
    SetAnim(task, g_anim.b);
    assert(!task->ProcessPed(Ped()));
    assert(g_assocQueries.empty() && g_blends.empty());
    delete task;

    // Association for m_animID already on the clump: no blend.
    // The query takes the anim id as uint32 (j), so a negative
    // id sign-extends into the full 32 bits.
    ResetFakes();
    task = new Task(Group(7), Anim(-5), 4.0f, false);
    g_foundResult = g_found.b;
    assert(!task->ProcessPed(Ped()));
    assert(g_assocQueries.size() == 1);
    assert(g_assocQueries[0].clump == g_ped.b + 0x80);
    assert(g_assocQueries[0].anim == 0xFFFFFFFBu);
    assert(g_blends.empty() && AnimOf(task) == nullptr);
    delete task;

    // No association: inline start blends and arms the finish
    // callback with FinishRunAnimCB + this.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 2.5f, false);
    assert(!task->ProcessPed(Ped()));
    assert(g_assocQueries.size() == 1 &&
           g_assocQueries[0].anim == 143u);
    assert(g_blends.size() == 1);
    assert(g_blends[0].clump == g_ped.b + 0x80);
    assert(g_blends[0].group == 7 && g_blends[0].anim == 143);
    assert(g_blends[0].blend == 2.5f);
    assert(AnimOf(task) == g_anim.b);
    assert(g_finishCalls.size() == 1);
    assert(g_finishCalls[0].assoc == g_anim.b);
    assert(g_finishCalls[0].callback ==
           reinterpret_cast<void*>(
               &CTaskSimpleAnim::FinishRunAnimCB));
    assert(g_finishCalls[0].data == task);
    delete task;

    // The finished flag is re-read after SetFinishCallback:
    // if registration sets it, ProcessPed returns true.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, false);
    g_finishSetsFinished = true;
    assert(task->ProcessPed(Ped()));
    assert(Flags(task) & 0x1);
    delete task;

    // Blend result is not null-checked before the callback.
    ResetFakes();
    task = new Task(Group(7), Anim(143), 4.0f, false);
    g_blendResult = nullptr;
    assert(!task->ProcessPed(Ped()));
    assert(AnimOf(task) == nullptr);
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].assoc == nullptr);
    delete task;

    // StartAnim: no association query, blends unconditionally
    // (overwriting m_pAnim), same finish callback.
    ResetFakes();
    task = new Task(Group(32), Anim(224), 4.0f, true);
    SetAnim(task, g_found.b);
    g_foundResult = g_found.b;
    task->StartAnim(Ped());
    assert(g_assocQueries.empty());
    assert(g_blends.size() == 1 && g_blends[0].group == 32 &&
           g_blends[0].anim == 224 && g_blends[0].blend == 4.0f);
    assert(AnimOf(task) == g_anim.b);
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].data == task);
    delete task;

    // StartAnim with a null blend result still registers the
    // callback on nullptr.
    ResetFakes();
    task = new Task(Group(0), Anim(1), 1.0f, false);
    g_blendResult = nullptr;
    task->StartAnim(Ped());
    assert(AnimOf(task) == nullptr);
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].assoc == nullptr);
    delete task;

    // Destructor (implicit, base cleanup): finish callback
    // reset to DefaultAnimCB with null data, assoc flag bit2
    // set, blend-out forced to -1 when not holding last frame.
    ResetFakes();
    task = new Task(Group(0), Anim(1), 1.0f, false);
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
    task = new Task(Group(0), Anim(1), 1.0f, true);
    SetAnim(task, g_anim.b);
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    delete task;
    assert(Get<uint16>(g_anim.b, 0x46) & 4);
    assert(Get<float>(g_anim.b, 0x34) == 0.5f);

    std::printf("test_task_simple_run_anim OK\n");
    return 0;
}
