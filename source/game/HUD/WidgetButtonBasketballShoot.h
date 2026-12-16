#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonBasketballShoot — FrontEnd/
// WidgetButtonBasketballShoot.cpp in the original (DWARF
// WidgetButtonBasketballShoot.h:13, byte_size 0xC8, public
// CWidgetButton, no members of its own). All 5 ledger symbols
// reimplemented in WidgetButtonBasketballShoot.cpp from the
// arm64 disassembly at 0x37461C..0x374820 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.

class CWidgetButtonBasketballShoot : public CWidgetButton {
public:
    // Parameter names INFERENSI from their use (DWARF carries
    // none): textureName -> base sprite, pos -> base position.
    // 0x37461C (C1=C2, one address).
    CWidgetButtonBasketballShoot(char const* textureName,
                                 WidgetPosition const& pos);
    // Inline in the original (only weak D0 0x3747D8, no D1/D2
    // symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonBasketballShoot() override {}

    // Inline in the original (weak 0x374814, TERAMATI).
    char const* GetName() override { return "Basketball Shoot"; }
                            // slot 2
    void Update() override; // 0x374658, vtable slot 0x21
};
VALIDATE_SIZE(CWidgetButtonBasketballShoot, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
