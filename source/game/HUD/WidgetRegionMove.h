#pragma once

#include "WidgetRegionLook.h" // CWidgetRegion minimal decl + CWidget

// CWidgetRegionMove — FrontEnd/WidgetRegionMove.cpp in the
// original (DWARF WidgetRegionMove.h:13, byte_size 0xC8). All 13
// ledger rows (12 unique functions; C1/C2 share 0x381EA0)
// reimplemented in WidgetRegionMove.cpp from the arm64
// disassembly at 0x381EA0..0x382650 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. m_fRadians reuses the
// base tail padding at 0xA4 (TERAMATI). GetName and GetRadians
// are inline in the original (GetName weak symbol 0x382644,
// GetRadians no symbol; TERAMATI), so they are inline here too.
// The destructor is NOT inline (D2 0x3825D4 / D0 0x382608,
// TERAMATI): it destroys m_SpriteIndicator and tail-calls
// ~CWidget, skipping CWidgetRegion (inline-empty there).
//
// NOTE (integration/dedupe, coordinator): the direct base
// CWidgetRegion is not reversed yet; its minimal declaration is
// reused from HUD/WidgetRegionLook.h. Replace that include with
// HUD/WidgetRegion.h when that batch lands.

class CWidgetRegionMove : public CWidgetRegion {
public:
    float m_fRadians;                 // 0xA4
    float m_fTouchLimit;              // 0xA8 (pad 0xAC)
    CSprite2d m_SpriteIndicator;      // 0xB0
    CVector2D m_vecIndicatorOrigin;   // 0xB8
    CVector2D m_vecTouchAnchorInternal; // 0xC0

    CWidgetRegionMove(char const* textureName,
                      WidgetPosition const& pos); // 0x381EA0
    ~CWidgetRegionMove() override;                // 0x3825D4

    void ClampInternalTouchAnchor(); // 0x3820FC, non-virtual
    void Draw() override;            // 0x382158
    void DrawHelpIcon(char const* name, float x, float y, float z,
                      int32 type) override; // 0x3823BC
    char const* GetName() override { return "Move"; } // 0x382644
    float GetRadians() { return m_fRadians; } // inline, no symbol
    void GetWidgetValue2(float* a, float* b) override; // 0x382560
    bool IsDoubleTapped() override;                    // 0x38234C
    bool IsTouched(CVector2D* coords) override;        // 0x38223C
    void OnInitialTouch() override;                    // 0x3824E4
    void Update() override;                            // 0x381F08
};
VALIDATE_SIZE(CWidgetRegionMove, 0xC8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionMove, m_fRadians, 0xA4);
VALIDATE_OFFSET(CWidgetRegionMove, m_fTouchLimit, 0xA8);
VALIDATE_OFFSET(CWidgetRegionMove, m_SpriteIndicator, 0xB0);
VALIDATE_OFFSET(CWidgetRegionMove, m_vecIndicatorOrigin, 0xB8);
VALIDATE_OFFSET(CWidgetRegionMove, m_vecTouchAnchorInternal, 0xC0);
#pragma GCC diagnostic pop
