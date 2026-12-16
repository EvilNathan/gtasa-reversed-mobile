// Host tests for CPedGroupDefaultTaskAllocatorFollowLimited
// (source/game/Peds/PedGroupDefaultTaskAllocatorFollowLimited.cpp).
// Externals are already reversed (CTask::operator new, the
// FollowLeaderInFormation/WanderGang ctors,
// CTaskComplexWander::ms_fTargetRadius), so their recording
// stubs are weak (attribute in front, out-of-line) and yield
// to the real definitions when linked into gtarev.
// ms_offsets is defined nowhere in the repo yet, so the
// fixture below defines it strong with distinct per-index
// values (collision_stubs.cpp only has a weak inert stub).
// No libc/libm/std::/global new/delete/vtable/typeinfo stubs
// (rand is the real libc one, seeded), and no vptr asserts.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game/Peds/PedGroup.h"
#include "game/Peds/PedGroupDefaultTaskAllocatorFollowLimited.h"
#include "game/Task/TaskComplexFollowLeaderInFormation.h"
#include "game/Task/TaskComplexWanderGang.h"

#define CHECK(x) assert(x)

namespace {
struct FollowCall {
    void* self;
    void* group;
    void* leader;
    float x, y, z, maxDist;
};
struct WanderCall {
    void* self;
    int32 moveState;
    uint8 dir;
    int32 minWanderTime;
    bool sensibly;
    float radius;
};
FollowCall g_follow[8];
int g_followCount = 0;
WanderCall g_wander[2];
int g_wanderCount = 0;
std::size_t g_newSizes[16];
int g_newCount = 0;
alignas(16) char g_pool[16][0x48];

void Reset() {
    g_followCount = g_wanderCount = g_newCount = 0;
    std::memset(g_pool, 0, sizeof(g_pool));
}
} // namespace

// --- weak stubs (already reversed elsewhere) ----------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_newSizes[g_newCount] = size;
    return g_pool[g_newCount++];
}
__attribute__((weak)) void StubFollowCtor(void* self, void* group,
                                         void* leader,
                                         const float* offset,
                                         float maxDist)
    asm("_ZN35CTaskComplexFollowLeaderInFormationC1EP9CPedGroupP4CPedRK7CVectorf");
__attribute__((weak)) void StubFollowCtor(void* self, void* group,
                                         void* leader,
                                         const float* offset,
                                         float maxDist) {
    g_follow[g_followCount++] = {self, group, leader, offset[0],
                                 offset[1], offset[2], maxDist};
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
    g_wander[g_wanderCount++] = {self, moveState, dir, minWanderTime,
                                 sensibly, radius};
}
} // extern "C"

__attribute__((weak)) const float
    CTaskComplexWander::ms_fTargetRadius = 0.5f;

// Strong fixture: defined nowhere in the repo yet.
const CFollowLeaderOffSets
    CTaskComplexFollowLeaderInFormation::ms_offsets = {
        {{1.0f, -1.0f}, {2.0f, -2.0f}, {3.0f, -3.0f}, {4.0f, -4.0f},
         {5.0f, -5.0f}, {6.0f, -6.0f}, {7.0f, -7.0f}, {8.0f, -8.0f}},
        {},
        0.0f};

namespace {
alignas(16) char g_groupMem[sizeof(CPedGroup)];
int g_pedIds[8];
int g_oldTask;
CPed* Ped(int i) { return reinterpret_cast<CPed*>(&g_pedIds[i]); }

// Zeroed group (no ctor: only the fields the allocator reads
// are set), all 8 default pairs populated, leader = member 7.
CPedGroup* MakeGroup() {
    std::memset(g_groupMem, 0, sizeof(g_groupMem));
    auto* group = reinterpret_cast<CPedGroup*>(g_groupMem);
    for (int i = 0; i < 8; i++) {
        auto& pair = group->m_intelligence.m_defaultPedTaskPairs[i];
        pair.m_pPed = Ped(i);
        pair.m_pTask = reinterpret_cast<CTask*>(&g_oldTask);
        pair.m_iSlot = 100 + i;
        pair.m_matchID = 200 + i;
        pair.m_bUsedTask = true;
    }
    group->m_membership.m_pMembers[7] = Ped(7);
    return group;
}

uint8 ExpectedDir(int seed) {
    std::srand(seed);
    return static_cast<uint8>(static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) * (1.0f / 65536.0f) *
        8.0f));
}
} // namespace

int main() {
    CPedGroupDefaultTaskAllocatorFollowLimited alloc;
    const CPedGroupDefaultTaskAllocator* base = &alloc;
    CHECK(base->GetType() == 1);
    CHECK(sizeof(alloc) == 0x8);

    // ped == nullptr: pairs 0..6 follow, pair 7 wanders.
    {
        Reset();
        CPedGroup* group = MakeGroup();
        group->m_intelligence.m_defaultPedTaskPairs[2].m_pPed =
            nullptr;
        std::srand(12345);
        base->AllocateDefaultTasks(group, nullptr);
        CHECK(g_followCount == 6);
        CHECK(g_wanderCount == 1);
        CHECK(g_newCount == 7);
        int expectIdx[6] = {0, 1, 3, 4, 5, 6};
        for (int k = 0; k < 6; k++) {
            int i = expectIdx[k];
            CHECK(g_newSizes[k] == 0x40);
            CHECK(g_follow[k].group == group);
            CHECK(g_follow[k].leader == Ped(7));
            CHECK(g_follow[k].x == i + 1.0f);
            CHECK(g_follow[k].y == -(i + 1.0f));
            CHECK(g_follow[k].z == 0.0f);
            CHECK(g_follow[k].maxDist == 10.0f);
            auto& pair =
                group->m_intelligence.m_defaultPedTaskPairs[i];
            CHECK(pair.m_pTask ==
                  reinterpret_cast<CTask*>(g_follow[k].self));
            // Quirk: slot/match/used untouched, old task leaked.
            CHECK(pair.m_iSlot == 100 + i);
            CHECK(pair.m_matchID == 200 + i);
            CHECK(pair.m_bUsedTask);
        }
        // Null-ped pair untouched.
        CHECK(group->m_intelligence.m_defaultPedTaskPairs[2].m_pTask ==
              reinterpret_cast<CTask*>(&g_oldTask));
        CHECK(g_newSizes[6] == 0x48);
        CHECK(g_wander[0].moveState == 4);
        CHECK(g_wander[0].dir == ExpectedDir(12345));
        CHECK(g_wander[0].dir < 8);
        CHECK(g_wander[0].minWanderTime == 5000);
        CHECK(g_wander[0].sensibly);
        CHECK(g_wander[0].radius == 0.5f);
        CHECK(group->m_intelligence.m_defaultPedTaskPairs[7].m_pTask ==
              reinterpret_cast<CTask*>(g_wander[0].self));
    }

    // ped filter: only the matching follower; rand not consumed.
    {
        Reset();
        CPedGroup* group = MakeGroup();
        std::srand(999);
        alloc.AllocateDefaultTasks(group, Ped(3));
        CHECK(g_followCount == 1);
        CHECK(g_wanderCount == 0);
        CHECK(g_follow[0].x == 4.0f && g_follow[0].y == -4.0f);
        std::srand(999);
        int first = std::rand();
        std::srand(999);
        alloc.AllocateDefaultTasks(group, Ped(3));
        CHECK(std::rand() == first);
        // Unknown ped: nothing allocated.
        Reset();
        int stranger = 0;
        alloc.AllocateDefaultTasks(
            group, reinterpret_cast<CPed*>(&stranger));
        CHECK(g_newCount == 0);
    }

    // ped == pair[7] ped: only the wander task.
    {
        Reset();
        CPedGroup* group = MakeGroup();
        std::srand(42);
        alloc.AllocateDefaultTasks(group, Ped(7));
        CHECK(g_followCount == 0);
        CHECK(g_wanderCount == 1);
        CHECK(g_wander[0].dir == ExpectedDir(42));
    }

    // Leader member null: follow ctor still gets nullptr leader.
    {
        Reset();
        CPedGroup* group = MakeGroup();
        group->m_membership.m_pMembers[7] = nullptr;
        alloc.AllocateDefaultTasks(group, Ped(0));
        CHECK(g_followCount == 1);
        CHECK(g_follow[0].leader == nullptr);
    }

    std::printf("ok\n");
    return 0;
}
