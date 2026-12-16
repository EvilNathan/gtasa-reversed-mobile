#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonSwim — FrontEnd/WidgetButtonSwim.cpp in the
// original (DWARF WidgetButtonSwim.h:13, byte_size 0xC8,
// public CWidgetButton at offset 0, no members of its own,
// TERAMATI). All 5 ledger symbols reimplemented in
// WidgetButtonSwim.cpp from the arm64 disassembly at
// 0x3763AC..0x3764C4 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout, signatures and parameter names pszSprite/WidgetPos
// are DWARF of the locked build (TERAMATI) unless marked
// INFERENSI / BELUM TERBUKTI.

class CWidgetButtonSwim : public CWidgetButton {
public:
    // 0x3763AC (C1=C2, one address), DWARF decl line 16.
    CWidgetButtonSwim(char const* pszSprite,
                      WidgetPosition const& WidgetPos);
    // Inline in the original (DWARF decl line 17; only weak
    // D0 0x37647C, no D1/D2 symbol, TERAMATI; vtable slot 0
    // points at CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonSwim() override {}

    // Inline in the original (DWARF decl line 19, weak
    // 0x3764B8, TERAMATI).
    char const* GetName() override { return "BTN SWIM"; }
                          // slot 2
    void Update() override; // 0x376400, slot 0x21 (DWARF
                            // decl line 20)
};
VALIDATE_SIZE(CWidgetButtonSwim, 0xC8);
// No members of its own (DWARF class DIE lists only the base
// and the four subprograms above, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
