#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonZoom — FrontEnd/WidgetButtonZoom.cpp in the
// original (DWARF WidgetButtonZoom.h:13, byte_size 0xC8,
// public CWidgetButton, no members of its own, TERAMATI).
// All 5 ledger symbols reimplemented in WidgetButtonZoom.cpp
// from the arm64 disassembly at 0x3765F8..0x3766C4 of the
// locked target build (SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Ctor parameter names pszSprite/WidgetPos/Mapping are DWARF
// (TERAMATI). Unlike most sibling buttons the HID mapping is
// passed in by the caller, not hardcoded (TERAMATI;
// TouchInterface creates it with WEAPON_ZOOM_IN/OUT, 34/35).
//
// NOTE (integration/dedupe, coordinator):
// HUD/HID.h cannot be included next to WidgetButton.h/
// Widget.h (it carries its own copies of HIDMapping/CHID,
// see its dedupe note), and Widget.h's minimal CHID lacks
// GetInputType, so CHID::GetInputType() is reached through
// an asm-labelled external in the .cpp (same pattern as
// Core/Pad.cpp).

class CWidgetButtonZoom : public CWidgetButton {
public:
    // 0x3765F8 (C1=C2, one address).
    CWidgetButtonZoom(char const* pszSprite,
                      WidgetPosition const& WidgetPos,
                      HIDMapping Mapping);
    // Inline in the original (only weak D0 0x37667C, no
    // D1/D2 symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonZoom() override {}

    // Inline in the original (weak 0x3766B8, TERAMATI).
    char const* GetName() override { return "BT Zoom"; }
                          // slot 2
    void Update() override; // 0x376638, vtable slot 0x21
};
VALIDATE_SIZE(CWidgetButtonZoom, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
