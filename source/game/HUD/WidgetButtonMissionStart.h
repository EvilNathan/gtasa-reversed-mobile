#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonMissionStart —
// FrontEnd/WidgetButtonMissionStart.cpp in the original
// (DWARF WidgetButtonMissionStart.h:16, byte_size 0xC8,
// public CWidgetButton, no members of its own). All 5 ledger
// rows (4 unique addresses; C1=C2) reimplemented from the
// arm64 disassembly at 0x374E34..0x374F20 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from their use (DWARF carries
// none): textureName -> base sprite, pos -> base position,
// mapping -> base HID mapping (passed through, TERAMATI).
//
// NOTE (integration/dedupe, coordinator): Update() reads
// CTouchInterface::m_pWidgets through the minimal
// CTouchInterface in HUD/Widget.h (TERAMATI there); the
// WidgetIDs values 25/66 are from HUD/TouchInterface.h
// (TERAMATI there), which cannot be included next to
// Widget.h (it carries its own copies of the widget types,
// same pattern as WidgetButtonHorn.cpp).

class CWidgetButtonMissionStart : public CWidgetButton {
public:
    // 0x374E34 (C1=C2, one address).
    CWidgetButtonMissionStart(char const* textureName,
                              WidgetPosition const& pos,
                              HIDMapping mapping);
    // Inline in the original (only weak D0 0x374ED8, no
    // D1/D2 symbol, TERAMATI; the D0 resets the vptr to
    // CWidgetButton's, destructs m_SpriteFill at +0xB0, then
    // CWidget's D2 and operator delete; vtable slot 0 points
    // at CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonMissionStart() override {}

    // Inline in the original (weak 0x374F14, TERAMATI).
    // Vtable slot 2.
    char const* GetName() override { return "BT Start"; }
    void Update() override; // 0x374E74, slot 0x21
};
VALIDATE_SIZE(CWidgetButtonMissionStart, 0xC8);
// No members of its own (DWARF byte_size == base, TERAMATI),
// so no offsets to validate beyond the base's in
// WidgetButton.h/Widget.h.
