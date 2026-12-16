// CEventPlayerCommandToGroupGather reversed from the locked
// arm64 libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5C99AC and 0x5C9BA4..0x5C9C18. Status: reversed, NOT yet
// verified on device. TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Behaviour (TERAMATI):
// - No own members; size 0x20 equals the base. The ctor
//   (inline-only in the original, no ledger symbol) forwards
//   GROUP_COMMAND_GATHER (2) and the ped to
//   CEventPlayerCommandToGroup, which registers the ped
//   reference.
// - D1/D2 are the shared base body 0x44C358 (vtable slot 0);
//   D0 (0x5C9BA4) calls that body then tail-calls
//   CEvent::operator delete (pool free). The defaulted
//   destructor below reproduces both.
// - AffectsPedGroup is NOT overridden (vtable slot 7 is the
//   base 0x44BDA8), unlike the Attack sibling.
// - CloneEditable (0x5C9BD0) allocates 0x20 via
//   CEvent::operator new and re-constructs from m_pPed, so
//   m_iType resets to GROUP_COMMAND_GATHER and the
//   accumulated/editable fields reset (quirks); a full pool
//   returns nullptr from operator new and the inlined ctor
//   then writes through it (same pattern as sibling events).

#include "EventPlayerCommandToGroupGather.h"

CEventPlayerCommandToGroupGather::CEventPlayerCommandToGroupGather(
    CPed* ped)
    : CEventPlayerCommandToGroup(GROUP_COMMAND_GATHER, ped) {}

CEventPlayerCommandToGroupGather::
    ~CEventPlayerCommandToGroupGather() = default;

// 0x5C9BC8
int32 CEventPlayerCommandToGroupGather::GetEventType() const {
    return 76;
}

// 0x5C99AC
int32 CEventPlayerCommandToGroupGather::GetEventPriority() const {
    return 45;
}

// 0x5C9BD0 — re-construction from m_pPed, see quirk notes.
CEvent* CEventPlayerCommandToGroupGather::CloneEditable() const {
    return new CEventPlayerCommandToGroupGather(m_pPed);
}
