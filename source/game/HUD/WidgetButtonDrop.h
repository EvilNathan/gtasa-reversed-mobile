#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonDrop — FrontEnd/WidgetButtonDrop.cpp in the
// original (DWARF WidgetButtonDrop.h:13, byte_size 0xC8,
// public CWidgetButton, no members of its own: size equals
// the base's, TERAMATI). All 4 ledger symbols reimplemented
// from the arm64 disassembly at 0x3756AC..0x375734 of the
// locked target build (SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from their use (DWARF carries
// none): textureName -> base sprite, pos -> base position,
// mapping -> base HID mapping (passed through, TERAMATI).
// Whether the original header declares further symbol-less
// members is BELUM TERBUKTI (the DWARF class DIE carries no
// member children in this build, TERAMATI).

class CWidgetButtonDrop : public CWidgetButton {
public:
    // 0x3756AC (C1=C2, one address).
    CWidgetButtonDrop(char const* textureName,
                      WidgetPosition const& pos,
                      HIDMapping mapping);
    // Inline in the original (only weak D0 0x3756EC, no
    // D1/D2 symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2, and the D0 resets the vptr to
    // CWidgetButton's, destructs m_SpriteFill at +0xB0, then
    // CWidget's D2 and operator delete). Defined inline here
    // too. No Update override: vtable slot 0x21 points at
    // CWidgetButton::Update (TERAMATI).
    ~CWidgetButtonDrop() override {}

    // Inline in the original (weak 0x375728, TERAMATI).
    // Vtable slot 2.
    char const* GetName() override { return "BTN DROP"; }
};
VALIDATE_SIZE(CWidgetButtonDrop, 0xC8);
// No members of its own (size == base, TERAMATI), so no
// offsets to validate beyond the base's in
// WidgetButton.h/Widget.h.
