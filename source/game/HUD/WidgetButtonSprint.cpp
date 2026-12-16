#include "WidgetButtonSprint.h"

#include <cmath>

// CWidgetButtonSprint, reversed from libGTASA.so arm64
// 0x3761B4..0x3763AC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace ext { // external symbols, original mangled names
// FindPlayerPed(int) 0x4EFAE0. Returns CPed*; only the
// m_pPlayerData pointer at +0x540 is read here (offset
// TERAMATI, see Core/PlayerInfo.h), so the type stays void*.
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
// CStats::GetFatAndMuscleModifier(eStatModAbilities)
// 0x4FF82C; the enum type cannot be named here without
// Core/Stats.h, the int32 argument carries its value
// (7 = STAT_MODIFIER_SPRINT_ENERGY, TERAMATI there).
float GetFatAndMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE"
        "17eStatModAbilities");
} // namespace ext

// 0x3761B4. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to
// WIDGET_FLAG_ALLLOW_SLIDING_TOUCH (64, sic) and the mapping
// to HID_MAPPING_SPRINT (all TERAMATI); the fill sprite is
// then set to "sprint" with TV range 0.12..0.88 (TERAMATI).
CWidgetButtonSprint::CWidgetButtonSprint(
    char const* pszSprite, WidgetPosition const& WidgetPos)
    : CWidgetButton(pszSprite, WidgetPos,
                    BUTTON_FLAGS_TURNS_RED,
                    WIDGET_FLAG_ALLLOW_SLIDING_TOUCH,
                    HID_MAPPING_SPRINT) {
    SetFillSprite("sprint", 0.12f, 0.88f);
}

// 0x37620C. Base update, then the fill level tracks the
// sprint energy: clamp(1 - (energy + 150) / (modifier +
// 150), 0, 1), where modifier is the SPRINT_ENERGY fat/
// muscle modifier and energy is m_fSprintEnergy
// (CPlayerPedData +0x24, TERAMATI). With no player ped the
// fill level is left untouched (TERAMATI). Quirks kept:
// FindPlayerPed(-1) is called a second time and its result
// (and m_pPlayerData) dereferenced with no null check.
void CWidgetButtonSprint::Update() {
    CWidgetButton::Update();
    if (ext::FindPlayerPed(-1)) {
        float modifier = ext::GetFatAndMuscleModifier(7);
        void* playerData = *reinterpret_cast<void**>(
            static_cast<char*>(ext::FindPlayerPed(-1)) + 0x540);
        float energy = *reinterpret_cast<float*>(
            static_cast<char*>(playerData) + 0x24);
        m_fFillLevel = std::fmax(
            std::fmin(1.0f - (energy + 150.0f) /
                                 (modifier + 150.0f),
                      1.0f),
            0.0f);
    }
}

// 0x376288. Quirk kept: the hardcoded mapping is
// HID_MAPPING_JUMP (3), not SPRINT, and the HID path returns
// IsReleased, not IsDoubleTapped (TERAMATI). Without a HID
// for JUMP it falls back to CWidget::IsDoubleTapped.
bool CWidgetButtonSprint::IsDoubleTapped() {
    if (CHID::Implements(HID_MAPPING_JUMP))
        return CHID::IsReleased(HID_MAPPING_JUMP);
    return CWidget::IsDoubleTapped();
}

// 0x3762C4. With a HID for SPRINT (hardcoded, TERAMATI) the
// icon is drawn by CHID with flag=false; otherwise the
// CWidgetButton version draws it (which re-checks
// Implements(m_HIDMapping) itself).
void CWidgetButtonSprint::DrawHelpIcon(char const* name,
                                       float x, float y,
                                       float z, int32 type) {
    if (CHID::Implements(HID_MAPPING_SPRINT)) {
        CHID::DrawHelpIcon(name, HID_MAPPING_SPRINT, x, y, z,
                           type, false);
        return;
    }
    CWidgetButton::DrawHelpIcon(name, x, y, z, type);
}
