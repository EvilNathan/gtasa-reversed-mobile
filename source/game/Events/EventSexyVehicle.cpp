#include "EventSexyVehicle.h"

#include <cstdint>

// CEventSexyVehicle reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x447818..0x447938 and 0x44DA14..0x44DAF4. Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// AffectsPed (TERAMATI): ped not alive (CPed::IsAlive result
// tested by bit 0 only) -> false, vehicle not examined;
// otherwise return m_pSexyVehicle != nullptr. Contrast
// CEventSexyPed, where a null sexy ped still affects a live
// ped — here a null vehicle never does. ped is never
// null-checked.
//
// Clone goes through the plain ctor (accumulated time and
// persistent flag reset, reference re-registered); a full
// event pool makes CEvent::operator new return nullptr and
// the inlined ctor then writes through it (same pattern as
// CEventSexyPed::CloneEditable).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CVehicle/CPed stay opaque in
// this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// Result tested by bit 0 only (tbz w0, #0, TERAMATI).
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

CEventSexyVehicle::CEventSexyVehicle(CVehicle* pSexyVehicle)
    : m_pSexyVehicle(pSexyVehicle) {
    if (m_pSexyVehicle)
        ext::CEntity__RegisterReference(m_pSexyVehicle,
                                        &m_pSexyVehicle);
}

CEventSexyVehicle::~CEventSexyVehicle() {
    if (m_pSexyVehicle)
        ext::CEntity__CleanUpOldReference(m_pSexyVehicle,
                                          &m_pSexyVehicle);
}

int32 CEventSexyVehicle::GetEventType() const { return 21; }

int32 CEventSexyVehicle::GetEventPriority() const { return 3; }

int32 CEventSexyVehicle::GetLifeTime() const { return 0; }

CEvent* CEventSexyVehicle::Clone() const {
    return new CEventSexyVehicle(m_pSexyVehicle);
}

bool CEventSexyVehicle::AffectsPed(CPed* ped) const {
    if ((reinterpret_cast<uintptr_t>(ext::CPed__IsAlive(ped)) &
         1) == 0)
        return false;
    return m_pSexyVehicle != nullptr;
}
