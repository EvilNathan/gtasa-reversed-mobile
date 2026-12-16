#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonAttack — FrontEnd/WidgetButtonAttack.cpp in the
// original (DWARF WidgetButtonAttack.h:13, byte_size 0xC8,
// public CWidgetButton, no members of its own). All 6 ledger
// symbols reimplemented in WidgetButtonAttack.cpp from the
// arm64 disassembly at 0x37444C..0x37461C of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from their use (DWARF carries
// none here): textureName/pos go to the base ctor.
// GetTextureName is non-virtual (TERAMATI: absent from the
// vtable at 0x827060; Update is slot 0x21, GetName slot 2,
// deleting destructor slot 1, slot 0 is CWidgetButton's D2).

class CWidgetButtonAttack : public CWidgetButton {
public:
    // 0x37444C (C1=C2, one address).
    CWidgetButtonAttack(char const* textureName,
                        WidgetPosition const& pos);
    // Inline in the original (only weak D0 0x3745D4, no D1/D2
    // symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonAttack() override {}

    void Update() override; // 0x374488, vtable slot 0x21
    // 0x374554, non-virtual, public (DWARF decl line 20).
    char const* GetTextureName();
    // Inline in the original (weak 0x374610, TERAMATI).
    char const* GetName() override { return "BTN ATK"; }
                          // slot 2
};
VALIDATE_SIZE(CWidgetButtonAttack, 0xC8);
// No members of its own (DWARF byte_size == base size and the
// ctor/dtor touch only base members, TERAMATI), so no offsets
// to validate beyond the base's in WidgetButton.h/Widget.h.
