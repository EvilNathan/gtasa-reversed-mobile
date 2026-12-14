// CPedGroups reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified
// on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Externals are asm-label free functions /
// variables carrying the original mangled name; the
// already-reversed ones are CPedGroupMembership,
// CPedGroupIntelligence, CPools::GetPed/GetPedRef,
// CGenericGameStorage::_Save/_LoadDataFromWorkBuffer,
// CTheScripts::IsPlayerOnAMission, CPed::IsPlayer,
// CTaskComplexBeInGroup ctor and CEventGroup::Add.
//
// Raw field offsets (TERAMATI): CPed m_pPlayerData +0x540,
// m_pPedIntelligence +0x538 (its CEventGroup at +0xC8);
// CPedGroupDefaultTaskAllocator vtable +0x8 returns the
// allocator type int (name GetType INFERENSI from the
// derived-class symbols); CEventScriptCommand size 0x28
// (DWARF Events.h:1752).
//
// Quirks kept: no bounds check on group index anywhere;
// GetGroupId/IsInPlayersGroup ignore ms_activeGroups;
// IsInPlayersGroup returns false for any ped with player
// data (incl. the player leader) and dereferences a null
// ped; CleanUpForShutDown flushes all 8 groups but leaves
// ms_activeGroups set; Init leaves ms_bIsPlayerOnAMission /
// ms_iNoOfPlayerKills alone; Save/Load move only the first
// 8 bytes (4 entries) of ScriptReferenceIndex[8]; Load
// resolves m_lastPedRespondedTo's ref and reads
// m_followLeader but discards both (neither field is
// restored), never flushes existing groups first, skips a
// non-player leader when the group already has one, and
// skips player/leader peds in the member pass; Process
// re-calls IsPlayerOnAMission() on every branch exactly as
// the original control flow does (2-5 calls per frame).

#include "PedGroups.h"

#include <cstdlib>
#include <cstring>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

EXT(bool, ext_SaveData,
    "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
    (void*, int32));
EXT(bool, ext_LoadData,
    "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
    (void*, int32));
EXT(int32, ext_GetPedRef, "_ZN6CPools9GetPedRefEP4CPed",
    (void*));
EXT(void*, ext_GetPed, "_ZN6CPools6GetPedEi", (int32));
EXT(bool, ext_IsPlayerOnAMission,
    "_ZN11CTheScripts18IsPlayerOnAMissionEv", ());
EXT(bool, ext_IsPlayer, "_ZNK4CPed8IsPlayerEv", (const void*));
// Not yet reversed:
EXT(void, ext_GroupProcess, "_ZN9CPedGroup7ProcessEv",
    (void*));
EXT(void*, ext_TaskNew, "_ZN5CTasknwEm", (std::size_t));
EXT(void, ext_BeInGroupCtor,
    "_ZN21CTaskComplexBeInGroupC1Eib", (void*, int32, bool));
EXT(void, ext_EventScriptCommandCtor,
    "_ZN19CEventScriptCommandC1EiP5CTaskb",
    (void*, int32, void*, bool));
EXT(void, ext_EventScriptCommandDtor,
    "_ZN19CEventScriptCommandD1Ev", (void*));
EXT(void, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, void*, bool));

EXTV(uint8, ext_UseDataFence, "UseDataFence");
EXTV(uint16, ext_DataFence, "DataFence");
EXTV(int32, ext_currentSaveFenceCount, "currentSaveFenceCount");

bool CPedGroups::ms_activeGroups[8];
uint16 CPedGroups::ScriptReferenceIndex[8];
CPedGroup CPedGroups::ms_groups[8];
bool CPedGroups::ms_bIsPlayerOnAMission;
int32 CPedGroups::ms_iNoOfPlayerKills;

namespace {

template <typename T>
T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

bool isMember(const CPedGroup& group, const CPed* ped) {
    for (const CPed* member : group.m_membership.m_pMembers)
        if (member == ped)
            return true;
    return false;
}

// Membership/intelligence Flush + created-by clear, the
// inlined CPedGroup::Flush body (TERAMATI at every site).
void flushGroup(CPedGroup& group) {
    group.m_membership.Flush();
    group.m_intelligence.Flush();
    group.m_iGroupCreatedBy = 0;
}

// Save/Load helpers: the original inlines a fenced
// SaveData<T>/LoadData<T> (malloc copy on save).
void saveFence() {
    if (!ext_UseDataFence)
        return;
    uint8 use = ext_UseDataFence;
    int32 count = ext_currentSaveFenceCount;
    uint16 fence =
        static_cast<uint16>(count + ext_DataFence);
    ext_UseDataFence = 0;
    ext_currentSaveFenceCount = count + 1;
    void* buf = std::malloc(2);
    *static_cast<uint16*>(buf) = fence;
    ext_SaveData(buf, 2);
    std::free(buf);
    ext_UseDataFence = use;
}
void saveInt32(int32 value) {
    saveFence();
    void* buf = std::malloc(4);
    *static_cast<int32*>(buf) = value;
    ext_SaveData(buf, 4);
    std::free(buf);
}
void loadFence() {
    if (!ext_UseDataFence)
        return;
    uint8 use = ext_UseDataFence;
    uint16 fence;
    ext_UseDataFence = 0;
    ext_LoadData(&fence, 2);
    ext_UseDataFence = use;
}
int32 loadInt32() {
    loadFence();
    int32 value;
    ext_LoadData(&value, 4);
    return value;
}

int32 pedRef(CPed* ped) {
    return ped ? ext_GetPedRef(ped) : -1;
}
CPed* pedFromRef(int32 ref) {
    return ref == -1
               ? nullptr
               : static_cast<CPed*>(ext_GetPed(ref));
}

// Load's per-ped script-command event: BeInGroup task in a
// CEventScriptCommand(3, ...) added to the ped's event
// group, then the membership change and a group Process.
void loadPedIntoGroup(CPedGroup& group, int32 groupId,
                      CPed* ped, bool isLeader) {
    void* task = ext_TaskNew(0x48);
    ext_BeInGroupCtor(task, groupId, isLeader);
    alignas(16) uint8 event[0x28];
    ext_EventScriptCommandCtor(event, 3, task, false);
    void* intelligence = at<void*>(ped, 0x538);
    ext_EventGroupAdd(static_cast<uint8*>(intelligence) + 0xC8,
                      event, false);
    if (isLeader)
        group.m_membership.SetLeader(ped);
    else
        group.m_membership.AddFollower(ped);
    ext_GroupProcess(&group);
    ext_EventScriptCommandDtor(event);
}

} // namespace

void CPedGroups::Save() {
    ext_SaveData(ms_activeGroups, 8);
    void* buf = std::malloc(8);
    std::memcpy(buf, ScriptReferenceIndex, 8);
    ext_SaveData(buf, 8);
    std::free(buf);
    for (int32 i = 0; i < 8; i++) {
        if (!ms_activeGroups[i])
            continue;
        CPedGroup& group = ms_groups[i];
        saveInt32(pedRef(group.m_lastPedRespondedTo));
        saveFence();
        ext_SaveData(&group.m_followLeader, 1);
        const void* allocator =
            group.m_intelligence.m_pDefaultTaskAllocator;
        using GetType = int32 (*)(const void*);
        void* const* vtable = at<void* const*>(
            const_cast<void*>(allocator), 0);
        saveInt32(reinterpret_cast<GetType>(vtable[1])(
            allocator));
        saveInt32(pedRef(group.m_membership.GetLeader()));
        for (int32 j = 0; j < 8; j++)
            saveInt32(pedRef(group.m_membership.GetMember(j)));
    }
}

void CPedGroups::Load() {
    ext_LoadData(ms_activeGroups, 8);
    ext_LoadData(ScriptReferenceIndex, 8);
    for (int32 i = 0; i < 8; i++) {
        if (!ms_activeGroups[i])
            continue;
        CPedGroup& group = ms_groups[i];
        // Resolved and read, then discarded (TERAMATI):
        // m_lastPedRespondedTo / m_followLeader are not
        // restored by Load.
        int32 lastRef = loadInt32();
        if (lastRef != -1)
            ext_GetPed(lastRef);
        loadFence();
        uint8 followLeader;
        ext_LoadData(&followLeader, 1);
        group.m_intelligence.SetDefaultTaskAllocatorType(
            loadInt32());
        CPed* leader = pedFromRef(loadInt32());
        if (leader &&
            (ext_IsPlayer(leader) ||
             !group.m_membership.GetLeader()))
            loadPedIntoGroup(group, i, leader, true);
        for (int32 j = 0; j < 8; j++) {
            CPed* ped = pedFromRef(loadInt32());
            if (!ped)
                continue;
            bool isPlayer = ext_IsPlayer(ped);
            if (ped == leader || isPlayer)
                continue;
            loadPedIntoGroup(group, i, ped, false);
        }
    }
}

CPedGroup* CPedGroups::GetPedsGroup(const CPed* ped) {
    for (int32 i = 0; i < 8; i++)
        if (ms_activeGroups[i] && ped &&
            isMember(ms_groups[i], ped))
            return &ms_groups[i];
    return nullptr;
}

int32 CPedGroups::GetGroupId(CPedGroup* group) {
    for (int32 i = 0; i < 8; i++)
        if (&ms_groups[i] == group)
            return i;
    return -1;
}

int32 CPedGroups::AddGroup() {
    for (int32 i = 0; i < 8; i++) {
        if (ms_activeGroups[i])
            continue;
        ms_activeGroups[i] = true;
        flushGroup(ms_groups[i]);
        return i;
    }
    return -1;
}

void CPedGroups::RemoveGroup(int32 groupId) {
    if (!ms_activeGroups[groupId])
        return;
    ms_activeGroups[groupId] = false;
    flushGroup(ms_groups[groupId]);
}

void CPedGroups::RemoveAllFollowersFromGroup(int32 groupId) {
    if (ms_activeGroups[groupId])
        ms_groups[groupId].m_membership.RemoveAllFollowers(
            false);
}

void CPedGroups::Init() {
    for (int32 i = 0; i < 8; i++) {
        RemoveGroup(i);
        ScriptReferenceIndex[i] = 1;
    }
}

void CPedGroups::Process() {
    for (int32 i = 0; i < 8; i++) {
        if (!ms_activeGroups[i])
            continue;
        CPedGroup& group = ms_groups[i];
        group.m_membership.Process();
        group.m_intelligence.Process();
        bool empty = true;
        for (const CPed* member :
             group.m_membership.m_pMembers)
            if (member)
                empty = false;
        if (empty)
            RemoveGroup(i);
    }
    // Mission decision-maker switching, control flow (and
    // IsPlayerOnAMission call count per path) as in the
    // original: groups not created by the player
    // (m_iGroupCreatedBy == 0) get decision maker 9 when a
    // mission starts / -1 when it ends or after 8 kills.
    auto setDecisionMaker = [](int32 type) {
        for (int32 i = 0; i < 8; i++)
            if (ms_activeGroups[i] &&
                ms_groups[i].m_iGroupCreatedBy == 0)
                ms_groups[i]
                    .m_intelligence.m_iDecisionMaker = type;
    };
    if (ext_IsPlayerOnAMission() &&
        !ms_bIsPlayerOnAMission) {
        ms_iNoOfPlayerKills = 0;
        setDecisionMaker(9);
        goto refresh;
    }
    if (!ext_IsPlayerOnAMission() &&
        ms_bIsPlayerOnAMission) {
        ms_iNoOfPlayerKills = 0;
        setDecisionMaker(-1);
        goto refresh;
    }
    if (ext_IsPlayerOnAMission() &&
        ms_iNoOfPlayerKills == 8) {
        setDecisionMaker(-1);
        goto refresh;
    }
    if (ext_IsPlayerOnAMission())
        setDecisionMaker(9);
refresh:
    ms_bIsPlayerOnAMission = ext_IsPlayerOnAMission();
    if (!ms_bIsPlayerOnAMission)
        ms_iNoOfPlayerKills = 0;
}

void CPedGroups::RegisterKillByPlayer() {
    if (ms_bIsPlayerOnAMission)
        ms_iNoOfPlayerKills++;
}

void CPedGroups::CleanUpForShutDown() {
    for (CPedGroup& group : ms_groups)
        flushGroup(group);
}

bool CPedGroups::IsGroupLeader(CPed* ped) {
    for (int32 i = 0; i < 8; i++)
        if (ped && ms_groups[i].m_membership.m_pMembers[7] ==
                       ped &&
            ms_activeGroups[i])
            return true;
    return false;
}

bool CPedGroups::IsInPlayersGroup(const CPed* ped) {
    if (at<const void*>(const_cast<CPed*>(ped), 0x540))
        return false;
    return isMember(ms_groups[0], ped);
}

bool CPedGroups::AreInSameGroup(const CPed* ped1,
                                const CPed* ped2) {
    if (!ped1 || !ped2)
        return false;
    for (int32 i = 0; i < 8; i++)
        if (ms_activeGroups[i] &&
            isMember(ms_groups[i], ped1) &&
            isMember(ms_groups[i], ped2))
            return true;
    return false;
}
