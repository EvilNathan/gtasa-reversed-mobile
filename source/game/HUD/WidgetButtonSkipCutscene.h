#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonSkipCutscene — FrontEnd/WidgetButtonSkipCutscene.cpp
// in the original (DWARF WidgetButtonSkipCutscene.h:13,
// byte_size 0xC8, public CWidgetButton, no members of its own).
// All 6 ledger symbols reimplemented from the arm64 disassembly
// at 0x37520C..0x3752D0 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from their use (DWARF carries
// none): textureName -> base sprite, pos -> base position.
//
// NOTE (integration/dedupe, coordinator): CHID::GetInputType is
// not declared on the minimal CHID in HUD/Widget.h (the
// canonical declaration is HUD/HID.h, which cannot be included
// next to Widget.h), so WidgetButtonSkipCutscene.cpp reaches
// it through an asm-labelled external, same pattern as
// WidgetButtonHydraulics.cpp / WidgetThumbCircle.cpp.

class CWidgetButtonSkipCutscene : public CWidgetButton {
public:
    // 0x37520C (C1=C2, one address).
    CWidgetButtonSkipCutscene(char const* textureName,
                              WidgetPosition const& pos);
    // Inline in the original (only weak D0 0x375284, no D1/D2
    // symbol, TERAMATI; the D0 resets the vptr to
    // CWidgetButton's, destructs m_SpriteFill at +0xB0, then
    // CWidget's D2 and operator delete). Defined inline here
    // too.
    ~CWidgetButtonSkipCutscene() override {}

    // Inline in the original (weak 0x3752CC, TERAMATI): a bare
    // ret, the button never draws itself (quirk kept; whatever
    // shows it goes through RenderExplicitly / the help icon,
    // INFERENSI). Vtable slot 5.
    void Draw() override {}
    // Inline in the original (weak 0x3752C0, TERAMATI). Slot 2.
    char const* GetName() override { return "BT Skip"; }
    void Update() override; // 0x375248, slot 0x21

    // Declared in DWARF (WidgetButtonSkipCutscene.h:22,
    // non-virtual, void) but with no symbol in the binary and
    // no ledger row (TERAMATI); body BELUM TERBUKTI, so it is
    // declared only, like CWidget::GetSpriteTextureName.
    void RenderExplicitly();
};
VALIDATE_SIZE(CWidgetButtonSkipCutscene, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
