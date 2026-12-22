// CEventEditableResponse bodies — see EventEditableResponse.h.
// Addresses are the locked arm64 build (SHA-256
// 12527bfd...c6af11); status reversed, not verified. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CPed/CPedGroup/CVehicle fields are reached by DWARF offset
// (cf. Peds/Ped.h, Peds/PedIntelligence.h, Vehicles/Vehicle.h)
// so this TU stays free of those layouts:
//   CPed +0x08 simple-transform position, +0x18 matrix*
//   (position at matrix+0x30), +0x538 m_pPedIntelligence,
//   +0x540 m_pPlayerData (m_Wanted at +0x00, wanted level
//   eWantedLevel at wanted+0x2C), +0x584 m_nPedFlags
//   (bit 8 = bInVehicle), +0x63C m_acquaintances,
//   +0x708 m_pMyVehicle, +0x720 m_nPedType.
//   CPedIntelligence +0xC8 m_eventGroup, +0x170
//   m_iMaxNumFriendsToInform, +0x174
//   m_fMaxInformFriendDistance, +0x228 CPed* friends[16]
//   (inside m_pedScanner; member name BELUM TERBUKTI).
//   CVehicle +0x5A0 pDriver, +0x5A8 pPassengers[8],
//   +0x5EC m_nMaxPassengers. CPedGroup +0x10 membership.
//   CEntity +0x5A type byte, low 3 bits; 3 = ped (INFERENSI).

#include "EventEditableResponse.h"

#include <cstddef>
#include <new>

// Externals not yet reversed (ledger unmapped), asm-labelled
// with the original mangled names. Already-reversed callees
// (CPed::IsPlayer, CPedGroupMembership::GetLeader/GetMember,
// CEventGroup::Add, IKChainManager_c::LookAt) use the same
// route to keep this TU free of their layouts.
void DecisionMakerTypes_Ctor(void* self)
    asm("_ZN19CDecisionMakerTypesC2Ev");
extern void* DecisionMakerTypes_m_pPedDecisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
int16 DecisionMakerTypes_MakeDecisionPed(
    const void* self, const CPed& ped, int32 eventType,
    int32 sourceType, bool inVehicle, int32 a, int32 b, int32 c,
    int32 d, bool e, int16& taskType, int16& facialTaskType)
    asm("_ZNK19CDecisionMakerTypes12MakeDecisionERK4CPediibiiiibRsS3_");
int16 DecisionMakerTypes_MakeDecisionGroup(
    const void* self, const CPedGroup& group, int32 eventType,
    int32 sourceType, bool inVehicle, int32 a, int32 b, int32 c,
    int32 d)
    asm("_ZNK19CDecisionMakerTypes12MakeDecisionERK9CPedGroupiibiiii");
int32 EventSource_ComputeEventSourceType(const CEvent& event,
                                         const CPed& ped)
    asm("_ZN12CEventSource22ComputeEventSourceTypeERK6CEventRK4CPed");
CPed* PedGroupMembership_GetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
CPed* PedGroupMembership_GetMember(const void* membership,
                                   int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
bool Ped_IsPlayer(const CPed* ped) asm("_ZNK4CPed8IsPlayerEv");
CPedGroup* PedGroups_GetPedsGroup(const CPed* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
bool InformGroupEventQueue_Add(CPed* ped, CPedGroup* group,
                               CEvent* event)
    asm("_ZN22CInformGroupEventQueue3AddEP4CPedP9CPedGroupP6CEvent");
bool InformFriendsEventQueue_Add(CPed* ped, CEvent* event)
    asm("_ZN24CInformFriendsEventQueue3AddEP4CPedP6CEvent");
uint32 Acquaintance_GetAcquaintances(const void* acquaintance,
                                     int32 index)
    asm("_ZNK13CAcquaintance16GetAcquaintancesEi");
uint32 PedType_GetPedFlag(int32 pedType)
    asm("_ZN8CPedType10GetPedFlagEi");
CPed* FindPlayerPed_Ext(int32 player) asm("_Z13FindPlayerPedi");
void EventGroup_Add(void* eventGroup, CEvent& event,
                    bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern char g_ikChainMan_Ext[] asm("g_ikChainMan");
void IKChainManager_LookAt(void* self, char* name, CPed* ped,
                           CEntity* entity, int32 duration,
                           int32 boneTag, void* offset,
                           uint8 keepHeadStill, float speed,
                           int32 blendTime, int32 priority,
                           uint8 force)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");

namespace {

template <typename T>
T& At(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool PedInVehicle(const CPed* ped) {
    return (At<uint32>(ped, 0x584) >> 8) & 1;
}

// Lazy singleton, repeated verbatim at all three decision
// sites in the original (quirk TERAMATI): allocate 0xF1C0
// bytes, construct in place, publish. No null check on the
// allocation result beyond operator new itself.
void* DecisionMakerTypes() {
    void* types = DecisionMakerTypes_m_pPedDecisionTypes;
    if (!types) {
        types = ::operator new(0xF1C0);
        DecisionMakerTypes_Ctor(types);
        DecisionMakerTypes_m_pPedDecisionTypes = types;
    }
    return types;
}

int32 SourceType(const CEventEditableResponse& event,
                 const CPed* ped) {
    return EventSource_ComputeEventSourceType(event, *ped);
}

// Clone() with the editable fields reset for the recipient.
// The clone is dereferenced with no null check (quirk
// TERAMATI, as in Clone itself).
CEventEditableResponse* ResetClone(
    const CEventEditableResponse& event) {
    auto* clone =
        static_cast<CEventEditableResponse*>(event.Clone());
    clone->m_iTaskType = 200;
    clone->m_bWitnessedFirstHand = false;
    return clone;
}

struct Vec3 {
    float x, y, z;
};

// Matrix position when present, else the simple-transform
// position at +0x08 (TERAMATI).
const Vec3& PedPosition(const CPed* ped) {
    const void* matrix = At<void* const>(ped, 0x18);
    if (matrix)
        return At<Vec3>(matrix, 0x30);
    return At<Vec3>(ped, 0x08);
}

} // namespace

// 0x442208 — base fields (accumulated 0, not persistent) come
// from the inlined CEvent ctor; witnessed first hand, task
// type 200 (no response yet), facial task type -1.
CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}

// D1/D2 0x44C380 (empty); D0 0x44222C is the pure-virtual
// deleting-destructor trap the compiler emits for this.
CEventEditableResponse::~CEventEditableResponse() = default;

// 0x3C115C
CEvent* CEventEditableResponse::Clone() const {
    auto* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    return clone;
}

// 0x3C11A8
bool CEventEditableResponse::HasEditableResponse() const {
    return true;
}

// 0x442230
void CEventEditableResponse::ComputeResponseTaskType(CPed* ped,
                                                     bool b) {
    if (m_iTaskType != 200)
        return;
    const int32 eventType = GetEventType();
    const int32 sourceType = SourceType(*this, ped);
    // Return value ignored; the decision is written through
    // the two int16 references (TERAMATI). 1700/1200 order is
    // the opposite of the group overload (quirk TERAMATI).
    DecisionMakerTypes_MakeDecisionPed(
        DecisionMakerTypes(), *ped, eventType, sourceType,
        PedInVehicle(ped), 1700, 1200, 300, -1, b, m_iTaskType,
        m_iFacialTaskType);
}

// 0x441FEC
void CEventEditableResponse::ComputeResponseTaskType(
    CPedGroup* group) {
    if (m_iTaskType != 200)
        return;
    const int32 eventType = GetEventType();
    const void* membership =
        static_cast<const char*>(static_cast<const void*>(group)) +
        0x10;

    CPed* ped = PedGroupMembership_GetLeader(membership);
    if (!ped || Ped_IsPlayer(ped)) {
        // First non-null member 0..6 (leader slot 7 excluded);
        // no IsPlayer check on members (quirk TERAMATI).
        ped = nullptr;
        for (int32 i = 0; i <= 6; ++i) {
            ped = PedGroupMembership_GetMember(membership, i);
            if (ped)
                break;
        }
    }
    if (ped) {
        const int32 sourceType = SourceType(*this, ped);
        m_iTaskType = DecisionMakerTypes_MakeDecisionGroup(
            DecisionMakerTypes(), *group, eventType, sourceType,
            PedInVehicle(ped), 1200, 1700, 300, -1);
        if (m_iTaskType != 200)
            return;
    } else {
        m_iTaskType = 200; // already 200; original stores it
    }

    // Second chance through a player leader. GetLeader is
    // called again for the IsPlayer test and a third time for
    // the decision itself (quirk TERAMATI).
    if (!PedGroupMembership_GetLeader(membership))
        return;
    if (!Ped_IsPlayer(PedGroupMembership_GetLeader(membership)))
        return;
    CPed* leader = PedGroupMembership_GetLeader(membership);
    const int32 sourceType = SourceType(*this, leader);
    m_iTaskType = DecisionMakerTypes_MakeDecisionGroup(
        DecisionMakerTypes(), *group, eventType, sourceType,
        PedInVehicle(leader), 1200, 1700, 300, -1);
}

// 0x442318
bool CEventEditableResponse::ComputeResponseTaskOfType(
    CPed* ped, int32 taskType) const {
    const int32 eventType = GetEventType();
    const int32 sourceType = SourceType(*this, ped);
    // Locals are uninitialised in the original; the decision
    // maker is trusted to write both (TERAMATI). Only the task
    // type is compared, sign-extended from int16.
    int16 decidedTaskType;
    int16 decidedFacialTaskType;
    DecisionMakerTypes_MakeDecisionPed(
        DecisionMakerTypes(), *ped, eventType, sourceType,
        PedInVehicle(ped), -1, -1, -1, taskType, false,
        decidedTaskType,
        decidedFacialTaskType);
    return decidedTaskType == taskType;
}

// 0x4423EC
bool CEventEditableResponse::WillRespond() const {
    return m_iTaskType != 200;
}

// 0x4423FC
bool CEventEditableResponse::InformGroup(CPed* ped) const {
    CPedGroup* group = PedGroups_GetPedsGroup(ped);
    if (!group)
        return false; // TERAMATI 0x4423FC: w0 still 0 (r6 fail)
    CEventEditableResponse* clone = ResetClone(*this);
    const bool added =
        InformGroupEventQueue_Add(ped, group, clone);
    if (clone && !added)
        delete clone;
    return true;
}

// 0x442488
bool CEventEditableResponse::InformRespectedFriends(
    CPed* ped) const {
    if (!m_bWitnessedFirstHand)
        return false;
    void* intelligence = At<void*>(ped, 0x538);
    const int32 maxFriends = At<int32>(intelligence, 0x170);
    if (maxFriends == 0)
        return false;
    float maxDistance = At<float>(intelligence, 0x174);
    const uint32 acquaintances = Acquaintance_GetAcquaintances(
        static_cast<const char*>(static_cast<const void*>(ped)) +
            0x63C,
        0);
    if (maxFriends < 1)
        return false; // negative count: still asked above
    maxDistance *= maxDistance;

    int32 informed = 0;
    for (int32 i = 0; i < 16; ++i) {
        CPed* friendPed = At<CPed*>(intelligence, 0x228 + i * 8);
        if (friendPed) {
            bool respected;
            if (At<int32>(ped, 0x720) == 6) {
                // Cop ped (type 6, INFERENSI name): only cop
                // friends, and only while the player has no
                // wanted level.
                if (At<int32>(friendPed, 0x720) != 6) {
                    respected = false;
                } else {
                    CPed* player = FindPlayerPed_Ext(0);
                    void* playerData = At<void*>(player, 0x540);
                    void* wanted = At<void*>(playerData, 0x00);
                    respected = At<int32>(wanted, 0x2C) == 0;
                }
            } else if (Ped_IsPlayer(ped)) {
                const uint32 friendAcquaintances =
                    Acquaintance_GetAcquaintances(
                        static_cast<const char*>(
                            static_cast<const void*>(friendPed)) +
                            0x63C,
                        0);
                respected = (PedType_GetPedFlag(
                                 At<int32>(ped, 0x720)) &
                             friendAcquaintances) != 0;
            } else {
                respected = (PedType_GetPedFlag(At<int32>(
                                 friendPed, 0x720)) &
                             acquaintances) != 0;
            }
            if (respected) {
                const Vec3& pos = PedPosition(ped);
                const Vec3& friendPos = PedPosition(friendPed);
                const float dx = pos.x - friendPos.x;
                const float dy = pos.y - friendPos.y;
                const float dz = pos.z - friendPos.z;
                // Strictly inside the squared range.
                if (dx * dx + dy * dy + dz * dz < maxDistance) {
                    CEventEditableResponse* clone =
                        ResetClone(*this);
                    if (InformFriendsEventQueue_Add(friendPed,
                                                    clone)) {
                        ++informed;
                    } else if (clone) {
                        delete clone;
                    }
                }
            }
        }
        if (informed >= maxFriends)
            break;
    }
    return informed != 0;
}

// 0x442668
bool CEventEditableResponse::InformVehicleOccupants(
    CPed* ped) const {
    if (!PedInVehicle(ped))
        return true;
    if (!DoInformVehicleOccupants(ped))
        return true;
    if (!m_bWitnessedFirstHand)
        return true;
    void* vehicle = At<void*>(ped, 0x708);

    CPed* driver = At<CPed*>(vehicle, 0x5A0);
    if (driver && driver != ped) {
        CEventEditableResponse* clone = ResetClone(*this);
        void* intelligence = At<void*>(driver, 0x538);
        EventGroup_Add(static_cast<char*>(intelligence) + 0xC8,
                       *clone, false);
        delete clone; // Add clones again; result ignored
    }
    // Loop bound is m_nMaxPassengers, re-read after each
    // informed passenger in the original (TERAMATI).
    for (int32 i = 0; i < At<uint8>(vehicle, 0x5EC); ++i) {
        CPed* passenger = At<CPed*>(vehicle, 0x5A8 + i * 8);
        if (passenger && passenger != ped) {
            CEventEditableResponse* clone = ResetClone(*this);
            void* intelligence = At<void*>(passenger, 0x538);
            EventGroup_Add(static_cast<char*>(intelligence) + 0xC8,
                           *clone, false);
            delete clone;
        }
    }
    return true;
}

// 0x44279C
bool CEventEditableResponse::TriggerLookAt(CPed* ped) const {
    CEntity* source = GetSourceEntity();
    if (source) {
        // Ped source looks at bone 5, anything else at -1;
        // priority is 3 either way (the original reloads the
        // type bits into the priority slot, quirk TERAMATI).
        const bool sourceIsPed =
            (At<uint8>(source, 0x5A) & 7) == 3;
        IKChainManager_LookAt(
            g_ikChainMan_Ext,
            const_cast<char*>("CEventEditableResponse"), ped,
            source, 2000, sourceIsPed ? 5 : -1, nullptr, 1, 0.25f,
            500, 3, 0);
    }
    return true;
}
