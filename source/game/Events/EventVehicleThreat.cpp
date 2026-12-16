// CEventVehicleThreat reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44850C..0x448600 and 0x44DE8C..0x44DF74. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed is a bare tail call to CPed::IsAlive (mov x0,x1;
//    b IsAlive): the threat vehicle is never examined, so a
//    live ped is affected even when m_pThreatVehicle is null,
//    and ped is never null-checked. The IsAlive result is
//    returned untested (no bit-0 tbz as in CEventSexyVehicle).
//  - CloneEditable goes through the plain constructor, so the
//    editable-response fields reset (task 200, facial -1,
//    witnessed-first-hand true, accumulated time 0) instead of
//    being copied; a full event pool makes operator new return
//    nullptr and the constructor then writes through it.
//
// CPed/CVehicle stay opaque; external functions are called
// through asm-labelled externals, like the other reversed
// classes.

#include "EventVehicleThreat.h"

#include <cstdint>

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

// 0x44850C — base fields as inlined there: accumulated time 0,
// not persistent, witnessed first hand, task 200, facial -1
// (all from the CEvent/CEventEditableResponse constructors).
CEventVehicleThreat::CEventVehicleThreat(CVehicle* threatVehicle)
    : m_pThreatVehicle(threatVehicle) {
    if (m_pThreatVehicle)
        ext::CEntity__RegisterReference(m_pThreatVehicle,
                                        &m_pThreatVehicle);
}

// D1/D2 0x448548; D0 0x448570 additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator delete.
CEventVehicleThreat::~CEventVehicleThreat() {
    if (m_pThreatVehicle)
        ext::CEntity__CleanUpOldReference(m_pThreatVehicle,
                                          &m_pThreatVehicle);
}

// 0x44DE8C
int32 CEventVehicleThreat::GetEventType() const { return 30; }

// 0x44DE94
int32 CEventVehicleThreat::GetEventPriority() const { return 19; }

// 0x44DE9C
int32 CEventVehicleThreat::GetLifeTime() const { return 0; }

// 0x44DEA4 — plain re-construction, see quirk note above.
CEvent* CEventVehicleThreat::CloneEditable() const {
    return new CEventVehicleThreat(m_pThreatVehicle);
}

// 0x4485F8 — tail call to CPed::IsAlive, see quirk note above.
bool CEventVehicleThreat::AffectsPed(CPed* ped) const {
    return reinterpret_cast<uintptr_t>(ext::CPed__IsAlive(ped)) != 0;
}
