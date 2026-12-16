// CEventPassObject reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...), disassembly 0x44AB28 (IsValid) and
// 0x630EB8..0x6310CC (inline virtuals). Status: reversed, NOT
// yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed always returns true; the ped is never looked
//    at, not even for null/alive.
//  - IsValid(ped) is a tail branch to CPed::IsAlive: m_pPed,
//    m_bIsPersistent and the lifetime are all ignored when a
//    ped is passed. IsValid(nullptr) inlines the CEvent base
//    rule, with GetLifeTime() still dispatched virtually
//    (vtable slot 4), so an expired accumulated time (> 0
//    here) invalidates a non-persistent event.
//  - Clone goes through the parameter ctor, resetting
//    m_iAccumulatedTime/m_bIsPersistent; m_isPasser is copied
//    as a raw uint8 (values other than 0/1 survive).
//  - Ctor/dtor register/clean up the m_pPed reference only
//    when non-null; the reference slot is &m_pPed itself.
//
// CPed stays opaque; external functions are called through
// asm-labelled externals, like the other reversed classes.

#include "EventPassObject.h"

namespace ext {

// CEntity::CleanUpOldReference(CEntity**), 0x4F3E0C.
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// CPed::IsAlive() const, 0x59AFC8.
bool CPed__IsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");

} // namespace ext

// D1/D2 0x630EC0, D0 0x631008 (then CEvent::operator delete).
CEventPassObject::~CEventPassObject() {
    if (m_pPed)
        ext::CEntity__CleanUpOldReference(m_pPed, &m_pPed);
}

// 0x631050
int32 CEventPassObject::GetEventType() const { return 89; }

// 0x630EB8
int32 CEventPassObject::GetEventPriority() const { return 11; }

// 0x631058
int32 CEventPassObject::GetLifeTime() const { return 0; }

// 0x631060
CEvent* CEventPassObject::Clone() const {
    return new CEventPassObject(m_pPed, m_isPasser);
}

// 0x6310C8
bool CEventPassObject::AffectsPed(CPed* /*ped*/) const {
    return true;
}

// 0x44AB28
bool CEventPassObject::IsValid(CPed* ped) const {
    if (ped)
        return ext::CPed__IsAlive(ped);
    if (m_bIsPersistent)
        return true;
    return m_iAccumulatedTime <= GetLifeTime();
}
