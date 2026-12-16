#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonTargeting — FrontEnd/WidgetButtonTargeting.cpp
// in the original (DWARF WidgetButtonTargeting.h:13,
// byte_size 0xC8, public CWidgetButton, no members of its
// own). All 5 ledger symbols reimplemented in
// WidgetButtonTargeting.cpp from the arm64 disassembly at
// 0x3753C0..0x375448 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI (DWARF carries none).

class CWidgetButtonTargeting : public CWidgetButton {
public:
    // 0x3753C0 (C1=C2, one address).
    CWidgetButtonTargeting(char const* textureName,
                           WidgetPosition const& pos);
    // Inline in the original (only weak D0 0x375400, no
    // D1/D2 symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonTargeting() override {}

    // Inline in the original (weak 0x37543C, TERAMATI).
    char const* GetName() override { return "TGT"; }
                          // slot 2
    void Update() override; // 0x3753FC, vtable slot 0x21
};
VALIDATE_SIZE(CWidgetButtonTargeting, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
