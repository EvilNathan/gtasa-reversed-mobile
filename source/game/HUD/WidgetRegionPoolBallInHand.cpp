#include "WidgetRegionPoolBallInHand.h"

#include <cmath>

// CWidgetRegionPoolBallInHand, reversed from libGTASA.so
// arm64 0x382650..0x382814 (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device. Quirks of the
// original are kept and noted inline.

namespace poolbih_ext {
// CTouchInterface::GetTouchDelta(int32); not declared on the
// minimal CTouchInterface in HUD/Widget.h.
CVector2D GetTouchDelta(int32 index)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi"); // 0x37185C
// CSprite::CalcScreenCoors(RwV3d const&, RwV3d*, float*,
// float*, bool, bool); HUD/Widget.h has no CSprite/RwV3d and
// Renderer/Sprite.h conflicts with it, so a local 3-float
// view is asm-labelled with the original mangling (bool=b).
struct Vec3 {
    float x, y, z;
};
bool CalcScreenCoors(Vec3 const& pos, Vec3* screen, float* a,
                     float* b, bool checkNear, bool checkFar)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
} // namespace poolbih_ext

// 0x382650. Flags 4 and mapping HID_MAPPING_UNKNOWN
// (TERAMATI immediates; flag bit 4 has no named constant in
// HUD/Widget.h's DWARF, BELUM TERBUKTI what it means).
CWidgetRegionPoolBallInHand::CWidgetRegionPoolBallInHand(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 4, HID_MAPPING_UNKNOWN) {
}

// 0x382688. Touch delta scaled by 0.2 (x) / -0.2 (y) in
// double, then by 1024/screenWidth in float (TERAMATI
// constants and operation order). Quirks kept: GetTouchDelta
// and GetScreenWidth are each called twice (once per axis,
// so the two axes can come from different deltas/widths),
// and neither output pointer is null-checked.
void CWidgetRegionPoolBallInHand::GetWidgetValue2(float* a,
                                                  float* b) {
    double x = (double)poolbih_ext::GetTouchDelta(m_nTouchIndex).x *
               0.2;
    *a = (float)(x * (double)(1024.0f / (float)GetScreenWidth()));

    double y = (double)poolbih_ext::GetTouchDelta(m_nTouchIndex).y *
               -0.2;
    *b = (float)(y * (double)(1024.0f / (float)GetScreenWidth()));
}

// 0x38272C. True only while this widget is the initial-touch
// widget for its touch index (TERAMATI). Quirks kept: the
// coords argument is ignored entirely and m_nTouchIndex is
// used unchecked (sign-extended) into the 4-entry array.
bool CWidgetRegionPoolBallInHand::IsTouched(CVector2D* /*coords*/) {
    return m_pInitialTouchWidget[m_nTouchIndex] == this;
}

// 0x382748. The (x, y, z) world position (INFERENSI) is
// projected with CalcScreenCoors (both checks true, scale
// outputs null, return value ignored — TERAMATI, so a failed
// projection still recentres on the zero-initialised output)
// and the screen rect is recentred on the projected point
// keeping its size. Quirk kept (TERAMATI register order):
// right uses the half-HEIGHT and bottom the half-WIDTH —
// the half extents are swapped on those two edges, so a
// non-square rect changes shape.
void CWidgetRegionPoolBallInHand::SetWidgetValue3(float x, float y,
                                                  float z) {
    poolbih_ext::Vec3 pos{x, y, z};
    poolbih_ext::Vec3 screen{0.0f, 0.0f, 0.0f};
    poolbih_ext::CalcScreenCoors(pos, &screen, nullptr, nullptr,
                                 true, true);

    float halfWidth =
        std::fabs(m_RectScreen.right - m_RectScreen.left) * 0.5f;
    float halfHeight =
        std::fabs(m_RectScreen.top - m_RectScreen.bottom) * 0.5f;
    SetScreenRect(CRect(screen.x - halfWidth, screen.y + halfHeight,
                        screen.x + halfHeight, screen.y - halfWidth));
}
