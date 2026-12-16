#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonRocket — FrontEnd/WidgetButtonRocket.cpp in the
// original (DWARF WidgetButtonRocket.h:13, byte_size 0xC8,
// public CWidgetButton, no members of its own: size equals the
// base's, TERAMATI). All 5 ledger symbols reimplemented from
// the arm64 disassembly at 0x374F20..0x374FA8 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from their use (DWARF carries
// none): textureName -> base sprite, pos -> base position.
// Whether the original header declares further symbol-less
// members is BELUM TERBUKTI (the DWARF class DIE carries no
// children in this build, TERAMATI).

class CWidgetButtonRocket : public CWidgetButton {
public:
    // 0x374F20 (C1=C2, one address).
    CWidgetButtonRocket(char const* textureName,
                        WidgetPosition const& pos);
    // Inline in the original (only weak D0 0x374F60, no D1/D2
    // symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2, and the D0 resets the vptr to
    // CWidgetButton's, destructs m_SpriteFill at +0xB0, then
    // CWidget's D2 and operator delete). Defined inline here
    // too.
    ~CWidgetButtonRocket() override {}

    // Inline in the original (weak 0x374F9C, TERAMATI).
    // Vtable slot 2.
    char const* GetName() override { return "RKT"; }
    void Update() override; // 0x374F5C, vtable slot 0x21
};
VALIDATE_SIZE(CWidgetButtonRocket, 0xC8);
// No members of its own (size == base, TERAMATI), so no
// offsets to validate beyond the base's in
// WidgetButton.h/Widget.h.
