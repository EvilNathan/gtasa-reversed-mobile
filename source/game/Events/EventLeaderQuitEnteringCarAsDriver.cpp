#include "EventLeaderQuitEnteringCarAsDriver.h"

// CEventLeaderQuitEnteringCarAsDriver reversed from the
// locked arm64 libGTASA.so (SHA-256 12527bfd...c6af11,
// verified), disassembly 0x44A268..0x44A2AC, 0x609868 and
// 0x609C40..0x609CB8, plus the inlined constructor at
// 0x609C8C / 0x5FE4F0. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed always returns false and TakesPriorityOver
//    always returns true, regardless of their arguments (the
//    arguments are not even read).
//  - HasEditableResponse / GetSourceEntity /
//    CanBeInterruptedBySameEvent are the inherited CEvent
//    bodies (false / nullptr / false): this event carries no
//    vehicle and no editable response.
//  - AffectsPedGroup: the group pointer is dereferenced
//    unchecked (a null group crashes, unlike the null
//    current event, which returns false). The wrapped event
//    pointer is likewise dereferenced unchecked, and only
//    its GetEventType() is consulted — exactly 54
//    (CEventLeaderEnteredCarAsDriver) makes the result true,
//    every other type false. `this` is never read.
//  - Clone goes through the plain (inlined) ctor, so
//    accumulated time and persistence reset instead of being
//    copied; a full event pool makes CEvent::operator new
//    return nullptr and the ctor then writes through it.
//  - D0 (0x609C40) is CEvent D2 plus a tail call to
//    CEvent::operator delete; here the implicit destructor
//    emits that same D0 (no D1/D2 symbol, matching the
//    ledger and vtable slot 0).
//
// CPedGroup / CEventGroupEvent stay opaque in this TU; fields
// are reached by DWARF offset: group +0x68 is
// m_intelligence (CPedGroup +0x60) + 0x08 m_pCurrentEvent
// (cf. Peds/PedGroup.h, Peds/PedGroupIntelligence.h), and
// current event +0x18 is m_pEvent (cf. Events/
// EventGroupEvent.h). GetEventType is vtable slot 2, called
// virtually exactly as in the original.

namespace {

template <typename T>
const T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

int32 CEventLeaderQuitEnteringCarAsDriver::GetEventType()
    const {
    return 57;
}

int32 CEventLeaderQuitEnteringCarAsDriver::GetEventPriority()
    const {
    return 48;
}

int32 CEventLeaderQuitEnteringCarAsDriver::GetLifeTime()
    const {
    return 0;
}

CEvent* CEventLeaderQuitEnteringCarAsDriver::Clone() const {
    return new CEventLeaderQuitEnteringCarAsDriver();
}

bool CEventLeaderQuitEnteringCarAsDriver::AffectsPed(
    CPed* /*ped*/) const {
    return false;
}

bool CEventLeaderQuitEnteringCarAsDriver::AffectsPedGroup(
    CPedGroup* group) const {
    // group->m_intelligence.m_pCurrentEvent
    const void* currentEvent = At<const void*>(group, 0x68);
    if (!currentEvent)
        return false;
    // currentEvent->m_pEvent, dereferenced unchecked.
    const CEvent* event = At<const CEvent*>(currentEvent, 0x18);
    return event->GetEventType() == 54;
}

bool CEventLeaderQuitEnteringCarAsDriver::TakesPriorityOver(
    const CEvent& /*other*/) const {
    return true;
}
