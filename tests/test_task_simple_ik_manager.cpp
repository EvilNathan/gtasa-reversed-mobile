// Host tests for CTaskSimpleIKManager
// (source/game/Task/TaskSimpleIKManager.cpp). Recording fakes for
// the slot tasks; stubs for the not-yet-reversed base
// (CTask/CTaskSimple) and CTaskSimpleIKChain::BlendOut are strong
// (collision_stubs.cpp carries weak inert versions of several).
// No libc/libm/std::/global new/delete/vtable stubs; the base
// typeinfo array follows the other Task tests. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>

#include "game/Task/TaskSimpleIKManager.h"

namespace {
int g_failures = 0;
int g_deleted = 0;
int g_processed = 0;
int g_cloned = 0;
int g_blendOut = 0;
int g_blendOutTime = -1;
void* g_blendOutThis = nullptr;
CPed* g_lastPed = nullptr;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

struct FakeChain : CTaskSimpleIKChain {
    bool finish;
    explicit FakeChain(bool f = false) : finish(f) {}
    ~FakeChain() override { ++g_deleted; }
    CTask* Clone() const override {
        ++g_cloned;
        return new FakeChain(finish);
    }
    bool ProcessPed(CPed* ped) override {
        ++g_processed;
        g_lastPed = ped;
        return finish;
    }
    int32 GetTaskType() const override { return 0; }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
};

void Reset() {
    g_deleted = g_processed = g_cloned = g_blendOut = 0;
    g_blendOutTime = -1;
    g_blendOutThis = nullptr;
    g_lastPed = nullptr;
}
} // namespace

// --- strong stubs (base + IKChain not reversed yet) -------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void* StubTaskClone(const void*) asm("_ZNK5CTask5CloneEv");
void* StubTaskClone(const void*) { return nullptr; }
int StubTaskType(const void*) asm("_ZNK5CTask11GetTaskTypeEv");
int StubTaskType(const void*) { return 0; }
bool StubTaskMakeAbortable(void*, void*, int, const void*)
    asm("_ZN5CTask13MakeAbortableEP4CPediPK6CEvent");
bool StubTaskMakeAbortable(void*, void*, int, const void*) {
    return false;
}
bool StubSimpleProcessPed(void*, void*)
    asm("_ZN11CTaskSimple10ProcessPedEP4CPed");
bool StubSimpleProcessPed(void*, void*) { return false; }
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubChainBlendOut(void* self, int time)
    asm("_ZN18CTaskSimpleIKChain8BlendOutEi");
void StubChainBlendOut(void* self, int time) {
    ++g_blendOut;
    g_blendOutThis = self;
    g_blendOutTime = time;
}
} // extern "C"

int main() {
    auto* ped = reinterpret_cast<CPed*>(static_cast<uintptr_t>(0x1234));

    // Ctor: empty slots, not aborting, task type 265.
    {
        Reset();
        CTaskSimpleIKManager mgr;
        for (int i = 0; i < 4; ++i) {
            CHECK(mgr.IsSlotEmpty(i) == 1);
            CHECK(mgr.GetTaskAtSlot(i) == nullptr);
        }
        CHECK(mgr.m_aborting == 0);
        CHECK(mgr.GetTaskType() == 265);
        // Empty manager processes as finished.
        CHECK(mgr.ProcessPed(ped) == true);
        CHECK(g_processed == 0);
    }

    // AddIKChainTask: explicit slot, then first-empty search,
    // then full manager returns 0 without storing (quirk).
    {
        Reset();
        CTaskSimpleIKManager mgr;
        auto* a = new FakeChain();
        auto* b = new FakeChain();
        auto* c = new FakeChain();
        auto* d = new FakeChain();
        CHECK(mgr.AddIKChainTask(b, 2) == 2);
        CHECK(mgr.GetTaskAtSlot(2) == b);
        CHECK(mgr.IsSlotEmpty(2) == 0);
        CHECK(mgr.AddIKChainTask(a, -1) == 0);
        CHECK(mgr.AddIKChainTask(c, -5) == 1);
        CHECK(mgr.AddIKChainTask(d, -1) == 3);
        auto* extra = new FakeChain();
        CHECK(mgr.AddIKChainTask(extra, -1) == 0); // full: not stored
        for (int i = 0; i < 4; ++i)
            CHECK(mgr.GetTaskAtSlot(i) != extra);
        delete extra;
        CHECK(g_deleted == 1);
        // Dtor deletes the 4 occupants.
    }
    CHECK(g_deleted == 5);

    // AddIKChainTask overwrites an occupied slot without deleting
    // the previous occupant (leak quirk, pinned).
    {
        Reset();
        CTaskSimpleIKManager mgr;
        auto* a = new FakeChain();
        auto* b = new FakeChain();
        CHECK(mgr.AddIKChainTask(a, 1) == 1);
        CHECK(mgr.AddIKChainTask(b, 1) == 1);
        CHECK(mgr.GetTaskAtSlot(1) == b);
        CHECK(g_deleted == 0);
        delete a; // leaked by the manager; test cleans up
    }
    CHECK(g_deleted == 2); // a manually, b by mgr dtor

    // RemoveIKChainTask deletes + nulls; removing empty is safe.
    {
        Reset();
        CTaskSimpleIKManager mgr;
        mgr.AddIKChainTask(new FakeChain(), 0);
        mgr.RemoveIKChainTask(0);
        CHECK(g_deleted == 1);
        CHECK(mgr.IsSlotEmpty(0) == 1);
        mgr.RemoveIKChainTask(0);
        mgr.RemoveIKChainTask(3);
        CHECK(g_deleted == 1);
    }

    // BlendOut forwards slot task + time.
    {
        Reset();
        CTaskSimpleIKManager mgr;
        auto* a = new FakeChain();
        mgr.AddIKChainTask(a, 3);
        mgr.BlendOut(3, 750);
        CHECK(g_blendOut == 1);
        CHECK(g_blendOutThis == a);
        CHECK(g_blendOutTime == 750);
    }

    // ProcessPed: running slot keeps manager unfinished and
    // stays; finished slot is deleted + nulled.
    {
        Reset();
        CTaskSimpleIKManager mgr;
        auto* run = new FakeChain(false);
        auto* done = new FakeChain(true);
        mgr.AddIKChainTask(run, 0);
        mgr.AddIKChainTask(done, 2);
        CHECK(mgr.ProcessPed(ped) == false);
        CHECK(g_processed == 2);
        CHECK(g_lastPed == ped);
        CHECK(g_deleted == 1);
        CHECK(mgr.GetTaskAtSlot(0) == run);
        CHECK(mgr.IsSlotEmpty(2) == 1);
        run->finish = true;
        CHECK(mgr.ProcessPed(ped) == true);
        CHECK(g_deleted == 2);
        CHECK(mgr.IsSlotEmpty(0) == 1);
    }

    // MakeAbortable priority != 2: sets m_aborting, returns false,
    // slots untouched; ProcessPed then reports finished at once
    // without processing or deleting.
    {
        Reset();
        CTaskSimpleIKManager mgr;
        mgr.AddIKChainTask(new FakeChain(), 1);
        CHECK(mgr.MakeAbortable(ped, 1, nullptr) == false);
        CHECK(mgr.m_aborting == 1);
        CHECK(mgr.IsSlotEmpty(1) == 0);
        CHECK(mgr.ProcessPed(ped) == true);
        CHECK(g_processed == 0);
        CHECK(g_deleted == 0);
        CHECK(mgr.MakeAbortable(ped, 0, nullptr) == false);
        CHECK(mgr.MakeAbortable(ped, 3, nullptr) == false);
        // Dtor still deletes the occupant.
    }
    CHECK(g_deleted == 1);

    // MakeAbortable priority == 2: deletes + nulls all, true,
    // and does not set m_aborting.
    {
        Reset();
        CTaskSimpleIKManager mgr;
        mgr.AddIKChainTask(new FakeChain(), 0);
        mgr.AddIKChainTask(new FakeChain(), 3);
        CHECK(mgr.MakeAbortable(ped, 2, nullptr) == true);
        CHECK(g_deleted == 2);
        CHECK(mgr.m_aborting == 0);
        for (int i = 0; i < 4; ++i)
            CHECK(mgr.IsSlotEmpty(i) == 1);
    }

    // Clone: occupied slots cloned, empty stay empty, m_aborting
    // not copied; original untouched.
    {
        Reset();
        CTaskSimpleIKManager mgr;
        auto* a = new FakeChain(true);
        mgr.AddIKChainTask(a, 1);
        mgr.m_aborting = 1;
        auto* clone =
            static_cast<CTaskSimpleIKManager*>(mgr.Clone());
        CHECK(clone != nullptr);
        CHECK(clone != &mgr);
        CHECK(g_cloned == 1);
        CHECK(clone->m_aborting == 0);
        CHECK(clone->IsSlotEmpty(0) == 1);
        CHECK(clone->GetTaskAtSlot(1) != nullptr);
        CHECK(clone->GetTaskAtSlot(1) != a);
        CHECK(mgr.GetTaskAtSlot(1) == a);
        // Clone processes its own copy to completion.
        CHECK(clone->ProcessPed(ped) == true);
        CHECK(g_deleted == 1);
        delete clone;
        CHECK(g_deleted == 1); // slot already emptied
    }
    CHECK(g_deleted == 2); // a by mgr dtor

    if (g_failures == 0)
        std::printf("test_task_simple_ik_manager: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
