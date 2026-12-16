#pragma once

#include "WidgetRegion.h" // CWidgetRegion base (canonical)

// CWidgetRegionSwipeRadio — FrontEnd/WidgetRegionSwipeRadio.cpp
// in the original (DWARF WidgetRegionSwipeRadio.h:13,
// byte_size 0xA8, vtable 0x82ABC8). All 7 ledger rows (6 unique
// addresses; C1/C2 share 0x385EB0) reimplemented in
// WidgetRegionSwipeRadio.cpp from the arm64 disassembly at
// 0x385EB0..0x386054 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. The class adds no
// members of its own (DWARF byte_size == base 0xA8, TERAMATI),
// so there are no own offsets to validate; base offsets are
// validated in HUD/Widget.h. GetName and the destructor are
// inline in the original (weak symbols 0x386048 / 0x386024 D0,
// TERAMATI; no D1/D2 symbol — the vtable D1 slot points at
// CWidget::~CWidget D2, TERAMATI), so they are inline here too;
// DrawHelpIcon is the key function. Parameter names are
// INFERENSI (DWARF carries types only).
//
// NOTE (integration/dedupe, coordinator): the canonical
// HUD/WidgetRegion.h is used for the base, NOT the minimal
// declaration in HUD/WidgetRegionLook.h, so this header must
// not be included together with WidgetRegionLook.h (or the
// headers reusing it) until that declaration is replaced.

class CWidgetRegionSwipeRadio : public CWidgetRegion {
public:
    CWidgetRegionSwipeRadio(char const* textureName,
                            WidgetPosition const& pos); // 0x385EB0
    ~CWidgetRegionSwipeRadio() override {} // 0x386024 (D0, weak)

    char const* GetName() override { return "Radio"; } // 0x386048
    void DrawHelpIcon(char const* name, float x, float y, float z,
                      int32 type) override;    // 0x385FB0
    bool IsSwipedLeft() override;              // 0x385EE8
    bool IsSwipedRight() override;             // 0x385F4C
};
VALIDATE_SIZE(CWidgetRegionSwipeRadio, 0xA8);
