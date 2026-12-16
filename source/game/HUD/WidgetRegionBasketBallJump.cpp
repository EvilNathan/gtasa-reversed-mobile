#include "WidgetRegionBasketBallJump.h"

// CWidgetRegionBasketBallJump, reversed from libGTASA.so
// arm64 0x380588..0x380660 (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device. Quirks of the
// original are kept and noted inline. External calls
// (TERAMATI via PLT relocations): CWidgetRegion ctor/Update,
// CWidget::OnInitialTouch, CTouchInterface::IsTouchDown
// (declared on the minimal CTouchInterface in HUD/Widget.h;
// HUD/TouchInterface.h cannot be included here, see header).

// 0x380588. Flags 0, mapping HID_MAPPING_UNKNOWN (TERAMATI
// immediates: no HID mapping at all, quirk). Flag bit 4 (no
// named constant in this TU's DWARF, BELUM TERBUKTI what it
// means) is OR-ed in after the base ctor.
CWidgetRegionBasketBallJump::CWidgetRegionBasketBallJump(
    char const* pszSprite, WidgetPosition const& WidgetPos)
    : CWidgetRegion(pszSprite, WidgetPos, 0,
                    HID_MAPPING_UNKNOWN),
      m_bTouched(false) {
    m_nFlags |= 4;
}

// 0x3805D0. The latch only clears once the touch index is no
// longer down (TERAMATI); while it stays down m_bTouched is
// left untouched, whatever set it.
void CWidgetRegionBasketBallJump::Update() {
    CWidgetRegion::Update();
    if (!CTouchInterface::IsTouchDown(m_nTouchIndex))
        m_bTouched = false;
}

// 0x380600. Calls CWidget::OnInitialTouch directly, skipping
// CWidgetRegion (TERAMATI; the region does not override it),
// then latches the touch.
void CWidgetRegionBasketBallJump::OnInitialTouch() {
    CWidget::OnInitialTouch();
    m_bTouched = true;
}

// 0x380628. Quirk (TERAMATI): coords is ignored entirely and
// there is no HID-mapping fallback (unlike
// CWidgetRegionSprint::IsTouched); the latch alone decides.
bool CWidgetRegionBasketBallJump::IsTouched(CVector2D*) {
    return m_bTouched;
}
