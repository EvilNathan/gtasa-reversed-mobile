#include "WidgetMap.h"

// CWidgetMap, reversed from libGTASA.so arm64
// 0x37C1C4..0x37C274 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace mapext {
// CTouchInterface::GetTouchDelta(int) (0x37185C in the
// original, TERAMATI via the PLT relocation at the
// IsTouched call site); not declared on the minimal
// CTouchInterface in HUD/Widget.h, and including
// HUD/TouchInterface.h here would redefine that class.
CVector2D GetTouchDelta(int32 index)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi");
} // namespace mapext

// 0x37C1C4. Nothing but the base ctor: flags 4 and
// HID_MAPPING_UNKNOWN are literals in the original
// (TERAMATI). Flag value 4 has no named constant in
// HUD/Widget.h; what it means is BELUM TERBUKTI.
CWidgetMap::CWidgetMap(char const* pszSprite,
                       WidgetPosition const& WidgetPos)
    : CWidget(pszSprite, WidgetPos, 4, HID_MAPPING_UNKNOWN) {}

// 0x37C1FC. Quirks kept (all TERAMATI):
// - *coords receives the touch *delta* (GetTouchDelta),
//   not the touch position, and is written whenever
//   coords is non-null, even when this widget is not the
//   initially touched one and the result is false.
// - No enabled / coords-inside-widget check at all:
//   touched means exactly "this is the initial-touch
//   widget for m_nTouchIndex".
// - m_nTouchIndex indexes m_pInitialTouchWidget with no
//   bounds check (sign-extended load in the original), so
//   a negative or >= 4 index reads out of bounds.
// - m_nTouchIndex is loaded again for the comparison
//   after GetTouchDelta returns, not cached across it.
bool CWidgetMap::IsTouched(CVector2D* coords) {
    if (coords)
        *coords = mapext::GetTouchDelta(m_nTouchIndex);
    return m_pInitialTouchWidget[m_nTouchIndex] == this;
}
