#pragma once

#include "WidgetRegion.h" // CWidgetRegion canonical base + CWidget

// CWidgetRegionPoolEnglish — FrontEnd/
// WidgetRegionPoolEnglish.cpp in the original (DWARF
// WidgetRegionPoolEnglish.h:13, byte_size 0xA8, vtable
// 0x82A3B0). All 6 ledger rows (5 unique addresses; C1/C2
// share 0x382814) reimplemented in
// WidgetRegionPoolEnglish.cpp from the arm64 disassembly
// at 0x382814..0x3828DC of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. The
// class adds no members of its own (DWARF: inheritance only,
// size == base 0xA8, TERAMATI), so there are no own offsets
// to validate; base offsets are validated in HUD/Widget.h.
// GetName and the destructor are inline in the original
// (weak symbols 0x3828D0 / 0x3828AC D0, TERAMATI; no D1/D2
// symbol — the vtable D1 slot points straight at
// CWidget::~CWidget, TERAMATI), so they are inline here too.
// Parameter names are INFERENSI (DWARF carries types only).

class CWidgetRegionPoolEnglish : public CWidgetRegion {
public:
    CWidgetRegionPoolEnglish(
        char const* textureName,
        WidgetPosition const& pos); // 0x382814
    ~CWidgetRegionPoolEnglish() override {} // 0x3828AC (D0)

    char const* GetName() override { return "Pool English"; }
    // 0x3828D0
    void GetWidgetValue2(float* a, float* b) override;
    // 0x38284C, slot 8
    bool IsTouched(CVector2D* coords) override;
    // 0x382890, slot 20
};
VALIDATE_SIZE(CWidgetRegionPoolEnglish, 0xA8);
