#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonSprint — FrontEnd/WidgetButtonSprint.cpp in the
// original (DWARF WidgetButtonSprint.h:13, byte_size 0xC8,
// public CWidgetButton, no members of its own). All 7 ledger
// symbols reimplemented in WidgetButtonSprint.cpp from the
// arm64 disassembly at 0x3761B4..0x3763AC of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names pszSprite/WidgetPos are DWARF (TERAMATI);
// the rest are INFERENSI from the base class.

class CWidgetButtonSprint : public CWidgetButton {
public:
    // 0x3761B4 (C1=C2, one address).
    CWidgetButtonSprint(char const* pszSprite,
                        WidgetPosition const& WidgetPos);
    // Inline in the original (only weak D0 0x376364, no D1/D2
    // symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonSprint() override {}

    void DrawHelpIcon(char const* name, float x, float y,
                      float z, int32 type) override;
                          // 0x3762C4, vtable slot 4
    // Inline in the original (weak 0x3763A0, TERAMATI).
    char const* GetName() override { return "BTN SPRINT"; }
                          // slot 2
    bool IsDoubleTapped() override; // 0x376288, slot 0xA
    void Update() override;         // 0x37620C, slot 0x21
};
VALIDATE_SIZE(CWidgetButtonSprint, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
