#include "WidgetRegionSteeringSelection.h"

#include <cmath>

// CWidgetRegionSteeringSelection, reversed from libGTASA.so
// arm64 0x384804..0x385EAC (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device. Quirks of the
// original are kept and noted inline.

namespace stext {
// CSprite2d methods not declared on the minimal CSprite2d in
// HUD/Widget.h (class itself already reversed).
void SpriteDraw(void* sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
void SpriteDrawRotated(void* sprite, CRect& rect, float angle,
                       CRGBA const& colour)
    asm("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA");
void DrawRectXLU(CRect const& rect, CRGBA const& c1,
                 CRGBA const& c2, CRGBA const& c3,
                 CRGBA const& c4)
    asm("_ZN9CSprite2d11DrawRectXLUERK5CRectRK5CRGBAS5_S5_S5_");
// CFont methods not declared on the minimal CFont in
// HUD/Widget.h (class itself already reversed).
float FontGetStringWidth(uint16* str, uint8 wholeString,
                         uint8 includeColorCodes)
    asm("_ZN5CFont14GetStringWidthEPthh");
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");
int16 FontGetNumberLines(float x, float y, uint16* str)
    asm("_ZN5CFont14GetNumberLinesEffPt");
void FontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
// CHID methods not declared on the minimal CHID in HUD/Widget.h
// (class itself already reversed).
bool HIDIsPressedPositive(HIDMapping mapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
bool HIDIsPressedNegative(HIDMapping mapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
// CText / TheText: not reversed yet, only what Draw calls.
void* TextGet(void* text, char const* key)
    asm("_ZN5CText3GetEPKc");
extern char TheText[] asm("TheText");
// Platform clock (double seconds) and keyboard state
// (OSKeyboardKey enum passed as int; only key 0 is used here).
double OS_TimeAccurate() asm("_Z15OS_TimeAccuratev");
bool LIB_KeyboardState(int32 key)
    asm("_Z17LIB_KeyboardState13OSKeyboardKey");
// RsGlobal: only the screen width field is claimed (TERAMATI:
// int32 width at +0x08).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth; // 0x08
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace stext

namespace {
// Inside test TERAMATI: left <= x <= right, bottom <= y <= top
// (CRect top is the maximum y here).
bool Inside(CRect const& r, CVector2D const& p) {
    return p.x >= r.left && p.x <= r.right && p.y >= r.bottom &&
           p.y <= r.top;
}

// Quirk (TERAMATI): button/circle/nub sprites are drawn twice
// with the identical rect and colour.
void DrawTwice(CSprite2d& sprite, CRect const& rect, int32 alpha) {
    CRGBA colour(255, 255, 255, (uint8)alpha);
    stext::SpriteDraw(&sprite, rect, colour);
    colour = CRGBA(255, 255, 255, (uint8)alpha);
    stext::SpriteDraw(&sprite, rect, colour);
}

// Shrink the font scale until the string fits maxWidth. For
// STR_HEA/STR_TXT/STR_F the shrunk scale is NOT stored back
// (quirk, TERAMATI); for STR_A/STR_B it is, so those two shrink
// cumulatively.
void FitScale(float& scale, char const* key, float maxWidth,
              bool storeBack) {
    float width = stext::FontGetStringWidth(
        (uint16*)stext::TextGet(stext::TheText, key), 1, 0);
    if (width > maxWidth) {
        float shrunk = scale * (maxWidth / width);
        if (storeBack)
            scale = shrunk;
        CFont::SetScale(shrunk);
    }
}

void PrintAt(float x, float y, char const* key) {
    CFont::PrintString(
        x, y, (uint16*)stext::TextGet(stext::TheText, key));
    stext::FontRenderFontBuffer();
}
} // namespace

// 0x384804. Base flags WIDGET_FLAG_ALT_INPUT_BACK (8192),
// mapping HID_MAPPING_UNKNOWN (TERAMATI immediates); unlike the
// touch-layout sibling, m_fFadeRate is left at the base value.
// Selection starts at -1/-1.
CWidgetRegionSteeringSelection::CWidgetRegionSteeringSelection(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos,
                    (int32)WIDGET_FLAG_ALT_INPUT_BACK,
                    HID_MAPPING_UNKNOWN),
      m_nCurrentSelection(-1),
      m_nInitialSelection(-1) {
    SetTexture(mSpriteOverlay, const_cast<char*>("white"), true);
    SetTexture(mSpriteNub, const_cast<char*>("hud_analognub"),
               true);
    SetTexture(mSpriteCircle, const_cast<char*>("hud_circle"),
               true);
    SetTexture(mSpriteLeft, const_cast<char*>("hud_left"), true);
    SetTexture(mSpriteRight, const_cast<char*>("hud_right"),
               true);
    SetTexture(mSpriteArrow, const_cast<char*>("Arrow"), true);
    BuildRects(); // inlined in the original
}

// 0x385DD4 (D2) / 0x385E38 (D0): destroys the six sprites in
// reverse declaration order, then ~CWidget directly
// (CWidgetRegion dtor inline-empty).
CWidgetRegionSteeringSelection::
    ~CWidgetRegionSteeringSelection() {}

// 0x384A44. Splits m_RectScreen vertically from the bottom:
// title 17.5%, info 10%, analog 27.5%, digital 22.5%, flick
// 22.5% of (height - 4), with a 1px gap between panels
// (TERAMATI factors; height is fabs(top - bottom)).
void CWidgetRegionSteeringSelection::BuildRects() {
    float h = std::fabs(m_RectScreen.top - m_RectScreen.bottom) -
              4.0f;
    float left = m_RectScreen.left;
    float right = m_RectScreen.right;
    mTitle = CRect(left, m_RectScreen.bottom + h * 0.175f, right,
                   m_RectScreen.bottom);
    mInfo = CRect(left, mTitle.top + 1.0f + h * 0.1f, right,
                  mTitle.top + 1.0f);
    mAnalogSelection = CRect(left, mInfo.top + 1.0f + h * 0.275f,
                             right, mInfo.top + 1.0f);
    mDigitalSelection =
        CRect(left, mAnalogSelection.top + 1.0f + h * 0.225f,
              right, mAnalogSelection.top + 1.0f);
    mFlickSelection =
        CRect(left, mDigitalSelection.top + 1.0f + h * 0.225f,
              right, mDigitalSelection.top + 1.0f);
}

// 0x384B04
void CWidgetRegionSteeringSelection::Draw() {
    if (!m_Color.a)
        return;
    float inset =
        std::fabs(m_RectScreen.right - m_RectScreen.left) *
        0.035f;
    float alphaFrac = (float)m_Color.a / 255.0f;
    int32 alpha150 = (int32)(alphaFrac * 150.0f);
    int32 alpha255 = (int32)(alphaFrac * 255.0f);

    // Gradient panels: top corners alpha150, bottom alpha255
    // (TERAMATI argument order c1..c4).
    CRGBA top(0, 0, 0, (uint8)alpha150);
    CRGBA bottom(0, 0, 0, (uint8)alpha255);
    stext::DrawRectXLU(mTitle, top, top, bottom, bottom);
    stext::DrawRectXLU(mInfo, top, top, bottom, bottom);
    stext::DrawRectXLU(mAnalogSelection, top, top, bottom,
                       bottom);
    stext::DrawRectXLU(mDigitalSelection, top, top, bottom,
                       bottom);
    stext::DrawRectXLU(mFlickSelection, top, top, bottom,
                       bottom);

    CFont::SetBackground(0, 0);
    float screenWidth = (float)stext::RsGlobal.maximumWidth;
    CFont::SetWrapx(screenWidth);
    // Quirk (TERAMATI): (width / 640) * 640, i.e. width.
    CFont::SetCentreSize((screenWidth / 640.0f) * 640.0f);
    CFont::SetProportional(1);
    CFont::SetColor(CRGBA(255, 255, 255, (uint8)alpha255));
    CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)alpha255));
    CFont::SetEdge(1);
    CFont::SetOrientation(1);

    float titleH = std::fabs(mTitle.top - mTitle.bottom);
    float rectW =
        std::fabs(m_RectScreen.right - m_RectScreen.left);

    // Title (font style 0), centred vertically in mTitle.
    CFont::SetFontStyle(0);
    float scale = titleH * 0.0265f;
    CFont::SetScale(scale);
    FitScale(scale, "STR_HEA", rectW - 2.0f * inset, false);
    PrintAt(mTitle.left + inset,
            (mTitle.top + mTitle.bottom) * 0.5f -
                0.5f * stext::FontGetHeight(false),
            "STR_HEA");

    // Info text (font style 1), centred vertically in mInfo.
    CFont::SetFontStyle(1);
    scale = titleH * 0.015f;
    CFont::SetScale(scale);
    FitScale(scale, "STR_TXT", rectW - 2.0f * inset, false);
    PrintAt(mInfo.left + inset,
            (mInfo.top + mInfo.bottom) * 0.5f -
                0.5f * stext::FontGetHeight(false),
            "STR_TXT");

    // Panel labels (font style 2) at 10% of each panel height.
    CFont::SetFontStyle(2);
    scale = titleH * 0.0165f;
    CFont::SetScale(scale);
    float maxWidth = rectW * 0.62f;
    FitScale(scale, "STR_A", maxWidth, true);
    FitScale(scale, "STR_B", maxWidth, true);
    FitScale(scale, "STR_F", maxWidth, false);
    PrintAt(mAnalogSelection.left + inset,
            mAnalogSelection.bottom +
                std::fabs(mAnalogSelection.top -
                          mAnalogSelection.bottom) *
                    0.1f,
            "STR_A");
    PrintAt(mDigitalSelection.left + inset,
            mDigitalSelection.bottom +
                std::fabs(mDigitalSelection.top -
                          mDigitalSelection.bottom) *
                    0.1f,
            "STR_B");
    PrintAt(mFlickSelection.left + inset,
            mFlickSelection.bottom +
                std::fabs(mFlickSelection.top -
                          mFlickSelection.bottom) *
                    0.1f,
            "STR_F");

    // Descriptions (font style 1). Quirk (TERAMATI): all three
    // shrink loops measure the text at the DIGITAL panel
    // position (35% of its height) against 57.5% of the digital
    // panel height, shrinking the shared scale by 0.98 per
    // iteration, even though STR_ANA/STR_FLI print in the
    // analog/flick panels.
    CFont::SetFontStyle(1);
    float digitalH =
        std::fabs(mDigitalSelection.top - mDigitalSelection.bottom);
    scale = digitalH * 0.05f * 0.65f * 0.25f;
    CFont::SetScale(scale);
    CFont::SetWrapx(m_RectScreen.left + rectW * 0.65f);
    const char* descKeys[3] = {"STR_ANA", "STR_BUT", "STR_FLI"};
    for (int i = 0; i < 3; i++) {
        for (;;) {
            // Panel fields are reloaded every iteration in the
            // original (TERAMATI).
            float h = std::fabs(mDigitalSelection.top -
                                mDigitalSelection.bottom);
            int16 lines = stext::FontGetNumberLines(
                mDigitalSelection.left + inset,
                mDigitalSelection.bottom + h * 0.35f,
                (uint16*)stext::TextGet(stext::TheText,
                                        descKeys[i]));
            float total =
                stext::FontGetHeight(false) * (float)lines;
            if (!(total >= h * 0.575f))
                break;
            scale *= 0.98f;
            CFont::SetScale(scale);
        }
    }
    CFont::SetColor(CRGBA(128, 128, 128, (uint8)alpha255));
    PrintAt(mAnalogSelection.left + inset,
            mAnalogSelection.bottom +
                std::fabs(mAnalogSelection.top -
                          mAnalogSelection.bottom) *
                    0.395f,
            "STR_ANA");
    PrintAt(mDigitalSelection.left + inset,
            mDigitalSelection.bottom + digitalH * 0.395f,
            "STR_BUT");
    PrintAt(mFlickSelection.left + inset,
            mFlickSelection.bottom +
                std::fabs(mFlickSelection.top -
                          mFlickSelection.bottom) *
                    0.395f,
            "STR_FLI");

    DrawButtons();

    // Selection overlay at 75/255 of the widget alpha (TERAMATI);
    // any selection other than 0/1/2 draws nothing.
    int32 overlayAlpha = (int32)(alphaFrac * 75.0f);
    CRGBA colour(255, 255, 255, (uint8)overlayAlpha);
    if (m_nCurrentSelection == 0)
        stext::SpriteDraw(&mSpriteOverlay, mAnalogSelection,
                          colour);
    else if (m_nCurrentSelection == 1)
        stext::SpriteDraw(&mSpriteOverlay, mDigitalSelection,
                          colour);
    else if (m_nCurrentSelection == 2)
        stext::SpriteDraw(&mSpriteOverlay, mFlickSelection,
                          colour);
}

// 0x385564. No alpha==0 early-out here (TERAMATI); alpha goes
// through a /255 *255 round trip (quirk, TERAMATI).
void CWidgetRegionSteeringSelection::DrawButtons() {
    int32 alpha = (int32)(((float)m_Color.a / 255.0f) * 255.0f);
    float digitalH =
        std::fabs(mDigitalSelection.top - mDigitalSelection.bottom);
    float digitalW = std::fabs(mDigitalSelection.right -
                               mDigitalSelection.left);
    float r = digitalH * 0.325f;      // button half-size
    float inset = digitalW * 0.035f;  // right-edge inset unit
    float cy =
        (mDigitalSelection.top + mDigitalSelection.bottom) * 0.5f;

    // Right button, then left button one diameter further left
    // (with an extra half-inset gap, TERAMATI).
    float rightEdge = mDigitalSelection.right - inset;
    CRect rightBtn(rightEdge - 2.0f * r, cy + r, rightEdge,
                   cy - r);
    DrawTwice(mSpriteRight, rightBtn, alpha);
    float leftEdge = mDigitalSelection.right - 1.5f * inset;
    CRect leftBtn(leftEdge - 4.0f * r, cy + r,
                  leftEdge - 2.0f * r, cy - r);
    DrawTwice(mSpriteLeft, leftBtn, alpha);

    // Flick arrows above the two buttons; the left one is
    // rotated by 3.14f (sic, not pi; TERAMATI).
    float arrowHalf = digitalH * 0.26f;
    float flickCy =
        (mFlickSelection.top + mFlickSelection.bottom) * 0.5f;
    float cxRight = (rightBtn.left + rightBtn.right) * 0.5f;
    CRect arrowRight(cxRight - arrowHalf, flickCy + arrowHalf,
                     cxRight + arrowHalf, flickCy - arrowHalf);
    {
        CRGBA colour(255, 255, 255, (uint8)alpha);
        stext::SpriteDrawRotated(&mSpriteArrow, arrowRight, 0.0f,
                                 colour);
    }
    float cxLeft = (leftBtn.left + leftBtn.right) * 0.5f;
    CRect arrowLeft(cxLeft - arrowHalf, flickCy + arrowHalf,
                    cxLeft + arrowHalf, flickCy - arrowHalf);
    {
        CRGBA colour(255, 255, 255, (uint8)alpha);
        stext::SpriteDrawRotated(&mSpriteArrow, arrowLeft, 3.14f,
                                 colour);
    }

    // Analog circle centred between the two arrow centres
    // horizontally and in the analog panel vertically.
    float analogH =
        std::fabs(mAnalogSelection.top - mAnalogSelection.bottom);
    float circleR = analogH * 0.4125f;
    float cx = (cxRight + cxLeft) * 0.5f;
    float analogCy =
        (mAnalogSelection.top + mAnalogSelection.bottom) * 0.5f;
    CRect circle(cx - circleR, analogCy + circleR, cx + circleR,
                 analogCy - circleR);
    DrawTwice(mSpriteCircle, circle, alpha);

    // Nub offset to 35% across/up the circle rect (TERAMATI).
    float nubHalf = analogH * 0.15f;
    float nubCx =
        circle.left + std::fabs(circle.right - circle.left) * 0.35f;
    float nubCy = circle.bottom +
                  std::fabs(circle.top - circle.bottom) * 0.35f;
    CRect nub(nubCx - nubHalf, nubCy + nubHalf, nubCx + nubHalf,
              nubCy - nubHalf);
    DrawTwice(mSpriteNub, nub, alpha);
}

// 0x385938. Quirk (TERAMATI): GetTouchPosition is fetched again
// for each panel test instead of reusing the first result.
void CWidgetRegionSteeringSelection::OnInitialTouch() {
    CVector2D pos =
        CTouchInterface::GetTouchPosition(m_nTouchIndex);
    if (Inside(mAnalogSelection, pos)) {
        m_nInitialSelection = 0;
        return;
    }
    pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
    if (Inside(mDigitalSelection, pos)) {
        m_nInitialSelection = 1;
        return;
    }
    pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
    m_nInitialSelection = Inside(mFlickSelection, pos) ? 2 : -1;
}

// 0x385D70. Quirk (TERAMATI): if LIB_KeyboardState(0) is false
// the current selection is forced to 0 before anything else.
bool CWidgetRegionSteeringSelection::IsReleased(
    CVector2D* coords) {
    if (!stext::LIB_KeyboardState(0))
        m_nCurrentSelection = 0;
    if (CWidget::IsReleased(coords))
        return true;
    return CHID::Implements(HID_MAPPING_ACCEPT) &&
           CHID::IsReleased(HID_MAPPING_ACCEPT);
}

// 0x385A1C
void CWidgetRegionSteeringSelection::Update() {
    BuildRects(); // inlined in the original
    ManageAlpha();
    CWidgetRegion::Update();
    if (!m_bEnabled)
        return;

    if (m_pInitialTouchWidget[m_nTouchIndex] == this) {
        if (IsTouched(nullptr)) {
            // Touch selection follows the initial selection's
            // panel only (TERAMATI control flow).
            int32 selection = -1;
            if (m_nInitialSelection == 0) {
                CVector2D pos = CTouchInterface::GetTouchPosition(
                    m_nTouchIndex);
                if (Inside(mAnalogSelection, pos))
                    selection = 0;
            } else if (m_nInitialSelection == 1) {
                CVector2D pos = CTouchInterface::GetTouchPosition(
                    m_nTouchIndex);
                if (Inside(mDigitalSelection, pos))
                    selection = 1;
            } else if (m_nInitialSelection == 2) {
                CVector2D pos = CTouchInterface::GetTouchPosition(
                    m_nTouchIndex);
                if (Inside(mFlickSelection, pos))
                    selection = 2;
            }
            m_nCurrentSelection = selection;
        } else if (!IsReleased(nullptr)) {
            m_nCurrentSelection = -1;
        }
        // Released: keep the current selection (TERAMATI).
    }

    if (CHID::Implements(HID_MAPPING_MENU_UP) ||
        CHID::Implements(HID_MAPPING_MENU_DOWN) ||
        CHID::Implements(HID_MAPPING_PED_MOVE_Y)) {
        if (CHID::Replaces(HID_MAPPING_MENU_UP) ||
            CHID::Replaces(HID_MAPPING_MENU_DOWN) ||
            CHID::Replaces(HID_MAPPING_PED_MOVE_Y)) {
            // Quirk (TERAMATI): clamp via float fmax.
            m_nCurrentSelection = (int32)std::fmax(
                (float)m_nCurrentSelection, 0.0f);
        }
        static float fLastAnalogtime; // 0x8EA1F8
        if (CHID::IsReleased(HID_MAPPING_MENU_UP) ||
            (stext::OS_TimeAccurate() - (double)fLastAnalogtime >
                 0.25 &&
             stext::HIDIsPressedNegative(
                 HID_MAPPING_PED_MOVE_Y))) {
            m_nCurrentSelection--;
            fLastAnalogtime = (float)stext::OS_TimeAccurate();
            if (m_nCurrentSelection < 0)
                m_nCurrentSelection = 2;
        }
        if (CHID::IsReleased(HID_MAPPING_MENU_DOWN) ||
            (stext::OS_TimeAccurate() - (double)fLastAnalogtime >
                 0.25 &&
             stext::HIDIsPressedPositive(
                 HID_MAPPING_PED_MOVE_Y))) {
            m_nCurrentSelection++;
            fLastAnalogtime = (float)stext::OS_TimeAccurate();
            if (m_nCurrentSelection >= 3)
                m_nCurrentSelection = 0;
        }
    }
}
