#include "EventGunShot.h"

#include <cmath>

// CEventGunShot reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x442854..0x442CA0 and
// 0x44C708..0x44C838. Status: reversed, NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - TakesPriorityOver with a same-type other event reads the
//    firing entity at other+0x18 unchecked, i.e. it assumes the
//    other event really is a CEventGunShot.
//  - CloneEditable goes through the plain constructor, so the
//    editable-response fields reset (task 200, facial -1,
//    witnessed-first-hand true, accumulated time 0) instead of
//    being copied; a full event pool makes operator new return
//    nullptr and the constructor then writes through it.
//  - AffectsPed dereferences the ped matrix without a null check
//    in the silent-shot tail (dot product against matrix+0x10,
//    the up row), and a clear line of sight makes a silent shot
//    NOT affect the ped while a blocked one does.
//  - The cop branch calls FindPlayerWanted(-1) afresh for every
//    use instead of caching it.
//  - ReportCriminalEvent is an empty override.
//
// CPed/CEntity/etc. stay opaque; fields are reached by offset and
// functions called through asm-labelled externals, like the other
// reversed classes. Field-name comments are INFERENSI unless they
// are DWARF members of CEventGunShot itself.

namespace ext {

struct Vec3 {
    float x, y, z;
};

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");   // 0x59AFC8
void* CPedGroups__AreInSameGroup(void*, void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_"); // 0x5B2BD4
void* CVehicle__IsPassenger(void*, void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed"); // 0x6A8740
void* FindPlayerWanted(int32) asm("_Z16FindPlayerWantedi"); // 0x4F0454
void* CWanted__IsInPursuit(void*, void*)
    asm("_ZN7CWanted11IsInPursuitEP7CCopPed"); // 0x506B58
void* CWanted__CanCopJoinPursuit(void*, void*)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed"); // 0x506104
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi"); // 0x4EFAE0
void* CWorld__GetIsLineOfSightClear(const Vec3&, const Vec3&, bool,
                                    bool, bool, bool, bool, bool,
                                    bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb"); // 0x5075A4

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Entity type is the low 3 bits of the byte at +0x5A; 3 = ped
// (INFERENSI name m_nType).
bool IsPedEntity(const void* entity) {
    return (field<uint8>(entity, 0x5A) & 7) == 3;
}

bool FiringPedIsPlayer(const void* firingEntity) {
    return firingEntity && IsPedEntity(firingEntity) &&
           ext::CPed__IsPlayer(const_cast<void*>(firingEntity));
}

// CPlaceable position: matrix translation at m_pMat+0x30 when a
// matrix is allocated, else the simple transform at +0x08.
const ext::Vec3& EntityPos(const void* entity) {
    const void* matrix = field<const void*>(entity, 0x18);
    if (!matrix)
        return field<ext::Vec3>(entity, 0x08);
    return field<ext::Vec3>(matrix, 0x30);
}

} // namespace

// 0x85F944
float CEventGunShot::ms_fGunShotSenseRangeForRiot2 = -1.0f;

// 0x442854 — base fields as inlined there: accumulated time 0,
// not persistent, witnessed first hand, task 200, facial -1
// (all from the CEvent/CEventEditableResponse constructors).
CEventGunShot::CEventGunShot(CEntity* firingEntity,
                             CVector shotOrigin, CVector shotTarget,
                             bool silent)
    : m_pFiringEntity(firingEntity), m_vShotOrigin(shotOrigin),
      m_vShotTarget(shotTarget), m_bSilent(silent) {
    if (m_pFiringEntity)
        ext::CEntity__RegisterReference(m_pFiringEntity,
                                       &m_pFiringEntity);
}

// D1/D2 0x4428A4; D0 0x4428CC additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator delete.
CEventGunShot::~CEventGunShot() {
    if (m_pFiringEntity)
        ext::CEntity__CleanUpOldReference(m_pFiringEntity,
                                          &m_pFiringEntity);
}

// 0x44C708
int32 CEventGunShot::GetEventType() const { return 15; }

// 0x44C710
int32 CEventGunShot::GetEventPriority() const { return 35; }

// 0x44C718
int32 CEventGunShot::GetLifeTime() const { return 0; }

// 0x44C74C — plain re-construction, see quirk note above.
CEvent* CEventGunShot::CloneEditable() const {
    return new CEventGunShot(m_pFiringEntity, m_vShotOrigin,
                             m_vShotTarget, m_bSilent);
}

// 0x442A38
bool CEventGunShot::AffectsPed(CPed* ped) const {
    if (!m_pFiringEntity)
        return false;
    if (IsPedEntity(m_pFiringEntity) &&
        ext::CPedGroups__AreInSameGroup(ped, m_pFiringEntity))
        return false;
    // INFERENSI: +0x585 bit 0 = in vehicle, +0x708 = m_pVehicle,
    // vehicle+0x5A0 = m_pDriver.
    if ((field<uint8>(ped, 0x585) & 1) &&
        field<const void*>(ped, 0x708)) {
        const void* vehicle = field<const void*>(ped, 0x708);
        if (ext::CVehicle__IsPassenger(const_cast<void*>(vehicle),
                                       ped) &&
            field<const void*>(vehicle, 0x5A0))
            return false;
    }
    // INFERENSI: +0x720 = m_nPedType (6 = cop), wanted+0x2C =
    // m_nWantedLevel.
    if (field<int32>(ped, 0x720) == 6 &&
        field<int32>(ext::FindPlayerWanted(-1), 0x2C) >= 1 &&
        (ext::CWanted__IsInPursuit(ext::FindPlayerWanted(-1), ped) ||
         ext::CWanted__CanCopJoinPursuit(ext::FindPlayerWanted(-1),
                                         ped)) &&
        m_pFiringEntity != ext::FindPlayerPed(-1))
        return false;
    if (!ext::CPed__IsAlive(ped))
        return false;
    if (m_pFiringEntity == reinterpret_cast<CEntity*>(ped))
        return false;
    if (ext::CPed__IsPlayer(ped))
        return false;

    const ext::Vec3& pedPos = EntityPos(ped);
    const ext::Vec3& firingPos = EntityPos(m_pFiringEntity);
    const float dx = pedPos.x - firingPos.x;
    const float dy = pedPos.y - firingPos.y;
    const float dz = pedPos.z - firingPos.z;
    const float distSq = dz * dz + (dx * dx + dy * dy);

    // INFERENSI: ped byte +0x548 = m_nCreatedBy (2 = mission),
    // +0x538 = m_pPedStats with sense ranges at +0x168/+0x16C.
    float range;
    if (ms_fGunShotSenseRangeForRiot2 > 0.0f) {
        range = field<uint8>(ped, 0x548) == 2
                    ? ms_fGunShotSenseRangeForRiot2
                    : 45.0f;
    } else if (field<uint8>(ped, 0x548) == 2) {
        const void* stats = field<const void*>(ped, 0x538);
        const float a = field<float>(stats, 0x168);
        const float b = field<float>(stats, 0x16C);
        range = std::fmax(a, b); // fmaxnm in the original
    } else {
        range = 45.0f;
    }
    if (distSq > range * range)
        return false;
    if (!m_bSilent)
        return true;

    // Silent shot: dot of (origin - pedPos) with the ped matrix
    // row at +0x10 (up); the matrix pointer is dereferenced
    // unchecked, as in the original.
    const void* matrix = field<const void*>(ped, 0x18);
    const ext::Vec3& up = field<ext::Vec3>(matrix, 0x10);
    const float dot =
        ((m_vShotOrigin.x - pedPos.x) * up.x +
         (m_vShotOrigin.y - pedPos.y) * up.y) +
        (m_vShotOrigin.z - pedPos.z) * up.z;
    if (dot <= 0.0f)
        return false;
    const ext::Vec3 origin{m_vShotOrigin.x, m_vShotOrigin.y,
                           m_vShotOrigin.z};
    return !ext::CWorld__GetIsLineOfSightClear(
        origin, pedPos, true, true, true, true, true, false, false);
}

// 0x442C60
bool CEventGunShot::IsCriminalEvent() const {
    return FiringPedIsPlayer(m_pFiringEntity);
}

// 0x442C9C — empty override (quirk TERAMATI).
void CEventGunShot::ReportCriminalEvent(CPed* /*ped*/) const {}

// 0x44C720
CEntity* CEventGunShot::GetSourceEntity() const {
    return m_pFiringEntity;
}

// 0x442954
bool CEventGunShot::TakesPriorityOver(const CEvent& other) const {
    if (other.GetEventType() != GetEventType())
        return GetEventPriority() >= other.GetEventPriority();
    // Same type: other is assumed to be a CEventGunShot and its
    // firing entity is read at +0x18 unchecked (quirk TERAMATI).
    const CEventGunShot& otherGunShot =
        static_cast<const CEventGunShot&>(other);
    return FiringPedIsPlayer(m_pFiringEntity) &&
           !FiringPedIsPlayer(otherGunShot.m_pFiringEntity);
}

// 0x44C728 — 160.0f constant at 0x7390A4 TERAMATI.
float CEventGunShot::GetLocalSoundLevel() const {
    return m_bSilent ? 0.0f : 160.0f;
}

// 0x44C744
bool CEventGunShot::CanBeInterruptedBySameEvent() const {
    return true;
}
