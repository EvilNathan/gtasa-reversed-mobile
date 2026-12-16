#include "EventCopCarBeingStolen.h"

// CEventCopCarBeingStolen reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11, verified),
// disassembly 0x44AB74..0x44AD3C and 0x44E6E4..0x44E7E0.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Ctor/dtor register and clean up the criminal reference
//    before the target-vehicle reference, each null-checked;
//    the vehicle member is re-read after the first call, so a
//    callee that rewrites it (through the registered
//    reference) is honoured.
//  - AffectsPed never compares its argument to m_pCriminal:
//    a living cop sitting in the target vehicle is affected
//    whoever the criminal is. Gate order: m_pCriminal
//    non-null, m_pTargetVehicle non-null, criminal alive,
//    ped alive, ped type cop, ped's vehicle is the target,
//    in-vehicle flag (the flag is the return value, checked
//    last). A null ped argument reaches CPed::IsAlive
//    unchecked once the first three gates pass.
//  - IsCriminalEvent / GetSourceEntity / HasEditableResponse
//    are the inherited CEvent bodies (false / nullptr /
//    false); see the header vtable note.
//  - Clone goes through the plain ctor (accumulated time 0,
//    not persistent); a full event pool makes
//    CEvent::operator new return nullptr and the inlined ctor
//    then writes through it (same pattern as the other
//    events).
//
// CPed fields reached by DWARF offset so this TU stays free of
// that layout: +0x585 in-vehicle flag byte (bit 0; m_nPedFlags
// bit 8 at +0x584, INFERENSI name), +0x708 m_pMyVehicle,
// +0x720 m_nPedType (6 = PEDTYPE_COP, Peds/PedType.h).

namespace ext {

// Asm-labelled externals, original mangled names. CPed /
// CVehicle stay opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
bool CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

namespace {

template <typename T>
const T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

CEventCopCarBeingStolen::CEventCopCarBeingStolen(
    CPed* pCriminal, CVehicle* pTargetVehicle)
    : m_pCriminal(pCriminal), m_pTargetVehicle(pTargetVehicle) {
    if (m_pCriminal)
        ext::CEntity__RegisterReference(m_pCriminal, &m_pCriminal);
    if (m_pTargetVehicle)
        ext::CEntity__RegisterReference(m_pTargetVehicle,
                                        &m_pTargetVehicle);
}

CEventCopCarBeingStolen::~CEventCopCarBeingStolen() {
    if (m_pCriminal)
        ext::CEntity__CleanUpOldReference(m_pCriminal,
                                          &m_pCriminal);
    if (m_pTargetVehicle)
        ext::CEntity__CleanUpOldReference(m_pTargetVehicle,
                                          &m_pTargetVehicle);
}

int32 CEventCopCarBeingStolen::GetEventType() const {
    return 16;
}

int32 CEventCopCarBeingStolen::GetEventPriority() const {
    return 38;
}

int32 CEventCopCarBeingStolen::GetLifeTime() const {
    return 0;
}

CEvent* CEventCopCarBeingStolen::Clone() const {
    return new CEventCopCarBeingStolen(m_pCriminal,
                                       m_pTargetVehicle);
}

bool CEventCopCarBeingStolen::AffectsPed(CPed* ped) const {
    if (!m_pCriminal)
        return false;
    if (!m_pTargetVehicle)
        return false;
    if (!ext::CPed__IsAlive(m_pCriminal))
        return false;
    if (!ext::CPed__IsAlive(ped))
        return false;
    if (At<int32>(ped, 0x720) != 6) // PEDTYPE_COP
        return false;
    if (At<const void*>(ped, 0x708) != m_pTargetVehicle)
        return false;
    return (At<uint8>(ped, 0x585) & 1) != 0;
}
