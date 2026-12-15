// CEventVehicleDamage reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44AD3C..0x44AFB0 and 0x44E7E0..0x44E7FC. Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - The constructor re-reads m_pInflictor after registering
//    the vehicle reference, so a registration side effect on
//    the member would be honoured.
//  - AffectsPed rejects a passenger of a driven vehicle
//    before comparing vehicles, so a passenger in the damaged
//    vehicle itself is unaffected while its driver is
//    affected; a passenger in a driverless vehicle falls
//    through to the plain vehicle comparison.
//  - IsCriminalEvent re-reads m_pInflictor and its type byte
//    after the IsPlayer call.
//  - ReportCriminalEvent queries PoliceDontCare before (and
//    regardless of) the ped-type-6 gate, re-reads the ped
//    type afterwards, and passes the ped pointer itself as
//    the unsigned-long-long RegisterCrime argument.
//  - ReportCriminalEvent dispatches IsCriminalEvent through
//    the vtable (slot 8), so a derived override would run.
//
// CPed/CVehicle/CEntity stay opaque; fields are reached by
// offset and functions called through asm-labelled externals,
// like the other reversed classes. Field-name comments are
// INFERENSI unless they are members of CEventVehicleDamage
// itself (DWARF Events.h:2761-2763).

#include "EventVehicleDamage.h"

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CVehicle__IsPassenger(void*, void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed"); // 0x6A8740
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi"); // 0x4EFAE0
void* FindPlayerWanted(int32) asm("_Z16FindPlayerWantedi"); // 0x4F0454
void* CPedType__PoliceDontCare(int32)
    asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi"); // 0x5C0B90
void* CWanted__RegisterCrime(void*, int32, const float*, void*, bool)
    asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb"); // 0x5057CC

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

// INFERENSI: entity type byte at +0x5A, low 3 bits; 2 =
// vehicle, 3 = ped (from how the callers branch on it).
int32 entityType(const void* entity) {
    return field<uint8>(entity, 0x5A) & 7;
}

// CPlaceable position: matrix translation at m_pMat+0x30 when
// a matrix is allocated, else the simple transform at +0x08.
const float* entityPos(const void* entity) {
    const void* matrix = field<const void*>(entity, 0x18);
    if (!matrix)
        return &field<float>(entity, 0x08);
    return &field<float>(matrix, 0x30);
}

} // namespace

// 0x44AD3C — base fields as inlined there: accumulated time 0,
// not persistent, witnessed first hand, task 200, facial -1
// (all from the CEvent/CEventEditableResponse constructors).
CEventVehicleDamage::CEventVehicleDamage(
    CVehicle* vehicle, CEntity* inflictor,
    const eWeaponType weaponUsed)
    : m_pVehicle(vehicle), m_pInflictor(inflictor),
      m_eWeaponUsed(weaponUsed) {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
    // m_pInflictor is re-read here, as in the original.
    if (m_pInflictor)
        ext::CEntity__RegisterReference(m_pInflictor,
                                        &m_pInflictor);
}

// D1/D2 0x44ADB4; D0 0x44AE08 is a bare trap because the
// destructor is pure virtual (see header).
CEventVehicleDamage::~CEventVehicleDamage() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(m_pVehicle, &m_pVehicle);
    if (m_pInflictor)
        ext::CEntity__CleanUpOldReference(m_pInflictor,
                                          &m_pInflictor);
}

// 0x44E7E0
int32 CEventVehicleDamage::GetEventPriority() const { return 49; }

// 0x44E7E8
int32 CEventVehicleDamage::GetLifeTime() const { return 0; }

// 0x44AE0C
bool CEventVehicleDamage::AffectsPed(CPed* ped) const {
    if (!truthy(ext::CPed__IsAlive(ped)))
        return false;
    if (!m_pInflictor)
        return false;
    // INFERENSI: ped byte +0x585 bit 0 = bInVehicle, ped
    // +0x708 = m_pMyVehicle, vehicle +0x5A0 = m_pDriver.
    if (field<uint8>(ped, 0x585) & 1) {
        const void* pedVehicle = field<const void*>(ped, 0x708);
        if (pedVehicle &&
            truthy(ext::CVehicle__IsPassenger(
                const_cast<void*>(pedVehicle), ped)) &&
            field<const void*>(pedVehicle, 0x5A0))
            return false;
    }
    if (!m_pVehicle)
        return false;
    return field<const void*>(ped, 0x708) == m_pVehicle;
}

// 0x44E7F0
float CEventVehicleDamage::GetLocalSoundLevel() const {
    return 55.0f; // rodata 0x744844
}

// 0x44AE84
CEntity* CEventVehicleDamage::GetSourceEntity() const {
    CEntity* source = m_pInflictor;
    if (!source)
        return source;
    if (entityType(source) != 2) // not a vehicle
        return source;
    // INFERENSI: vehicle +0x5A0 = m_pDriver.
    const void* driver = field<const void*>(source, 0x5A0);
    if (!driver)
        return source;
    return const_cast<CEntity*>(
        static_cast<const CEntity*>(driver));
}

// 0x44AEAC
bool CEventVehicleDamage::IsCriminalEvent() const {
    const CEntity* inflictor = m_pInflictor;
    if (!inflictor)
        return false;
    if (entityType(inflictor) == 3 && // ped
        truthy(ext::CPed__IsPlayer(
            const_cast<CEntity*>(inflictor))))
        return true;
    // m_pInflictor and its type are re-read here, as in the
    // original.
    inflictor = m_pInflictor;
    if (entityType(inflictor) != 2) // not a vehicle
        return false;
    return field<const void*>(inflictor, 0x5A0) ==
           ext::FindPlayerPed(-1);
}

// 0x44AF1C
void CEventVehicleDamage::ReportCriminalEvent(CPed* ped) const {
    // Virtual dispatch through slot 8, as in the original.
    if (!IsCriminalEvent())
        return;
    if (!m_pInflictor)
        return;
    // INFERENSI: ped +0x720 = m_nPedType; 6 = cop.
    const bool dontCare = truthy(ext::CPedType__PoliceDontCare(
        field<int32>(ped, 0x720)));
    if (field<int32>(ped, 0x720) != 6)
        return;
    ext::CWanted__RegisterCrime(ext::FindPlayerWanted(-1), 8,
                                entityPos(m_pInflictor), ped,
                                dontCare);
}
