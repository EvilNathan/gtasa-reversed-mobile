#include "WidgetRegionPoolEnglish.h"

// CWidgetRegionPoolEnglish, reversed from libGTASA.so
// arm64 0x382814..0x3828DC (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device. Quirks of the
// original are kept and noted inline.

namespace poolenglish_ext {
// CTouchInterface::GetTouchDelta(int32); not declared on the
// minimal CTouchInterface in HUD/Widget.h.
CVector2D GetTouchDelta(int32 index)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi"); // 0x37185C
} // namespace poolenglish_ext

// 0x382814. Flags 4 and mapping HID_MAPPING_UNKNOWN
// (TERAMATI immediates; flag bit 4 has no named constant in
// HUD/Widget.h's DWARF, BELUM TERBUKTI what it means).
CWidgetRegionPoolEnglish::CWidgetRegionPoolEnglish(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 4, HID_MAPPING_UNKNOWN) {
}

// 0x38284C. Raw touch delta, unscaled (TERAMATI: no
// arithmetic at all, unlike PoolBallInHand). Quirks kept:
// GetTouchDelta is called twice (once per axis, so the two
// axes can come from different deltas), x is stored before
// the second call, and neither output pointer is
// null-checked.
void CWidgetRegionPoolEnglish::GetWidgetValue2(float* a,
                                               float* b) {
    *a = poolenglish_ext::GetTouchDelta(m_nTouchIndex).x;
    *b = poolenglish_ext::GetTouchDelta(m_nTouchIndex).y;
}

// 0x382890. True only while this widget is the initial-touch
// widget for its touch index (TERAMATI). Quirks kept: the
// coords argument is ignored entirely and m_nTouchIndex is
// used unchecked (sign-extended) into the 4-entry array.
bool CWidgetRegionPoolEnglish::IsTouched(CVector2D* /*coords*/) {
    return m_pInitialTouchWidget[m_nTouchIndex] == this;
}
