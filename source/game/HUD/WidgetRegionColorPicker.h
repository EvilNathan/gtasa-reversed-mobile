#pragma once

#include "WidgetRegion.h" // CWidgetRegion canonical base + CWidget

// CWidgetRegionColorPicker — FrontEnd/WidgetRegionColorPicker.cpp
// in the original (DWARF WidgetRegionColorPicker.h:13, byte_size
// 0xA8, vtable 0x829B98). All 5 ledger rows (4 unique addresses;
// C1/C2 share 0x380660) reimplemented in
// WidgetRegionColorPicker.cpp from the arm64 disassembly at
// 0x380660..0x380754 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. The class adds no
// members of its own (DWARF: size == base 0xA8, and the ctor
// only installs the vptr after the base ctor, TERAMATI), so
// there are no own offsets to validate; base offsets are
// validated in HUD/Widget.h. Inheritance from CWidgetRegion is
// TERAMATI (ctor calls CWidgetRegion C2; vtable Draw/IsRegion/
// Update slots point at the CWidgetRegion implementations).
// GetName and the destructor are inline in the original (weak
// symbols 0x380748 / 0x380724 D0, TERAMATI; no D1/D2 symbol —
// the vtable D1 slot points straight at CWidget::~CWidget),
// so they are inline here too; GetWidgetValue is the key
// function. Parameter names are INFERENSI (DWARF carries types
// only for this class).
//
// NOTE (integration/dedupe, coordinator): the canonical
// HUD/WidgetRegion.h is used for the base, NOT the minimal
// declaration in HUD/WidgetRegionLook.h, so this header must
// not be included together with WidgetRegionLook.h (or the
// headers reusing it) until that declaration is replaced.
// HUD/TouchInterface.h is deliberately not included: its
// CRGBA/CRect/CSprite2d copies conflict with HUD/Widget.h;
// CTouchInterface::GetTouchPosition is declared on the minimal
// CTouchInterface in HUD/Widget.h.

class CWidgetRegionColorPicker : public CWidgetRegion {
public:
    CWidgetRegionColorPicker(char const* textureName,
                             WidgetPosition const& pos); // 0x380660
    ~CWidgetRegionColorPicker() override {}              // 0x380724

    char const* GetName() override { return "Color Pick"; } // 0x380748
    float GetWidgetValue() override; // 0x380698, slot 7
};
VALIDATE_SIZE(CWidgetRegionColorPicker, 0xA8);
