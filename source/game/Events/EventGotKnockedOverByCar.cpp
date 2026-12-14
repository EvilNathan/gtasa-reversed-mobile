#include "EventGotKnockedOverByCar.h"

#include <cstdint>

// CEventGotKnockedOverByCar reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44B024..0x44B170 and 0x44E8C0..0x44E9B4. Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved:
//  - AffectsPed checks m_pVehicle before querying the ped at
//    all, and a player ped short-circuits before IsAlive.
//  - GetSourceEntity returns the vehicle's driver, not the
//    vehicle; only the vehicle pointer is null-checked.
//  - CloneEditable re-runs the plain ctor on a pool slot, so
//    editable-response fields reset (task 200, facial -1,
//    witnessed-first-hand true, accumulated time 0) instead of
//    being copied; the original inlines it with no null check
//    on the slot, so a full pool crashes there (here `new` on
//    the noexcept pool operator new may skip the ctor instead
//    — BELUM TERBUKTI which the host compiler emits; only
//    reachable when the event pool is exhausted).
//
// CPed/CVehicle stay opaque; fields are reached by offset and
// functions called through asm-labelled externals, like the
// other reversed classes. Field-name comments are INFERENSI
// unless they are members of CEventGotKnockedOverByCar itself.

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");   // 0x59AFC8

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

// 0x44B024. Base fields are zeroed/set by the
// CEventEditableResponse ctor, as inlined in the original
// (accumulated time 0, not persistent, witnessed first hand,
// task 200, facial -1).
CEventGotKnockedOverByCar::CEventGotKnockedOverByCar(
    CVehicle* vehicle)
    : m_pVehicle(vehicle) {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

// D1/D2 0x44B060; D0 0x44B088 additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator
// delete.
CEventGotKnockedOverByCar::~CEventGotKnockedOverByCar() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

// 0x44E8C0
int32 CEventGotKnockedOverByCar::GetEventType() const {
    return 43;
}

// 0x44E8C8
int32 CEventGotKnockedOverByCar::GetEventPriority() const {
    return 37;
}

// 0x44E8D0
int32 CEventGotKnockedOverByCar::GetLifeTime() const {
    return 0;
}

// 0x44B110 — vehicle first, then IsPlayer, then IsAlive
// (order TERAMATI).
bool CEventGotKnockedOverByCar::AffectsPed(CPed* ped) const {
    if (!m_pVehicle)
        return false;
    if (truthy(ext::CPed__IsPlayer(ped)))
        return false;
    return truthy(ext::CPed__IsAlive(ped));
}

// 0x44B154 — driver at vehicle+0x5A0 (pDriver, INFERENSI name).
CEntity* CEventGotKnockedOverByCar::GetSourceEntity() const {
    if (!m_pVehicle)
        return nullptr;
    return field<CEntity*>(m_pVehicle, 0x5A0);
}

// 0x44E8D8
float CEventGotKnockedOverByCar::GetLocalSoundLevel() const {
    return 55.0f; // rodata 0x744844
}

// 0x44E8E4 — plain re-construction, see quirk note above.
CEvent* CEventGotKnockedOverByCar::CloneEditable() const {
    return new CEventGotKnockedOverByCar(m_pVehicle);
}
