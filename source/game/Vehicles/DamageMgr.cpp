// CDamageManager — see DamageMgr.h for scope/status. Bodies
// from the arm64 disassembly of the locked target build;
// addresses in the header. Status: reversed, NOT verified.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.

#include "DamageMgr.h"

#include <cstdlib>

// ---- external functions (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

// CDoor::Open(float); this = &automobile->Door[door]
// (CAutomobile + 0x770 + door * 0x18, TERAMATI offsets).
EXT(void, ext_CDoorOpen, "_ZN5CDoor4OpenEf", (void*, float)); // 0x691770
EXT(void, ext_SetPanelDamage,
    "_ZN11CAutomobile14SetPanelDamageE7ePanelsb",
    (CAutomobile*, ePanels, bool)); // 0x6731C0
EXT(void, ext_SetBumperDamage,
    "_ZN11CAutomobile15SetBumperDamageE7ePanelsb",
    (CAutomobile*, ePanels, bool)); // 0x6729EC
EXT(void, ext_SetDoorDamage,
    "_ZN11CAutomobile13SetDoorDamageE6eDoorsb",
    (CAutomobile*, eDoors, bool)); // 0x6733BC

// Per-group damage multipliers, indexed by tComponentGroup:
// {2.5, 1.25, 3.2, 1.4, 2.5, 2.8, 0.5} TERAMATI from .data.
extern float G_aComponentDamage[] __asm__("G_aComponentDamage"); // 0x88CF88

namespace {

// The original bitfield shifts are computed in 8/7-bit fields
// (ubfiz) and the hardware shift then masks the amount to 5
// bits; replicate both masks so out-of-range indices behave
// as in the locked build instead of invoking UB.
uint32 LightShift(eLights light) {
    return ((static_cast<uint32>(light) & 0x7Fu) << 1) & 31u;
}
uint32 PanelShift(int32 panel) {
    return ((static_cast<uint32>(panel) & 0x3Fu) << 2) & 31u;
}
// (component - 12) * 2 in the original arithmetic: components
// 12.. share m_Panels at 2 bits each, below the panel fields.
uint32 AeroplaneShift(int32 component) {
    return (((static_cast<uint32>(component) << 1) + 0xE8u) & 0xFEu) & 31u;
}

} // namespace

// 0x6908A0. *index is preset to 0xFE and only overwritten on
// success; a negative component returns false with *group
// untouched. Bumpers (16/17) map to CG_BUMPER with panel
// indices 5/6, panels 11..15 to CG_PANEL with indices 0..4.
bool CDamageManager::GetComponentGroup(tComponent component,
                                       tComponentGroup* group,
                                       uint8* index) {
    *index = 0xFE;
    if (component >= CT_PANEL_FRONT_LEFT) {
        *group = component > CT_PANEL_WINDSCREEN ? CG_BUMPER : CG_PANEL;
        *index = static_cast<uint8>(component - CT_PANEL_FRONT_LEFT);
    } else if (component >= CT_DOOR_BONNET) {
        *group = component == CT_DOOR_BOOT
                     ? CG_BOOT
                     : (component == CT_DOOR_BONNET ? CG_BONNET : CG_DOOR);
        *index = static_cast<uint8>(component - CT_DOOR_BONNET);
    } else if (component >= CT_WHEEL_FRONT_LEFT) {
        *group = CG_WHEEL;
        *index = static_cast<uint8>(component - CT_WHEEL_FRONT_LEFT);
    } else if (component == CT_ENGINE) {
        *group = CG_ENGINE;
        *index = 0;
    } else {
        return false;
    }
    return true;
}

// 0x690934. Zeroes engine/wheels/doors/lights/panels only;
// fWheelDamageEffect (and the 0x0F padding byte) survive.
void CDamageManager::ResetDamageStatus() {
    m_Engine = 0;
    for (uint8& wheel : m_Wheel)
        wheel = 0;
    for (uint8& door : m_Door)
        door = 0;
    m_Lights = 0;
    m_Panels = 0;
}

// 0x690948. Status is not masked to 2 bits: excess bits spill
// into the neighbouring light fields (quirk, TERAMATI).
void CDamageManager::SetLightStatus(eLights light, uint32 status) {
    const uint32 shift = LightShift(light);
    m_Lights = (m_Lights & ~(3u << shift)) | (status << shift);
}

// 0x69096C.
uint32 CDamageManager::GetLightStatus(eLights light) const {
    return (m_Lights >> LightShift(light)) & 3u;
}

// 0x690980. Status is not masked to 4 bits (spill quirk).
void CDamageManager::SetPanelStatus(int32 panel, uint32 status) {
    const uint32 shift = PanelShift(panel);
    m_Panels = (m_Panels & ~(0xFu << shift)) | (status << shift);
}

// 0x6909A4.
uint32 CDamageManager::GetPanelStatus(int32 panel) const {
    return (m_Panels >> PanelShift(panel)) & 0xFu;
}

// 0x6909B8. No bounds check.
void CDamageManager::SetWheelStatus(int32 wheel, uint32 status) {
    m_Wheel[wheel] = static_cast<uint8>(status);
}

// 0x6909C4. No bounds check.
uint32 CDamageManager::GetWheelStatus(int32 wheel) const {
    return m_Wheel[wheel];
}

// 0x6909D0. Out-of-range doors are silently ignored.
void CDamageManager::SetDoorStatus(eDoors door, uint32 status) {
    if (static_cast<uint32>(door) <= REAR_RIGHT_DOOR)
        m_Door[door] = static_cast<uint8>(status);
}

// 0x6909E4. The int overload takes component-style ids
// 8..11, mapped through a table {3, 5, 2, 4} (TERAMATI
// .rodata 0x761B00); anything else is ignored.
void CDamageManager::SetDoorStatus(int32 door, uint32 status) {
    static const int32 kDoorFromId[4] = {3, 5, 2, 4};
    if (static_cast<uint32>(door - 8) <= 3)
        m_Door[kDoorFromId[door - 8]] = static_cast<uint8>(status);
}

// 0x690A08. Out-of-range doors report 4 (fully damaged).
uint32 CDamageManager::GetDoorStatus(eDoors door) const {
    if (static_cast<uint32>(door) > REAR_RIGHT_DOOR)
        return 4;
    return m_Door[door];
}

// 0x690A24. Same id mapping as SetDoorStatus(int32, ...).
uint32 CDamageManager::GetDoorStatus(int32 door) const {
    static const int32 kDoorFromId[4] = {3, 5, 2, 4};
    if (static_cast<uint32>(door - 8) > 3)
        return 4;
    return m_Door[kDoorFromId[door - 8]];
}

// 0x690A50. Clamped to 250 (unsigned compare).
void CDamageManager::SetEngineStatus(uint32 status) {
    m_Engine = static_cast<uint8>(status < 250u ? status : 250u);
}

// 0x690A64.
uint32 CDamageManager::GetEngineStatus() const {
    return m_Engine;
}

// 0x690A6C. Status is not masked to 2 bits (spill quirk).
void CDamageManager::SetAeroplaneCompStatus(int32 component,
                                            uint32 status) {
    const uint32 shift = AeroplaneShift(component);
    m_Panels = (m_Panels & ~(3u << shift)) | (status << shift);
}

// 0x690A98.
uint32 CDamageManager::GetAeroplaneCompStatus(int32 component) const {
    return (m_Panels >> AeroplaneShift(component)) & 3u;
}

// 0x690AB4. Status 0/1 opens the physical door fully
// (CDoor::Open(0)) and jumps to 2; 2 -> 3; 3 -> 4 only on a
// 1-in-8 rand() roll, else false; 4 -> false; above 4 ->
// true with the status left unchanged (quirk, TERAMATI).
bool CDamageManager::ProgressDoorDamage(uint8 door,
                                        CAutomobile* automobile) {
    if (door > REAR_RIGHT_DOOR)
        return false;
    switch (m_Door[door]) {
    case 0:
    case 1:
        ext_CDoorOpen(static_cast<char*>(static_cast<void*>(automobile)) +
                          0x770 + door * 0x18,
                      0.0f);
        m_Door[door] = 2;
        return true;
    case 2:
        m_Door[door] = 3;
        return true;
    case 3:
        if ((std::rand() & 7) != 0)
            return false;
        m_Door[door] = 4;
        return true;
    case 4:
        return false;
    default:
        return true;
    }
}

// 0x690B44. Stub in the locked build: always false, the
// impulse is ignored (quirk, TERAMATI).
bool CDamageManager::ProgressEngineDamage(float impulse) {
    (void)impulse;
    return false;
}

// 0x690B4C. Status 3 is terminal. From 2, progression needs
// a rand() roll: 1-in-2 for the windscreen (panel 4), 1-in-8
// for every other panel. Statuses above 3 keep incrementing
// through the unmasked setter (quirk, TERAMATI).
bool CDamageManager::ProgressPanelDamage(uint8 panel) {
    const uint32 status = GetPanelStatus(panel);
    if (status == 3)
        return false;
    if (status == 2) {
        const int32 roll = std::rand();
        if (panel == WINDSCREEN_PANEL) {
            if (roll & 1)
                return false;
        } else if (roll & 7) {
            return false;
        }
    }
    SetPanelStatus(panel, status + 1);
    return true;
}

// 0x690BD8. No bounds check; only status exactly 2 stops
// progression, higher statuses keep incrementing (byte wrap).
bool CDamageManager::ProgressWheelDamage(uint8 wheel) {
    if (m_Wheel[wheel] == 2)
        return false;
    ++m_Wheel[wheel];
    return true;
}

// 0x690C04. Same shape as ProgressWheelDamage on the 2-bit
// aeroplane fields in m_Panels.
bool CDamageManager::ProgressAeroplaneDamage(uint8 component) {
    const uint32 status = GetAeroplaneCompStatus(component);
    if (status == 2)
        return false;
    SetAeroplaneCompStatus(component, status + 1);
    return true;
}

// 0x690C50. Requires bCanBeVisiblyDamaged (CAutomobile flags
// byte at 0xA84, bit 4). Damage is impulse scaled by the
// per-group multiplier (windscreen takes a further 0.6x);
// the multiplier parameter is never read (quirk, TERAMATI).
// At or below 150.0 nothing happens and false is returned;
// above it the component progresses and true is returned
// even if the progression roll failed. CG_ENGINE (and any
// unknown group) progresses nothing but still returns true.
// A negative component leaves the group uninitialised in the
// original (BELUM TERBUKTI what it reads); CG_MAX is used
// here so the lookup stays in bounds and the switch no-ops.
bool CDamageManager::ApplyDamage(CAutomobile* automobile,
                                 tComponent component, float impulse,
                                 float multiplier) {
    (void)multiplier;
    const uint8 flags =
        *(static_cast<const uint8*>(static_cast<const void*>(automobile)) +
          0xA84);
    if (!(flags & 0x10))
        return false;

    tComponentGroup group = CG_MAX;
    uint8 index;
    GetComponentGroup(component, &group, &index);

    float damage = G_aComponentDamage[group] * impulse;
    if (component == CT_PANEL_WINDSCREEN)
        damage *= 0.6f;
    if (!(damage > 150.0f))
        return false;

    switch (group) {
    case CG_BUMPER:
        if (ProgressPanelDamage(index))
            ext_SetBumperDamage(automobile, static_cast<ePanels>(index),
                                false);
        break;
    case CG_WHEEL:
        ProgressWheelDamage(index);
        break;
    case CG_DOOR:
    case CG_BONNET:
    case CG_BOOT:
        if (ProgressDoorDamage(index, automobile))
            ext_SetDoorDamage(automobile, static_cast<eDoors>(index),
                              false);
        break;
    case CG_PANEL:
        // Panel index doubles as the light index, so the
        // windscreen (4) sets bits 8..9 of m_Lights (quirk).
        SetLightStatus(static_cast<eLights>(index), 1);
        if (ProgressPanelDamage(index))
            ext_SetPanelDamage(automobile, static_cast<ePanels>(index),
                               false);
        break;
    default:
        break;
    }
    return true;
}

// 0x690EAC. Parameter name INFERENSI: when false, one random
// wheel is set to 2 — the (rand & 0xFFFF) / 65536 * 3 index
// only ever yields 0..2, so the rear-right wheel is never
// chosen (quirk, TERAMATI). All doors go to 4, both bumpers
// progress three times, then m_Lights AND m_Panels are
// zeroed together (wiping the bumper progression just made,
// quirk, TERAMATI) and the engine is set to 250.
void CDamageManager::FuckCarCompletely(bool dontKillWheels) {
    if (!dontKillWheels) {
        const int32 wheel = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 3.0f);
        m_Wheel[wheel] = 2;
    }
    for (uint8& door : m_Door)
        door = 4;
    for (int32 i = 0; i < 3; ++i) {
        ProgressPanelDamage(FRONT_BUMPER);
        ProgressPanelDamage(REAR_BUMPER);
    }
    m_Lights = 0;
    m_Panels = 0;
    m_Engine = 250;
}

// 0x6910BC. Table TERAMATI (.rodata 0x761AC0); rear panels
// have no car node (-1), as does any out-of-range panel.
int32 CDamageManager::GetCarNodeIndexFromPanel(ePanels panel) {
    static const int32 kNodeFromPanel[MAX_PANELS] = {15, 14, -1, -1,
                                                     18, 12, 13};
    if (static_cast<uint32>(panel) > REAR_BUMPER)
        return -1;
    return kNodeFromPanel[panel];
}

// 0x6910DC. Table TERAMATI (.rodata 0x761AE0).
int32 CDamageManager::GetCarNodeIndexFromDoor(eDoors door) {
    static const int32 kNodeFromDoor[MAX_DOORS] = {16, 17, 10, 8, 11, 9};
    if (static_cast<uint32>(door) > REAR_RIGHT_DOOR)
        return -1;
    return kNodeFromDoor[door];
}
