#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonHorn — FrontEnd/WidgetButtonHorn.cpp in the
// original (DWARF WidgetButtonHorn.h:7, byte_size 0xC8,
// public CWidgetButton, no members of its own). All 6 ledger
// symbols reimplemented in WidgetButtonHorn.cpp from the
// arm64 disassembly at 0x375CD8..0x375EBC of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI (DWARF carries none).
// SetupPositionAndScale is public and non-virtual in the
// original (DWARF WidgetButtonHorn.h:16, TERAMATI); it is
// not a vtable slot.
//
// NOTE (integration/dedupe, coordinator):
// HUD/TouchInterface.h cannot be included next to
// WidgetButton.h/Widget.h (it carries its own copies of
// HIDMapping/WidgetPosition/CRGBA/CRect/CSprite2d/CHID/
// CWidget, see its dedupe note), so
// CTouchInterface::GetWidgetPosition(WidgetPositionIDs, ...)
// is reached through an asm-labelled external in the .cpp,
// using the WidgetPositionIDs values from TouchInterface.h
// (TERAMATI there), same pattern as
// WidgetButtonVehicleShoot.cpp.

class CWidgetButtonHorn : public CWidgetButton {
public:
    // 0x375CD8 (C1=C2, one address).
    CWidgetButtonHorn(char const* textureName,
                      WidgetPosition const& pos);
    // Inline in the original (only weak D0 0x375E74, no
    // D1/D2 symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonHorn() override {}

    // Inline in the original (weak 0x375EB0, TERAMATI).
    char const* GetName() override { return "BT Horn"; }
                          // slot 2
    void Update() override; // 0x375DC0, vtable slot 0x21
    void SetupPositionAndScale(); // 0x375D5C, non-virtual
};
VALIDATE_SIZE(CWidgetButtonHorn, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
