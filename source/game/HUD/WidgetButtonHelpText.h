#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonHelpText — FrontEnd/WidgetButtonHelpText.cpp in
// the original (DWARF WidgetButtonHelpText.h:13, byte_size
// 0xC8, public CWidgetButton, no members of its own). All 5
// ledger symbols reimplemented from the arm64 disassembly at
// 0x374820..0x3748A8 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from their use (DWARF carries
// none): textureName -> base sprite, pos -> base position.

class CWidgetButtonHelpText : public CWidgetButton {
public:
    // 0x374820 (C1=C2, one address).
    CWidgetButtonHelpText(char const* textureName,
                          WidgetPosition const& pos);
    // Inline in the original (only weak D0 0x37485C, no D1/D2
    // symbol, TERAMATI; the D0 resets the vptr to
    // CWidgetButton's, destructs m_SpriteFill at +0xB0, then
    // CWidget's D2 and operator delete). Defined inline here
    // too.
    ~CWidgetButtonHelpText() override {}

    // Inline in the original (weak 0x3748A4, TERAMATI): a bare
    // ret, the button never draws itself (quirk kept; whatever
    // shows it goes through RenderExplicitly / the help icon,
    // INFERENSI). Vtable slot 5.
    void Draw() override {}
    // Inline in the original (weak 0x374898, TERAMATI). Slot 2.
    char const* GetName() override { return "BTN HLP"; }

    // Declared in DWARF (WidgetButtonHelpText.h:21,
    // non-virtual, void) but with no symbol in the binary and
    // no ledger row (TERAMATI); body BELUM TERBUKTI, so it is
    // declared only, like CWidget::GetSpriteTextureName.
    void RenderExplicitly();
};
VALIDATE_SIZE(CWidgetButtonHelpText, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
