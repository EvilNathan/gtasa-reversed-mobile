// Host tests for
// CPedGroupDefaultTaskAllocatorSitInLeaderCar (reversed,
// NOT verified on device). Every external the body calls
// is already reversed, so their stubs are weak (attribute
// in front of the out-of-line definition) and only
// record/allocate. No libc/libm/std::/global new/delete/
// vtable/typeinfo stubs: compile with -fno-rtti. The
// sequence stub ctor installs a local fake vptr whose
// slot 1 (deleting dtor) records the delete and frees;
// the vptr value itself is not asserted.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Peds/PedGroupDefaultTaskAllocatorSitInLeaderCar.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

enum Kind { kNone, kSeq, kDriver, kPassenger, kCarDrive };
struct Rec {
    void* p = nullptr;
    std::size_t size = 0;
    Kind kind = kNone;
    void* vehicle = nullptr;
    void* utility = nullptr;
    int door = -999;
    bool flag = true;
};
Rec g_recs[128];
int g_nRecs = 0;
int g_newCalls = 0;
int g_deleteCalls = 0;
int g_doorCalls = 0;
int g_doorIndex[16];
void* g_doorVehicle[16];
void* g_addSeq[32];
void* g_addTask[32];
int g_nAdds = 0;

Rec* Find(void* p) {
    // Latest first: freed task addresses get reused.
    for (int i = g_nRecs - 1; i >= 0; --i)
        if (g_recs[i].p == p)
            return &g_recs[i];
    return nullptr;
}
int g_kindTotals[5] = {};
int CountKind(Kind k) { return g_kindTotals[k]; }

// Fake deleting dtor (vtable slot 1) for sequences.
void FakeSeqDelete(void* self) {
    ++g_deleteCalls;
    auto** tasks = reinterpret_cast<void**>(
        static_cast<char*>(self) + 0x20); // m_tasks[8]
    for (int i = 0; i < 8; ++i) {
        if (tasks[i] && Find(tasks[i]))
            Find(tasks[i])->kind = kNone;
        std::free(tasks[i]);
    }
    if (Find(self))
        Find(self)->kind = kNone;
    std::free(self);
}
void FakeSlot0(void*) {}
void (*g_fakeVtable[2])(void*) = {&FakeSlot0,
                                  &FakeSeqDelete};
} // namespace

// --- weak stubs (already reversed) -------------------------
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm"); // CTask::operator new 0x5D7414
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    ++g_newCalls;
    void* p = std::malloc(size);
    std::memset(p, 0, size);
    g_recs[g_nRecs].p = p;
    g_recs[g_nRecs].size = size;
    ++g_nRecs;
    return p;
}
__attribute__((weak)) void StubSeqCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev"); // 0x5F4D4C
__attribute__((weak)) void StubSeqCtor(void* self) {
    Find(self)->kind = kSeq;
    ++g_kindTotals[kSeq];
    *reinterpret_cast<void**>(self) = g_fakeVtable;
}
__attribute__((weak)) bool StubAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask"); // 0x5F5058
__attribute__((weak)) bool StubAddTask(void* self, void* task) {
    g_addSeq[g_nAdds] = self;
    g_addTask[g_nAdds] = task;
    ++g_nAdds;
    auto** tasks = reinterpret_cast<void**>(
        static_cast<char*>(self) + 0x20);
    for (int i = 0; i < 8; ++i)
        if (!tasks[i]) {
            tasks[i] = task;
            break;
        }
    return true;
}
__attribute__((weak)) void StubDriverCtor(void* self,
                                          void* vehicle)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
__attribute__((weak)) void StubDriverCtor(void* self,
                                          void* vehicle) {
    Rec* r = Find(self);
    r->kind = kDriver;
    ++g_kindTotals[kDriver];
    r->vehicle = vehicle;
}
__attribute__((weak)) void StubPassengerCtor(void* self,
                                             void* vehicle,
                                             int door, bool flag)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
__attribute__((weak)) void StubPassengerCtor(void* self,
                                             void* vehicle,
                                             int door, bool flag) {
    Rec* r = Find(self);
    r->kind = kPassenger;
    ++g_kindTotals[kPassenger];
    r->vehicle = vehicle;
    r->door = door;
    r->flag = flag;
}
__attribute__((weak)) void StubCarDriveCtor(void* self,
                                            void* vehicle,
                                            void* utility,
                                            bool flag)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28"
        "CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDriveCtor(void* self,
                                            void* vehicle,
                                            void* utility,
                                            bool flag) {
    Rec* r = Find(self);
    r->kind = kCarDrive;
    ++g_kindTotals[kCarDrive];
    r->vehicle = vehicle;
    r->utility = utility;
    r->flag = flag;
}
__attribute__((weak)) int StubComputeDoor(const void* vehicle,
                                          int index)
    asm("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAs"
        "PassengerERK8CVehiclei"); // 0x619140
__attribute__((weak)) int StubComputeDoor(const void* vehicle,
                                          int index) {
    g_doorVehicle[g_doorCalls] = const_cast<void*>(vehicle);
    g_doorIndex[g_doorCalls] = index;
    ++g_doorCalls;
    return 100 + index;
}

namespace {
// Raw storage: group 0x4A0, ped needs +0x708, vehicle
// needs +0x5EC.
struct RawGroup {
    alignas(8) char b[0x4A0];
    RawGroup() { std::memset(b, 0, sizeof(b)); }
    CPedGroup* group() {
        return reinterpret_cast<CPedGroup*>(b);
    }
    CPedTaskPair& pair(int i) {
        return group()->m_intelligence.m_defaultPedTaskPairs[i];
    }
    void SetMember(int i, CPed* p) {
        group()->m_membership.m_pMembers[i] = p;
    }
};
struct RawPed {
    alignas(8) char b[0x720];
    RawPed() { std::memset(b, 0, sizeof(b)); }
    CPed* ped() { return reinterpret_cast<CPed*>(b); }
    void SetVehicle(void* v) {
        std::memcpy(b + 0x708, &v, sizeof(v));
    }
};
struct RawVehicle {
    alignas(8) char b[0x600];
    RawVehicle() { std::memset(b, 0, sizeof(b)); }
    void* ptr() { return b; }
    CVehicle* vehicle() {
        return reinterpret_cast<CVehicle*>(b);
    }
    void SetMaxPassengers(unsigned char n) { b[0x5EC] = n; }
};

char g_sentinel[8];
CTask* Sentinel() {
    return reinterpret_cast<CTask*>(g_sentinel);
}
void Reset() {
    g_nRecs = 0;
    g_newCalls = 0;
    g_deleteCalls = 0;
    g_doorCalls = 0;
    g_nAdds = 0;
    for (int& n : g_kindTotals)
        n = 0;
}
void DestroySeq(CTask* t) {
    if (!t || t == Sentinel())
        return;
    auto** vtable = *reinterpret_cast<void (***)(void*)>(t);
    vtable[1](t);
}
void DestroyAll(RawGroup& g) {
    for (int i = 0; i < 8; ++i)
        DestroySeq(g.pair(i).m_pTask);
}
// Subtask kinds of a stored sequence, via the AddTask log.
void CheckSeq(CTask* seq, Kind first, Kind second, int line) {
    void* subs[2] = {nullptr, nullptr};
    int n = 0;
    for (int i = 0; i < g_nAdds && n < 2; ++i)
        if (g_addSeq[i] == seq)
            subs[n++] = g_addTask[i];
    Check(n == 2, "seq has 2 subtasks", line);
    if (n == 2) {
        Check(Find(subs[0]) && Find(subs[0])->kind == first,
              "first subtask kind", line);
        Check(Find(subs[1]) && Find(subs[1])->kind == second,
              "second subtask kind", line);
    }
}
#define CHECK_SEQ(seq, a, b) CheckSeq((seq), (a), (b), __LINE__)
} // namespace

int main() {
    CPedGroupDefaultTaskAllocatorSitInLeaderCar alloc;
    const CPedGroupDefaultTaskAllocator& base = alloc;
    CHECK(base.GetType() == 4); // vtable slot 1

    RawPed leader, member[7], pairPed[8];
    RawVehicle veh;
    veh.SetMaxPassengers(3);

    // Leader null: nothing allocated, pairs untouched.
    {
        RawGroup g;
        for (int i = 0; i < 8; ++i) {
            g.pair(i).m_pPed = pairPed[i].ped();
            g.pair(i).m_pTask = Sentinel();
            if (i < 7)
                g.SetMember(i, member[i].ped());
        }
        Reset();
        base.AllocateDefaultTasks(g.group(), nullptr);
        CHECK(g_newCalls == 0);
        CHECK(g_doorCalls == 0);
        for (int i = 0; i < 8; ++i)
            CHECK(g.pair(i).m_pTask == Sentinel());
    }

    // Leader without vehicle: same.
    {
        RawGroup g;
        g.SetMember(7, leader.ped());
        leader.SetVehicle(nullptr);
        for (int i = 0; i < 8; ++i) {
            g.pair(i).m_pPed = pairPed[i].ped();
            g.pair(i).m_pTask = Sentinel();
        }
        Reset();
        alloc.AllocateDefaultTasks(g.group(), nullptr);
        CHECK(g_newCalls == 0);
        for (int i = 0; i < 8; ++i)
            CHECK(g.pair(i).m_pTask == Sentinel());
    }

    // Full run, ped == nullptr, maxPassengers = 3.
    {
        RawGroup g;
        leader.SetVehicle(veh.ptr());
        g.SetMember(7, leader.ped());
        for (int i = 0; i < 8; ++i) {
            g.pair(i).m_pPed = pairPed[i].ped();
            g.pair(i).m_pTask = Sentinel();
            g.pair(i).m_iSlot = 100 + i;
            g.pair(i).m_matchID = 200 + i;
            g.pair(i).m_bUsedTask = true;
            if (i < 7)
                g.SetMember(i, member[i].ped());
        }
        Reset();
        base.AllocateDefaultTasks(g.group(), nullptr);
        CHECK(g_deleteCalls == 0);
        CHECK(CountKind(kSeq) == 4);
        CHECK(CountKind(kDriver) == 1);
        CHECK(CountKind(kPassenger) == 3);
        CHECK(CountKind(kCarDrive) == 4);
        // Allocation sizes: seq/driver/passenger 0x70,
        // car-drive 0x78.
        for (int i = 0; i < g_nRecs; ++i)
            CHECK(g_recs[i].size ==
                  (g_recs[i].kind == kCarDrive ? 0x78u
                                               : 0x70u));
        // Leader sequence built first.
        CHECK(g_addSeq[0] == g.pair(7).m_pTask);
        CHECK_SEQ(g.pair(7).m_pTask, kDriver, kCarDrive);
        for (int i = 0; i < 3; ++i)
            CHECK_SEQ(g.pair(i).m_pTask, kPassenger,
                      kCarDrive);
        // i >= maxPassengers: untouched, door never asked.
        for (int i = 3; i < 7; ++i)
            CHECK(g.pair(i).m_pTask == Sentinel());
        CHECK(g_doorCalls == 3);
        for (int i = 0; i < 3; ++i) {
            CHECK(g_doorIndex[i] == i);
            CHECK(g_doorVehicle[i] == veh.ptr());
        }
        // Ctor args: vehicle everywhere, passenger door
        // 100+i with flag false, car-drive utility null,
        // flag false.
        int doorsSeen = 0;
        for (int i = 0; i < g_nRecs; ++i) {
            const Rec& r = g_recs[i];
            if (r.kind != kSeq)
                CHECK(r.vehicle == veh.ptr());
            if (r.kind == kPassenger) {
                CHECK(r.door == 100 + doorsSeen);
                CHECK(!r.flag);
                ++doorsSeen;
            }
            if (r.kind == kCarDrive) {
                CHECK(r.utility == nullptr);
                CHECK(!r.flag);
            }
        }
        // Bookkeeping untouched.
        for (int i = 0; i < 8; ++i) {
            CHECK(g.pair(i).m_iSlot == 100 + i);
            CHECK(g.pair(i).m_matchID == 200 + i);
            CHECK(g.pair(i).m_bUsedTask);
        }
        DestroyAll(g);
        CHECK(g_deleteCalls == 4);
    }

    // Ped filter: only pair[1] matches. The other sequences
    // are still built (doors computed) and then deleted.
    {
        RawGroup g;
        g.SetMember(7, leader.ped());
        for (int i = 0; i < 8; ++i) {
            g.pair(i).m_pPed = pairPed[i].ped();
            g.pair(i).m_pTask = Sentinel();
            if (i < 7)
                g.SetMember(i, member[i].ped());
        }
        Reset();
        alloc.AllocateDefaultTasks(g.group(),
                                   pairPed[1].ped());
        CHECK(CountKind(kSeq) == 4);
        CHECK(g_doorCalls == 3);
        CHECK(g_deleteCalls == 3); // leader + pairs 0, 2
        CHECK(g.pair(1).m_pTask != Sentinel());
        CHECK_SEQ(g.pair(1).m_pTask, kPassenger, kCarDrive);
        for (int i : {0, 2, 3, 4, 5, 6, 7})
            CHECK(g.pair(i).m_pTask == Sentinel());
        DestroyAll(g);
    }

    // Member gate vs pair filter are independent:
    // maxPassengers 7, member[2] null (no build for i=2
    // even though pair[2] has a ped), pair[3] ped null
    // (built then deleted), pair[7] ped null (leader
    // sequence built then deleted).
    {
        veh.SetMaxPassengers(7);
        RawGroup g;
        g.SetMember(7, leader.ped());
        for (int i = 0; i < 8; ++i) {
            g.pair(i).m_pPed = pairPed[i].ped();
            g.pair(i).m_pTask = Sentinel();
            if (i < 7)
                g.SetMember(i, member[i].ped());
        }
        g.SetMember(2, nullptr);
        g.pair(3).m_pPed = nullptr;
        g.pair(7).m_pPed = nullptr;
        Reset();
        alloc.AllocateDefaultTasks(g.group(), nullptr);
        CHECK(CountKind(kSeq) == 7); // leader + 6 followers
        CHECK(g_doorCalls == 6);
        for (int i = 0; i < g_doorCalls; ++i)
            CHECK(g_doorIndex[i] != 2);
        CHECK(g_deleteCalls == 2); // leader + pair 3
        for (int i : {0, 1, 4, 5, 6})
            CHECK(g.pair(i).m_pTask != Sentinel());
        for (int i : {2, 3, 7})
            CHECK(g.pair(i).m_pTask == Sentinel());
        DestroyAll(g);
        veh.SetMaxPassengers(3);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
