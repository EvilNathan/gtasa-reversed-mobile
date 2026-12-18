// CAEPedWeaponAudioEntity — see AEPedWeaponAudioEntity.h for
// layout, provenance and integration conflicts. Reimplemented
// from the arm64 disassembly of the locked target build;
// address of each function is noted at its definition. Status:
// reversed, NOT yet verified on device.
//
// Quirks kept as observed (TERAMATI):
// - AddAudioEvent: events 148, 149 and 152 are in range but do
//   nothing; event 156 forwards a hard-coded 156 to
//   ReportStealthKill instead of the event argument (same
//   value on this path, kept literal); the chainsaw events
//   never read the current weapon type.
// - Initialise stores m_pParentPed before the base Initialise
//   and sets m_bInitialised after it; no null check, so
//   Initialise(nullptr) still sets the flag.
// - Terminate clears flag and parent before the base
//   Terminate.
// - Service never checks m_bInitialised: a null parent, an
//   in-vehicle parent, a swimming parent or a non-flamethrower
//   current weapon all stop the flame-thrower idle loop.

#include "AEPedWeaponAudioEntity.h"

namespace {

template <typename T>
T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// Current weapon type slot: int8 index at ped+0x8DC, 32-byte
// weapon slots from ped+0x730, type is the first int32
// (TERAMATI; CPed::m_nCurrentWeapon / m_WeaponSlots in
// Peds/Ped.h, which cannot be included here — it defines the
// opaque copy of this class).
int32* CurrentWeaponTypePtr(void* ped) {
    const int32 slot = Field<int8>(ped, 0x8DC);
    return &Field<int32>(ped, slot * 32 + 0x730);
}

} // namespace

// --- Externals (original mangled names; reversed elsewhere) ---

// CPedIntelligence::GetTaskSwim() const, 0x5B5C4C (reversed in
// Peds/PedIntelligence.cpp). The intelligence pointer is
// ped+0x538 (CPed::m_pPedIntelligence, TERAMATI offset).
void* GetTaskSwim(const void* self)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");

// 0x4798B8
void CAEPedWeaponAudioEntity::AddAudioEvent(int32 event) {
    if (!m_bInitialised || !m_pParentPed)
        return;
    // Jump table at 0x74A8AC, events 145..156 (TERAMATI).
    if (static_cast<uint32>(event - 145) > 11)
        return;
    int32* weaponType = CurrentWeaponTypePtr(m_pParentPed);
    CPhysical* physical =
        reinterpret_cast<CPhysical*>(m_pParentPed);
    switch (event) {
    case 145:
    case 150:
    case 151:
        WeaponFire(static_cast<eWeaponType>(*weaponType), physical,
                   event);
        break;
    case 146:
    case 147:
        WeaponReload(static_cast<eWeaponType>(*weaponType),
                     physical, event);
        break;
    case 153:
    case 154:
    case 155:
        ReportChainsawEvent(physical, event);
        break;
    case 156:
        ReportStealthKill(static_cast<eWeaponType>(*weaponType),
                          physical, 156);
        break;
    default: // 148, 149, 152: no-op (quirk)
        break;
    }
}

// 0x47992C
void CAEPedWeaponAudioEntity::Initialise(CEntity* entity) {
    m_pParentPed = reinterpret_cast<CPed*>(entity);
    CAEWeaponAudioEntity::Initialise();
    m_bInitialised = 1;
}

// 0x479958
void CAEPedWeaponAudioEntity::Terminate() {
    m_bInitialised = 0;
    m_pParentPed = nullptr;
    CAEWeaponAudioEntity::Terminate();
}

// 0x479964
void CAEPedWeaponAudioEntity::Service() {
    CPed* ped = m_pParentPed;
    // ped+0x585 bit 0: CPedFlags bInVehicle (TERAMATI offset;
    // name from Peds/Ped.h). Short-circuit order as observed:
    // in-vehicle skips GetTaskSwim, swimming skips the weapon
    // read. 37 = WEAPONTYPE_FLAMETHROWER (DWARF enum).
    if (ped && !(Field<uint8>(ped, 0x585) & 1) &&
        !GetTaskSwim(Field<void*>(ped, 0x538)) &&
        *CurrentWeaponTypePtr(ped) == 37)
        PlayFlameThrowerIdleGasLoop(
            reinterpret_cast<CPhysical*>(ped));
    else
        StopFlameThrowerIdleGasLoop();
}

// CAEPedWeaponAudioEntity has no key function (no
// UpdateParameters override, inline ctor, defaulted dtor),
// so its vtable is weak and only emitted where the class
// is instantiated -- and no TU instantiates it (embedded
// opaque in CPed, vptr stamped from an asm external). This
// never-called anchor forces the weak vtable emission
// here, matching the original weak
// _ZTV23CAEPedWeaponAudioEntity (0x8322B8, 24 bytes, single
// inherited CAEWeaponAudioEntity::UpdateParameters slot).
namespace {
__attribute__((used)) CAEPedWeaponAudioEntity*
EmitPedWeaponAudioVTable() {
    return new CAEPedWeaponAudioEntity;
}
} // namespace
