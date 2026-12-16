#include "WidgetButtonAnimatedArcade.h"

// CWidgetButtonAnimatedArcade, reversed from libGTASA.so
// arm64 0x3742D8..0x37444C (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device. Quirks of the
// original are kept and noted inline. The destructor is
// inline in the header, as in the original (weak D0 only).

// 0x3742D8. Pure forwarding ctor: every argument goes to
// CWidgetButtonAnimated unchanged (TERAMATI); the only other
// effect is this class's vptr, installed by the compiler.
CWidgetButtonAnimatedArcade::CWidgetButtonAnimatedArcade(
    char const* textureName, char const* textureNameDepressed,
    WidgetPosition const& pos, uint32 buttonFlags,
    uint32 widgetFlags, char const* text, HIDMapping mapping)
    : CWidgetButtonAnimated(textureName, textureNameDepressed,
                            pos, buttonFlags, widgetFlags, text,
                            mapping) {}

// 0x374308. Exactly 0/1/2/3 recolours the button green /
// yellow / red / black by force-setting both the normal
// sprite (m_Sprite, +0x10) to the "Released" texture and the
// depressed sprite (m_SpriteDepressed, +0xD8) to the
// "Pressed" one, in that order (TERAMATI). The four tests
// are independent ifs, not else-if (TERAMATI), so any other
// value — including NaN — changes nothing, and -0.0f counts
// as 0. Quirk kept: unlike the base override, this never
// touches BUTTON_FLAG_IS_STUCK_DOWN (TERAMATI), so
// GetWidgetValue still reports the base's stuck state, not
// the colour.
void CWidgetButtonAnimatedArcade::SetWidgetValue(float value) {
    if (value == 0.0f) {
        SetTexture(m_Sprite,
                   const_cast<char*>("ArcadeGreenReleased"),
                   true);
        SetTexture(m_SpriteDepressed,
                   const_cast<char*>("ArcadeGreenPressed"), true);
    }
    if (value == 1.0f) {
        SetTexture(m_Sprite,
                   const_cast<char*>("ArcadeYellowReleased"),
                   true);
        SetTexture(m_SpriteDepressed,
                   const_cast<char*>("ArcadeYellowPressed"),
                   true);
    }
    if (value == 2.0f) {
        SetTexture(m_Sprite,
                   const_cast<char*>("ArcadeRedReleased"), true);
        SetTexture(m_SpriteDepressed,
                   const_cast<char*>("ArcadeRedPressed"), true);
    }
    if (value == 3.0f) {
        SetTexture(m_Sprite,
                   const_cast<char*>("ArcadeBlackReleased"),
                   true);
        SetTexture(m_SpriteDepressed,
                   const_cast<char*>("ArcadeBlackPressed"), true);
    }
}
