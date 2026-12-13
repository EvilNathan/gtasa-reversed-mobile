// Host tests for CPedGroupMembership (reversed, NOT verified
// on device). Every external function is already reversed, so
// its stub is weak (attribute in front). No libc/std::/new/
// delete/vtable/typeinfo stubs; rand is the real libc rand,
// reseeded per check. MI_GANG_* and CPools::ms_pPedPool are
// external data fixtures defined here.
#include "../source/game/Peds/PedGroupMembership.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
struct Blob {
    alignas(16) uint8 b[0x1000];
    Blob() { std::memset(b, 0, sizeof(b)); }
    void* p() { return b; }
    template <typename T> T* as() { return reinterpret_cast<T*>(b); }
};

// ---- weak stubs for already-reversed externals ----
static int cntReg = 0, cntClean = 0, cntSetDM = 0, cntRestore = 0;
static int cntBlip = 0, cntGive = 0;
static void* lastRegPed = nullptr;
static int32 lastSetDMArg = -1, lastBlipType = -1, lastBlipHandle = -1;
static int32 lastGiveObject = -1, lastGiveArg = -1;
static void* lastGivePed = nullptr;

__attribute__((weak)) void stubReg(void* ped, void**)
    __asm__("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void stubReg(void* ped, void**) {
    cntReg++;
    lastRegPed = ped;
}
__attribute__((weak)) void stubClean(void*, void**)
    __asm__("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void stubClean(void*, void**) { cntClean++; }
// Fake ped flags live in padding bytes: +0x549 player,
// +0x54A alive. nullptr counts as player so the original's
// null-slot IsPlayer call is observable without crashing.
__attribute__((weak)) bool stubIsPlayer(const void* ped)
    __asm__("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool stubIsPlayer(const void* ped) {
    return !ped || at<uint8>(const_cast<void*>(ped), 0x549) != 0;
}
__attribute__((weak)) bool stubIsAlive(const void* ped)
    __asm__("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool stubIsAlive(const void* ped) {
    return ped && at<uint8>(const_cast<void*>(ped), 0x54A) != 0;
}
__attribute__((weak)) void* stubGive(void* ped, int32 object, uint8 arg)
    __asm__("_ZN4CPed21GiveObjectToPedToHoldEih");
__attribute__((weak)) void* stubGive(void* ped, int32 object, uint8 arg) {
    cntGive++;
    lastGivePed = ped;
    lastGiveObject = object;
    lastGiveArg = arg;
    return nullptr;
}
__attribute__((weak)) void stubSetDM(void*, int32 type)
    __asm__("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
__attribute__((weak)) void stubSetDM(void*, int32 type) {
    cntSetDM++;
    lastSetDMArg = type;
}
__attribute__((weak)) void stubRestore(void*)
    __asm__("_ZN16CPedIntelligence27RestorePedDecisionMakerTypeEv");
__attribute__((weak)) void stubRestore(void*) { cntRestore++; }
__attribute__((weak)) void stubBlip(int32 type, int32 handle)
    __asm__("_ZN6CRadar18ClearBlipForEntityE9eBlipTypei");
__attribute__((weak)) void stubBlip(int32 type, int32 handle) {
    cntBlip++;
    lastBlipType = type;
    lastBlipHandle = handle;
}

// ---- external data fixtures (values are test-local) ----
uint16 MI_GANG_SMOKE = 111;
uint16 MI_GANG_DRINK = 222;
alignas(16) static uint8 poolObjects[0x4000];
static Blob poolFlags;
struct PoolHead { uint8* objects; uint8* flags; };
static PoolHead poolHead{poolObjects, poolFlags.b};
extern "C" void* stubPedPool __asm__("_ZN6CPools11ms_pPedPoolE");
void* stubPedPool = &poolHead;

// ---- fake ped/group setup ----
static int intelSentinel;
static void initPed(Blob& ped, bool player = false, bool alive = true) {
    std::memset(ped.b, 0, sizeof(ped.b));
    at<void*>(ped.p(), 0x538) = &intelSentinel;
    at<uint8>(ped.p(), 0x549) = player;
    at<uint8>(ped.p(), 0x54A) = alive;
}
static void setPos(Blob& ped, float x, float y, float z) {
    at<float>(ped.p(), 0x8) = x;
    at<float>(ped.p(), 0xC) = y;
    at<float>(ped.p(), 0x10) = z;
}
static void resetCounts() {
    cntReg = cntClean = cntSetDM = cntRestore = cntBlip = cntGive = 0;
}

int main() {
    Blob group, p0, p1, p2, p3, leader;
    initPed(p0); initPed(p1); initPed(p2); initPed(p3); initPed(leader);

    // Ctor: members null, separation 60, m_pPedGroup untouched.
    {
        alignas(16) uint8 raw[sizeof(CPedGroupMembership)];
        std::memset(raw, 0xAA, sizeof(raw));
        auto* m = new (raw) CPedGroupMembership();
        CHECK(m->CountMembers() == 0);
        CHECK(m->m_fMaxSeparation == 60.0f);
        CHECK(at<uint8>(raw, 0) == 0xAA);
        m->~CPedGroupMembership();
    }
    CHECK(CPedGroupMembership::ms_fMaxSeparation == 60.0f);
    CHECK(CPedGroupMembership::ms_fPlayerGroupMaxSeparation == 80.0f);

    CPedGroupMembership m;
    m.m_pPedGroup = group.as<CPedGroup>();
    CHECK(m.GetLeader() == nullptr);
    CHECK(!m.IsMember(nullptr) && !m.IsFollower(nullptr));
    CHECK(!m.IsLeader(nullptr));

    // AddMember / queries / counts (leader is slot 7).
    resetCounts();
    m.AddMember(p0.as<CPed>(), 0);
    m.AddMember(p1.as<CPed>(), 2);
    m.AddMember(leader.as<CPed>(), 7);
    CHECK(cntReg == 3 && cntSetDM == 3 && lastSetDMArg == 0);
    CHECK(m.GetMember(0) == p0.as<CPed>());
    CHECK(m.GetLeader() == leader.as<CPed>());
    CHECK(m.IsMember(leader.as<CPed>()) && m.IsLeader(leader.as<CPed>()));
    CHECK(m.IsFollower(p0.as<CPed>()) && !m.IsFollower(leader.as<CPed>()));
    CHECK(m.CountMembers() == 3 && m.CountMembersExcludingLeader() == 2);

    // RemoveMember(CPed*): cleanup + restore, slot cleared.
    resetCounts();
    m.RemoveMember(p0.as<CPed>());
    CHECK(m.GetMember(0) == nullptr);
    CHECK(cntClean == 1 && cntRestore == 1 && cntBlip == 0);
    m.RemoveMember(p3.as<CPed>()); // not a member: no-op
    CHECK(cntClean == 1);
    // Quirk: nullptr matches the first empty slot.
    m.RemoveMember(nullptr);
    CHECK(cntClean == 1 && cntRestore == 1); // null slot: IsPlayer stub true

    // From / copy ctor: all 8 slots registered (nulls too),
    // group + separation copied.
    m.m_fMaxSeparation = 42.0f;
    resetCounts();
    CPedGroupMembership copy(m);
    CHECK(cntReg == 8);
    CHECK(copy.GetMember(2) == p1.as<CPed>());
    CHECK(copy.GetLeader() == leader.as<CPed>());
    CHECK(copy.m_pPedGroup == group.as<CPedGroup>());
    CHECK(copy.m_fMaxSeparation == 42.0f);
    copy.Flush();
    CHECK(copy.CountMembers() == 0);
    m.Flush();

    // RemoveMember(int) blip path + player-leader flag bit.
    {
        // ped placed at pool index 2 for the handle
        uint8* slot = poolObjects + 2 * 0x9C8;
        std::memset(slot, 0, 0x900);
        at<void*>(slot, 0x538) = &intelSentinel;
        at<uint8>(slot, 0x54A) = 1;
        at<uint64>(slot, 0x58C) = 0x2000;
        poolFlags.b[2] = 0xAB;
        Blob playerLeader;
        initPed(playerLeader, true);
        at<void*>(playerLeader.p(), 0x540) = &intelSentinel;
        m.AddMember(playerLeader.as<CPed>(), 7);
        m.AddMember(reinterpret_cast<CPed*>(slot), 1);
        resetCounts();
        m.RemoveMember(1);
        CHECK(cntBlip == 1 && lastBlipType == 2);
        CHECK(lastBlipHandle == ((2 << 8) | 0xAB));
        CHECK((at<uint64>(slot, 0x58C) & 0x2000) == 0);
        CHECK((at<uint64>(slot, 0x584) >> 52 & 1) == 1);
        CHECK(cntRestore == 1);
        // Player ped removal: no restore/blip.
        resetCounts();
        m.RemoveMember(7);
        CHECK(cntRestore == 0 && cntBlip == 0 && cntClean == 1);
        m.Flush();
    }

    // RemoveAllFollowers / RemoveNFollowers skip leader and
    // (conditionally) CharCreatedBy == 2.
    initPed(p0); initPed(p1); initPed(p2); initPed(leader);
    at<uint8>(p1.p(), 0x548) = 2;
    m.AddMember(p0.as<CPed>(), 0);
    m.AddMember(p1.as<CPed>(), 1);
    m.AddMember(p2.as<CPed>(), 2);
    m.AddMember(leader.as<CPed>(), 7);
    m.RemoveNFollowers(1); // removes p0 only, count not spent on p1
    CHECK(!m.GetMember(0) && m.GetMember(1) && m.GetMember(2));
    m.RemoveNFollowers(5); // p1 skipped (mission), p2 removed
    CHECK(m.GetMember(1) && !m.GetMember(2) && m.GetLeader());
    m.RemoveAllFollowers(true); // keeps mission ped + leader
    CHECK(m.GetMember(1) && m.GetLeader());
    m.RemoveAllFollowers(false);
    CHECK(!m.GetMember(1) && m.GetLeader());
    m.Flush();

    // GetObjectForPedToHold branches via reseeded rand.
    {
        int seen[3] = {};
        for (unsigned seed = 1; seed < 10000 && !(seen[0] && seen[1] && seen[2]); seed++) {
            std::srand(seed);
            float v = static_cast<float>(std::rand() & 0xFFFF);
            v *= 1.0f / 65536.0f;
            v *= 100.0f;
            int32 roll = static_cast<int32>(v);
            int32 expect = roll <= 32 ? 111 : roll <= 65 ? 222 : -1;
            std::srand(seed);
            CHECK(m.GetObjectForPedToHold() == expect);
            seen[expect == 111 ? 0 : expect == 222 ? 1 : 2] = 1;
        }
        CHECK(seen[0] && seen[1] && seen[2]);
    }

    // SetLeader: promotes follower, replaces old leader,
    // gang object only when group flag clear + unarmed.
    initPed(p0); initPed(leader);
    std::memset(group.b, 0, sizeof(group.b));
    m.m_pPedGroup = group.as<CPedGroup>();
    m.AddMember(p0.as<CPed>(), 3);
    m.AddMember(leader.as<CPed>(), 7);
    at<uint8>(group.p(), 0x498) = 1; // suppress handout
    resetCounts();
    m.SetLeader(p0.as<CPed>());
    CHECK(m.GetLeader() == p0.as<CPed>() && !m.GetMember(3));
    CHECK(cntGive == 0);
    at<uint8>(group.p(), 0x498) = 0;
    at<int32>(p1.p(), 0x730) = 5; // armed current slot
    initPed(p1);
    at<int32>(p1.p(), 0x730) = 5;
    resetCounts();
    m.SetLeader(p1.as<CPed>());
    CHECK(m.GetLeader() == p1.as<CPed>() && cntGive == 0);
    // Unarmed: handout happens iff roll <= 65; force via seed.
    initPed(p2);
    for (unsigned seed = 1;; seed++) {
        std::srand(seed);
        float v = static_cast<float>(std::rand() & 0xFFFF);
        v *= 1.0f / 65536.0f;
        v *= 100.0f;
        if (static_cast<int32>(v) <= 32) {
            std::srand(seed);
            break;
        }
    }
    resetCounts();
    m.SetLeader(p2.as<CPed>());
    CHECK(cntGive == 1 && lastGivePed == p2.p());
    CHECK(lastGiveObject == 111 && lastGiveArg == 1);
    m.Flush();

    // AddFollower: flag bits cleared even for duplicate/full,
    // first empty follower slot used.
    initPed(leader, true);
    at<void*>(leader.p(), 0x540) = &intelSentinel;
    m.AddMember(leader.as<CPed>(), 7);
    initPed(p0);
    at<uint64>(p0.p(), 0x584) = 1ULL << 52;
    at<uint64>(p0.p(), 0x58C) = 0x02000000ULL;
    at<uint8>(group.p(), 0x498) = 1;
    m.AddFollower(p0.as<CPed>());
    CHECK(m.GetMember(0) == p0.as<CPed>());
    CHECK(at<uint64>(p0.p(), 0x584) == 0);
    CHECK(at<uint64>(p0.p(), 0x58C) == 0);
    at<uint64>(p0.p(), 0x58C) = 0x02000000ULL;
    m.AddFollower(p0.as<CPed>()); // duplicate: still clears
    CHECK(m.CountMembersExcludingLeader() == 1);
    CHECK(at<uint64>(p0.p(), 0x58C) == 0);
    Blob extra[7];
    for (int i = 0; i < 6; i++) {
        initPed(extra[i]);
        m.AddFollower(extra[i].as<CPed>());
    }
    CHECK(m.CountMembersExcludingLeader() == 7);
    initPed(extra[6]);
    at<uint64>(extra[6].p(), 0x58C) = 0x02000000ULL;
    m.AddFollower(extra[6].as<CPed>()); // full
    CHECK(!m.IsMember(extra[6].as<CPed>()));
    CHECK(at<uint64>(extra[6].p(), 0x58C) == 0);
    m.Flush();

    // AppointNewLeader: first follower promoted; no-op cases.
    m.AppointNewLeader();
    CHECK(!m.GetLeader());
    initPed(p1); initPed(p2);
    m.AddMember(p2.as<CPed>(), 4);
    m.AddMember(p1.as<CPed>(), 1);
    m.AppointNewLeader();
    CHECK(m.GetLeader() == p1.as<CPed>() && !m.GetMember(1));
    CHECK(m.GetMember(4) == p2.as<CPed>());
    m.AppointNewLeader(); // leader exists: no-op
    CHECK(m.GetLeader() == p1.as<CPed>());
    m.Flush();

    // Process: dead follower out, dead non-player leader
    // replaced by first follower, separation removal.
    initPed(leader); initPed(p0); initPed(p1); initPed(p2);
    setPos(leader, 0, 0, 0);
    setPos(p0, 10, 0, 0);       // within 60
    setPos(p1, 100, 0, 0);      // too far, same area -> out
    setPos(p2, 100, 0, 0);      // too far, other area -> kept
    at<uint8>(p2.p(), 0x4B) = 3;
    m.m_fMaxSeparation = 60.0f;
    m.AddMember(p0.as<CPed>(), 0);
    m.AddMember(p1.as<CPed>(), 1);
    m.AddMember(p2.as<CPed>(), 2);
    m.AddMember(leader.as<CPed>(), 7);
    m.Process();
    CHECK(m.GetMember(0) && !m.GetMember(1) && m.GetMember(2));
    at<uint8>(p0.p(), 0x54A) = 0; // dead follower
    m.Process();
    CHECK(!m.GetMember(0));
    at<uint8>(leader.p(), 0x54A) = 0; // dead leader -> p2 promoted
    m.Process();
    CHECK(m.GetLeader() == p2.as<CPed>() && !m.GetMember(2));
    m.Flush();
    // Dead player leader is kept; flag 0x40 follower kept far.
    initPed(leader, true, false);
    initPed(p0);
    setPos(leader, 0, 0, 0);
    setPos(p0, 500, 0, 0);
    at<uint8>(p0.p(), 0x58D) = 0x40;
    m.AddMember(p0.as<CPed>(), 0);
    m.AddMember(leader.as<CPed>(), 7);
    m.Process();
    CHECK(m.GetLeader() == leader.as<CPed>() && m.GetMember(0));
    m.Flush();
    // Matrix position path.
    initPed(leader); initPed(p0);
    Blob matrix;
    at<void*>(leader.p(), 0x18) = matrix.p();
    at<float>(matrix.p(), 0x30) = 1000.0f;
    setPos(p0, 1000, 0, 0);
    m.AddMember(p0.as<CPed>(), 0);
    m.AddMember(leader.as<CPed>(), 7);
    m.Process();
    CHECK(m.GetMember(0) != nullptr);
    m.Flush();

    if (failures == 0)
        std::printf("all ped group membership tests passed\n");
    return failures ? 1 : 0;
}
