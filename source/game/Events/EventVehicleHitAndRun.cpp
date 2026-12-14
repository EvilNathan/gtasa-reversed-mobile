#include "EventVehicleHitAndRun.h"

#include <cstdint>

// CEventVehicleHitAndRun reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44712C..0x447268 and 0x44D4C0..0x44D670. Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved:
//  - The ctor registers the vehicle reference before the ped
//    reference and checks neither for null, unlike the dtor
//    which guards both (vehicle first again).
//  - AffectsPed ignores `this` entirely: it is exactly
//    ped->IsAlive().
//  - IsCriminalEvent dereferences m_pVehicle unchecked; only
//    the driver pointer is null-checked.
//  - ReportCriminalEvent ignores its ped argument, reads the
//    ped type from m_pPed, and passes the driver pointer
//    itself as the RegisterCrime crime id (u_native).
//  - Clone re-runs the ctor on a pool slot; the original
//    inlines it with no null check on the slot, so a full
//    pool crashes there (here `new` on the noexcept pool
//    operator new may skip the ctor instead — BELUM
//    TERBUKTI which the host compiler emits; only reachable
//    when the event pool is exhausted).
//
// CPed/CVehicle/CWanted stay opaque; fields are reached by
// DWARF offset and functions called through asm-labelled
// externals, like the other reversed classes. Field-name
// comments are INFERENSI unless they are members of
// CEventVehicleHitAndRun itself.

namespace ext {

struct Vec3 {
    float x, y, z;
};

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");   // 0x59AFC8
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* FindPlayerWanted(int32) asm("_Z16FindPlayerWantedi"); // 0x4F0454
void* CWanted__RegisterCrime(void*, int32, const Vec3*, void*, bool)
    asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");
    // 0x5057CC; crime id is u_native (uint64 on arm64)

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

// CPlaceable position: matrix translation at +0x30 when a
// matrix is present ([entity+0x18]), else the inline position
// at +0x08. Returned by reference, as in the original.
const ext::Vec3& entityPos(const void* entity) {
    const char* matrix = field<const char*>(entity, 0x18);
    const char* base = static_cast<const char*>(entity);
    return *reinterpret_cast<const ext::Vec3*>(matrix ? matrix + 0x30
                                                       : base + 0x8);
}

} // namespace

CEventVehicleHitAndRun::CEventVehicleHitAndRun(CPed* ped,
                                               CVehicle* vehicle)
    : m_pPed(ped), m_pVehicle(vehicle) {
    // No null checks, vehicle first (quirk TERAMATI). Base
    // fields are zeroed by the CEvent ctor, as inlined in the
    // original.
    ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
    ext::CEntity__RegisterReference(m_pPed, &m_pPed);
}

CEventVehicleHitAndRun::~CEventVehicleHitAndRun() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(m_pVehicle, &m_pVehicle);
    if (m_pPed)
        ext::CEntity__CleanUpOldReference(m_pPed, &m_pPed);
}

int32 CEventVehicleHitAndRun::GetEventType() const {
    return 14;
}

int32 CEventVehicleHitAndRun::GetEventPriority() const {
    return 14;
}

int32 CEventVehicleHitAndRun::GetLifeTime() const {
    return 0;
}

CEvent* CEventVehicleHitAndRun::Clone() const {
    return new CEventVehicleHitAndRun(m_pPed, m_pVehicle);
}

bool CEventVehicleHitAndRun::AffectsPed(CPed* ped) const {
    return truthy(ext::CPed__IsAlive(ped));
}

bool CEventVehicleHitAndRun::IsCriminalEvent() const {
    // Driver at CVehicle+0x5A0 (pDriver, DWARF in Vehicle.h).
    void* driver = field<void*>(m_pVehicle, 0x5A0);
    return driver && truthy(ext::CPed__IsPlayer(driver));
}

void CEventVehicleHitAndRun::ReportCriminalEvent(CPed*) const {
    if (!IsCriminalEvent()) // virtual dispatch in the original
        return;
    // Ped type at CPed+0x720 (m_nPedType); 6 is the cop type
    // (INFERENSI name, value TERAMATI). Read before
    // FindPlayerWanted, as in the original.
    int32 pedType = field<int32>(m_pPed, 0x720);
    void* wanted = ext::FindPlayerWanted(-1);
    void* driver = field<void*>(m_pVehicle, 0x5A0);
    // CRIME_RUNOVER_COP (11) / CRIME_RUNOVER_PED (10); the
    // driver pointer doubles as the crime id (quirk TERAMATI).
    ext::CWanted__RegisterCrime(wanted, pedType == 6 ? 11 : 10,
                                &entityPos(m_pVehicle), driver,
                                false);
}

float CEventVehicleHitAndRun::GetLocalSoundLevel() const {
    return 100.0f; // rodata 0x738F6C
}
