#include "EventPedEnteredMyVehicle.h"

// CEventPedEnteredMyVehicle reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44726C..0x447414 and 0x44D670..0x44D788. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked INFERENSI
// / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Ctor registers both references unconditionally (ped,
//    then vehicle), passing even a null ped/vehicle as `this`
//    to CEntity::RegisterReference; the dtor, by contrast,
//    null-checks both before CleanUpOldReference. Each second
//    member is re-read after the first call, so a callee that
//    rewrites the other member (through the registered
//    reference) is honoured.
//  - AffectsPed never compares its argument to
//    m_pPedThatEnteredVehicle: alive + in-vehicle + argument's
//    m_pMyVehicle == m_pVehicle + non-null entered ped is
//    enough. Check order: IsAlive, m_pMyVehicle non-null,
//    in-vehicle flag, vehicle equality, entered ped non-null.
//  - GetSourceEntity returns the entered ped, not the vehicle.
//  - CloneEditable goes through the plain ctor (editable
//    fields reset, accumulated time 0); a full event pool
//    makes CEvent::operator new return nullptr and the inlined
//    ctor then writes through it (same pattern as
//    CEventDraggedOutCar).
//
// CPed fields reached by DWARF offset so this TU stays free of
// that layout: +0x585 in-vehicle flag byte (bit 0; m_nPedFlags
// bit 8 at +0x584, INFERENSI name), +0x708 m_pMyVehicle.

namespace ext {

// Asm-labelled externals, original mangled names. CPed /
// CVehicle stay opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv");

} // namespace ext

namespace {

template <typename T>
const T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

CEventPedEnteredMyVehicle::CEventPedEnteredMyVehicle(
    const CPed* pPedThatEnteredVehicle, const CVehicle* pVehicle,
    const int iTargetDoor)
    : m_pPedThatEnteredVehicle(
          const_cast<CPed*>(pPedThatEnteredVehicle)),
      m_pVehicle(const_cast<CVehicle*>(pVehicle)),
      m_iTargetDoor(iTargetDoor) {
    // No null checks in the original (quirk TERAMATI).
    ext::CEntity__RegisterReference(m_pPedThatEnteredVehicle,
                                    &m_pPedThatEnteredVehicle);
    ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
}

CEventPedEnteredMyVehicle::~CEventPedEnteredMyVehicle() {
    if (m_pPedThatEnteredVehicle)
        ext::CEntity__CleanUpOldReference(
            m_pPedThatEnteredVehicle, &m_pPedThatEnteredVehicle);
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(m_pVehicle, &m_pVehicle);
}

int32 CEventPedEnteredMyVehicle::GetEventType() const {
    return 17;
}

int32 CEventPedEnteredMyVehicle::GetEventPriority() const {
    return 39;
}

int32 CEventPedEnteredMyVehicle::GetLifeTime() const {
    return 0;
}

CEvent* CEventPedEnteredMyVehicle::CloneEditable() const {
    return new CEventPedEnteredMyVehicle(m_pPedThatEnteredVehicle,
                                         m_pVehicle, m_iTargetDoor);
}

bool CEventPedEnteredMyVehicle::AffectsPed(CPed* ped) const {
    if (!ext::CPed__IsAlive(ped))
        return false;
    const void* myVehicle = At<const void*>(ped, 0x708);
    if (!myVehicle)
        return false;
    if (!(At<uint8>(ped, 0x585) & 1))
        return false;
    if (myVehicle != m_pVehicle)
        return false;
    return m_pPedThatEnteredVehicle != nullptr;
}

CEntity* CEventPedEnteredMyVehicle::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pPedThatEnteredVehicle);
}

float CEventPedEnteredMyVehicle::GetLocalSoundLevel() const {
    return 60.0f;
}
