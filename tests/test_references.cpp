// Host tests for CReferences (reversed, NOT verified on
// device). Already-reversed externals (CPedGroup::Process,
// CPedGroupMembership::SetLeader, CPools pool statics,
// CPedGroups::ms_groups) are stubbed weak, attribute in front
// of the out-of-line definition; not-yet-reversed externals
// (FindPlayerPed, FindPlayerVehicle) are stubbed strong,
// only in this test. No libc/std::/global new/delete/
// vtable/typeinfo stubs, and no vptr is ever asserted:
// entities are raw buffers with pReferences at +0x38.
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Pools.h"
#include "../source/game/Core/References.h"
#include "../source/game/Peds/PedGroups.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- fixtures / counters ----
static int cntFindPed = 0, cntFindVehicle = 0;
static int32 lastFindPedArg = 0, lastFindVehicleArg = 0;
static bool lastFindVehicleFlag = true;
static void* g_playerPed = nullptr;
static void* g_playerVehicle = nullptr;
static int cntSetLeader = 0, cntGroupProcess = 0;
static void* lastSetLeaderThis = nullptr;
static void* lastSetLeaderPed = nullptr;
static void* lastProcessThis = nullptr;

// Fake entity: only pReferences (+0x38) is touched.
struct FakeEntity {
    alignas(16) uint8 b[0x60];
    FakeEntity() { std::memset(b, 0, sizeof(b)); }
    CEntity* e() { return reinterpret_cast<CEntity*>(b); }
    CReference*& refs() { return at<CReference*>(b, 0x38); }
};

// Player ped buffer: pReferences +0x38, m_pPlayerData +0x540
// pointing at playerData, m_PlayerGroup at playerData+0x4C.
struct FakePlayerPed {
    alignas(16) uint8 b[0x600];
    alignas(16) uint8 playerData[0xD8];
    FakePlayerPed() {
        std::memset(b, 0, sizeof(b));
        std::memset(playerData, 0, sizeof(playerData));
        at<void*>(b, 0x540) = playerData;
    }
    CEntity* e() { return reinterpret_cast<CEntity*>(b); }
    CReference*& refs() { return at<CReference*>(b, 0x38); }
    void setGroup(int32 group) { at<int32>(playerData, 0x4C) = group; }
};

// ---- weak stubs for already-reversed externals ----
__attribute__((weak)) void CPedGroup::Process() {
    ++cntGroupProcess;
    lastProcessThis = this;
}
__attribute__((weak)) void CPedGroupMembership::SetLeader(CPed* ped) {
    ++cntSetLeader;
    lastSetLeaderThis = this;
    lastSetLeaderPed = ped;
}
// Pool statics (defined strong in Pools.cpp) and ms_groups
// (defined strong in PedGroups.cpp): weak raw storage so the
// real definitions win when linked; no CPedGroup ctor runs.
__attribute__((weak)) CPedPool* CPools::ms_pPedPool = nullptr;
__attribute__((weak)) CVehiclePool* CPools::ms_pVehiclePool = nullptr;
__attribute__((weak)) CObjectPool* CPools::ms_pObjectPool = nullptr;
__attribute__((weak, aligned(16))) uint8 msGroupsRaw[8 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");

// ---- strong stubs for not-yet-reversed externals ----
CPed* FindPlayerPed(int32 player) {
    ++cntFindPed;
    lastFindPedArg = player;
    return reinterpret_cast<CPed*>(g_playerPed);
}
CVehicle* FindPlayerVehicle(int32 player, bool a) {
    ++cntFindVehicle;
    lastFindVehicleArg = player;
    lastFindVehicleFlag = a;
    return reinterpret_cast<CVehicle*>(g_playerVehicle);
}

// Build a reference list on `entity` from owner slots; nodes
// are caller-owned so the free-list splice stays inspectable.
static void LinkRefs(FakeEntity& entity, CReference* nodes,
                     CEntity** slots, int32 count) {
    for (int32 i = 0; i < count; ++i) {
        nodes[i].pNext = i + 1 < count ? &nodes[i + 1] : nullptr;
        nodes[i].ppReferenceAddress = &slots[i];
    }
    entity.refs() = count ? &nodes[0] : nullptr;
}

int main() {
    // Init: poison the pool first; afterwards pEmptyList is
    // aRefs, all 3000 nodes chain in order, every
    // ppReferenceAddress is null, the tail ends the list.
    std::memset(static_cast<void*>(CReferences::aRefs), 0xAB, sizeof(CReferences::aRefs));
    CReferences::pEmptyList = nullptr;
    CReferences::Init();
    CHECK(CReferences::pEmptyList == &CReferences::aRefs[0]);
    CHECK(CReferences::ListSize(CReferences::pEmptyList) == 3000);
    bool chainOk = true;
    for (int32 i = 0; i < 3000; ++i) {
        CReference* want =
            i + 1 < 3000 ? &CReferences::aRefs[i + 1] : nullptr;
        if (CReferences::aRefs[i].pNext != want ||
            CReferences::aRefs[i].ppReferenceAddress != nullptr)
            chainOk = false;
    }
    CHECK(chainOk);
    CHECK(CReferences::aRefs[2999].pNext == nullptr);

    // ListSize: null, single, and a short hand-built list.
    CHECK(CReferences::ListSize(nullptr) == 0);
    CReference nodes[4] = {};
    nodes[0].pNext = &nodes[1];
    nodes[1].pNext = &nodes[2];
    nodes[2].pNext = nullptr;
    CHECK(CReferences::ListSize(&nodes[0]) == 3);
    CHECK(CReferences::ListSize(&nodes[2]) == 1);

    // RemoveReferencesToPlayer, no vehicle and no ped: the
    // vehicle is probed twice only when present, the ped
    // check returns early, no group work happens.
    cntFindPed = cntFindVehicle = 0;
    cntSetLeader = cntGroupProcess = 0;
    g_playerPed = g_playerVehicle = nullptr;
    CReferences::RemoveReferencesToPlayer();
    CHECK(cntFindVehicle == 1);
    CHECK(lastFindVehicleArg == -1 && lastFindVehicleFlag == false);
    CHECK(cntFindPed == 1 && lastFindPedArg == -1);
    CHECK(cntSetLeader == 0 && cntGroupProcess == 0);

    // Vehicle present, ped absent: vehicle references are
    // resolved (owner slots pointing at the vehicle nulled,
    // other slots kept, whole list spliced onto pEmptyList
    // in order, ppReferenceAddress cleared), then early
    // return after the ped check.
    {
        FakeEntity vehicle, other;
        CReference vnodes[3] = {};
        CEntity* slots[3] = {vehicle.e(), other.e(), vehicle.e()};
        LinkRefs(vehicle, vnodes, slots, 3);
        CReference sentinel = {};
        CReferences::pEmptyList = &sentinel;
        g_playerVehicle = vehicle.b;
        g_playerPed = nullptr;
        cntFindPed = cntFindVehicle = 0;
        CReferences::RemoveReferencesToPlayer();
        CHECK(cntFindVehicle == 2);
        CHECK(cntFindPed == 1);
        CHECK(slots[0] == nullptr);
        CHECK(slots[1] == other.e());
        CHECK(slots[2] == nullptr);
        CHECK(vehicle.refs() == nullptr);
        CHECK(CReferences::pEmptyList == &vnodes[0]);
        CHECK(vnodes[0].pNext == &vnodes[1]);
        CHECK(vnodes[1].pNext == &vnodes[2]);
        CHECK(vnodes[2].pNext == &sentinel);
        CHECK(vnodes[0].ppReferenceAddress == nullptr);
        CHECK(vnodes[1].ppReferenceAddress == nullptr);
        CHECK(vnodes[2].ppReferenceAddress == nullptr);
        CHECK(cntSetLeader == 0 && cntGroupProcess == 0);
    }

    // Ped present (no vehicle): ped references resolved the
    // same way, then SetLeader on ms_groups[group].m_membership
    // with the ped, then Process on that group. FindPlayerPed
    // is called 5 times in total (quirk kept).
    {
        FakePlayerPed ped;
        ped.setGroup(3);
        CReference pnodes[2] = {};
        CEntity* slots[2] = {ped.e(), ped.e()};
        for (int32 i = 0; i < 2; ++i) {
            pnodes[i].pNext = i + 1 < 2 ? &pnodes[i + 1] : nullptr;
            pnodes[i].ppReferenceAddress = &slots[i];
        }
        ped.refs() = &pnodes[0];
        CReferences::pEmptyList = nullptr;
        g_playerVehicle = nullptr;
        g_playerPed = ped.b;
        cntFindPed = cntFindVehicle = 0;
        cntSetLeader = cntGroupProcess = 0;
        lastSetLeaderThis = lastSetLeaderPed = lastProcessThis = nullptr;
        CReferences::RemoveReferencesToPlayer();
        CHECK(cntFindVehicle == 1);
        CHECK(cntFindPed == 5);
        CHECK(slots[0] == nullptr && slots[1] == nullptr);
        CHECK(ped.refs() == nullptr);
        CHECK(CReferences::pEmptyList == &pnodes[0]);
        CHECK(pnodes[1].pNext == nullptr);
        CHECK(cntSetLeader == 1);
        CHECK(lastSetLeaderThis ==
              static_cast<void*>(msGroupsRaw + 3 * 0x4A0 + 0x10));
        CHECK(lastSetLeaderPed == static_cast<void*>(ped.b));
        CHECK(cntGroupProcess == 1);
        CHECK(lastProcessThis ==
              static_cast<void*>(msGroupsRaw + 3 * 0x4A0));
    }

    // Ped with no references and group 0: resolve is a no-op,
    // group work still runs.
    {
        FakePlayerPed ped;
        ped.setGroup(0);
        g_playerPed = ped.b;
        g_playerVehicle = nullptr;
        CReferences::pEmptyList = nullptr;
        cntSetLeader = cntGroupProcess = 0;
        CReferences::RemoveReferencesToPlayer();
        CHECK(CReferences::pEmptyList == nullptr);
        CHECK(cntSetLeader == 1 && cntGroupProcess == 1);
        CHECK(lastProcessThis == static_cast<void*>(msGroupsRaw));
    }
    g_playerPed = g_playerVehicle = nullptr;

    // PruneAllReferencesInWorld: fake pools at the real
    // strides. Each pool has a free slot (flag bit 7) whose
    // stale references must be left untouched, an occupied
    // slot with a mix of live/stale nodes, and (ped pool) an
    // occupied slot with no references. Stale nodes land on
    // pEmptyList most-recent-first within an entity, pools
    // in ped/vehicle/object order, slots high to low.
    {
        struct FakePool {
            alignas(16) uint8 storage[3 * 0xC68];
            uint8 flags[3];
            CPool<CPed, CCopPed> pool;
            FakePool(int32 stride, int32 size) {
                std::memset(storage, 0, sizeof(storage));
                std::memset(flags, 0, sizeof(flags));
                pool.m_aStorage =
                    reinterpret_cast<CCopPed*>(storage);
                pool.m_aFlags = flags;
                pool.m_nSize = size;
                pool.m_nFreeIndex = 0;
                pool.m_bOwnsArrays = false;
                pool.m_bDealWithNoMemory = false;
                (void)stride;
            }
            CEntity* entityAt(int32 stride, int32 i) {
                return reinterpret_cast<CEntity*>(storage +
                                                  i * stride);
            }
            CReference*& refsAt(int32 stride, int32 i) {
                return at<CReference*>(storage + i * stride, 0x38);
            }
        };
        FakePool pedPool(0x9C8, 3), vehiclePool(0xC68, 2),
            objectPool(0x220, 2);
        CPools::ms_pPedPool = &pedPool.pool;
        CPools::ms_pVehiclePool =
            reinterpret_cast<CVehiclePool*>(&vehiclePool.pool);
        CPools::ms_pObjectPool =
            reinterpret_cast<CObjectPool*>(&objectPool.pool);

        FakeEntity other;
        CReference pnodes[3] = {}, vnodes[2] = {}, onodes[1] = {},
                   freeNodes[1] = {};
        CEntity* pslots[3] = {other.e(), nullptr, other.e()};
        CEntity* vslots[2] = {other.e(), nullptr};
        CEntity* oslots[1] = {other.e()};
        CEntity* freeSlots[1] = {other.e()};

        // Ped slot 2 (occupied): stale, live, stale.
        pslots[1] = pedPool.entityAt(0x9C8, 2);
        for (int32 i = 0; i < 3; ++i) {
            pnodes[i].pNext = i + 1 < 3 ? &pnodes[i + 1] : nullptr;
            pnodes[i].ppReferenceAddress = &pslots[i];
        }
        pedPool.refsAt(0x9C8, 2) = &pnodes[0];
        // Ped slot 1: free, stale node must survive untouched.
        pedPool.flags[1] = 0x80;
        freeNodes[0].ppReferenceAddress = &freeSlots[0];
        pedPool.refsAt(0x9C8, 1) = &freeNodes[0];
        // Ped slot 0: occupied, no references.
        // Vehicle slot 1 (occupied): stale, live.
        vslots[1] = vehiclePool.entityAt(0xC68, 1);
        vnodes[0].pNext = &vnodes[1];
        vnodes[0].ppReferenceAddress = &vslots[0];
        vnodes[1].ppReferenceAddress = &vslots[1];
        vehiclePool.refsAt(0xC68, 1) = &vnodes[0];
        // Vehicle slot 0: free.
        vehiclePool.flags[0] = 0xFF;
        // Object slot 1: occupied, single stale node.
        onodes[0].ppReferenceAddress = &oslots[0];
        objectPool.refsAt(0x220, 1) = &onodes[0];
        // Object slot 0: occupied, no references.

        CReference sentinel = {};
        CReferences::pEmptyList = &sentinel;
        CReferences::PruneAllReferencesInWorld();

        // Live nodes stay linked on their entities.
        CHECK(pedPool.refsAt(0x9C8, 2) == &pnodes[1]);
        CHECK(pnodes[1].pNext == nullptr);
        CHECK(pnodes[1].ppReferenceAddress == &pslots[1]);
        CHECK(vehiclePool.refsAt(0xC68, 1) == &vnodes[1]);
        CHECK(vnodes[1].pNext == nullptr);
        CHECK(objectPool.refsAt(0x220, 1) == nullptr);
        // Free slot untouched.
        CHECK(pedPool.refsAt(0x9C8, 1) == &freeNodes[0]);
        CHECK(freeNodes[0].ppReferenceAddress == &freeSlots[0]);
        // Owner slots of stale nodes are NOT nulled by prune.
        CHECK(pslots[0] == other.e() && pslots[2] == other.e());
        // Free list order: object stale, vehicle stale, ped
        // stale nodes (second stale before first), sentinel.
        CHECK(CReferences::pEmptyList == &onodes[0]);
        CHECK(onodes[0].pNext == &vnodes[0]);
        CHECK(vnodes[0].pNext == &pnodes[2]);
        CHECK(pnodes[2].pNext == &pnodes[0]);
        CHECK(pnodes[0].pNext == &sentinel);
        CHECK(onodes[0].ppReferenceAddress == nullptr);
        CHECK(vnodes[0].ppReferenceAddress == nullptr);
        CHECK(pnodes[0].ppReferenceAddress == nullptr);
        CHECK(pnodes[2].ppReferenceAddress == nullptr);
        CHECK(CReferences::ListSize(CReferences::pEmptyList) == 5);

        // Zero-size pools are skipped entirely.
        pedPool.pool.m_nSize = 0;
        vehiclePool.pool.m_nSize = 0;
        objectPool.pool.m_nSize = 0;
        CReferences::pEmptyList = &sentinel;
        CReferences::PruneAllReferencesInWorld();
        CHECK(CReferences::pEmptyList == &sentinel);
        CHECK(pedPool.refsAt(0x9C8, 2) == &pnodes[1]);
    }

    if (failures == 0)
        std::printf("test_references: all checks passed\n");
    return failures ? 1 : 0;
}
