#pragma once

#include "WidgetRegionLook.h" // CWidgetRegion minimal decl + CWidget

// CWidgetRegionSteer — FrontEnd/WidgetRegionSteer.cpp in the
// original (DWARF WidgetRegionSteer.h:13, byte_size 0xC0).
// All 10 ledger rows (9 unique functions; C1/C2 share 0x383A98,
// no D1 symbol) reimplemented in WidgetRegionSteer.cpp from
// the arm64 disassembly at 0x383A98..0x384024 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// m_fTouchLimit reuses the base tail padding at 0xA4
// (TERAMATI). GetName is inline in the original (weak symbol
// 0x384018, TERAMATI), so it is inline here too. The
// destructor is NOT inline (D2 0x383FA8 / D0 0x383FDC,
// TERAMATI): it destroys m_SpriteIndicator, then tail-calls
// ~CWidget, skipping CWidgetRegion (inline-empty there).
//
// NOTE (integration/dedupe, coordinator): the direct base
// CWidgetRegion is not reversed yet; its minimal declaration
// is reused from HUD/WidgetRegionLook.h (which also brings
// the canonical CRGBA/CRect/CSprite2d from HUD/Widget.h — no
// duplicate definitions here). Replace that include with
// HUD/WidgetRegion.h when that batch lands.

class CWidgetRegionSteer : public CWidgetRegion {
public:
    float m_fTouchLimit;               // 0xA4 (base tail padding)
    CSprite2d m_SpriteIndicator;       // 0xA8
    CVector2D m_vecIndicatorOrigin;    // 0xB0
    CVector2D m_vecTouchAnchorInternal; // 0xB8

    CWidgetRegionSteer(char const* textureName,
                       WidgetPosition const& pos); // 0x383A98
    ~CWidgetRegionSteer() override;                // 0x383FA8

    void ClampInternalTouchAnchor(); // 0x383C30, non-virtual
    void Draw() override;            // 0x383C8C
    char const* GetName() override { return "Steer"; } // 0x384018
    bool IsTouched(CVector2D* coords) override;        // 0x383D84
    void OnInitialTouch() override;                    // 0x383F2C
    void Update() override;                            // 0x383B00
};
VALIDATE_SIZE(CWidgetRegionSteer, 0xC0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionSteer, m_fTouchLimit, 0xA4);
VALIDATE_OFFSET(CWidgetRegionSteer, m_SpriteIndicator, 0xA8);
VALIDATE_OFFSET(CWidgetRegionSteer, m_vecIndicatorOrigin, 0xB0);
VALIDATE_OFFSET(CWidgetRegionSteer, m_vecTouchAnchorInternal,
                0xB8);
#pragma GCC diagnostic pop
