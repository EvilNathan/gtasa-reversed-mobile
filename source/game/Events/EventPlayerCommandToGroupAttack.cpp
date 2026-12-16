// CEventPlayerCommandToGroupAttack reversed from the locked
// arm64 libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44BED4..0x44BFAC, 0x5B40E8 and 0x5B4218..0x5B4288.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Behaviour (TERAMATI):
// - No own members; size 0x20 equals the base. The ctor
//   (inline-only in the original, no ledger symbol) forwards
//   GROUP_COMMAND_ATTACK (0) and the ped to
//   CEventPlayerCommandToGroup, which registers the ped
//   reference.
// - D1/D2 are the shared base body 0x44C358 (vtable slot 0);
//   D0 (0x5B4218) calls that body then tail-calls
//   CEvent::operator delete (pool free). The defaulted
//   destructor below reproduces both.
// - AffectsPedGroup (0x44BED4) first calls the base
//   implementation directly (not virtually); on false it
//   returns false without querying any member. Otherwise it
//   scans members 0..6 in order (unrolled in the original)
//   via CPedGroupMembership::GetMember on group+0x10: a null
//   member is skipped, and the first member whose byte at
//   CPed+0x58C has bit 5 clear makes the result true at
//   once. Bit 5 of that byte is
//   bDoesntListenToPlayerGroupCommands (CPedFlags word +0x8
//   of m_nPedFlags at CPed+0x584; name TERAMATI from the
//   Ped.h DWARF layout). If every present member has the bit
//   set, or no member exists, the result is false (quirk:
//   the base check passing is not enough). Other bits of the
//   byte are ignored. m_iType and m_pPed play no part.
// - CloneEditable (0x5B4244) allocates 0x20 via
//   CEvent::operator new and re-constructs from m_pPed, so
//   m_iType resets to GROUP_COMMAND_ATTACK and the
//   accumulated/editable fields reset (quirks); a full pool
//   returns nullptr from operator new and the inlined ctor
//   then writes through it (same pattern as sibling events).

#include "EventPlayerCommandToGroupAttack.h"

#include <cstdint>

namespace ext {

// Asm-labelled external, original mangled name. Already
// reversed elsewhere (Peds/PedGroupMembership.cpp); CPed and
// CPedGroup stay opaque in this TU. this = &group->m_membership
// (CPedGroup +0x10, TERAMATI).
CPed* CPedGroupMembership__GetMember(const void*, int32)
    asm("_ZNK19CPedGroupMembership9GetMemberEi"); // 0x5AB910

} // namespace ext

namespace {

// bDoesntListenToPlayerGroupCommands: bit 5 of the byte at
// CPed+0x58C (TERAMATI offset/mask).
bool doesntListen(const CPed* ped) {
    const uint8 flags = *reinterpret_cast<const uint8*>(
        reinterpret_cast<const char*>(ped) + 0x58C);
    return (flags & 0x20) != 0;
}

} // namespace

CEventPlayerCommandToGroupAttack::CEventPlayerCommandToGroupAttack(
    CPed* ped)
    : CEventPlayerCommandToGroup(GROUP_COMMAND_ATTACK, ped) {}

CEventPlayerCommandToGroupAttack::
    ~CEventPlayerCommandToGroupAttack() = default;

// 0x5B423C
int32 CEventPlayerCommandToGroupAttack::GetEventType() const {
    return 71;
}

// 0x5B40E8
int32 CEventPlayerCommandToGroupAttack::GetEventPriority() const {
    return 44;
}

// 0x44BED4 — see quirk notes above.
bool CEventPlayerCommandToGroupAttack::AffectsPedGroup(
    CPedGroup* group) const {
    if (!CEventPlayerCommandToGroup::AffectsPedGroup(group))
        return false;
    const void* membership =
        static_cast<const char*>(static_cast<const void*>(group)) +
        0x10;
    for (int32 i = 0; i <= 6; ++i) {
        CPed* member =
            ext::CPedGroupMembership__GetMember(membership, i);
        if (member && !doesntListen(member))
            return true;
    }
    return false;
}

// 0x5B4244 — re-construction from m_pPed, see quirk notes.
CEvent* CEventPlayerCommandToGroupAttack::CloneEditable() const {
    return new CEventPlayerCommandToGroupAttack(m_pPed);
}
