#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonMissionCancel —
// FrontEnd/WidgetButtonMissionCancel.cpp in the original
// (DWARF WidgetButtonMissionCancel.h:7, byte_size 0xC8,
// public CWidgetButton, no members of its own). All 5 ledger
// rows (4 unique addresses; C1=C2) reimplemented from the
// arm64 disassembly at 0x375FF8..0x3761B4 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from their use (DWARF carries
// none): textureName -> base sprite, pos -> base position,
// mapping -> base HID mapping (passed through, TERAMATI).
//
// NOTE (integration/dedupe, coordinator):
// CTouchInterface::GetWidgetPosition(WidgetPositionIDs, ...)
// and CTheScripts::pActiveScripts are reached through
// asm-labelled externals in WidgetButtonMissionCancel.cpp:
// HUD/Widget.h carries only a minimal CTouchInterface (no
// WidgetPositionIDs / GetWidgetPosition) and no CTheScripts,
// and the canonical HUD/TouchInterface.h /
// Scripts/TheScripts.h cannot be included next to Widget.h
// (same pattern as WidgetButtonVehicleShoot.cpp /
// WidgetRegionLook.cpp).

class CWidgetButtonMissionCancel : public CWidgetButton {
public:
    // 0x375FF8 (C1=C2, one address).
    CWidgetButtonMissionCancel(char const* textureName,
                               WidgetPosition const& pos,
                               HIDMapping mapping);
    // Inline in the original (only weak D0 0x37616C, no D1/D2
    // symbol, TERAMATI; the D0 resets the vptr to
    // CWidgetButton's, destructs m_SpriteFill at +0xB0, then
    // CWidget's D2 and operator delete). Defined inline here
    // too.
    ~CWidgetButtonMissionCancel() override {}

    // Inline in the original (weak 0x3761A8, TERAMATI).
    // Vtable slot 2.
    char const* GetName() override { return "BT Cancel"; }
    void Update() override; // 0x376038, slot 0x21
};
VALIDATE_SIZE(CWidgetButtonMissionCancel, 0xC8);
// No members of its own (DWARF byte_size == base, TERAMATI),
// so no offsets to validate beyond the base's in
// WidgetButton.h/Widget.h.
