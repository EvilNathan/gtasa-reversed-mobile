#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetRadar — FrontEnd/WidgetRadar.cpp in the original
// (DWARF WidgetRadar.h:14, byte_size 0xB0, public CWidget).
// All 7 ledger rows (6 unique functions; C1/C2 share
// 0x37FCE0) reimplemented in WidgetRadar.cpp from the arm64
// disassembly at 0x37FCE0..0x37FED4 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. The
// only own member is the public crosshair sprite at 0xA8
// (DWARF name mSpriteCrossHairs, TERAMATI); the base layout
// is validated in HUD/Widget.h. GetName and the destructor
// are inline in the original (weak symbols 0x37FEC8 and
// D2 0x37FE58 / D0 0x37FE8C, no D1 symbol, TERAMATI), so
// they are inline here too.

class CWidgetRadar : public CWidget {
public:
    CSprite2d mSpriteCrossHairs; // 0xA8

    // Parameter names INFERENSI from their use (DWARF carries
    // none): textureName -> base sprite, pos -> base position.
    CWidgetRadar(char const* textureName,
                 WidgetPosition const& pos); // 0x37FCE0
    ~CWidgetRadar() override {} // weak D2/D0, see note above

    char const* GetName() override { return "Radar"; } // slot 2
    bool IsHeldDown() override; // 0x37FDFC, vtable slot 11
    void Update() override;     // 0x37FD84, vtable slot 33
};
VALIDATE_SIZE(CWidgetRadar, 0xB0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRadar, mSpriteCrossHairs, 0xA8);
#pragma GCC diagnostic pop
