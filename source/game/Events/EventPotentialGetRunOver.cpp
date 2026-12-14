#include "EventPotentialGetRunOver.h"

#include <cstdint>

// CEventPotentialGetRunOver reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x446820..0x446964 and 0x44D0C4..0x44D1D0. Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved:
//  - GetSourceEntity returns the vehicle's driver, not the
//    vehicle; only the vehicle pointer is null-checked.
//  - AffectsPed checks the ped fields before the vehicle, and
//    a vehicle whose type field (+0x734) equals 5 never
//    affects any ped (which type 5 names is BELUM TERBUKTI).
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
// unless they are members of CEventPotentialGetRunOver itself.

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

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

// 0x446820. Base fields are zeroed/set by the
// CEventEditableResponse ctor, as inlined in the original
// (accumulated time 0, not persistent, witnessed first hand,
// task 200, facial -1).
CEventPotentialGetRunOver::CEventPotentialGetRunOver(
    CVehicle* vehicle)
    : m_pVehicle(vehicle) {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

// D1/D2 0x44685C; D0 0x446884 additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator
// delete.
CEventPotentialGetRunOver::~CEventPotentialGetRunOver() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

// 0x44D0C4
int32 CEventPotentialGetRunOver::GetEventType() const {
    return 12;
}

// 0x44D0CC
int32 CEventPotentialGetRunOver::GetEventPriority() const {
    return 51;
}

// 0x44D0D4
int32 CEventPotentialGetRunOver::GetLifeTime() const {
    return 0;
}

// 0x44690C
bool CEventPotentialGetRunOver::AffectsPed(CPed* ped) const {
    if (!truthy(ext::CPed__IsAlive(ped)))
        return false;
    // INFERENSI: ped+0x150 non-null means the ped is in/on a
    // vehicle; +0x585 bit 0 is the in-vehicle flag. Both are
    // checked before the vehicle (order TERAMATI).
    if (field<const void*>(ped, 0x150))
        return false;
    if (field<uint8>(ped, 0x585) & 1)
        return false;
    if (!m_pVehicle)
        return false;
    // Vehicle type field; type 5 is exempt (name BELUM
    // TERBUKTI).
    return field<int32>(m_pVehicle, 0x734) != 5;
}

// 0x44D0DC — driver at vehicle+0x5A0 (pDriver, INFERENSI name).
CEntity* CEventPotentialGetRunOver::GetSourceEntity() const {
    if (!m_pVehicle)
        return nullptr;
    return field<CEntity*>(m_pVehicle, 0x5A0);
}

// 0x44D0F4
float CEventPotentialGetRunOver::GetLocalSoundLevel() const {
    return 100.0f; // rodata 0x738F6C
}

// 0x44D100 — plain re-construction, see quirk note above.
CEvent* CEventPotentialGetRunOver::CloneEditable() const {
    return new CEventPotentialGetRunOver(m_pVehicle);
}
