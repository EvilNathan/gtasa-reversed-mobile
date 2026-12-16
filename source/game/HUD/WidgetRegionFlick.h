#pragma once

#include "WidgetRegion.h" // CWidgetRegion base (canonical)

// CWidgetRegionFlick — FrontEnd/WidgetRegionFlick.cpp in the
// original (DWARF WidgetRegionFlick.h:7, byte_size 0xB0). All 8
// ledger rows (C1/C2 share 0x380D5C) reimplemented in
// WidgetRegionFlick.cpp from the arm64 disassembly at
// 0x380D5C..0x381144 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. m_nSteerAmount reuses
// the base tail padding at 0xA4 (TERAMATI); mSpriteArrow extends
// the class to 0xB0. GetName and the destructor are inline in the
// original (weak symbols 0x381138/0x3810C8/0x3810FC, TERAMATI),
// so they are inline here too; the generated destructor destroys
// mSpriteArrow then the base, as the original D2 does.
//
// NOTE (integration/dedupe, coordinator): HUD/WidgetRegionLook.h
// (and the headers reusing its minimal CWidgetRegion) conflict
// with the canonical HUD/WidgetRegion.h included here, so this
// header cannot share a TU with those until they are deduped.

class CWidgetRegionFlick : public CWidgetRegion {
public:
    int32 m_nSteerAmount;   // 0xA4 (base tail padding)
    CSprite2d mSpriteArrow; // 0xA8

    CWidgetRegionFlick(char const* textureName,
                       WidgetPosition const& pos); // 0x380D5C
    ~CWidgetRegionFlick() override {}              // 0x3810C8 (D2)

    void Draw() override; // 0x380E94, slot 5
    char const* GetName() override {
        return "Flick Steer";
    } // 0x381138, slot 2
    bool IsTouched(CVector2D* coords) override; // 0x381000, slot 20
    void Update() override;                     // 0x380DB8, slot 33
};
VALIDATE_SIZE(CWidgetRegionFlick, 0xB0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionFlick, m_nSteerAmount, 0xA4);
VALIDATE_OFFSET(CWidgetRegionFlick, mSpriteArrow, 0xA8);
#pragma GCC diagnostic pop
