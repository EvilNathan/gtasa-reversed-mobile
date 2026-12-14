// Host tests for CPedGroups (reversed, NOT verified on
// device). Already-reversed externals are stubbed weak
// (attribute in front of the out-of-line definition);
// not-yet-reversed externals (CPedGroup ctor/dtor/Process,
// CTask::operator new, CEventScriptCommand ctor/dtor) are
// stubbed strong, only in this test. No libc/std::/global
// new/delete/vtable/typeinfo stubs; the fake allocator
// carries a hand-built vtable. UseDataFence/DataFence/
// currentSaveFenceCount are external data fixtures.
#include "../source/game/Peds/PedGroups.h"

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

// ---- fixtures / counters ----
static int cntMembershipFlush = 0, cntIntelligenceFlush = 0;
static int cntMembershipProcess = 0, cntIntelligenceProcess = 0;
static int cntRemoveAllFollowers = 0, lastRemoveAllArg = -1;
static int cntSetLeader = 0, cntAddFollower = 0;
static int cntGroupProcess = 0, cntEventAdd = 0;
static int cntEventCtor = 0, cntEventDtor = 0;
static int cntTaskNew = 0, lastTaskSize = 0;
static int cntBeInGroup = 0, lastBeInGroupId = -1;
static bool lastBeInGroupLeader = false;
static int lastAllocType = -99, cntAllocType = 0;
static int cntGetPed = 0, cntMissionCalls = 0;
static bool g_onMission = false;
static bool g_clearOnProcess = false;
static void* lastEventGroup = nullptr;
static int32 lastEventType = -1;
static bool lastEventFlag = true, lastEventAddFlag = true;

uint8 g_useDataFence asm("UseDataFence");
uint16 g_dataFence asm("DataFence");
int32 g_currentSaveFenceCount asm("currentSaveFenceCount");

// Fake allocator: vtable slot +0x8 returns the type at +0x8.
struct FakeAllocator {
    void** vptr;
    int32 type;
};
static int32 fakeGetType(const void* alloc) {
    return at<int32>(const_cast<void*>(alloc), 0x8);
}
static void* allocSlots[2] = {nullptr, (void*)&fakeGetType};
static FakeAllocator g_allocator = {allocSlots, 0};

// Fake peds: intelligence ptr +0x538, player data +0x540,
// player flag byte +0x549 (fixture only).
struct Ped {
    alignas(16) uint8 b[0x600];
    alignas(16) uint8 intel[0x100];
    Ped() { std::memset(b, 0, sizeof(b));
            std::memset(intel, 0, sizeof(intel));
            at<void*>(b, 0x538) = intel; }
    CPed* p() { return reinterpret_cast<CPed*>(b); }
    void setPlayer(bool player) {
        at<uint8>(b, 0x549) = player ? 1 : 0;
        at<void*>(b, 0x540) = player ? (void*)b : nullptr;
    }
};
static Ped pedA, pedB, pedC, pedPlayer, pedLeader;
static Ped* allPeds[] = {&pedA, &pedB, &pedC, &pedPlayer,
                         &pedLeader};

// Save/load byte stream.
static uint8 stream[8192];
static std::size_t streamLen = 0, streamPos = 0;

// ---- weak stubs for already-reversed externals ----
__attribute__((weak)) CPedGroupMembership::CPedGroupMembership() {
    m_pPedGroup = nullptr;
    for (CPed*& m : m_pMembers)
        m = nullptr;
    m_fMaxSeparation = 60.0f;
}
__attribute__((weak)) CPedGroupMembership::~CPedGroupMembership() {}
__attribute__((weak)) void CPedGroupMembership::Flush() {
    cntMembershipFlush++;
    for (CPed*& m : m_pMembers)
        m = nullptr;
}
__attribute__((weak)) void CPedGroupMembership::Process() {
    cntMembershipProcess++;
    if (g_clearOnProcess)
        for (CPed*& m : m_pMembers)
            m = nullptr;
}
__attribute__((weak)) void
CPedGroupMembership::RemoveAllFollowers(bool keep) {
    cntRemoveAllFollowers++;
    lastRemoveAllArg = keep ? 1 : 0;
    for (int32 i = 0; i < 7; i++)
        m_pMembers[i] = nullptr;
}
__attribute__((weak)) CPed*
CPedGroupMembership::GetLeader() const {
    return m_pMembers[7];
}
__attribute__((weak)) CPed*
CPedGroupMembership::GetMember(int32 i) const {
    return m_pMembers[i];
}
__attribute__((weak)) void
CPedGroupMembership::SetLeader(CPed* ped) {
    cntSetLeader++;
    m_pMembers[7] = ped;
}
__attribute__((weak)) void
CPedGroupMembership::AddFollower(CPed* ped) {
    cntAddFollower++;
    for (int32 i = 0; i < 7; i++)
        if (!m_pMembers[i]) {
            m_pMembers[i] = ped;
            return;
        }
}
__attribute__((weak)) CPedGroupIntelligence::CPedGroupIntelligence()
    : m_pPedGroup(nullptr), m_pCurrentEvent(nullptr),
      m_pHighestPriorityEvent(nullptr),
      m_pDefaultTaskAllocator(nullptr),
      m_pPrimaryTaskAllocator(nullptr),
      m_pEventResponseTaskAllocator(nullptr),
      m_iDecisionMaker(0), m_iSequenceTaskID(0) {}
__attribute__((weak)) CPedGroupIntelligence::~CPedGroupIntelligence() {}
__attribute__((weak)) void CPedGroupIntelligence::Flush() {
    cntIntelligenceFlush++;
}
__attribute__((weak)) void CPedGroupIntelligence::Process() {
    cntIntelligenceProcess++;
}
__attribute__((weak)) void
CPedGroupIntelligence::SetDefaultTaskAllocatorType(int32 type) {
    cntAllocType++;
    lastAllocType = type;
    g_allocator.type = type;
    m_pDefaultTaskAllocator =
        reinterpret_cast<const CPedGroupDefaultTaskAllocator*>(
            &g_allocator);
}

__attribute__((weak)) bool stubSaveData(void* data, int32 size)
    __asm__("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) bool stubSaveData(void* data, int32 size) {
    std::memcpy(stream + streamLen, data, size);
    streamLen += size;
    return true;
}
__attribute__((weak)) bool stubLoadData(void* data, int32 size)
    __asm__("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) bool stubLoadData(void* data, int32 size) {
    std::memcpy(data, stream + streamPos, size);
    streamPos += size;
    return true;
}
__attribute__((weak)) int32 stubGetPedRef(void* ped)
    __asm__("_ZN6CPools9GetPedRefEP4CPed");
__attribute__((weak)) int32 stubGetPedRef(void* ped) {
    for (int32 i = 0; i < 5; i++)
        if (allPeds[i]->p() == ped)
            return 100 + i;
    return -2;
}
__attribute__((weak)) void* stubGetPed(int32 ref)
    __asm__("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* stubGetPed(int32 ref) {
    cntGetPed++;
    if (ref >= 100 && ref < 105)
        return allPeds[ref - 100]->p();
    return nullptr;
}
__attribute__((weak)) bool stubIsPlayerOnAMission()
    __asm__("_ZN11CTheScripts18IsPlayerOnAMissionEv");
__attribute__((weak)) bool stubIsPlayerOnAMission() {
    cntMissionCalls++;
    return g_onMission;
}
__attribute__((weak)) bool stubIsPlayer(const void* ped)
    __asm__("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool stubIsPlayer(const void* ped) {
    return ped && at<uint8>(const_cast<void*>(ped), 0x549);
}
__attribute__((weak)) void stubBeInGroupCtor(void*, int32 id,
                                             bool leader)
    __asm__("_ZN21CTaskComplexBeInGroupC1Eib");
__attribute__((weak)) void stubBeInGroupCtor(void*, int32 id,
                                             bool leader) {
    cntBeInGroup++;
    lastBeInGroupId = id;
    lastBeInGroupLeader = leader;
}
__attribute__((weak)) void stubEventGroupAdd(void* group,
                                             void*, bool flag)
    __asm__("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void stubEventGroupAdd(void* group,
                                             void*, bool flag) {
    cntEventAdd++;
    lastEventGroup = group;
    lastEventAddFlag = flag;
}

// ---- strong stubs for not-yet-reversed externals ----
// CPedGroup ctor/dtor mirror the observed field writes of
// 0x5B1C24 (fixture only; the class is not reversed here).
CPedGroup::CPedGroup()
    : m_lastPedRespondedTo(nullptr), m_followLeader(true),
      m_iGroupCreatedBy(0) {
    m_membership.m_pPedGroup = this;
    m_intelligence.m_pPedGroup = this;
}
CPedGroup::~CPedGroup() {}
void stubGroupProcess(void*)
    __asm__("_ZN9CPedGroup7ProcessEv");
void stubGroupProcess(void*) { cntGroupProcess++; }
void* stubTaskNew(std::size_t size) __asm__("_ZN5CTasknwEm");
void* stubTaskNew(std::size_t size) {
    cntTaskNew++;
    lastTaskSize = (int)size;
    return std::malloc(size);
}
void stubEventCtor(void*, int32 type, void*, bool flag)
    __asm__("_ZN19CEventScriptCommandC1EiP5CTaskb");
void stubEventCtor(void*, int32 type, void*, bool flag) {
    cntEventCtor++;
    lastEventType = type;
    lastEventFlag = flag;
}
void stubEventDtor(void*)
    __asm__("_ZN19CEventScriptCommandD1Ev");
void stubEventDtor(void*) { cntEventDtor++; }

static void reset() {
    for (int32 i = 0; i < 8; i++) {
        CPedGroups::ms_activeGroups[i] = false;
        CPedGroups::ScriptReferenceIndex[i] = 0;
        CPedGroup& g = CPedGroups::ms_groups[i];
        g.m_lastPedRespondedTo = nullptr;
        g.m_followLeader = true;
        g.m_iGroupCreatedBy = 0;
        g.m_intelligence.m_iDecisionMaker = 0;
        g.m_intelligence.m_pDefaultTaskAllocator =
            reinterpret_cast<
                const CPedGroupDefaultTaskAllocator*>(
                &g_allocator);
        for (CPed*& m : g.m_membership.m_pMembers)
            m = nullptr;
    }
    CPedGroups::ms_bIsPlayerOnAMission = false;
    CPedGroups::ms_iNoOfPlayerKills = 0;
    g_allocator.type = 0;
    g_onMission = false;
    g_clearOnProcess = false;
    g_useDataFence = 0;
    g_dataFence = 0;
    g_currentSaveFenceCount = 0;
    streamLen = streamPos = 0;
    cntMembershipFlush = cntIntelligenceFlush = 0;
    cntMembershipProcess = cntIntelligenceProcess = 0;
    cntRemoveAllFollowers = cntSetLeader = cntAddFollower = 0;
    cntGroupProcess = cntEventAdd = cntEventCtor = 0;
    cntEventDtor = cntTaskNew = cntBeInGroup = 0;
    cntAllocType = cntGetPed = cntMissionCalls = 0;
    pedPlayer.setPlayer(true);
}

int main() {
    // Init / AddGroup / RemoveGroup / followers.
    reset();
    CPedGroups::ms_activeGroups[1] = true;
    CPedGroups::ms_groups[1].m_membership.m_pMembers[0] =
        pedA.p();
    for (int32 i = 0; i < 8; i++)
        CPedGroups::ScriptReferenceIndex[i] = 9;
    CPedGroups::Init();
    for (int32 i = 0; i < 8; i++) {
        CHECK(!CPedGroups::ms_activeGroups[i]);
        CHECK(CPedGroups::ScriptReferenceIndex[i] == 1);
    }
    CHECK(cntMembershipFlush == 1 &&
          cntIntelligenceFlush == 1);
    CPedGroups::ms_groups[0].m_iGroupCreatedBy = 7;
    CHECK(CPedGroups::AddGroup() == 0);
    CHECK(CPedGroups::ms_activeGroups[0]);
    CHECK(CPedGroups::ms_groups[0].m_iGroupCreatedBy == 0);
    for (int32 i = 1; i < 8; i++)
        CHECK(CPedGroups::AddGroup() == i);
    CHECK(CPedGroups::AddGroup() == -1);
    CPedGroups::ms_groups[3].m_membership.m_pMembers[0] =
        pedA.p();
    CPedGroups::ms_groups[3].m_membership.m_pMembers[7] =
        pedLeader.p();
    CPedGroups::RemoveAllFollowersFromGroup(3);
    CHECK(cntRemoveAllFollowers == 1 &&
          lastRemoveAllArg == 0);
    CHECK(!CPedGroups::ms_groups[3]
               .m_membership.m_pMembers[0]);
    CHECK(CPedGroups::ms_groups[3]
              .m_membership.m_pMembers[7] == pedLeader.p());
    int flushBefore = cntMembershipFlush;
    CPedGroups::RemoveGroup(3);
    CHECK(!CPedGroups::ms_activeGroups[3]);
    CHECK(cntMembershipFlush == flushBefore + 1);
    CPedGroups::RemoveGroup(3); // inactive: no-op
    CPedGroups::RemoveAllFollowersFromGroup(3);
    CHECK(cntMembershipFlush == flushBefore + 1);
    CHECK(cntRemoveAllFollowers == 1);

    // Membership queries.
    reset();
    CPedGroups::ms_activeGroups[0] = true;
    CPedGroups::ms_activeGroups[2] = true;
    CPedGroup& g0 = CPedGroups::ms_groups[0];
    CPedGroup& g2 = CPedGroups::ms_groups[2];
    g0.m_membership.m_pMembers[0] = pedA.p();
    g0.m_membership.m_pMembers[7] = pedPlayer.p();
    g2.m_membership.m_pMembers[1] = pedB.p();
    g2.m_membership.m_pMembers[7] = pedLeader.p();
    CHECK(CPedGroups::GetPedsGroup(pedA.p()) == &g0);
    CHECK(CPedGroups::GetPedsGroup(pedLeader.p()) == &g2);
    CHECK(CPedGroups::GetPedsGroup(pedC.p()) == nullptr);
    CHECK(CPedGroups::GetPedsGroup(nullptr) == nullptr);
    CPedGroups::ms_activeGroups[2] = false;
    CHECK(CPedGroups::GetPedsGroup(pedB.p()) == nullptr);
    CHECK(CPedGroups::GetGroupId(&g2) == 2); // active ignored
    CHECK(CPedGroups::GetGroupId(nullptr) == -1);
    CHECK(!CPedGroups::IsGroupLeader(pedLeader.p()));
    CPedGroups::ms_activeGroups[2] = true;
    CHECK(CPedGroups::IsGroupLeader(pedLeader.p()));
    CHECK(!CPedGroups::IsGroupLeader(pedA.p()));
    CHECK(!CPedGroups::IsGroupLeader(nullptr));
    CHECK(CPedGroups::AreInSameGroup(pedA.p(), pedPlayer.p()));
    CHECK(!CPedGroups::AreInSameGroup(pedA.p(), pedB.p()));
    CHECK(!CPedGroups::AreInSameGroup(nullptr, pedA.p()));
    CHECK(!CPedGroups::AreInSameGroup(pedA.p(), nullptr));
    // IsInPlayersGroup: player-data ped is never "in" it,
    // even as leader of group 0; active flag ignored.
    CHECK(CPedGroups::IsInPlayersGroup(pedA.p()));
    CHECK(!CPedGroups::IsInPlayersGroup(pedPlayer.p()));
    CHECK(!CPedGroups::IsInPlayersGroup(pedB.p()));
    CPedGroups::ms_activeGroups[0] = false;
    CHECK(CPedGroups::IsInPlayersGroup(pedA.p()));

    // Process: empty group removed, mission DM switching.
    reset();
    CPedGroups::ms_activeGroups[0] = true;
    CPedGroups::ms_activeGroups[1] = true;
    CPedGroups::ms_groups[0].m_membership.m_pMembers[7] =
        pedLeader.p();
    CPedGroups::ms_groups[0].m_iGroupCreatedBy = 1;
    CPedGroups::Process();
    CHECK(cntMembershipProcess == 2 &&
          cntIntelligenceProcess == 2);
    CHECK(CPedGroups::ms_activeGroups[0]);
    CHECK(!CPedGroups::ms_activeGroups[1]); // was empty
    CHECK(cntMissionCalls == 5); // stable false, msb false
    CHECK(!CPedGroups::ms_bIsPlayerOnAMission);
    // Mission starts: DM 9 only for createdBy == 0 groups.
    CPedGroups::ms_activeGroups[1] = true;
    CPedGroups::ms_groups[1].m_membership.m_pMembers[7] =
        pedLeader.p();
    CPedGroups::ms_groups[0].m_intelligence.m_iDecisionMaker =
        -5;
    CPedGroups::ms_groups[1].m_intelligence.m_iDecisionMaker =
        -5;
    CPedGroups::ms_iNoOfPlayerKills = 3;
    g_onMission = true;
    cntMissionCalls = 0;
    CPedGroups::Process();
    CHECK(cntMissionCalls == 2);
    CHECK(CPedGroups::ms_bIsPlayerOnAMission);
    CHECK(CPedGroups::ms_iNoOfPlayerKills == 0);
    CHECK(CPedGroups::ms_groups[0]
              .m_intelligence.m_iDecisionMaker == -5);
    CHECK(CPedGroups::ms_groups[1]
              .m_intelligence.m_iDecisionMaker == 9);
    CPedGroups::RegisterKillByPlayer();
    CHECK(CPedGroups::ms_iNoOfPlayerKills == 1);
    // 8 kills on mission: DM back to -1.
    CPedGroups::ms_iNoOfPlayerKills = 8;
    CPedGroups::ms_groups[1].m_intelligence.m_iDecisionMaker =
        9;
    CPedGroups::Process();
    CHECK(CPedGroups::ms_groups[1]
              .m_intelligence.m_iDecisionMaker == -1);
    CHECK(CPedGroups::ms_iNoOfPlayerKills == 8);
    // Mission ends: DM -1, kills cleared, kill not counted.
    CPedGroups::ms_groups[1].m_intelligence.m_iDecisionMaker =
        9;
    g_onMission = false;
    CPedGroups::Process();
    CHECK(!CPedGroups::ms_bIsPlayerOnAMission);
    CHECK(CPedGroups::ms_iNoOfPlayerKills == 0);
    CHECK(CPedGroups::ms_groups[1]
              .m_intelligence.m_iDecisionMaker == -1);
    CPedGroups::RegisterKillByPlayer();
    CHECK(CPedGroups::ms_iNoOfPlayerKills == 0);

    // CleanUpForShutDown: flushes all, active flags stay.
    reset();
    CPedGroups::ms_activeGroups[4] = true;
    CPedGroups::CleanUpForShutDown();
    CHECK(cntMembershipFlush == 8 &&
          cntIntelligenceFlush == 8);
    CHECK(CPedGroups::ms_activeGroups[4]);

    // Save/Load roundtrip with data fence on.
    reset();
    g_useDataFence = 1;
    g_dataFence = 0x1000;
    CPedGroups::ms_activeGroups[0] = true;
    for (int32 i = 0; i < 8; i++)
        CPedGroups::ScriptReferenceIndex[i] =
            (uint16)(10 + i);
    CPedGroup& sg = CPedGroups::ms_groups[0];
    sg.m_lastPedRespondedTo = pedC.p();
    sg.m_followLeader = false;
    g_allocator.type = 3;
    sg.m_membership.m_pMembers[0] = pedA.p();
    sg.m_membership.m_pMembers[1] = pedPlayer.p();
    sg.m_membership.m_pMembers[2] = pedB.p();
    sg.m_membership.m_pMembers[7] = pedLeader.p();
    CPedGroups::Save();
    CHECK(streamLen > 16);
    CHECK(stream[0] == 1 && stream[1] == 0);
    // Only ScriptReferenceIndex[0..3] are saved.
    uint16 savedRef[4];
    std::memcpy(savedRef, stream + 8, 8);
    CHECK(savedRef[0] == 10 && savedRef[3] == 13);
    int fencesAfterSave = g_currentSaveFenceCount;
    CHECK(fencesAfterSave == 12); // last, follow, type,
                                  // leader, 8 members
    // Wipe and load back; sentinels prove the discarded
    // fields and the untouched ScriptReferenceIndex tail.
    for (CPed*& m : sg.m_membership.m_pMembers)
        m = nullptr;
    sg.m_lastPedRespondedTo = pedA.p();
    sg.m_followLeader = true;
    for (int32 i = 0; i < 8; i++)
        CPedGroups::ScriptReferenceIndex[i] = 99;
    CPedGroups::ms_activeGroups[0] = false;
    streamPos = 0;
    CPedGroups::Load();
    CHECK(streamPos == streamLen);
    CHECK(CPedGroups::ms_activeGroups[0]);
    CHECK(CPedGroups::ScriptReferenceIndex[0] == 10);
    CHECK(CPedGroups::ScriptReferenceIndex[3] == 13);
    CHECK(CPedGroups::ScriptReferenceIndex[4] == 99);
    CHECK(CPedGroups::ScriptReferenceIndex[7] == 99);
    CHECK(sg.m_lastPedRespondedTo == pedA.p()); // discarded
    CHECK(sg.m_followLeader == true);            // discarded
    CHECK(cntAllocType == 1 && lastAllocType == 3);
    CHECK(sg.m_membership.m_pMembers[7] == pedLeader.p());
    CHECK(sg.m_membership.m_pMembers[0] == pedA.p());
    CHECK(sg.m_membership.m_pMembers[1] == pedB.p());
    CHECK(!sg.m_membership.m_pMembers[2]); // player skipped
    CHECK(cntSetLeader == 1 && cntAddFollower == 2);
    CHECK(cntTaskNew == 3 && lastTaskSize == 0x48);
    CHECK(cntBeInGroup == 3 && lastBeInGroupId == 0 &&
          !lastBeInGroupLeader);
    CHECK(cntEventCtor == 3 && lastEventType == 3 &&
          !lastEventFlag);
    CHECK(cntEventAdd == 3 && !lastEventAddFlag);
    CHECK(lastEventGroup ==
          (void*)(pedB.intel + 0xC8));
    CHECK(cntGroupProcess == 3 && cntEventDtor == 3);
    CHECK(cntGetPed == 6); // discarded last + leader +
                           // A/player/B/leader member slots

    // Load with an existing leader: non-player saved leader
    // is skipped, player saved leader overwrites.
    reset();
    {
        uint8 active[8] = {1, 0, 0, 0, 0, 0, 0, 0};
        uint16 refs[4] = {1, 1, 1, 1};
        int32 lastRef = -1, allocType = 2;
        uint8 follow = 1;
        int32 leaderRef = 104; // pedLeader
        int32 memberRef = -1;
        std::memcpy(stream, active, 8);
        std::memcpy(stream + 8, refs, 8);
        std::size_t p = 16;
        auto put = [&](const void* d, std::size_t n) {
            std::memcpy(stream + p, d, n);
            p += n;
        };
        put(&lastRef, 4);
        put(&follow, 1);
        put(&allocType, 4);
        put(&leaderRef, 4);
        for (int32 i = 0; i < 8; i++)
            put(&memberRef, 4);
        streamLen = p;
        streamPos = 0;
    }
    CPedGroups::ms_groups[0].m_membership.m_pMembers[7] =
        pedA.p();
    CPedGroups::Load();
    CHECK(cntSetLeader == 0);
    CHECK(CPedGroups::ms_groups[0]
              .m_membership.m_pMembers[7] == pedA.p());
    // Same stream, saved leader is the player ped.
    int32 playerRef = 103;
    std::memcpy(stream + 16 + 4 + 1 + 4, &playerRef, 4);
    streamPos = 0;
    CPedGroups::Load();
    CHECK(cntSetLeader == 1);
    CHECK(CPedGroups::ms_groups[0]
              .m_membership.m_pMembers[7] == pedPlayer.p());

    if (failures == 0)
        std::printf("all ped groups tests passed\n");
    return failures ? 1 : 0;
}
