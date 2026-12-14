#include "EventDeath.h"

// CEventDeath reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x44632C..0x4463DC
// and 0x44CDE8..0x44CEAC. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed returns true unconditionally, argument unread.
//  - Clone goes through the two-arg ctor: accumulated time and
//    persistence reset, only drowned flag and time of death
//    carry over. A full event pool makes CEvent::operator new
//    return nullptr and the inlined ctor then writes through it
//    (same pattern as CEventDraggedOutCar::CloneEditable).
//  - The one-arg ctor stamps m_iTimeOfDeath from the uint32
//    CTimer::m_snTimeInMilliseconds into an int32 member.
//  - D0 (0x446390) is the inlined CEvent::operator delete pool
//    free with no null/bounds check; here the compiler emits
//    the call to that same operator delete.

namespace ext {

// Asm-labelled external, original mangled name.
extern uint32 CTimer__m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558

} // namespace ext

CEventDeath::CEventDeath(const bool bHasDrowned)
    : m_bHasDrowned(bHasDrowned),
      m_iTimeOfDeath(
          static_cast<int32>(ext::CTimer__m_snTimeInMilliseconds)) {}

CEventDeath::CEventDeath(const bool bHasDrowned,
                         const int32 iTimeOfDeath)
    : m_bHasDrowned(bHasDrowned), m_iTimeOfDeath(iTimeOfDeath) {}

CEventDeath::~CEventDeath() = default;

int32 CEventDeath::GetEventType() const {
    return 10;
}

int32 CEventDeath::GetEventPriority() const {
    return 73;
}

int32 CEventDeath::GetLifeTime() const {
    return 0;
}

CEvent* CEventDeath::Clone() const {
    return new CEventDeath(m_bHasDrowned, m_iTimeOfDeath);
}

bool CEventDeath::AffectsPed(CPed* /*ped*/) const {
    return true;
}
