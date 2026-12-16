#pragma once

#include "WidgetRegion.h" // CWidgetRegion canonical base + CWidget

// CWidgetRegionBasketBallJump — FrontEnd/
// WidgetRegionBasketBallJump.cpp in the original (DWARF
// WidgetRegionBasketBallJump.h:6, byte_size 0xA8, vtable
// 0x829A70). All 7 ledger rows (6 unique addresses; C1/C2
// share 0x380588) reimplemented in
// WidgetRegionBasketBallJump.cpp from the arm64 disassembly
// at 0x380588..0x380660 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout, member name and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// m_bTouched reuses the base tail padding at 0xA4 (TERAMATI,
// same trick as CWidgetRegionSprint::m_bTouched), so the size
// stays 0xA8. GetName and the destructor are inline in the
// original (weak symbols 0x380654 / 0x380630 D0, TERAMATI; no
// D1/D2 symbol), so they are inline here too. Parameter names
// pszSprite / WidgetPos are DWARF (TERAMATI); the IsTouched
// parameter name is INFERENSI (DWARF carries the type only).
// Members are public here so VALIDATE_OFFSET can name them
// (layout/mangling unaffected).
//
// NOTE (integration/dedupe, coordinator): the canonical
// HUD/WidgetRegion.h is used for the base, NOT the minimal
// declaration in HUD/WidgetRegionLook.h, so this header must
// not be included together with WidgetRegionLook.h (or the
// headers reusing it) until that declaration is replaced.

class CWidgetRegionBasketBallJump : public CWidgetRegion {
public:
    bool m_bTouched; // 0xA4 (base tail padding, pad 0xA5..0xA7)

    CWidgetRegionBasketBallJump(
        char const* pszSprite,
        WidgetPosition const& WidgetPos); // 0x380588
    ~CWidgetRegionBasketBallJump() override {} // 0x380630 (D0)

    char const* GetName() override { return "BB Jump"; }
                                               // 0x380654
    bool IsTouched(CVector2D* coords) override; // 0x380628
    void OnInitialTouch() override;             // 0x380600
    void Update() override;                     // 0x3805D0
};
VALIDATE_SIZE(CWidgetRegionBasketBallJump, 0xA8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionBasketBallJump, m_bTouched, 0xA4);
#pragma GCC diagnostic pop
