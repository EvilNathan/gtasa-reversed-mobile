// CEventVehicleDied reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x449E68..0x449FC0 and 0x44E28C..0x44E368. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - The constructor tail-calls RegisterReference even for a
//    null vehicle (no null check, unlike the destructor which
//    does check before CleanUpOldReference, and unlike
//    CEventVehicleOnFire's constructor). Whether
//    RegisterReference itself tolerates a null this is BELUM
//    TERBUKTI from this class alone.
//  - AffectsPed is const but writes the m_bLeavingVehicle
//    cache; DWARF shows no mutable on the member, so the
//    original reaches it through a const_cast (INFERENSI
//    mechanism, TERAMATI write). Once cached true it is never
//    rechecked; cached false is rewritten on every call.
//  - With m_bLeavingVehicle cached true, neither the
//    leave-car task nor the bInVehicle flag is consulted.
//  - Clone goes through the plain constructor, so
//    m_bLeavingVehicle and the accumulated time reset instead
//    of being copied; a full event pool makes operator new
//    return nullptr and the constructor then writes through
//    it.
//
// CPed/CVehicle stay opaque; fields are reached by offset and
// functions called through asm-labelled externals, like the
// other reversed classes. Field-name comments are INFERENSI
// unless they are members of CEventVehicleDied itself
// (m_pDeadVehicle/m_bLeavingVehicle are DWARF,
// Events.h:1836-1837).

#include "EventVehicleDied.h"

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi"); // 0x64E348

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool truthy(void* p) {
    return reinterpret_cast<uintptr_t>(p) != 0;
}

} // namespace

// 0x449E68 — base fields as inlined there: accumulated time 0,
// not persistent (from the CEvent constructor).
CEventVehicleDied::CEventVehicleDied(CVehicle* deadVehicle)
    : m_pDeadVehicle(deadVehicle), m_bLeavingVehicle(false) {
    // No null check (quirk TERAMATI, see header).
    ext::CEntity__RegisterReference(m_pDeadVehicle,
                                    &m_pDeadVehicle);
}

// D1/D2 0x449E98; D0 0x449EC0 additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator delete.
CEventVehicleDied::~CEventVehicleDied() {
    if (m_pDeadVehicle)
        ext::CEntity__CleanUpOldReference(m_pDeadVehicle,
                                          &m_pDeadVehicle);
}

// 0x44E28C
int32 CEventVehicleDied::GetEventType() const { return 35; }

// 0x44E294
int32 CEventVehicleDied::GetEventPriority() const { return 72; }

// 0x44E29C
int32 CEventVehicleDied::GetLifeTime() const { return 0; }

// 0x44E2A4 — plain re-construction, see quirk note above.
CEvent* CEventVehicleDied::Clone() const {
    return new CEventVehicleDied(m_pDeadVehicle);
}

// 0x449F48
bool CEventVehicleDied::AffectsPed(CPed* ped) const {
    if (!truthy(ext::CPed__IsAlive(ped)))
        return false;
    if (!m_bLeavingVehicle) {
        // INFERENSI: ped +0x538 = m_pPedIntelligence, task
        // manager at intelligence +0x08; task type 704 =
        // leave-car. Neither pointer is null-checked.
        const char* intelligence = field<const char*>(ped, 0x538);
        void* task = ext::CTaskManager__FindActiveTaskByType(
            intelligence + 0x08, 704);
        // Cache write through the const this (quirk TERAMATI).
        const_cast<bool&>(m_bLeavingVehicle) = task != nullptr;
        // INFERENSI: byte +0x585 bit 0 = bInVehicle.
        if (!task && !(field<uint8>(ped, 0x585) & 1))
            return false;
    }
    if (!m_pDeadVehicle)
        return false;
    // INFERENSI: ped +0x708 = m_pMyVehicle.
    return field<const void*>(ped, 0x708) == m_pDeadVehicle;
}
