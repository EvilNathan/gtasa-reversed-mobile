#include "EventGroupEvent.h"

#include <new>

// CEventGroupEvent reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...), disassembly 0x446604..0x446820 and
// 0x44CFC0..0x44D0C4. Status: reversed, NOT yet verified on
// device.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed always returns false; only AffectsPedGroup can
//    be true, via the distressed ped's group membership.
//  - BaseEventTakesPriorityOverBaseEvent: an inner event whose
//    type is in {7, 54, 55, 57, 71, 76, 77} (mask 0x00C2000B
//    over type-54, plus type 7) counts as "special" (naming
//    INFERENSI). If the other inner event is special, the result
//    is exactly "this inner event is special"; if only this one
//    is special the result is true; only when neither is special
//    does it delegate to m_pEvent->TakesPriorityOver. Both inner
//    events are dereferenced unchecked.
//  - Clone allocates from the event pool first, then clones the
//    inner event, then constructs (base fields reset); a full
//    pool makes operator new return nullptr and the constructor
//    then writes through it, as in the other event clones.
//  - The destructor deletes the owned inner event through its
//    deleting destructor (vtable slot 1), so it returns to the
//    event pool; a null inner event is tolerated, as is a null
//    distressed ped in both ctor and dtor.

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// this = &group->m_membership (CPedGroup +0x10, TERAMATI).
void* CPedGroupMembership__IsMember(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed"); // 0x5AB868

} // namespace ext

namespace {

bool truthy(void* p) {
    return reinterpret_cast<uintptr_t>(p) != 0;
}

// TERAMATI set; what the types mean is INFERENSI (group-critical
// inner events). The original tests type 7 separately from the
// 54..77 mask range.
bool isSpecialType(int32 type) {
    if (type == 7)
        return true;
    uint32 shifted = static_cast<uint32>(type - 54);
    return shifted <= 23 && ((0x00C2000Bu >> shifted) & 1u) != 0;
}

} // namespace

CEventGroupEvent::CEventGroupEvent(CPed* ped, CEvent* event)
    : m_pDistressedPed(ped), m_pEvent(event) {
    if (m_pDistressedPed)
        ext::CEntity__RegisterReference(m_pDistressedPed,
                                        &m_pDistressedPed);
}

CEventGroupEvent::~CEventGroupEvent() {
    if (m_pDistressedPed)
        ext::CEntity__CleanUpOldReference(m_pDistressedPed,
                                          &m_pDistressedPed);
    delete m_pEvent; // null-safe, as in the original
}

int32 CEventGroupEvent::GetEventType() const {
    return 47;
}

int32 CEventGroupEvent::GetEventPriority() const {
    return 41;
}

int32 CEventGroupEvent::GetLifeTime() const {
    return 0;
}

CEvent* CEventGroupEvent::Clone() const {
    // Allocation before the inner Clone, as in the original.
    void* mem = operator new(sizeof(CEventGroupEvent));
    CEvent* inner = m_pEvent->Clone(); // unchecked (quirk)
    return ::new (mem) CEventGroupEvent(m_pDistressedPed, inner);
}

bool CEventGroupEvent::AffectsPed(CPed* /*ped*/) const {
    return false;
}

bool CEventGroupEvent::AffectsPedGroup(CPedGroup* group) const {
    const void* membership =
        static_cast<const char*>(static_cast<const void*>(group)) +
        0x10;
    return truthy(ext::CPedGroupMembership__IsMember(
        membership, m_pDistressedPed));
}

float CEventGroupEvent::GetLocalSoundLevel() const {
    return 100.0f; // literal at 0x738F6C TERAMATI
}

bool CEventGroupEvent::BaseEventTakesPriorityOverBaseEvent(
    const CEventGroupEvent& other) const {
    bool thisSpecial = isSpecialType(m_pEvent->GetEventType());
    bool otherSpecial = isSpecialType(other.m_pEvent->GetEventType());
    if (otherSpecial)
        return thisSpecial;
    if (thisSpecial)
        return true;
    return m_pEvent->TakesPriorityOver(*other.m_pEvent);
}
