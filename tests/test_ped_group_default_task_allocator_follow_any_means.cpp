// Host tests for CPedGroupDefaultTaskAllocatorFollowAnyMeans
// (reversed, NOT verified on device). The externals the body
// calls are already reversed (CTask::operator new/delete, the
// CTaskComplexFollowLeaderAnyMeans / CTaskComplexWanderGang
// ctors, CTaskComplexWander::ms_fTargetRadius), so their
// stubs are weak (attribute in front of the out-of-line
// definition) and only record/allocate.
// CTaskComplexFollowLeaderInFormation::ms_offsets is defined
// nowhere in the repo yet (only a weak inert stub in
// tests/collision_stubs.cpp), so its definition here is
// strong, with distinct offsets per index; remove it when
// CFollowLeaderOffSets lands with a real definition. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs
// (rand/srand are the real libc ones, seeded to pin the
// direction formula), and no vptr asserts.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Peds/PedGroupDefaultTaskAllocatorFollowAnyMeans.h"
#include "game/Peds/PedGroup.h"
#include "game/Task/TaskComplexFollowLeaderInFormation.h"
#include "game/Task/TaskComplexWanderGang.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

int g_newCalls = 0;
std::size_t g_newSizes[16] = {};
char g_events[64] = {}; // 'n' new, 'f' follow ctor, 'w' wander ctor
int g_eventCount = 0;
void Event(char e) { g_events[g_eventCount++] = e; }

struct FollowCall {
    void* self;
    void* group;
    void* leader;
    CVector offset;
};
FollowCall g_follow[16] = {};
int g_followCalls = 0;

struct WanderCall {
    void* self;
    int32 moveState;
    uint8 dir;
    int32 minWanderTime;
    bool sensibly;
    float radius;
};
WanderCall g_wander[16] = {};
int g_wanderCalls = 0;

void ResetCounts() {
    g_newCalls = 0;
    g_eventCount = 0;
    std::memset(g_events, 0, sizeof(g_events));
    g_followCalls = 0;
    g_wanderCalls = 0;
}
} // namespace

// --- weak stubs (already reversed) -------------------------
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm"); // CTask::operator new 0x5D7414
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    Event('n');
    g_newSizes[g_newCalls++] = size;
    void* p = std::malloc(size);
    std::memset(p, 0xA5, size); // poison: ctor would clear
    return p;
}
// Only reached from the host build's exception-cleanup path
// if a task ctor threw; the locked build has no such path.
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv"); // CTask::operator delete 0x5D7498
__attribute__((weak)) void StubTaskDelete(void* p) { std::free(p); }
__attribute__((weak)) void StubFollowCtor(void* self, void* group,
                                          void* leader,
                                          const CVector& offset)
    asm("_ZN32CTaskComplexFollowLeaderAnyMeansC1EP9CPedGroupP4CPedRK7CVector");
__attribute__((weak)) void StubFollowCtor(void* self, void* group,
                                          void* leader,
                                          const CVector& offset) {
    Event('f');
    g_follow[g_followCalls++] = {self, group, leader, offset};
}
__attribute__((weak)) void StubWanderCtor(void* self, int32 moveState,
                                          uint8 dir,
                                          int32 minWanderTime,
                                          bool sensibly, float radius)
    asm("_ZN22CTaskComplexWanderGangC1Eihibf");
__attribute__((weak)) void StubWanderCtor(void* self, int32 moveState,
                                          uint8 dir,
                                          int32 minWanderTime,
                                          bool sensibly, float radius) {
    Event('w');
    g_wander[g_wanderCalls++] = {self, moveState, dir,
                                 minWanderTime, sensibly, radius};
}
__attribute__((weak)) const float
    CTaskComplexWander::ms_fTargetRadius = 0.5f;

// --- strong definition (not yet reversed anywhere) ---------
// Distinct standing offsets per pair index; moving offsets
// and scale are never read by the code under test.
const CFollowLeaderOffSets
    CTaskComplexFollowLeaderInFormation::ms_offsets = {
        {{10.0f, -10.0f},
         {11.0f, -11.0f},
         {12.0f, -12.0f},
         {13.0f, -13.0f},
         {14.0f, -14.0f},
         {15.0f, -15.0f},
         {16.0f, -16.0f},
         {17.0f, -17.0f}},
        {{0.0f, 0.0f},
         {0.0f, 0.0f},
         {0.0f, 0.0f},
         {0.0f, 0.0f},
         {0.0f, 0.0f},
         {0.0f, 0.0f},
         {0.0f, 0.0f},
         {0.0f, 0.0f}},
        1.0f};

namespace {
// Raw CPedGroup storage: only m_membership.m_pMembers[7]
// (group+0x50) and the default pair array (group+0x378) are
// touched by the code under test.
struct RawGroup {
    alignas(8) char b[0x4A0];
    RawGroup() { std::memset(b, 0, sizeof(b)); }
    CPedGroup* group() {
        return reinterpret_cast<CPedGroup*>(b);
    }
    CPedTaskPair& pair(int i) {
        return group()->m_intelligence.m_defaultPedTaskPairs[i];
    }
    void SetLeader(CPed* leader) {
        group()->m_membership.m_pMembers[7] = leader;
    }
    void SentinelTasks() {
        for (int i = 0; i < 8; ++i)
            pair(i).m_pTask = Sentinel();
    }
    void FreeTasks() {
        for (int i = 0; i < 8; ++i)
            if (pair(i).m_pTask && pair(i).m_pTask != Sentinel())
                std::free(pair(i).m_pTask);
    }
    static CTask* Sentinel();
};

char g_pedA[8], g_pedB[8], g_pedC[8], g_leader[8];
char g_sentinel[8] = {0x5A};
CPed* Ped(char* p) { return reinterpret_cast<CPed*>(p); }
CTask* RawGroup::Sentinel() {
    return reinterpret_cast<CTask*>(g_sentinel);
}

// Direction the original computes from the next rand().
uint8 ExpectedDir(unsigned seed) {
    std::srand(seed);
    return static_cast<uint8>(static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 8.0f));
}
} // namespace

int main() {
    CPedGroupDefaultTaskAllocatorFollowAnyMeans alloc;
    const CPedGroupDefaultTaskAllocator& base = alloc;
    CHECK(sizeof(alloc) == 0x8);
    CHECK(base.GetType() == 0); // vtable slot 1
    CHECK(alloc.GetType() == 0);

    // ped == nullptr: every non-null follower pair gets a
    // follow task, pair [7] a wander task; null-ped pairs
    // keep their (stale) task pointer.
    {
        RawGroup g;
        g.SetLeader(Ped(g_leader));
        g.pair(0).m_pPed = Ped(g_pedA);
        g.pair(1).m_pPed = nullptr;
        g.pair(2).m_pPed = Ped(g_pedB);
        g.pair(6).m_pPed = Ped(g_pedA); // duplicate ped
        g.pair(7).m_pPed = Ped(g_leader);
        g.SentinelTasks();
        for (int i = 0; i < 8; ++i) {
            g.pair(i).m_iSlot = 100 + i;
            g.pair(i).m_matchID = 200 + i;
            g.pair(i).m_bUsedTask = true;
        }
        ResetCounts();
        const uint8 dir = ExpectedDir(42);
        std::srand(42);
        base.AllocateDefaultTasks(g.group(), nullptr); // slot 0
        CHECK(g_newCalls == 4);
        CHECK(g_newSizes[0] == 0x38 && g_newSizes[1] == 0x38 &&
              g_newSizes[2] == 0x38 && g_newSizes[3] == 0x48);
        CHECK(std::strcmp(g_events, "nfnfnfnw") == 0);
        CHECK(g_followCalls == 3);
        // Pair-index order and offsets (gaps keep their slot).
        const int idx[3] = {0, 2, 6};
        for (int k = 0; k < 3; ++k) {
            CHECK(g_follow[k].self == g.pair(idx[k]).m_pTask);
            CHECK(g_follow[k].group == g.group());
            CHECK(g_follow[k].leader == Ped(g_leader));
            CHECK(g_follow[k].offset.x == 10.0f + idx[k]);
            CHECK(g_follow[k].offset.y == -10.0f - idx[k]);
            CHECK(g_follow[k].offset.z == 0.0f);
        }
        // Separate task per pair, even for the same ped.
        CHECK(g.pair(0).m_pTask != g.pair(6).m_pTask);
        for (int i : {1, 3, 4, 5})
            CHECK(g.pair(i).m_pTask == RawGroup::Sentinel());
        CHECK(g_wanderCalls == 1);
        CHECK(g_wander[0].self == g.pair(7).m_pTask);
        CHECK(g_wander[0].moveState == 4);
        CHECK(g_wander[0].dir == dir);
        CHECK(g_wander[0].minWanderTime == 5000);
        CHECK(g_wander[0].sensibly);
        CHECK(g_wander[0].radius == 0.5f);
        // Pair bookkeeping untouched; overwritten sentinel
        // itself never written (old task not deleted here).
        for (int i = 0; i < 8; ++i) {
            CHECK(g.pair(i).m_iSlot == 100 + i);
            CHECK(g.pair(i).m_matchID == 200 + i);
            CHECK(g.pair(i).m_bUsedTask);
        }
        CHECK(g_sentinel[0] == 0x5A);
        g.FreeTasks();
    }

    // ped != nullptr, a follower: only pairs holding that
    // ped, and rand() is not consumed (pair [7] skipped).
    {
        RawGroup g;
        g.SetLeader(Ped(g_leader));
        g.pair(0).m_pPed = Ped(g_pedA);
        g.pair(3).m_pPed = Ped(g_pedB);
        g.pair(5).m_pPed = Ped(g_pedB);
        g.pair(7).m_pPed = Ped(g_leader);
        g.SentinelTasks();
        ResetCounts();
        std::srand(7);
        alloc.AllocateDefaultTasks(g.group(), Ped(g_pedB));
        const int next = std::rand();
        std::srand(7);
        CHECK(next == std::rand()); // rand untouched
        CHECK(g_newCalls == 2);
        CHECK(std::strcmp(g_events, "nfnf") == 0);
        CHECK(g_follow[0].offset.x == 13.0f);
        CHECK(g_follow[1].offset.x == 15.0f);
        CHECK(g.pair(0).m_pTask == RawGroup::Sentinel());
        CHECK(g.pair(7).m_pTask == RawGroup::Sentinel());
        g.FreeTasks();

        // Ped not in the group: nothing allocated.
        g.SentinelTasks();
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), Ped(g_pedC));
        CHECK(g_newCalls == 0);
        for (int i = 0; i < 8; ++i)
            CHECK(g.pair(i).m_pTask == RawGroup::Sentinel());
    }

    // ped == pair [7] ped only: wander task alone, direction
    // formula pinned across seeds (0..7).
    for (unsigned seed : {1u, 42u, 12345u, 999999u}) {
        RawGroup g;
        g.SetLeader(Ped(g_leader));
        g.pair(0).m_pPed = Ped(g_pedA);
        g.pair(7).m_pPed = Ped(g_leader);
        g.SentinelTasks();
        ResetCounts();
        const uint8 dir = ExpectedDir(seed);
        CHECK(dir < 8);
        std::srand(seed);
        alloc.AllocateDefaultTasks(g.group(), Ped(g_leader));
        CHECK(g_newCalls == 1);
        CHECK(g_newSizes[0] == 0x48);
        CHECK(std::strcmp(g_events, "nw") == 0);
        CHECK(g_wanderCalls == 1);
        CHECK(g_wander[0].dir == dir);
        CHECK(g.pair(0).m_pTask == RawGroup::Sentinel());
        g.FreeTasks();
    }

    // Same ped in a follower pair and pair [7], targeted:
    // both kinds, decided by pair index alone. Null
    // membership leader is passed through as-is.
    {
        RawGroup g;
        g.SetLeader(nullptr);
        g.pair(4).m_pPed = Ped(g_pedA);
        g.pair(7).m_pPed = Ped(g_pedA);
        g.SentinelTasks();
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), Ped(g_pedA));
        CHECK(std::strcmp(g_events, "nfnw") == 0);
        CHECK(g_followCalls == 1);
        CHECK(g_follow[0].leader == nullptr);
        CHECK(g_follow[0].offset.x == 14.0f);
        CHECK(g_wanderCalls == 1);
        g.FreeTasks();
    }

    // Empty group, ped == nullptr: nothing allocated, rand
    // not consumed.
    {
        RawGroup g;
        ResetCounts();
        std::srand(7);
        alloc.AllocateDefaultTasks(g.group(), nullptr);
        const int next = std::rand();
        std::srand(7);
        CHECK(next == std::rand());
        CHECK(g_newCalls == 0);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
