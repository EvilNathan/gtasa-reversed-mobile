#pragma once

#include "WidgetRegionLook.h" // CWidgetRegion minimal decl + CWidget

// CWidgetRegionSprint — FrontEnd/WidgetRegionSprint.cpp in the
// original (DWARF WidgetRegionSprint.h:13, byte_size 0xC0). All
// 10 ledger rows (9 unique addresses; C1/C2 share 0x383514)
// reimplemented in WidgetRegionSprint.cpp from the arm64
// disassembly at 0x383514..0x383A98 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. m_bTouched reuses the
// base tail padding at 0xA4 (TERAMATI). GetName is inline in the
// original (weak symbol 0x383A8C, TERAMATI), so it is inline here
// too. The destructor is NOT inline (D2 0x3839FC / D0 0x383A40,
// TERAMATI): it destroys both sprites, then tail-calls ~CWidget,
// skipping CWidgetRegion (inline-empty there).
//
// NOTE (integration/dedupe, coordinator): the direct base
// CWidgetRegion is not reversed yet; its minimal declaration is
// reused from HUD/WidgetRegionLook.h. Replace that include with
// HUD/WidgetRegion.h when that batch lands.

class CWidgetRegionSprint : public CWidgetRegion {
public:
    bool m_bTouched;                  // 0xA4 (pad 0xA5..0xA7)
    int32 m_nCornerAlpha;             // 0xA8
    float m_fSprintEnergyPercentage;  // 0xAC
    CSprite2d mSpriteCorner;          // 0xB0
    CSprite2d mSpriteCornerIcon;      // 0xB8

    CWidgetRegionSprint(char const* textureName,
                        WidgetPosition const& pos); // 0x383514
    ~CWidgetRegionSprint() override;                // 0x3839FC

    void Draw() override;            // 0x38381C
    char const* GetName() override { return "Sprint"; } // 0x383A8C
    bool IsDoubleTapped() override;  // 0x3837E0
    bool IsTouched(CVector2D* coords) override; // 0x38379C
    void OnInitialTouch() override;  // 0x383774
    void Update() override;          // 0x3835B0
};
VALIDATE_SIZE(CWidgetRegionSprint, 0xC0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionSprint, m_bTouched, 0xA4);
VALIDATE_OFFSET(CWidgetRegionSprint, m_nCornerAlpha, 0xA8);
VALIDATE_OFFSET(CWidgetRegionSprint, m_fSprintEnergyPercentage,
                0xAC);
VALIDATE_OFFSET(CWidgetRegionSprint, mSpriteCorner, 0xB0);
VALIDATE_OFFSET(CWidgetRegionSprint, mSpriteCornerIcon, 0xB8);
#pragma GCC diagnostic pop
