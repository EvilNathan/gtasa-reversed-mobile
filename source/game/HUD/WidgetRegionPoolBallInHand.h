#pragma once

#include "WidgetRegion.h" // CWidgetRegion canonical base + CWidget

// CWidgetRegionPoolBallInHand — FrontEnd/
// WidgetRegionPoolBallInHand.cpp in the original (DWARF
// WidgetRegionPoolBallInHand.h:13, byte_size 0xA8, vtable
// 0x82A288). All 7 ledger rows (6 unique addresses; C1/C2
// share 0x382650) reimplemented in
// WidgetRegionPoolBallInHand.cpp from the arm64 disassembly
// at 0x382650..0x382814 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. The
// class adds no members of its own (DWARF: inheritance only,
// size == base 0xA8, TERAMATI), so there are no own offsets
// to validate; base offsets are validated in HUD/Widget.h.
// GetName and the destructor are inline in the original
// (weak symbols 0x382808 / 0x3827E4 D0, TERAMATI; no D1/D2
// symbol — the vtable D1 slot points straight at
// CWidget::~CWidget, TERAMATI), so they are inline here too.
// Parameter names are INFERENSI (DWARF carries types only).

class CWidgetRegionPoolBallInHand : public CWidgetRegion {
public:
    CWidgetRegionPoolBallInHand(
        char const* textureName,
        WidgetPosition const& pos); // 0x382650
    ~CWidgetRegionPoolBallInHand() override {} // 0x3827E4 (D0)

    char const* GetName() override { return "Pool BIH"; }
    // 0x382808
    void GetWidgetValue2(float* a, float* b) override;
    // 0x382688, slot 8
    bool IsTouched(CVector2D* coords) override;
    // 0x38272C, slot 20
    void SetWidgetValue3(float x, float y, float z) override;
    // 0x382748, slot 30
};
VALIDATE_SIZE(CWidgetRegionPoolBallInHand, 0xA8);
