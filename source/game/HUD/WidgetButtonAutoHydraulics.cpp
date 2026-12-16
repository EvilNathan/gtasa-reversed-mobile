#include "WidgetButtonAutoHydraulics.h"

// CWidgetButtonAutoHydraulics, reversed from libGTASA.so
// arm64 0x375EBC..0x375FF8 (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device. Quirks of the
// original are kept and noted inline.

namespace ext { // external symbols, original mangled names
// CTheScripts::IsPlayerOnAMission() 0x3F4158. Declared
// returning uint8 (Bool8) here, as in Core/Cheat.cpp and
// Vehicles/Plane.cpp: the disassembly compares/stores the
// raw byte (uxtb/and #0xff/strb, TERAMATI), and the return
// type is not encoded in the mangling. Scripts/TheScripts.h
// declares bool instead — conflict noted for the
// coordinator; which spelling the original used is
// INFERENSI, the raw-byte behaviour is TERAMATI.
uint8 IsPlayerOnAMission()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
void* FindPlayerVehicle(int32 player, bool flag)
    asm("_Z17FindPlayerVehicleib"); // 0x4EFDEC
} // namespace ext

// 0x375EBC. Button flags hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 1024|2048
// (0xC00; neither bit has a named constant in Widget.h's
// DWARF, meaning BELUM TERBUKTI), mapping to
// HID_MAPPING_AUTO_HYDRAULICS (32) (TERAMATI immediates).
// m_bIsPlayerOnAMission starts clear.
CWidgetButtonAutoHydraulics::CWidgetButtonAutoHydraulics(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED,
                    1024u | 2048u, HID_MAPPING_AUTO_HYDRAULICS),
      m_bIsPlayerOnAMission(0) {}

// 0x375EFC. Base update, then the mission flag is refreshed:
// IsPlayerOnAMission is called up to three times per frame
// (TERAMATI quirk, never cached), and a rising edge (flag
// changed and the second call is nonzero) zeroes
// m_fUserData; a falling edge leaves it. The stored flag is
// the third call's raw byte. Without a player vehicle
// Update returns there. Otherwise the sprite texture is
// reset every frame (TERAMATI, no change check) to
// "menu_up"/"menu_down" by the sign of m_fUserData, with
// the sense inverted for vehicle model indices 531/525
// (int16 at vehicle+0x32, TERAMATI offset/values; which
// vehicles those are is BELUM TERBUKTI here — repo comments
// disagree). Zero and NaN take the b.le side: "menu_down"
// for 531/525, "menu_up" otherwise (TERAMATI).
void CWidgetButtonAutoHydraulics::Update() {
    CWidgetButton::Update();
    if (m_bIsPlayerOnAMission != ext::IsPlayerOnAMission()) {
        if (ext::IsPlayerOnAMission())
            m_fUserData = 0.0f;
    }
    m_bIsPlayerOnAMission = ext::IsPlayerOnAMission();
    void* vehicle = ext::FindPlayerVehicle(-1, false);
    if (!vehicle)
        return;
    int16 modelIndex =
        *reinterpret_cast<int16 const*>(
            static_cast<uint8 const*>(vehicle) + 0x32);
    char const* textureName;
    if (modelIndex == 531 || modelIndex == 525)
        textureName =
            m_fUserData > 0.0f ? "menu_up" : "menu_down";
    else
        textureName =
            m_fUserData > 0.0f ? "menu_down" : "menu_up";
    SetTexture(m_Sprite, const_cast<char*>(textureName),
               false);
}
