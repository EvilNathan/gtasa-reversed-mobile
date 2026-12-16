#include "EventLeaderEntryExit.h"

// CEventLeaderEntryExit reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11, verified),
// disassembly 0x44BD1C..0x44BD64 and 0x44C568..0x44C6E8.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - TakesPriorityOver and CanBeInterruptedBySameEvent
//    always return true, regardless of their arguments
//    (the arguments are not even read).
//  - GetEventPriority (55) and AffectsPed are inherited
//    from CEventAreaCodes; GetSourceEntity is the
//    inherited CEvent body returning nullptr, so the
//    leader ped is not exposed as source entity, and
//    HasEditableResponse stays false (not an editable
//    response event).
//  - AffectsPedGroup: null m_pTargetPed -> false without
//    touching the group (a null group is tolerated only in
//    that case); otherwise the group pointer is
//    dereferenced unchecked (membership at group +0x10)
//    and the result is GetLeader() == m_pTargetPed, with
//    m_pTargetPed reloaded after the GetLeader call.
//  - Clone goes through the plain (inlined) ctor, so the
//    base fields reset instead of being copied; a full
//    event pool makes CEvent::operator new return nullptr
//    and the inlined ctor then writes through it.
//  - The destructor is exactly the base one (folded onto
//    CEventAreaCodes D2 in the locked build): the base
//    null-checks m_pTargetPed before CleanUpOldReference,
//    matching the ctor's null-checked RegisterReference;
//    D0 then frees through CEvent::operator delete (the
//    pool free inlined at 0x44C598..0x44C5E4).

namespace ext {

// Asm-labelled external, original mangled name. Already
// reversed elsewhere (Peds/PedGroupMembership.cpp);
// CPedGroup stays opaque in this TU. this = &group->
// m_membership (CPedGroup +0x10, TERAMATI).
CPed* CPedGroupMembership__GetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv"); // 0x5AB860

} // namespace ext

CEventLeaderEntryExit::~CEventLeaderEntryExit() = default;

int32 CEventLeaderEntryExit::GetEventType() const {
    return 77;
}

int32 CEventLeaderEntryExit::GetLifeTime() const {
    return 0;
}

CEvent* CEventLeaderEntryExit::Clone() const {
    return new CEventLeaderEntryExit(m_pTargetPed);
}

bool CEventLeaderEntryExit::AffectsPedGroup(
    CPedGroup* group) const {
    if (!m_pTargetPed)
        return false;
    const void* membership =
        static_cast<const char*>(
            static_cast<const void*>(group)) +
        0x10;
    CPed* leader =
        ext::CPedGroupMembership__GetLeader(membership);
    // m_pTargetPed is reloaded after the call in the
    // original (TERAMATI), not cached before it.
    return leader == m_pTargetPed;
}

bool CEventLeaderEntryExit::TakesPriorityOver(
    const CEvent& /*other*/) const {
    return true;
}

bool CEventLeaderEntryExit::CanBeInterruptedBySameEvent()
    const {
    return true;
}
