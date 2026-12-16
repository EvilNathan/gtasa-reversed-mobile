#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonVCShoot — FrontEnd/WidgetButtonVCShoot.cpp in
// the original (DWARF WidgetButtonVCShoot.h:13, byte_size
// 0xC8, public CWidgetButton, no members of its own). All 5
// ledger symbols reimplemented from the arm64 disassembly at
// 0x3764C4..0x3765F8 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. Ctor
// parameter names pszSprite/WidgetPos are DWARF (TERAMATI).
// Vtable 0x8286B0 (TERAMATI): slot 0 is CWidgetButton's D2,
// slot 1 the deleting destructor below, slot 2 GetName,
// slot 0x21 Update; every other slot is inherited unchanged.

class CWidgetButtonVCShoot : public CWidgetButton {
public:
    // 0x3764C4 (C1=C2, one address).
    CWidgetButtonVCShoot(char const* pszSprite,
                         WidgetPosition const& WidgetPos);
    // Inline in the original (only weak D0 0x3765B0, no D1/D2
    // symbol, TERAMATI). Defined inline here too.
    ~CWidgetButtonVCShoot() override {}

    // Inline in the original (weak 0x3765EC, TERAMATI).
    char const* GetName() override { return "VC Shoot"; }
                          // slot 2
    void Update() override; // 0x376500, vtable slot 0x21
};
VALIDATE_SIZE(CWidgetButtonVCShoot, 0xC8);
// No members of its own (DWARF byte_size == base size and the
// ctor/dtor touch only base members, TERAMATI), so no offsets
// to validate beyond the base's in WidgetButton.h/Widget.h.
