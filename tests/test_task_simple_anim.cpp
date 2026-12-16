// Host tests for CTaskSimpleAnim
// (source/game/Task/TaskSimpleAnim.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), base/not-yet-
// reversed ones are strong and live only here. No libc/libm/
// std:: or global new/delete stubs, and no stub for this
// class's own vtable/typeinfo; the base class CTaskSimple
// typeinfo storage is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleAnim.h"

namespace {
struct Raw {
    alignas(8) char b[0x700];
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

// Concrete subclass: the class under test is abstract
// (Clone/GetTaskType/ProcessPed pure, TERAMATI vtable).
struct TestAnim : CTaskSimpleAnim {
    explicit TestAnim(bool hold) : CTaskSimpleAnim(hold) {}
    CTask* Clone() const override { return nullptr; }
    int32 GetTaskType() const override { return 0; }
    bool ProcessPed(CPed*) override { return false; }
    using CTaskSimpleAnim::m_bDontInterrupt;
    using CTaskSimpleAnim::m_bHoldLastFrame;
    using CTaskSimpleAnim::m_bIsFinished;
    using CTaskSimpleAnim::m_pAnim;
};

Raw g_ped, g_anim, g_event, g_eventTask;
int32 g_eventType = 0;
int32 g_eventTaskType = 0;
int g_eventTypeCalls = 0;
int g_eventTaskTypeCalls = 0;

std::vector<std::size_t> g_taskAllocSizes;
std::vector<void*> g_taskDeletes;
struct BlendCall {
    void* clump;
    int32 group;
    int32 anim;
    float blend;
};
std::vector<BlendCall> g_blends;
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

int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}
int32 FakeTaskType(const void*) {
    ++g_eventTaskTypeCalls;
    return g_eventTaskType;
}
// Vtables with the slots the code calls: event slot 2,
// carried-task slot 5 (GetTaskType).
void* g_eventVtable[4] = {nullptr, nullptr,
                          reinterpret_cast<void*>(&FakeEventType),
                          nullptr};
void* g_taskVtable[8] = {nullptr, nullptr, nullptr, nullptr,
                         nullptr,
                         reinterpret_cast<void*>(&FakeTaskType),
                         nullptr, nullptr};

void ResetFakes() {
    g_taskAllocSizes.clear();
    g_taskDeletes.clear();
    g_blends.clear();
    g_finishCalls.clear();
    g_eventType = 0;
    g_eventTaskType = 0;
    g_eventTypeCalls = 0;
    g_eventTaskTypeCalls = 0;
    for (Raw* raw : {&g_ped, &g_anim, &g_event, &g_eventTask})
        std::memset(raw->b, 0, sizeof(raw->b));
    Put<void*>(g_ped.b, 0x20, g_ped.b + 0x80); // clump
    Put<int32>(g_ped.b, 0x630, 55);            // anim group
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_event.b, 0x18, nullptr);
    Put<void*>(g_eventTask.b, 0, g_taskVtable);
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEvent* Event() { return reinterpret_cast<CEvent*>(g_event.b); }
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
uint8 Flags(TestAnim* task) { return Get<uint8>(task, 0x18); }
void SetFlags(TestAnim* task, uint8 flags) {
    Put<uint8>(task, 0x18, flags);
}
void SetAnimFlags(uint16 flags) { Put<uint16>(g_anim.b, 0x46, flags); }
uint16 AnimFlags() { return Get<uint16>(g_anim.b, 0x46); }
} // namespace

// --- base class storage (not this class's vtable/typeinfo) ----
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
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
    return g_anim.b;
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
__attribute__((weak)) void StubTaskSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
__attribute__((weak)) void StubTaskSimpleDtor(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubTaskSimpleDtor(void*) {}
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void*) {
    return nullptr;
}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) { return true; }
__attribute__((weak)) bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubSetPedPosition(void*, void*) {
    return false;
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
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
} // extern "C"

int main() {
    // Ctor: poisoned allocation, flag bits 3..7 survive
    // (0xAB & 0xF8 = 0xA8), bit2 = bHoldLastFrame, bits 0/1
    // cleared; tail pad untouched; m_pAnim null.
    ResetFakes();
    TestAnim* task = new TestAnim(false);
    assert(g_taskAllocSizes.size() == 1 &&
           g_taskAllocSizes[0] == 0x20);
    assert(Flags(task) == 0xA8);
    assert(task->m_pAnim == nullptr);
    assert(task->m_pParent == nullptr);
    for (int off = 0x19; off < 0x20; ++off)
        assert(Get<uint8>(task, off) == 0xAB);
    delete task; // no anim: no callback
    assert(g_finishCalls.empty());
    assert(g_taskDeletes.size() == 1);

    ResetFakes();
    task = new TestAnim(true);
    assert(Flags(task) == 0xAC); // hold bit2 set
    delete task;

    // FinishRunAnimCB: association ignored (nullptr fine),
    // m_pAnim nulled, finished set, other flag bits kept.
    ResetFakes();
    task = new TestAnim(true);
    task->m_pAnim = Anim();
    SetFlags(task, 0xF4);
    CTaskSimpleAnim::FinishRunAnimCB(nullptr, task);
    assert(task->m_pAnim == nullptr);
    assert(Flags(task) == 0xF5);
    delete task;
    assert(g_finishCalls.empty());

    // Destructor with anim, not holding: callback reset to
    // DefaultAnimCB/null, assoc flag bit2 set (others kept),
    // blend-out forced to -1 (f30 > 0, f34 >= 0).
    ResetFakes();
    task = new TestAnim(false);
    task->m_pAnim = Anim();
    SetAnimFlags(0x10);
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    void* taskPtr = task;
    delete task;
    assert(g_finishCalls.size() == 1);
    assert(g_finishCalls[0].assoc == g_anim.b);
    assert(g_finishCalls[0].callback ==
           static_cast<void*>(defaultAnimCB));
    assert(g_finishCalls[0].data == nullptr);
    assert(AnimFlags() == 0x14);
    assert(Get<float>(g_anim.b, 0x34) == -1.0f);
    assert(g_taskDeletes.size() == 1 &&
           g_taskDeletes[0] == taskPtr);

    // Destructor holding last frame / f30 <= 0 / f34 < 0:
    // no forced blend-out in each case.
    for (int i = 0; i < 3; ++i) {
        ResetFakes();
        task = new TestAnim(i == 0);
        task->m_pAnim = Anim();
        Put<float>(g_anim.b, 0x30, i == 1 ? 0.0f : 1.0f);
        Put<float>(g_anim.b, 0x34, i == 2 ? -0.5f : 0.5f);
        delete task;
        assert(g_finishCalls.size() == 1);
        assert(AnimFlags() & 4);
        assert(Get<float>(g_anim.b, 0x34) ==
               (i == 2 ? -0.5f : 0.5f));
    }

    // MakeAbortable priority 1, anim flag bit4 set: blend-out
    // written directly (-4), abort succeeds, callback reset,
    // finished set, m_pAnim nulled.
    ResetFakes();
    task = new TestAnim(false);
    task->m_pAnim = Anim();
    SetAnimFlags(0x10);
    Put<float>(g_anim.b, 0x34, 0.5f);
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    assert(Get<float>(g_anim.b, 0x34) == -4.0f);
    assert(AnimFlags() == 0x14);
    assert(g_blends.empty());
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].callback ==
               static_cast<void*>(defaultAnimCB));
    assert(task->m_pAnim == nullptr);
    assert(task->m_bIsFinished);
    delete task;
    assert(g_finishCalls.size() == 1); // dtor: anim already null

    // Priority 0, not holding, anim bit4 clear: blends anim 3
    // in with +4 on the ped clump/group, but abort fails and
    // the task keeps its anim (quirk).
    ResetFakes();
    task = new TestAnim(false);
    task->m_pAnim = Anim();
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(g_blends.size() == 1);
    assert(g_blends[0].clump == g_ped.b + 0x80);
    assert(g_blends[0].group == 55 && g_blends[0].anim == 3);
    assert(g_blends[0].blend == 4.0f);
    assert(AnimFlags() == 4);
    assert(g_finishCalls.empty());
    assert(task->m_pAnim == Anim());
    assert(!task->m_bIsFinished);
    task->m_pAnim = nullptr;
    delete task;

    // Priority 2: hold cleared first, blend-out -1000 written
    // when bit4 set, abort succeeds.
    ResetFakes();
    task = new TestAnim(true);
    task->m_pAnim = Anim();
    SetAnimFlags(0x10);
    assert(task->MakeAbortable(Ped(), 2, nullptr));
    assert(!task->m_bHoldLastFrame);
    assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
    assert(task->m_bIsFinished && task->m_pAnim == nullptr);
    delete task;

    // Priority 2 with bit4 clear: blends in with +1000.
    ResetFakes();
    task = new TestAnim(false);
    task->m_pAnim = Anim();
    assert(task->MakeAbortable(Ped(), 2, nullptr));
    assert(g_blends.size() == 1 && g_blends[0].blend == 1000.0f);
    delete task;

    // Priority 3 holding last frame: no blend-out at all, but
    // abort succeeds via the hold bit.
    ResetFakes();
    task = new TestAnim(true);
    task->m_pAnim = Anim();
    SetAnimFlags(0x10);
    Put<float>(g_anim.b, 0x34, 0.5f);
    assert(task->MakeAbortable(Ped(), 3, nullptr));
    assert(Get<float>(g_anim.b, 0x34) == 0.5f);
    assert(g_blends.empty());
    assert(AnimFlags() == 0x14); // bit2 still marked
    assert(task->m_bIsFinished);
    delete task;

    // No anim: priority 1 succeeds without setting finished
    // (quirk); priority 0 not holding fails; priority 0
    // holding succeeds, still without finished.
    ResetFakes();
    task = new TestAnim(false);
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    assert(!task->m_bIsFinished);
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(g_finishCalls.empty() && g_blends.empty());
    delete task;
    task = new TestAnim(true);
    assert(task->MakeAbortable(Ped(), 0, nullptr));
    assert(!task->m_bIsFinished);
    delete task;

    // DontInterrupt + event type != 32: immediate false, no
    // side effects, event type queried once.
    ResetFakes();
    task = new TestAnim(false);
    task->m_pAnim = Anim();
    task->m_bDontInterrupt = 1;
    g_eventType = 7;
    assert(!task->MakeAbortable(Ped(), 1, Event()));
    assert(g_eventTypeCalls == 1);
    assert(AnimFlags() == 0 && g_blends.empty() &&
           g_finishCalls.empty());
    assert(task->m_pAnim == Anim());
    task->m_pAnim = nullptr;
    delete task;

    // Priority 2 skips the dont-interrupt check entirely.
    ResetFakes();
    task = new TestAnim(false);
    task->m_pAnim = Anim();
    task->m_bDontInterrupt = 1;
    g_eventType = 7;
    assert(task->MakeAbortable(Ped(), 2, Event()));
    assert(g_eventTypeCalls == 1); // only the second check
    assert(task->m_bIsFinished);
    delete task;

    // Event type 32 carrying a type-401 task: no blend-out,
    // only the assoc flag mark. DontInterrupt set, so the
    // event type is queried twice (quirk). Priority 0 not
    // holding still fails the abort.
    ResetFakes();
    task = new TestAnim(false);
    task->m_pAnim = Anim();
    task->m_bDontInterrupt = 1;
    SetAnimFlags(0x10);
    Put<float>(g_anim.b, 0x34, 0.5f);
    g_eventType = 32;
    g_eventTaskType = 401;
    Put<void*>(g_event.b, 0x18, g_eventTask.b);
    assert(!task->MakeAbortable(Ped(), 0, Event()));
    assert(g_eventTypeCalls == 2);
    assert(g_eventTaskTypeCalls == 1);
    assert(Get<float>(g_anim.b, 0x34) == 0.5f);
    assert(g_blends.empty() && g_finishCalls.empty());
    assert(AnimFlags() == 0x14);
    assert(task->m_pAnim == Anim());
    task->m_pAnim = nullptr;
    delete task;

    // Same event, holding: abort succeeds, still no blend-out.
    ResetFakes();
    task = new TestAnim(true);
    task->m_pAnim = Anim();
    SetAnimFlags(0x10);
    Put<float>(g_anim.b, 0x34, 0.5f);
    g_eventType = 32;
    g_eventTaskType = 401;
    Put<void*>(g_event.b, 0x18, g_eventTask.b);
    assert(task->MakeAbortable(Ped(), 0, Event()));
    assert(g_eventTypeCalls == 1); // no dont-interrupt query
    assert(Get<float>(g_anim.b, 0x34) == 0.5f);
    assert(task->m_bIsFinished && task->m_pAnim == nullptr);
    delete task;

    // Event type 32 but carried task null / wrong type:
    // normal blend-out path.
    for (int i = 0; i < 2; ++i) {
        ResetFakes();
        task = new TestAnim(false);
        task->m_pAnim = Anim();
        SetAnimFlags(0x10);
        g_eventType = 32;
        g_eventTaskType = 400;
        Put<void*>(g_event.b, 0x18,
                   i == 0 ? nullptr
                          : static_cast<void*>(g_eventTask.b));
        assert(task->MakeAbortable(Ped(), 1, Event()));
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(g_eventTaskTypeCalls == i);
        delete task;
    }

    std::printf("test_task_simple_anim OK\n");
    return 0;
}
