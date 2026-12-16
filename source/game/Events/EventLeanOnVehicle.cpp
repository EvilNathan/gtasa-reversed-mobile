#include "EventLeanOnVehicle.h"

// CEventLeanOnVehicle reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44AADC..0x44AB28 and 0x630EB0..0x631008. Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Ctor/dtor are inline in the header, as in the original
// (no C1/C2/D1 ledger symbols; D2 0x630F00 / D0 0x630F40
// only). Clone goes through the plain ctor (accumulated
// time and persistent flag reset, vehicle reference
// re-registered); a full event pool makes
// CEvent::operator new return nullptr and the inlined ctor
// then writes through it (same pattern as the sibling
// events).
//
// IsValid (TERAMATI): a non-null ped tail-calls
// CPed::IsAlive and its result is returned untouched — the
// accumulated time / persistent flag are not consulted. A
// null ped runs the CEvent-style check instead: persistent
// short-circuits true, otherwise m_iAccumulatedTime is
// compared (signed <=) against the virtual GetLifeTime().
// AffectsPed ignores its argument and always returns true.

namespace ext {

// Asm-labelled external, original mangled name; already
// reversed elsewhere (ledger). CPed stays opaque in this TU.
bool CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

int32 CEventLeanOnVehicle::GetEventType() const { return 92; }

int32 CEventLeanOnVehicle::GetEventPriority() const { return 12; }

int32 CEventLeanOnVehicle::GetLifeTime() const { return 0; }

CEvent* CEventLeanOnVehicle::Clone() const {
    return new CEventLeanOnVehicle(m_pVehicle, m_time);
}

bool CEventLeanOnVehicle::AffectsPed(CPed*) const { return true; }

bool CEventLeanOnVehicle::IsValid(CPed* ped) const {
    if (ped)
        return ext::CPed__IsAlive(ped);
    if (m_bIsPersistent)
        return true;
    return m_iAccumulatedTime <= GetLifeTime();
}
