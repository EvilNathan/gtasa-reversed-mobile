// CEventInteriorUseInfo reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44AA44 (IsValid) and 0x6437B0..0x64385C (inline
// virtuals). Status: reversed, NOT yet verified on device.
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed always returns true; the ped is never
//    looked at, not even for null/alive.
//  - IsValid(ped) is a tail branch to CPed::IsAlive:
//    m_pInteriorInfo, m_pInterior, m_duration,
//    m_bIsPersistent and the lifetime are all ignored when
//    a ped is passed. IsValid(nullptr) inlines the CEvent
//    base rule, with GetLifeTime() still dispatched
//    virtually (vtable slot 4), so an expired accumulated
//    time (> 0 here) invalidates a non-persistent event.
//  - Clone goes through the parameter ctor, resetting
//    m_iAccumulatedTime/m_bIsPersistent; m_doInstantly is
//    copied as a raw uint8 (values other than 0/1 survive).
//  - D1/D2 are the shared empty CEvent body (0x44C380);
//    D0 (0x6437B8) then calls CEvent::operator delete.
//    Neither pointer member is reference-counted.
//
// CPed stays opaque; the external is called through an
// asm-labelled external, like the other reversed classes.

#include "EventInteriorUseInfo.h"

namespace ext {

// CPed::IsAlive() const, 0x59AFC8. Declared bool: the
// original tail-branches and passes the raw word through,
// so a bool caller observes bit 0 (TERAMATI).
bool CPed__IsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");

} // namespace ext

// D1/D2 shared 0x44C380, D0 0x6437B8 (then
// CEvent::operator delete).
CEventInteriorUseInfo::~CEventInteriorUseInfo() = default;

// 0x6437DC
int32 CEventInteriorUseInfo::GetEventType() const { return 81; }

// 0x6437B0
int32 CEventInteriorUseInfo::GetEventPriority() const { return 9; }

// 0x6437E4
int32 CEventInteriorUseInfo::GetLifeTime() const { return 0; }

// 0x6437EC
CEvent* CEventInteriorUseInfo::Clone() const {
    return new CEventInteriorUseInfo(m_pInteriorInfo, m_pInterior,
                                     m_duration, m_doInstantly);
}

// 0x643854
bool CEventInteriorUseInfo::AffectsPed(CPed* /*ped*/) const {
    return true;
}

// 0x44AA44
bool CEventInteriorUseInfo::IsValid(CPed* ped) const {
    if (ped)
        return ext::CPed__IsAlive(ped);
    if (m_bIsPersistent)
        return true;
    return m_iAccumulatedTime <= GetLifeTime();
}
