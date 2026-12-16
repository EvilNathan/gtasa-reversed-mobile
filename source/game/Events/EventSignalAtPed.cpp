// CEventSignalAtPed reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11, verified),
// disassembly 0x44AA90..0x44AADC (76 bytes, the class's
// only ledger symbol). Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// IsValid quirks preserved (TERAMATI):
//  - A non-null ped tail-branches to CPed::IsAlive and its
//    result is returned untouched: m_pPed (never read), the
//    persistent flag and the lifetime are all ignored, and
//    the ped checked is the argument, not m_pPed.
//  - A null ped inlines the CEvent base rule instead:
//    m_bIsPersistent (byte at 0x0C, any nonzero) short-
//    circuits true, otherwise m_iAccumulatedTime (0x08) is
//    compared signed <= against GetLifeTime() dispatched
//    virtually (vtable slot 4, [vptr+0x20]).
//
// The DWARF-declared ctor/dtor/other virtuals have no
// symbols in the locked build and stay undefined (BELUM
// TERBUKTI, see the header); this TU defines IsValid only,
// so no vtable is emitted here, matching the original.
//
// CPed stays opaque; the external is called through an
// asm-labelled external, like the other reversed classes.

#include "EventSignalAtPed.h"

namespace ext {

// CPed::IsAlive() const, 0x59AFC8 (already reversed).
bool CPed__IsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");

} // namespace ext

// 0x44AA90
bool CEventSignalAtPed::IsValid(CPed* ped) const {
    if (ped)
        return ext::CPed__IsAlive(ped);
    if (m_bIsPersistent)
        return true;
    return m_iAccumulatedTime <= GetLifeTime();
}
