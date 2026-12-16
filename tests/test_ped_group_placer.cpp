// Host tests for CPedGroupPlacer (reversed, NOT verified
// on device). Already-reversed externals are stubbed weak
// (attribute in front of the out-of-line definition);
// not-yet-reversed externals (FindPlayerPed,
// CPedPlacement::IsPositionClearForPed) are stubbed strong,
// only in this test. No libc/std::/global new/delete/
// vtable/typeinfo stubs; rand is the real libc rand, seeded
// per test. Fake peds are raw buffers with the TERAMATI
// field offsets.
#undef NDEBUG
#include "../source/game/Peds/PedGroupPlacer.h"
#include "../source/game/Core/Vector.h"
#include "../source/game/Peds/PedGroups.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- fixture state ----
static int cntAddGroup, cntMembershipFlush, cntIntelligenceFlush;
static int cntMembershipProcess, cntIntelligenceProcess;
static void* leaderSet;
static void* followersAdded[8];
static int cntFollowersAdded;
static const void* allocatorSet;
static bool g_sphereVisible;
static float g_multiplier;
static int cntGround;
static bool g_groundHit[16];
static float g_groundZ[16];
static int cntChooseGang, lastGang;
static int g_model;
static int cntAddPed, g_addPedFailAt; // 1-based, 0 = never
static void* createdPeds[16];
static int cntCreated;
static void* removedPeds[16];
static int cntRemoved;
static bool g_losClear;
static int cntLos;
static void* alphaClumps[16];
static int alphaValues[16];
static int cntAlpha;
static int cntBeInGroup;
static int beInGroupIds[16];
static bool beInGroupLeader[16];
static int cntWander;
static int wanderArgs[16][3];
static bool wanderFlag[16];
static float wanderRadius[16];
static int cntSetTask;
static int setTaskSlots[32];
static bool g_clearInitial, g_clearPerPed;
static float lastClearRadius;
static int cntClearInitial, cntClearPerPed;
static void* g_entitySlots[9];
static int g_entityFromCall; // per-ped clear call to fill from

struct FakePed {
    alignas(16) uint8 bytes[0x800];
};
static FakePed pedPool[16];
static FakePed playerPed;
static uint8 modelInfo[0x80];
static uint8 colModel[0x40];
static char taskPool[16][0x48];
static int cntTaskNew;

static void initPed(void* ped, const CVector& pos) {
    std::memset(ped, 0, 0x800);
    at<void*>(ped, 0x18) = nullptr; // no matrix: inline pos
    at<CVector>(ped, 0x8) = pos;
    at<void*>(ped, 0x20) = static_cast<uint8*>(ped) + 0x100;
    at<void*>(ped, 0x538) = static_cast<uint8*>(ped) + 0x600;
    at<float>(ped, 0x6C4) = -9.0f;
    at<float>(ped, 0x6C8) = -9.0f;
}

// ---- weak data: already-reversed statics ----
__attribute__((weak)) bool CPedGroups::ms_activeGroups[8];
__attribute__((weak)) CPedGroup CPedGroups::ms_groups[8];
__attribute__((weak)) char stubTheCamera[16] asm("TheCamera");
__attribute__((weak)) void* stubModelInfoPtrs[64]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) float stubMsOffsets[16]
    asm("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");
__attribute__((weak)) char stubFollowAlloc[8]
    asm("_ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE");
__attribute__((weak)) char stubStandAlloc[8]
    asm("_ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE");
__attribute__((weak)) char stubRandomAlloc[8]
    asm("_ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE");
__attribute__((weak)) float stubWanderRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");

// ---- weak stubs: already-reversed externals ----
__attribute__((weak)) CPedGroupMembership::CPedGroupMembership() {
    for (auto& m : m_pMembers) m = nullptr;
    m_fMaxSeparation = 60.0f;
}
__attribute__((weak)) CPedGroupMembership::~CPedGroupMembership() {}
__attribute__((weak)) void CPedGroupMembership::Flush() {
    cntMembershipFlush++;
    for (auto& m : m_pMembers) m = nullptr;
}
__attribute__((weak)) void CPedGroupMembership::Process() {
    cntMembershipProcess++;
}
__attribute__((weak)) void
CPedGroupMembership::SetLeader(CPed* ped) {
    leaderSet = ped;
    m_pMembers[7] = ped;
}
__attribute__((weak)) void
CPedGroupMembership::AddFollower(CPed* ped) {
    followersAdded[cntFollowersAdded++] = ped;
}
__attribute__((weak)) CPedGroupIntelligence::CPedGroupIntelligence()
    : m_pPedGroup(nullptr), m_pCurrentEvent(nullptr),
      m_pHighestPriorityEvent(nullptr),
      m_pDefaultTaskAllocator(nullptr),
      m_pPrimaryTaskAllocator(nullptr),
      m_pEventResponseTaskAllocator(nullptr),
      m_iDecisionMaker(0), m_iSequenceTaskID(0) {}
__attribute__((weak))
CPedGroupIntelligence::~CPedGroupIntelligence() {}
__attribute__((weak)) void CPedGroupIntelligence::Flush() {
    cntIntelligenceFlush++;
}
__attribute__((weak)) void CPedGroupIntelligence::Process() {
    cntIntelligenceProcess++;
}
__attribute__((weak)) void
CPedGroupIntelligence::SetDefaultTaskAllocator(
    const CPedGroupDefaultTaskAllocator* alloc) {
    allocatorSet = alloc;
    m_pDefaultTaskAllocator = alloc;
}
__attribute__((weak)) CPedGroup::CPedGroup()
    : m_lastPedRespondedTo(nullptr), m_followLeader(false),
      m_iGroupCreatedBy(0) {}
__attribute__((weak)) CPedGroup::~CPedGroup() {}
__attribute__((weak)) int32 CPedGroups::AddGroup() {
    cntAddGroup++;
    for (int32 i = 0; i < 8; i++) {
        if (ms_activeGroups[i])
            continue;
        ms_activeGroups[i] = true;
        ms_groups[i].m_membership.Flush();
        ms_groups[i].m_intelligence.Flush();
        ms_groups[i].m_iGroupCreatedBy = 0;
        return i;
    }
    return -1;
}
__attribute__((weak)) bool stubIsSphereVisible(void*,
                                                const CVector&,
                                                float radius)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
__attribute__((weak)) bool stubIsSphereVisible(void*,
                                                const CVector&,
                                                float radius) {
    CHECK(radius == 3.0f);
    return g_sphereVisible;
}
__attribute__((weak)) float stubMultiplier()
    asm("_ZN11CPopulation25PedCreationDistMultiplierEv");
__attribute__((weak)) float stubMultiplier() {
    return g_multiplier;
}
__attribute__((weak)) float stubGroundZ(float, float, float,
                                         bool* hit, void**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
__attribute__((weak)) float stubGroundZ(float, float, float,
                                         bool* hit, void**) {
    int i = cntGround++;
    *hit = g_groundHit[i < 16 ? i : 15];
    return g_groundZ[i < 16 ? i : 15];
}
__attribute__((weak)) int32 stubChooseGang(int32 gang)
    asm("_ZN11CPopulation20ChooseGangOccupationEi");
__attribute__((weak)) int32 stubChooseGang(int32 gang) {
    cntChooseGang++;
    lastGang = gang;
    return g_model;
}
__attribute__((weak)) void* stubAddPed(ePedType, uint32,
                                        const CVector& pos, bool)
    asm("_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb");
__attribute__((weak)) void* stubAddPed(ePedType, uint32,
                                        const CVector& pos, bool) {
    cntAddPed++;
    if (cntAddPed == g_addPedFailAt)
        return nullptr;
    void* ped = &pedPool[cntCreated];
    initPed(ped, pos);
    createdPeds[cntCreated++] = ped;
    return ped;
}
__attribute__((weak)) void stubRemovePed(void* ped)
    asm("_ZN11CPopulation9RemovePedEP4CPed");
__attribute__((weak)) void stubRemovePed(void* ped) {
    removedPeds[cntRemoved++] = ped;
}
__attribute__((weak)) bool stubLos(const CVector&, const CVector&,
                                    bool a, bool, bool, bool,
                                    bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool stubLos(const CVector&, const CVector&,
                                    bool a, bool, bool, bool,
                                    bool, bool, bool) {
    cntLos++;
    CHECK(a);
    return g_losClear;
}
__attribute__((weak)) void stubSetClumpAlpha(void* clump,
                                              int32 alpha)
    asm("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi");
__attribute__((weak)) void stubSetClumpAlpha(void* clump,
                                              int32 alpha) {
    alphaClumps[cntAlpha] = clump;
    alphaValues[cntAlpha] = alpha;
    cntAlpha++;
}
__attribute__((weak)) float stubAngle(float, float, float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float stubAngle(float, float, float, float) {
    return 1.25f;
}
__attribute__((weak)) void* stubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* stubTaskNew(std::size_t size) {
    CHECK(size == 0x48);
    return taskPool[cntTaskNew++];
}
__attribute__((weak)) void stubBeInGroupCtor(void*, int32 id,
                                              bool leader)
    asm("_ZN21CTaskComplexBeInGroupC1Eib");
__attribute__((weak)) void stubBeInGroupCtor(void*, int32 id,
                                              bool leader) {
    beInGroupIds[cntBeInGroup] = id;
    beInGroupLeader[cntBeInGroup] = leader;
    cntBeInGroup++;
}
__attribute__((weak)) void stubWanderCtor(void*, int32 a, uint8 dir,
                                           int32 b, bool flag,
                                           float radius)
    asm("_ZN22CTaskComplexWanderGangC1Eihibf");
__attribute__((weak)) void stubWanderCtor(void*, int32 a, uint8 dir,
                                           int32 b, bool flag,
                                           float radius) {
    wanderArgs[cntWander][0] = a;
    wanderArgs[cntWander][1] = dir;
    wanderArgs[cntWander][2] = b;
    wanderFlag[cntWander] = flag;
    wanderRadius[cntWander] = radius;
    cntWander++;
}
__attribute__((weak)) void stubSetTask(void*, void*, int32 slot,
                                        bool)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void stubSetTask(void*, void*, int32 slot,
                                        bool) {
    setTaskSlots[cntSetTask++] = slot;
}

// ---- strong stubs: not yet reversed ----
void* stubFindPlayerPed(int32)
    asm("_Z13FindPlayerPedi");
void* stubFindPlayerPed(int32) { return &playerPed; }
bool stubIsPositionClear(const CVector&, float radius,
                         int32 maxEntities, void** entities,
                         uint8, uint8, uint8)
    asm("_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfiPP7CEntityhhh");
bool stubIsPositionClear(const CVector&, float radius,
                         int32 maxEntities, void** entities,
                         uint8, uint8, uint8) {
    lastClearRadius = radius;
    if (maxEntities == -1) {
        cntClearInitial++;
        CHECK(entities == nullptr);
        return g_clearInitial;
    }
    CHECK(maxEntities == 9);
    if (cntClearPerPed++ >= g_entityFromCall)
        for (int i = 0; i < 9; i++)
            entities[i] = g_entitySlots[i];
    return g_clearPerPed;
}

static void reset() {
    cntAddGroup = cntMembershipFlush = cntIntelligenceFlush = 0;
    cntMembershipProcess = cntIntelligenceProcess = 0;
    leaderSet = nullptr;
    cntFollowersAdded = 0;
    allocatorSet = nullptr;
    g_sphereVisible = false;
    g_multiplier = 1.0f;
    cntGround = 0;
    for (int i = 0; i < 16; i++) {
        g_groundHit[i] = true;
        g_groundZ[i] = 9.0f; // spawn z = max(10, 10) = 10
    }
    cntChooseGang = 0;
    lastGang = -99;
    g_model = 10;
    cntAddPed = 0;
    g_addPedFailAt = 0;
    cntCreated = 0;
    cntRemoved = 0;
    g_losClear = true;
    cntLos = 0;
    cntAlpha = 0;
    cntBeInGroup = 0;
    cntWander = 0;
    cntSetTask = 0;
    cntTaskNew = 0;
    g_clearInitial = true;
    g_clearPerPed = true;
    cntClearInitial = cntClearPerPed = 0;
    lastClearRadius = -1.0f;
    for (auto& e : g_entitySlots) e = nullptr;
    g_entityFromCall = 0;
    for (auto& a : CPedGroups::ms_activeGroups) a = false;
    for (int i = 0; i < 8; i++) {
        stubMsOffsets[i * 2] = static_cast<float>(i);
        stubMsOffsets[i * 2 + 1] = -static_cast<float>(i);
    }
    std::memset(modelInfo, 0, sizeof(modelInfo));
    std::memset(colModel, 0, sizeof(colModel));
    at<void*>(modelInfo, 0x30) = colModel;
    at<float>(colModel, 0x24) = 0.35f;
    at<void*>(modelInfo, 0x40) = modelInfo; // loaded
    for (auto& p : stubModelInfoPtrs) p = modelInfo;
    stubWanderRadius = 2.5f;
    initPed(&playerPed, CVector(1000.0f, 1000.0f, 10.0f));
    std::srand(42);
}

int main() {
    CPedGroupPlacer placer;
    const CVector pos(0.0f, 0.0f, 10.0f);
    CHECK(CPedGroupPlacer::ms_minGangSize == 1);
    CHECK(CPedGroupPlacer::ms_maxGangSize == 5);
    CHECK(sizeof(CPedGroupPlacer) == 1);

    // Bad modes: no claim at all.
    reset();
    CHECK(!placer.PlaceGroup(PEDTYPE_GANG1, 3, pos, 4));
    CHECK(!placer.PlaceGroup(PEDTYPE_GANG1, 3, pos, -1));
    CHECK(!placer.PlaceGroup(PEDTYPE_GANG1, 3, pos, 6));
    CHECK(cntAddGroup == 0);

    // Formation success, 3 peds.
    reset();
    CHECK(placer.PlaceGroup(PEDTYPE_GANG2, 3, pos, 0));
    CHECK(CPedGroups::ms_activeGroups[0]);
    CHECK(cntMembershipFlush == 1 && cntIntelligenceFlush == 1);
    CHECK(lastGang == 1); // type 8 - 7
    CHECK(cntCreated == 3);
    CHECK(leaderSet == createdPeds[0]);
    CHECK(cntFollowersAdded == 2);
    CHECK(followersAdded[0] == createdPeds[1]);
    CHECK(allocatorSet == stubFollowAlloc);
    CHECK(cntMembershipProcess == 3);
    CHECK(cntIntelligenceProcess == 3);
    CHECK(cntBeInGroup == 3);
    CHECK(beInGroupLeader[0] && !beInGroupLeader[1] &&
          !beInGroupLeader[2]);
    CHECK(beInGroupIds[0] == 0);
    CHECK(cntSetTask == 3 && setTaskSlots[0] == 3);
    // Followers at leader + ms_offsets[1], [2]; alpha 0 only
    // for followers; headings untouched.
    CHECK(at<CVector>(createdPeds[1], 0x8).x == 1.0f);
    CHECK(at<CVector>(createdPeds[1], 0x8).y == -1.0f);
    CHECK(at<CVector>(createdPeds[2], 0x8).x == 2.0f);
    CHECK(cntAlpha == 2 && alphaValues[0] == 0);
    CHECK(alphaClumps[0] ==
          static_cast<uint8*>(createdPeds[1]) + 0x100);
    CHECK(at<float>(createdPeds[0], 0x6C4) == -9.0f);
    CHECK(lastClearRadius == 3.0f);

    // Formation num<=1: lone leader still succeeds.
    reset();
    CHECK(placer.PlaceFormationGroup(PEDTYPE_GANG1, 1, pos, 0));
    CHECK(cntCreated == 1 && cntAlpha == 0);
    reset();
    CHECK(placer.PlaceFormationGroup(PEDTYPE_GANG1, -2, pos, 0));
    CHECK(cntCreated == 1);

    // All groups active: false, nothing flushed/created.
    reset();
    for (auto& a : CPedGroups::ms_activeGroups) a = true;
    CHECK(!placer.PlaceFormationGroup(PEDTYPE_GANG1, 3, pos, 0));
    CHECK(cntMembershipFlush == 0 && cntCreated == 0);

    // Visible too close: false, but group stays claimed.
    reset();
    g_sphereVisible = true;
    initPed(&playerPed, pos);
    CHECK(!placer.PlaceFormationGroup(PEDTYPE_GANG1, 3, pos, 0));
    CHECK(CPedGroups::ms_activeGroups[0]);
    CHECK(cntMembershipFlush == 1 && cntCreated == 0);
    // Visible but far: proceeds.
    reset();
    g_sphereVisible = true;
    CHECK(placer.PlaceFormationGroup(PEDTYPE_GANG1, 2, pos, 0));

    // Initial clear check fails: claimed, false.
    reset();
    g_clearInitial = false;
    CHECK(!placer.PlaceChatGroup(PEDTYPE_GANG1, 3, pos, 2));
    CHECK(CPedGroups::ms_activeGroups[0] && cntCreated == 0);

    // Formation follower ground miss / z jump: removed,
    // leader alone still succeeds.
    reset();
    g_groundHit[1] = false; // first follower
    CHECK(placer.PlaceFormationGroup(PEDTYPE_GANG1, 3, pos, 0));
    CHECK(cntCreated == 3 && cntRemoved == 1);
    CHECK(removedPeds[0] == createdPeds[1]);
    CHECK(cntFollowersAdded == 1);
    reset();
    g_groundZ[1] = 30.0f; // follower z far above leader
    CHECK(placer.PlaceFormationGroup(PEDTYPE_GANG1, 2, pos, 0));
    CHECK(cntRemoved == 1 && cntFollowersAdded == 0);
    // LOS blocked: same removal.
    reset();
    g_losClear = false;
    CHECK(placer.PlaceFormationGroup(PEDTYPE_GANG1, 2, pos, 0));
    CHECK(cntRemoved == 1);

    // Chat num<2: false before claiming.
    reset();
    CHECK(!placer.PlaceChatGroup(PEDTYPE_GANG1, 1, pos, 2));
    CHECK(cntAddGroup == 0);
    reset();
    CHECK(!placer.PlaceRandomGroup(PEDTYPE_GANG1, 1, pos, 5));
    CHECK(cntAddGroup == 0);

    // Chat success: stand-still allocator, headings, alpha
    // for all, per-ped clear radius = col radius, and its
    // false return is ignored when slots are empty.
    reset();
    g_clearPerPed = false;
    CHECK(placer.PlaceGroup(PEDTYPE_GANG1, 3, pos, 3));
    CHECK(cntCreated == 3);
    CHECK(allocatorSet == stubStandAlloc);
    CHECK(lastClearRadius == 0.35f);
    CHECK(cntAlpha == 3);
    CHECK(at<float>(createdPeds[0], 0x6C4) == 1.25f);
    CHECK(at<float>(createdPeds[2], 0x6C8) == 1.25f);
    CHECK(beInGroupLeader[0] && !beInGroupLeader[1]);

    // Foreign entity in slots blocks everyone (even though
    // the clear check returns true): count 0, false,
    // group stays claimed.
    reset();
    g_entitySlots[0] = &playerPed;
    CHECK(!placer.PlaceChatGroup(PEDTYPE_GANG1, 3, pos, 2));
    CHECK(cntCreated == 0);
    CHECK(CPedGroups::ms_activeGroups[0]);
    // Already-placed ped in slots does not block.
    reset();
    g_entityFromCall = 1; // fill from second candidate on
    g_entitySlots[0] = &pedPool[0]; // first created ped
    CHECK(placer.PlaceChatGroup(PEDTYPE_GANG1, 3, pos, 2));
    CHECK(cntCreated == 3);

    // Chat AddPed failure: RemovePed(nullptr) quirk, the
    // next ped becomes leader.
    reset();
    g_addPedFailAt = 1;
    CHECK(placer.PlaceChatGroup(PEDTYPE_GANG1, 3, pos, 2));
    CHECK(cntRemoved == 1 && removedPeds[0] == nullptr);
    CHECK(cntCreated == 2);
    CHECK(leaderSet == createdPeds[0]);

    // Random: wander + BeInGroup(false) for every ped,
    // SetTask slots 4 then 3, random allocator.
    reset();
    CHECK(placer.PlaceGroup(PEDTYPE_GANG1, 3, pos, 5));
    CHECK(cntCreated == 3);
    CHECK(allocatorSet == stubRandomAlloc);
    CHECK(cntWander == 3 && cntBeInGroup == 3);
    for (int i = 0; i < 3; i++) {
        CHECK(wanderArgs[i][0] == 4);
        CHECK(wanderArgs[i][1] >= 0 && wanderArgs[i][1] <= 7);
        CHECK(wanderArgs[i][2] == 5000);
        CHECK(wanderFlag[i]);
        CHECK(wanderRadius[i] == 2.5f);
        CHECK(!beInGroupLeader[i]);
        CHECK(setTaskSlots[i * 2] == 4);
        CHECK(setTaskSlots[i * 2 + 1] == 3);
    }
    CHECK(cntFollowersAdded == 2);
    CHECK(cntMembershipProcess == 3);

    if (failures == 0)
        std::printf("test_ped_group_placer: all checks passed\n");
    return failures ? 1 : 0;
}
