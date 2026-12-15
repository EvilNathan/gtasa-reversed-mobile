#include "EventAcquaintancePed.h"

#include <cstddef>
#include <cstdint>

// CEventAcquaintancePed reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x3C1154, 0x3C11B0, 0x3C11C8, 0x448124..0x448398 and
// 0x44C2E0. Status: reversed, NOT yet verified on device.
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Gate orders (TERAMATI):
// - AffectsPed: null m_pAcquaintancePed -> false (ped is not
//   touched); ped->m_pFire (+0x900) non-null -> false; ped not
//   alive -> false; acquaintance not alive -> false; else
//   !CPedGroups::AreInSameGroup(ped, acquaintance). ped itself
//   is never null-checked. IsAlive/AreInSameGroup results are
//   tested by bit 0 only.
// - AffectsPedGroup: null m_pAcquaintancePed -> false (group
//   is not touched); acquaintance already a member of the
//   group (membership at group+0x10) -> false. For Like (38)
//   and Respect (39) only: acquaintance ==
//   group->m_lastPedRespondedTo (+0x00) -> false; a player
//   group leader (GetLeader asked twice when non-null, quirk)
//   -> false; acquaintance a member of the player's group
//   (FindPlayerPed(-1)->m_pPlayerData (+0x540) group id at
//   +0x4C indexing CPedGroups::ms_groups, stride 0x4A0,
//   membership +0x10) -> false. Everything else -> true.
//   GetEventType() is re-asked for each of the four
//   comparisons (39 first, then 38, in both blocks; quirk),
//   and group/player/playerData are dereferenced unchecked.
// - TakesPriorityOver: other.GetEventType() is asked before
//   this->GetEventType(). Equal types: return
//   acquaintance-is-player && !other-is-player, where the
//   other ped is read at other+0x18 whatever its real class
//   (quirk), a null acquaintance counts as not-player and a
//   null other ped counts as not-player too; IsPlayer is
//   tested by bit 0 only. Different types: return
//   this->GetEventPriority() >= other.GetEventPriority()
//   (this asked first).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger) except FindPlayerPed (unmapped);
// CPed/CPedGroup stay opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// Results tested by bit 0 only (TERAMATI).
void* CPed__IsPlayer(const CPed*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv");   // 0x59AFC8
void* CPedGroupMembership__IsMember(const void*, const CPed*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed"); // 0x5AB868
CPed* CPedGroupMembership__GetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv"); // 0x5AB860
void* CPedGroups__AreInSameGroup(const CPed*, const CPed*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_"); // 0x5B2BD4
CPed* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");  // 0x4EFAE0
extern char g_PedGroups[] asm("_ZN10CPedGroups9ms_groupsE"); // stride 0x4A0

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool bit0(void* p) {
    return (reinterpret_cast<uintptr_t>(p) & 1) != 0;
}

} // namespace

CEventAcquaintancePed::CEventAcquaintancePed(CPed* pAcquaintancePed)
    : m_pAcquaintancePed(pAcquaintancePed) {
    if (m_pAcquaintancePed)
        ext::CEntity__RegisterReference(m_pAcquaintancePed,
                                        &m_pAcquaintancePed);
}

CEventAcquaintancePed::~CEventAcquaintancePed() {
    if (m_pAcquaintancePed)
        ext::CEntity__CleanUpOldReference(m_pAcquaintancePed,
                                          &m_pAcquaintancePed);
}

int32 CEventAcquaintancePed::GetLifeTime() const { return 0; }

CEntity* CEventAcquaintancePed::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pAcquaintancePed);
}

bool CEventAcquaintancePed::CanBeInterruptedBySameEvent() const {
    return true;
}

bool CEventAcquaintancePed::AffectsPed(CPed* ped) const {
    if (!m_pAcquaintancePed)
        return false;
    if (field<const void*>(ped, 0x900)) // ped->m_pFire
        return false;
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;
    if (!bit0(ext::CPed__IsAlive(m_pAcquaintancePed)))
        return false;
    return !bit0(
        ext::CPedGroups__AreInSameGroup(ped, m_pAcquaintancePed));
}

bool CEventAcquaintancePed::AffectsPedGroup(CPedGroup* group) const {
    if (!m_pAcquaintancePed)
        return false;
    const char* membership =
        reinterpret_cast<const char*>(group) + 0x10;
    if (bit0(ext::CPedGroupMembership__IsMember(
            membership, m_pAcquaintancePed)))
        return false;
    // Like (38) / Respect (39) only; GetEventType() re-asked
    // per comparison, 39 before 38 (quirk TERAMATI).
    if (GetEventType() == 39 || GetEventType() == 38) {
        if (m_pAcquaintancePed ==
            field<const CPed*>(group, 0x00)) // m_lastPedRespondedTo
            return false;
    }
    if (GetEventType() == 39 || GetEventType() == 38) {
        CPed* leader =
            ext::CPedGroupMembership__GetLeader(membership);
        if (leader) {
            // Asked a second time, first result discarded
            // except for the null check (quirk TERAMATI).
            leader = ext::CPedGroupMembership__GetLeader(membership);
            if (bit0(ext::CPed__IsPlayer(leader)))
                return false;
        }
        const void* playerData =
            field<const void*>(ext::FindPlayerPed(-1), 0x540);
        const int32 playerGroup = field<int32>(playerData, 0x4C);
        return !bit0(ext::CPedGroupMembership__IsMember(
            ext::g_PedGroups + playerGroup * 0x4A0 + 0x10,
            m_pAcquaintancePed));
    }
    return true;
}

bool CEventAcquaintancePed::TakesPriorityOver(
    const CEvent& other) const {
    const int32 otherType = other.GetEventType();
    const int32 myType = GetEventType();
    if (otherType == myType) {
        const bool mineIsPlayer =
            m_pAcquaintancePed &&
            bit0(ext::CPed__IsPlayer(m_pAcquaintancePed));
        // Read at other+0x18 whatever the other event's real
        // class is (quirk TERAMATI).
        const CPed* otherPed = field<const CPed*>(&other, 0x18);
        const bool otherIsPlayer =
            otherPed && bit0(ext::CPed__IsPlayer(otherPed));
        return mineIsPlayer && !otherIsPlayer;
    }
    const int32 myPriority = GetEventPriority();
    const int32 otherPriority = other.GetEventPriority();
    return myPriority >= otherPriority;
}
