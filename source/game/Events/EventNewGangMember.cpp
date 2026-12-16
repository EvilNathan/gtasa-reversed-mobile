#include "EventNewGangMember.h"

// CEventNewGangMember reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11, verified),
// disassembly 0x5C999C and 0x5C99F4..0x5C9AE4.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed always returns true; its argument is not
//    even read, so nullptr is affected too.
//  - GetLifeTime is 0, yet IsValid stays the inherited
//    CEvent body (persistent or accumulated <= 0).
//  - GetSourceEntity is the inherited CEvent body
//    returning nullptr, so m_pPed is not exposed as source
//    entity, and HasEditableResponse stays false (not an
//    editable response event).
//  - Clone goes through the plain (inlined) ctor, so the
//    base fields reset instead of being copied; a full
//    event pool makes CEvent::operator new return nullptr
//    and the inlined ctor then writes through it.
//  - The destructor null-checks m_pPed before
//    CleanUpOldReference, matching the ctor's null-checked
//    RegisterReference; D0 then frees through
//    CEvent::operator delete.

namespace ext {

// Asm-labelled external, original mangled name. Already
// reversed elsewhere (Core/Entity.cpp); CPed stays opaque
// in this TU.
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C

} // namespace ext

CEventNewGangMember::~CEventNewGangMember() {
    if (m_pPed)
        ext::CEntity__CleanUpOldReference(m_pPed, &m_pPed);
}

int32 CEventNewGangMember::GetEventType() const {
    return 90;
}

int32 CEventNewGangMember::GetEventPriority() const {
    return 42;
}

int32 CEventNewGangMember::GetLifeTime() const {
    return 0;
}

CEvent* CEventNewGangMember::Clone() const {
    return new CEventNewGangMember(m_pPed);
}

bool CEventNewGangMember::AffectsPed(CPed* /*ped*/) const {
    return true;
}
