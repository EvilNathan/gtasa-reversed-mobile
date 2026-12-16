#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonSwapWeapons — FrontEnd/WidgetButtonSwapWeapons.cpp
// in the original (DWARF WidgetButtonSwapWeapons.h:13,
// byte_size 0xC8, public CWidgetButton, no members of its own).
// All 5 ledger symbols (C1=C2 at one address, Update, D0,
// GetName) reimplemented in WidgetButtonSwapWeapons.cpp from
// the arm64 disassembly at 0x3752D0..0x3753C0 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI (DWARF carries none).
//
// NOTE (integration/dedupe, coordinator):
// HUD/TouchInterface.h and Core/GameLogic.h cannot be included
// next to WidgetButton.h/Widget.h without risking duplicate
// minimal declarations, so CTouchInterface::GetWidgetPosition
// and CGameLogic::IsCoopGameGoingOn are reached through
// asm-labelled externals in the .cpp, using the
// WidgetPositionIDs values from TouchInterface.h (TERAMATI
// there), same pattern as WidgetButtonHorn.cpp.

class CWidgetButtonSwapWeapons : public CWidgetButton {
public:
    // 0x3752D0 (C1=C2, one address).
    CWidgetButtonSwapWeapons(char const* textureName,
                             WidgetPosition const& pos);
    // Inline in the original (only weak D0 0x375378, no
    // D1/D2 symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonSwapWeapons() override {}

    // Inline in the original (weak 0x3753B4, TERAMATI).
    char const* GetName() override { return "BTN SW"; }
                          // slot 2
    void Update() override; // 0x37530C, vtable slot 0x21
};
VALIDATE_SIZE(CWidgetButtonSwapWeapons, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
