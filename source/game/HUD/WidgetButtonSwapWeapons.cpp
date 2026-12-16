#include "WidgetButtonSwapWeapons.h"

// CWidgetButtonSwapWeapons, reversed from libGTASA.so arm64
// 0x3752D0..0x3753C0 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace ext { // external symbols, original mangled names
// CTouchInterface::GetWidgetPosition(WidgetPositionIDs, float&,
// float&, float&, float&) 0x37182C; the enum type cannot be
// named here (see header note), ids are TouchInterface.h
// WidgetPositionIDs values (TERAMATI).
void GetWidgetPosition(int32 id, float& x, float& y, float& sx,
                       float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
// CGameLogic::IsCoopGameGoingOn() 0x3CE920, returns bool
// (TERAMATI: tbz on bit 0 of w0 at the call site; DWARF
// gamelogic.h:112 via Core/GameLogic.h).
bool IsCoopGameGoingOn()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
} // namespace ext

namespace {
// WidgetPositionIDs (TouchInterface.h, TERAMATI).
enum {
    WIDGET_POSITION_TARGETING_AND_ATTACK = 14,
    WIDGET_POSITION_SWAP_WEAPONS = 17,
};
} // namespace

// 0x3752D0. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 0xC00 (the
// individual flag names for bits 0x400/0x800 are BELUM
// TERBUKTI; Widget.h declares no constants for them) and the
// mapping to HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE (33,
// TERAMATI). Unlike CWidgetButtonHorn the ctor does NOT
// refetch the widget position: the passed pos is used as-is
// until the first Update() overwrites it (quirk kept,
// TERAMATI).
CWidgetButtonSwapWeapons::CWidgetButtonSwapWeapons(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED,
                    0xC00,
                    HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE) {}

// 0x37530C. Every frame the origin/scale are refetched BEFORE
// the base update runs (TERAMATI order, opposite of
// CWidgetButtonHorn): while a coop game is going on the
// button takes WIDGET_POSITION_TARGETING_AND_ATTACK (14),
// otherwise WIDGET_POSITION_SWAP_WEAPONS (17) (TERAMATI;
// reusing the targeting/attack slot in coop is the original
// quirk, kept). The locals are zero-initialised before the
// fetch, so a fetch that writes nothing zeroes origin/scale
// (TERAMATI).
void CWidgetButtonSwapWeapons::Update() {
    float x = 0.0f, y = 0.0f, sx = 0.0f, sy = 0.0f;
    ext::GetWidgetPosition(
        ext::IsCoopGameGoingOn()
            ? WIDGET_POSITION_TARGETING_AND_ATTACK
            : WIDGET_POSITION_SWAP_WEAPONS,
        x, y, sx, sy);
    m_fOriginX = x;
    m_fOriginY = y;
    m_fScaleX = sx;
    m_fScaleY = sy;
    CWidgetButton::Update();
}
