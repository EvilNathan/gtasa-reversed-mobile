#pragma once

#include "WidgetButtonAnimated.h" // CWidgetButtonAnimated base

// CWidgetButtonAnimatedArcade —
// FrontEnd/WidgetButtonAnimatedArcade.cpp in the original
// (DWARF WidgetButtonAnimatedArcade.h:13, byte_size 0x1F0,
// public CWidgetButtonAnimated, no members of its own: size
// equals the base's, TERAMATI). All 4 ledger symbols
// reimplemented from the arm64 disassembly at
// 0x3742D8..0x37444C of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI, mirroring the base ctor they
// are forwarded to unchanged (DWARF carries none). Whether
// the original header declares further symbol-less members is
// BELUM TERBUKTI (the DWARF class DIE carries no children in
// this build, TERAMATI). Everything except SetWidgetValue is
// inherited: vtable slot 2 is the base's GetName ("BTN AN"),
// Draw/Update/GetWidgetValue/SetWidgetValue2 likewise
// (TERAMATI from the vtable relocations at 0x826F30).

class CWidgetButtonAnimatedArcade
    : public CWidgetButtonAnimated {
public:
    // 0x3742D8 (C1=C2, one address). Forwards every argument
    // to CWidgetButtonAnimated unchanged, then installs this
    // class's vptr (TERAMATI).
    CWidgetButtonAnimatedArcade(char const* textureName,
                                char const* textureNameDepressed,
                                WidgetPosition const& pos,
                                uint32 buttonFlags,
                                uint32 widgetFlags,
                                char const* text,
                                HIDMapping mapping);
    // Inline in the original (only weak D0 0x374428, no
    // D1/D2 symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButtonAnimated's D2, and the D0 calls that D2
    // then operator delete). Defined inline here too.
    ~CWidgetButtonAnimatedArcade() override {}

    // 0x374308, vtable slot 0x1C. Recolours the button by
    // swapping both sprite textures; see the .cpp.
    void SetWidgetValue(float value) override;
};
VALIDATE_SIZE(CWidgetButtonAnimatedArcade, 0x1F0);
// No members of its own (size == base, TERAMATI), so no
// offsets to validate beyond the base's in
// WidgetButtonAnimated.h/WidgetButton.h/Widget.h.
