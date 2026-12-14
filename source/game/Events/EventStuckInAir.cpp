#include "EventStuckInAir.h"

// CEventStuckInAir reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x44A860..0x44AA44
// and 0x44E604..0x44E6E4. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Clone goes through the ctor: accumulated time and
//    persistence reset, only m_pPed carries over (and is
//    re-registered). A full event pool makes
//    CEvent::operator new return nullptr and the inlined ctor
//    then writes through it (same pattern as CEventDeath).
//  - AffectsPed never reads m_pPed; it tests the argument
//    ped's bIsStanding flag and stuck counter, and dereferences
//    the argument (and its intelligence) unchecked.
//  - GetEventPriority reloads m_pPed / m_pPedIntelligence
//    after GetCurrentEventType returns, so a reference cleanup
//    during that call would be observed (and dereferenced).
//  - TakesPriorityOver calls other.GetEventPriority() twice
//    on the compare path (three priority calls in total with
//    this->GetEventPriority()); the 73 threshold is not this
//    event's own priority (63 or 75).
//  - D0 (0x44A8BC) is the inlined CEvent::operator delete pool
//    free with no null/bounds check; here the compiler emits
//    the call to that same operator delete.
//
// CPed stays opaque; fields are reached by DWARF offset:
// CPed +0x538 m_pPedIntelligence, +0x584 m_nPedFlags (bit 0
// bIsStanding); CPedIntelligence +0x68 m_eventHandler
// (CEventHandler), +0xD8 m_eventGroup.m_iNoOfEvents
// (0xC8 + 0x10), +0x412 m_stuckChecker.m_nStuck (0x404 + 0xE,
// uint16). Names from DWARF / Peds/Ped.h /
// Peds/PedIntelligence.h, offsets TERAMATI.

namespace ext {

// Asm-labelled externals, original mangled names. All three
// are already reversed elsewhere in this repo (Core/Entity.cpp,
// Events/EventHandler.cpp).
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
int32 CEventHandler__GetCurrentEventType(const void*)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv"); // 0x450684

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

const char* intelligence(const void* ped) {
    return field<const char*>(ped, 0x538);
}

} // namespace

CEventStuckInAir::CEventStuckInAir(CPed* ped) : m_pPed(ped) {
    if (m_pPed)
        ext::CEntity__RegisterReference(m_pPed, &m_pPed);
}

CEventStuckInAir::~CEventStuckInAir() {
    if (m_pPed)
        ext::CEntity__CleanUpOldReference(m_pPed, &m_pPed);
}

int32 CEventStuckInAir::GetEventType() const {
    return 93;
}

int32 CEventStuckInAir::GetEventPriority() const {
    if (m_pPed &&
        ext::CEventHandler__GetCurrentEventType(
            intelligence(m_pPed) + 0x68) != 93 &&
        field<int32>(intelligence(m_pPed), 0xD8) > 1)
        return 75;
    return 63;
}

int32 CEventStuckInAir::GetLifeTime() const {
    return 0;
}

CEvent* CEventStuckInAir::Clone() const {
    return new CEventStuckInAir(m_pPed);
}

bool CEventStuckInAir::AffectsPed(CPed* ped) const {
    if (field<uint8>(ped, 0x584) & 1) // bIsStanding
        return false;
    return field<uint16>(intelligence(ped), 0x412) != 0;
}

bool CEventStuckInAir::TakesPriorityOver(
    const CEvent& other) const {
    if (other.GetEventPriority() <= 73 &&
        other.GetEventType() != 93)
        return true;
    return GetEventPriority() >= other.GetEventPriority();
}

bool CEventStuckInAir::CanBeInterruptedBySameEvent() const {
    return true;
}
