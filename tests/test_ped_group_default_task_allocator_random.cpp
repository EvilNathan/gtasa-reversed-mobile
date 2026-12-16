// Host tests for CPedGroupDefaultTaskAllocatorRandom
// (reversed, NOT verified on device). The externals the body
// calls are already reversed (CTask::operator new/delete,
// the CTaskComplexGangFollower / CTaskComplexGangLeader
// ctors, CTaskComplexGangFollower::SetFollowLeader), so
// their stubs are weak (attribute in front of the
// out-of-line definition) and only record/allocate.
// CTaskComplexFollowLeaderInFormation::ms_offsets is defined
// nowhere in the repo yet (only a weak inert stub in
// tests/collision_stubs.cpp), so its definition here is
// strong, with distinct offsets per index; remove it when
// CFollowLeaderOffSets lands with a real definition. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs,
// and no vptr asserts.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Peds/PedGroupDefaultTaskAllocatorRandom.h"
#include "game/Task/TaskComplexFollowLeaderInFormation.h"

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
char g_events[64] = {}; // 'n' new, 'f' follower ctor,
                        // 's' SetFollowLeader, 'l' leader ctor
int g_eventCount = 0;
void Event(char e) { g_events[g_eventCount++] = e; }

struct FollowerCall {
    void* self;
    void* group;
    void* leader;
    uint8 index;
    CVector offset;
    float radius;
};
FollowerCall g_follower[16] = {};
int g_followerCalls = 0;

struct SetCall {
    void* self;
    uint8 followLeader;
};
SetCall g_set[16] = {};
int g_setCalls = 0;

struct LeaderCall {
    void* self;
    void* group;
};
LeaderCall g_leader[16] = {};
int g_leaderCalls = 0;

void ResetCounts() {
    g_newCalls = 0;
    g_eventCount = 0;
    std::memset(g_events, 0, sizeof(g_events));
    g_followerCalls = 0;
    g_setCalls = 0;
    g_leaderCalls = 0;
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
__attribute__((weak)) void StubFollowerCtor(void* self, void* group,
                                            void* leader,
                                            uint8 index,
                                            CVector offset,
                                            float radius)
    asm("_ZN24CTaskComplexGangFollowerC1EP9CPedGroupP4CPedh7CVectorf");
__attribute__((weak)) void StubFollowerCtor(void* self, void* group,
                                            void* leader,
                                            uint8 index,
                                            CVector offset,
                                            float radius) {
    Event('f');
    g_follower[g_followerCalls++] = {self, group, leader, index,
                                     offset, radius};
}
__attribute__((weak)) void StubSetFollowLeader(void* self,
                                               uint8 followLeader)
    asm("_ZN24CTaskComplexGangFollower15SetFollowLeaderEh");
__attribute__((weak)) void StubSetFollowLeader(void* self,
                                               uint8 followLeader) {
    Event('s');
    g_set[g_setCalls++] = {self, followLeader};
}
__attribute__((weak)) void StubLeaderCtor(void* self, void* group)
    asm("_ZN22CTaskComplexGangLeaderC1EP9CPedGroup");
__attribute__((weak)) void StubLeaderCtor(void* self, void* group) {
    Event('l');
    g_leader[g_leaderCalls++] = {self, group};
}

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
// Raw CPedGroup storage: only m_followLeader (group+0x8),
// m_membership.m_pMembers[7] (group+0x50) and the default
// pair array (group+0x378) are touched by the code under
// test.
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

char g_pedA[8], g_pedB[8], g_pedC[8], g_leaderPed[8];
char g_sentinel[8] = {0x5A};
CPed* Ped(char* p) { return reinterpret_cast<CPed*>(p); }
CTask* RawGroup::Sentinel() {
    return reinterpret_cast<CTask*>(g_sentinel);
}
} // namespace

int main() {
    CPedGroupDefaultTaskAllocatorRandom alloc;
    const CPedGroupDefaultTaskAllocator& base = alloc;
    CHECK(sizeof(alloc) == 0x8);
    CHECK(base.GetType() == 5); // vtable slot 1
    CHECK(alloc.GetType() == 5);

    // ped == nullptr, m_followLeader true: every non-null
    // follower pair gets a gang-follower task followed by
    // SetFollowLeader(1), pair [7] a gang-leader task;
    // null-ped pairs keep their (stale) task pointer.
    {
        RawGroup g;
        g.group()->m_followLeader = true;
        g.SetLeader(Ped(g_leaderPed));
        g.pair(0).m_pPed = Ped(g_pedA);
        g.pair(1).m_pPed = nullptr;
        g.pair(2).m_pPed = Ped(g_pedB);
        g.pair(6).m_pPed = Ped(g_pedA); // duplicate ped
        g.pair(7).m_pPed = Ped(g_leaderPed);
        g.SentinelTasks();
        for (int i = 0; i < 8; ++i) {
            g.pair(i).m_iSlot = 100 + i;
            g.pair(i).m_matchID = 200 + i;
            g.pair(i).m_bUsedTask = true;
        }
        ResetCounts();
        base.AllocateDefaultTasks(g.group(), nullptr); // slot 0
        CHECK(g_newCalls == 4);
        CHECK(g_newSizes[0] == 0x60 && g_newSizes[1] == 0x60 &&
              g_newSizes[2] == 0x60 && g_newSizes[3] == 0x48);
        CHECK(std::strcmp(g_events, "nfsnfsnfsnl") == 0);
        CHECK(g_followerCalls == 3);
        // Pair-index order, index arg and offsets (gaps keep
        // their slot).
        const int idx[3] = {0, 2, 6};
        for (int k = 0; k < 3; ++k) {
            CHECK(g_follower[k].self == g.pair(idx[k]).m_pTask);
            CHECK(g_follower[k].group == g.group());
            CHECK(g_follower[k].leader == Ped(g_leaderPed));
            CHECK(g_follower[k].index == idx[k]);
            CHECK(g_follower[k].offset.x == 10.0f + idx[k]);
            CHECK(g_follower[k].offset.y == -10.0f - idx[k]);
            CHECK(g_follower[k].offset.z == 0.0f);
            CHECK(g_follower[k].radius == 10.0f);
            CHECK(g_set[k].self == g.pair(idx[k]).m_pTask);
            CHECK(g_set[k].followLeader == 1);
        }
        // Separate task per pair, even for the same ped.
        CHECK(g.pair(0).m_pTask != g.pair(6).m_pTask);
        for (int i : {1, 3, 4, 5})
            CHECK(g.pair(i).m_pTask == RawGroup::Sentinel());
        CHECK(g_leaderCalls == 1);
        CHECK(g_leader[0].self == g.pair(7).m_pTask);
        CHECK(g_leader[0].group == g.group());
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

    // ped != nullptr, a follower, m_followLeader false:
    // only pairs holding that ped, SetFollowLeader(0).
    {
        RawGroup g;
        g.group()->m_followLeader = false;
        g.SetLeader(Ped(g_leaderPed));
        g.pair(0).m_pPed = Ped(g_pedA);
        g.pair(3).m_pPed = Ped(g_pedB);
        g.pair(5).m_pPed = Ped(g_pedB);
        g.pair(7).m_pPed = Ped(g_leaderPed);
        g.SentinelTasks();
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), Ped(g_pedB));
        CHECK(g_newCalls == 2);
        CHECK(std::strcmp(g_events, "nfsnfs") == 0);
        CHECK(g_follower[0].index == 3);
        CHECK(g_follower[0].offset.x == 13.0f);
        CHECK(g_follower[1].index == 5);
        CHECK(g_follower[1].offset.x == 15.0f);
        CHECK(g_set[0].followLeader == 0);
        CHECK(g_set[1].followLeader == 0);
        CHECK(g_leaderCalls == 0);
        CHECK(g.pair(0).m_pTask == RawGroup::Sentinel());
        CHECK(g.pair(7).m_pTask == RawGroup::Sentinel());
        g.FreeTasks();

        // Ped not in the group: nothing allocated.
        g.SentinelTasks();
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), Ped(g_pedC));
        CHECK(g_newCalls == 0);
        CHECK(g_eventCount == 0);
        for (int i = 0; i < 8; ++i)
            CHECK(g.pair(i).m_pTask == RawGroup::Sentinel());
    }

    // Same ped in a follower pair and pair [7], targeted:
    // both kinds, decided by pair index alone. Null
    // membership leader is passed through as-is.
    {
        RawGroup g;
        g.group()->m_followLeader = true;
        g.SetLeader(nullptr);
        g.pair(4).m_pPed = Ped(g_pedA);
        g.pair(7).m_pPed = Ped(g_pedA);
        g.SentinelTasks();
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), Ped(g_pedA));
        CHECK(std::strcmp(g_events, "nfsnl") == 0);
        CHECK(g_followerCalls == 1);
        CHECK(g_follower[0].leader == nullptr);
        CHECK(g_follower[0].index == 4);
        CHECK(g_follower[0].offset.x == 14.0f);
        CHECK(g_leaderCalls == 1);
        g.FreeTasks();
    }

    // Empty group, ped == nullptr: nothing allocated.
    {
        RawGroup g;
        ResetCounts();
        alloc.AllocateDefaultTasks(g.group(), nullptr);
        CHECK(g_newCalls == 0);
        CHECK(g_eventCount == 0);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
