// CEmergencyPed reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Externals with no declaration in Ped.h are asm-label
// free functions carrying the original mangled name (original
// address in the trailing comment), the same pattern as
// CopPed.cpp.

#include "EmergencyPed.h"

#include <cmath>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

// CAEPedSpeechAudioEntity::Initialise(CEntity*) 0x4785F8
EXT(void, ExtSpeechInitialise,
    "_ZN23CAEPedSpeechAudioEntity10InitialiseEP7CEntity",
    (void*, CEntity*));
// CWeapon::Update(CPed*) 0x707730
EXT(void, ExtWeaponUpdate, "_ZN7CWeapon6UpdateEP4CPed",
    (CWeapon*, CPed*));

// 0x594974 (C1/C2). The speech entity at +0x340 is
// re-initialised here even though CPed's ctor already did so
// (TERAMATI; same quirk as CCopPed).
CEmergencyPed::CEmergencyPed(uint32 pedType, uint32 modelIndex)
    : CPed(pedType) {
    SetModelIndex(modelIndex);
    ExtSpeechInitialise(&m_PedSpeechAudioEntity, this);
}

// 0x5949BC. Quirk (TERAMATI): the current weapon is updated
// twice per frame unless the ped is dying — PED_DEAD (55)
// skips both updates, PED_DIE (54) still gets one, and the
// second check re-reads m_nPedState after the first update
// (so a state change to PED_DIE during that update suppresses
// the second, while a change to PED_DEAD does not). The weapon
// slot index m_nCurrentWeapon (int8, +0x8DC) is used unchecked
// and recomputed for the second update; Update receives a null
// ped pointer, not `this`.
void CEmergencyPed::ProcessControl() {
    CPed::ProcessControl();
    if (m_nFlags.bWasPostponed)
        return;
    if (m_nPedState == PED_DEAD)
        return;
    ExtWeaponUpdate(&m_WeaponSlots[m_nCurrentWeapon], nullptr);
    if (m_nPedState != PED_DIE)
        ExtWeaponUpdate(&m_WeaponSlots[m_nCurrentWeapon],
                        nullptr);
}

// 0x594A2C. True when this ped has no vehicle at all
// (m_pMyVehicle +0x708 null, TERAMATI quirk), otherwise when
// the 3D distance between the vehicle's position and the given
// ped's position is at most 30.0 (inclusive). Positions come
// from the matrix translation when a matrix is allocated, else
// the simple transform (+0x18/+0x08 pattern TERAMATI). The
// negated comparison preserves the original fcmp/b.le
// behaviour for a NaN distance (unordered counts as in range).
// The ped argument is dereferenced unchecked once a vehicle
// exists.
bool CEmergencyPed::InRange(CPed* ped) {
    if (!m_pMyVehicle)
        return true;
    // CVehicle is only forward-declared in Ped.h; the vehicle
    // subobject starts with CEntity at offset 0 (INFERENSI from
    // the +0x08/+0x18 position pattern, same as CPed's).
    CVector vehiclePos =
        reinterpret_cast<CEntity*>(m_pMyVehicle)->GetPosition();
    CVector pedPos = ped->GetPosition();
    float dx = vehiclePos.x - pedPos.x;
    float dy = vehiclePos.y - pedPos.y;
    float dz = vehiclePos.z - pedPos.z;
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    return !(dist > 30.0f);
}
