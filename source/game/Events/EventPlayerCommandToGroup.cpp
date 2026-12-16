#include "EventPlayerCommandToGroup.h"

#include <cstddef>
#include <cstdint>

// CEventPlayerCommandToGroup reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44BD64..0x44BED4, 0x44C358 and 0x44C6E8..0x44C6FC.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - The ctor stores m_iType unchecked; values outside the
//    GROUP_COMMAND_* enum are kept as-is. The base fields are
//    the CEventEditableResponse defaults (accumulated 0, not
//    persistent, witnessed first hand, task type 200, facial
//    task type -1), inlined into the ctor.
//  - AffectsPed always returns false and TakesPriorityOver
//    always returns true, whatever the arguments.
//  - AffectsPedGroup never null-checks group: membership is
//    group+0x10 even for a null group. A null leader yields
//    false without touching the members; a non-player leader
//    (IsPlayer bit 0 clear) also yields false. Otherwise
//    members 0..6 are scanned in order (unrolled in the
//    original): a null member is skipped, and the first
//    member whose area-code byte at CPed+0x4B (m_areaCode,
//    name INFERENSI from PedGroupMembership.h) differs from
//    the leader's makes the result false at once; if all
//    present members match, the result is true. m_iType and
//    m_pPed play no part in the check.
//  - The dtor only cleans up the registered ped reference;
//    the empty base destructors are inlined.

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed/CPedGroup stay opaque in
// this TU. IsPlayer's result is tested by bit 0 only
// (tbz w0, #0, TERAMATI), hence the void* return.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// this = &group->m_membership (CPedGroup +0x10, TERAMATI).
CPed* CPedGroupMembership__GetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv"); // 0x5AB860
CPed* CPedGroupMembership__GetMember(const void*, int32)
    asm("_ZNK19CPedGroupMembership9GetMemberEi"); // 0x5AB910
void* CPed__IsPlayer(const CPed*)
    asm("_ZNK4CPed8IsPlayerEv"); // 0x595400

} // namespace ext

namespace {

uint8 areaCode(const CPed* ped) {
    return *reinterpret_cast<const uint8*>(
        reinterpret_cast<const char*>(ped) + 0x4B);
}

} // namespace

CEventPlayerCommandToGroup::CEventPlayerCommandToGroup(
    int32 type, CPed* ped)
    : m_iType(type), m_pPed(ped) {
    if (m_pPed)
        ext::CEntity__RegisterReference(m_pPed, &m_pPed);
}

CEventPlayerCommandToGroup::~CEventPlayerCommandToGroup() {
    if (m_pPed)
        ext::CEntity__CleanUpOldReference(m_pPed, &m_pPed);
}

int32 CEventPlayerCommandToGroup::GetLifeTime() const {
    return 0;
}

bool CEventPlayerCommandToGroup::AffectsPed(CPed* /*ped*/) const {
    return false;
}

bool CEventPlayerCommandToGroup::AffectsPedGroup(
    CPedGroup* group) const {
    const void* membership =
        static_cast<const char*>(static_cast<const void*>(group)) +
        0x10;
    CPed* leader = ext::CPedGroupMembership__GetLeader(membership);
    if (!leader)
        return false;
    if ((reinterpret_cast<uintptr_t>(ext::CPed__IsPlayer(leader)) &
         1) == 0)
        return false;
    for (int32 i = 0; i <= 6; ++i) {
        CPed* member =
            ext::CPedGroupMembership__GetMember(membership, i);
        if (member && areaCode(member) != areaCode(leader))
            return false;
    }
    return true;
}

CEntity* CEventPlayerCommandToGroup::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pPed);
}

bool CEventPlayerCommandToGroup::TakesPriorityOver(
    const CEvent& /*other*/) const {
    return true;
}
