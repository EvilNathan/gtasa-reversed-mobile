#include "WidgetRegionColorPicker.h"

#include <cmath>

// CWidgetRegionColorPicker, reversed from libGTASA.so arm64
// 0x380660..0x380754 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

// 0x380660. Flags 4, mapping HID_MAPPING_UNKNOWN (TERAMATI
// immediates; flag bit 4 has no named constant in this TU's
// DWARF, BELUM TERBUKTI what it means). Nothing else: the
// class has no members of its own (TERAMATI).
CWidgetRegionColorPicker::CWidgetRegionColorPicker(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 4, HID_MAPPING_UNKNOWN) {}

// 0x380698. 8x8 colour-grid index of the current touch as a
// float (INFERENSI from the arithmetic; TERAMATI constants).
// Not touched (virtual IsTouched(nullptr), slot 20) returns
// 0.0f, indistinguishable from cell 0 (quirk, TERAMATI).
// Otherwise the column is trunc((touchX - rect.left) /
// fabs(rect.right - rect.left) * 8) and the row is
// trunc((touchY - rect.bottom) / fabs(rect.top - rect.bottom)
// * 8) — the fcvtzs #3 fixed-point conversions in the original
// are exactly trunc(value * 8) (TERAMATI) — and the result is
// float(column + row * 8). Quirks kept (TERAMATI): the touch
// position is fetched twice, once for x and once for y (with
// m_nTouchIndex reloaded for the second call), so the two
// axes can come from different samples; and nothing is
// clamped, so a touch on/past an edge yields a column/row of
// 8 or more (or negative), i.e. an index outside 0..63.
float CWidgetRegionColorPicker::GetWidgetValue() {
    if (!IsTouched(nullptr))
        return 0.0f;

    float xFraction =
        (CTouchInterface::GetTouchPosition(m_nTouchIndex).x -
         m_RectScreen.left) /
        std::fabs(m_RectScreen.right - m_RectScreen.left);
    float yFraction =
        (CTouchInterface::GetTouchPosition(m_nTouchIndex).y -
         m_RectScreen.bottom) /
        std::fabs(m_RectScreen.top - m_RectScreen.bottom);

    int32 column = (int32)(xFraction * 8.0f);
    int32 row = (int32)(yFraction * 8.0f);
    return (float)(column + row * 8);
}
