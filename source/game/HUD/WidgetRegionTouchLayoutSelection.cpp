#include "WidgetRegionTouchLayoutSelection.h"

#include <cmath>

// CWidgetRegionTouchLayoutSelection, reversed from libGTASA.so
// arm64 0x386054..0x3871E8 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace tlsext {
// CSprite2d methods not declared on the minimal CSprite2d in
// HUD/Widget.h (class itself already reversed).
void SpriteDraw(void* sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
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
// Platform clock (double seconds).
double OS_TimeAccurate() asm("_Z15OS_TimeAccuratev");
// RsGlobal: only the screen width field is claimed (TERAMATI:
// int32 width at +0x08).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth; // 0x08
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace tlsext

namespace {
// Inside test TERAMATI: left <= x <= right, bottom <= y <= top
// (CRect top is the maximum y here).
bool Inside(CRect const& r, CVector2D const& p) {
    return p.x >= r.left && p.x <= r.right && p.y >= r.bottom &&
           p.y <= r.top;
}

// Button square of half-size 0.2125 * rectHeight, right edge
// inset 0.04 * rectHeight from the selection rect, centred at
// bottom + centreFrac * rectHeight (TERAMATI in both
// DrawClassicButtons and DrawAdaptedButtons).
CRect ButtonRect(CRect const& sel, float centreFrac) {
    float h = std::fabs(sel.top - sel.bottom);
    float r = h * 0.2125f;
    float right = sel.right - h * 0.04f;
    float cy = sel.bottom + h * centreFrac;
    return CRect(right - 2.0f * r, cy + r, right, cy - r);
}

// Attack button: same square shifted left by one more diameter
// plus another 0.04 * rectHeight inset (TERAMATI).
CRect AttackRect(CRect const& sel) {
    float h = std::fabs(sel.top - sel.bottom);
    float r = h * 0.2125f;
    float right = sel.right - 2.0f * (h * 0.04f) - 2.0f * r;
    float cy = sel.bottom + h * 0.275f;
    return CRect(right - 2.0f * r, cy + r, right, cy - r);
}

// Quirk (TERAMATI): every button sprite is drawn twice with the
// identical rect and colour.
void DrawTwice(CSprite2d& sprite, CRect const& rect, int32 alpha) {
    CRGBA colour(255, 255, 255, (uint8)alpha);
    tlsext::SpriteDraw(&sprite, rect, colour);
    colour = CRGBA(255, 255, 255, (uint8)alpha);
    tlsext::SpriteDraw(&sprite, rect, colour);
}

// Shrink the font scale until the string fits maxWidth. The
// scale is updated in place, so successive calls shrink
// cumulatively (quirk, TERAMATI).
void FitScale(float& scale, char const* key, float maxWidth) {
    float width = tlsext::FontGetStringWidth(
        (uint16*)tlsext::TextGet(tlsext::TheText, key), 1, 0);
    if (width > maxWidth) {
        scale = scale * (maxWidth / width);
        CFont::SetScale(scale);
    }
}

void PrintAt(float x, float y, char const* key) {
    CFont::PrintString(
        x, y, (uint16*)tlsext::TextGet(tlsext::TheText, key));
    tlsext::FontRenderFontBuffer();
}
} // namespace

// 0x386054. Base flags 0, mapping HID_MAPPING_UNKNOWN (TERAMATI
// immediates). m_fFadeRate = 1024.0f (TERAMATI bit pattern
// 0x44800000). Selection starts at -1/-1.
CWidgetRegionTouchLayoutSelection::
    CWidgetRegionTouchLayoutSelection(
        char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 0, HID_MAPPING_UNKNOWN),
      m_nCurrentSelection(-1),
      m_nInitialSelection(-1) {
    m_fFadeRate = 1024.0f;
    SetTexture(mSpriteOverlay, const_cast<char*>("white"), true);
    SetTexture(mSpriteAttack, const_cast<char*>("punch"), true);
    SetTexture(mSpriteCrouch, const_cast<char*>("hud_crouch"),
               true);
    SetTexture(mSpriteSprint, const_cast<char*>("sprint"), true);
    SetTexture(mSpriteSprintRim, const_cast<char*>("hud_circle"),
               true);
    SetTexture(mSpriteRunningMan, const_cast<char*>("sprint"),
               true);
    SetTexture(mSpriteRunningManBack,
               const_cast<char*>("CornerGradient"), true);
    BuildRects(); // inlined in the original
}

// 0x3870FC (D2) / 0x387168 (D0): destroys the seven sprites in
// reverse declaration order, then ~CWidget directly
// (CWidgetRegion dtor inline-empty).
CWidgetRegionTouchLayoutSelection::
    ~CWidgetRegionTouchLayoutSelection() {}

// 0x386240. Splits m_RectScreen vertically: title bottom 15%,
// classic 15%..56.25%, advanced 56.25%..100% (TERAMATI factors
// 0.15 / 0.5625; height is fabs(top - bottom) from bottom).
void CWidgetRegionTouchLayoutSelection::BuildRects() {
    float h = std::fabs(m_RectScreen.top - m_RectScreen.bottom);
    float y0 = m_RectScreen.bottom;
    float y1 = y0 + h * 0.15f;
    float y2 = y0 + h * 0.5625f;
    float y3 = y0 + h;
    mTitle = CRect(m_RectScreen.left, y1, m_RectScreen.right, y0);
    mClassicSelection =
        CRect(m_RectScreen.left, y2, m_RectScreen.right, y1);
    mAdvancedSelection =
        CRect(m_RectScreen.left, y3, m_RectScreen.right, y2);
}

// 0x3862AC
void CWidgetRegionTouchLayoutSelection::Draw() {
    if (!m_Color.a)
        return;
    float alphaFrac = (float)m_Color.a / 255.0f;
    int32 alpha150 = (int32)(alphaFrac * 150.0f);
    int32 alpha255 = (int32)(alphaFrac * 255.0f);

    // Gradient panels: top corners alpha150, bottom alpha255
    // (TERAMATI argument order c1..c4).
    CRGBA top(0, 0, 0, (uint8)alpha150);
    CRGBA bottom(0, 0, 0, (uint8)alpha255);
    tlsext::DrawRectXLU(mTitle, top, top, bottom, bottom);
    tlsext::DrawRectXLU(mClassicSelection, top, top, bottom,
                        bottom);
    tlsext::DrawRectXLU(mAdvancedSelection, top, top, bottom,
                        bottom);

    CFont::SetBackground(0, 0);
    float screenWidth = (float)tlsext::RsGlobal.maximumWidth;
    CFont::SetWrapx(screenWidth);
    // Quirk (TERAMATI): (width / 640) * 640, i.e. width.
    CFont::SetCentreSize((screenWidth / 640.0f) * 640.0f);
    CFont::SetProportional(1);
    CFont::SetColor(CRGBA(255, 255, 255, (uint8)alpha255));
    CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)alpha255));
    CFont::SetEdge(1);
    CFont::SetFontStyle(3);

    float titleH = std::fabs(mTitle.top - mTitle.bottom);
    float scale = titleH * 0.02125f;
    CFont::SetScale(scale);
    float rectW =
        std::fabs(m_RectScreen.right - m_RectScreen.left);
    float maxWidth = rectW * 0.66f;
    FitScale(scale, "TOU_HEA", maxWidth);
    FitScale(scale, "TOU_C", maxWidth);
    FitScale(scale, "TOU_A", maxWidth);

    CFont::SetOrientation(0);
    PrintAt((mTitle.left + mTitle.right) * 0.5f,
            (mTitle.top + mTitle.bottom) * 0.5f -
                0.5f * tlsext::FontGetHeight(false),
            "TOU_HEA");

    CFont::SetOrientation(1);
    PrintAt(mClassicSelection.left +
                std::fabs(mClassicSelection.right -
                          mClassicSelection.left) *
                    0.05f,
            mClassicSelection.bottom +
                std::fabs(mClassicSelection.top -
                          mClassicSelection.bottom) *
                    0.1f,
            "TOU_C");
    PrintAt(mAdvancedSelection.left +
                std::fabs(mAdvancedSelection.right -
                          mAdvancedSelection.left) *
                    0.05f,
            mAdvancedSelection.bottom +
                std::fabs(mAdvancedSelection.top -
                          mAdvancedSelection.bottom) *
                    0.1f,
            "TOU_A");

    CFont::SetFontStyle(1);
    scale = titleH * 0.019f;
    CFont::SetScale(scale);
    maxWidth = rectW * 0.625f * 3.0f;
    FitScale(scale, "TOU_CLA", maxWidth);
    FitScale(scale, "TOU_ADV", maxWidth);
    CFont::SetWrapx(m_RectScreen.left + rectW * 0.675f);
    PrintAt(mClassicSelection.left +
                std::fabs(mClassicSelection.right -
                          mClassicSelection.left) *
                    0.05f,
            mClassicSelection.bottom +
                std::fabs(mClassicSelection.top -
                          mClassicSelection.bottom) *
                    0.35f,
            "TOU_CLA");
    PrintAt(mAdvancedSelection.left +
                std::fabs(mAdvancedSelection.right -
                          mAdvancedSelection.left) *
                    0.05f,
            mAdvancedSelection.bottom +
                std::fabs(mAdvancedSelection.top -
                          mAdvancedSelection.bottom) *
                    0.35f,
            "TOU_ADV");

    DrawClassicButtons();
    DrawAdaptedButtons();

    // Selection overlay at 75/255 of the widget alpha (TERAMATI);
    // any selection other than 0/1 draws nothing.
    int32 overlayAlpha = (int32)(alphaFrac * 75.0f);
    if (m_nCurrentSelection == 0) {
        CRGBA colour(255, 255, 255, (uint8)overlayAlpha);
        tlsext::SpriteDraw(&mSpriteOverlay, mClassicSelection,
                           colour);
    } else if (m_nCurrentSelection == 1) {
        CRGBA colour(255, 255, 255, (uint8)overlayAlpha);
        tlsext::SpriteDraw(&mSpriteOverlay, mAdvancedSelection,
                           colour);
    }
}

// 0x386900. No alpha==0 early-out here (TERAMATI); alpha goes
// through a /255 *255 round trip (quirk, TERAMATI).
void CWidgetRegionTouchLayoutSelection::DrawClassicButtons() {
    int32 alpha = (int32)(((float)m_Color.a / 255.0f) * 255.0f);
    DrawTwice(mSpriteCrouch, ButtonRect(mClassicSelection, 0.275f),
              alpha);
    DrawTwice(mSpriteAttack, AttackRect(mClassicSelection), alpha);
    CRect sprint = ButtonRect(mClassicSelection, 0.75f);
    DrawTwice(mSpriteSprintRim, sprint, alpha);
    DrawTwice(mSpriteSprint, sprint, alpha);
}

// 0x386B60. Same alpha round trip; the running-man back plate
// is drawn once at 100/255 alpha (TERAMATI).
void CWidgetRegionTouchLayoutSelection::DrawAdaptedButtons() {
    float alphaFrac = (float)m_Color.a / 255.0f;
    int32 alpha = (int32)(alphaFrac * 255.0f);
    DrawTwice(mSpriteAttack, AttackRect(mAdvancedSelection),
              alpha);

    float h =
        std::fabs(mAdvancedSelection.top - mAdvancedSelection.bottom);
    float r = h * 0.2125f;
    float right = mAdvancedSelection.right - h * 0.04f;
    float cy = mAdvancedSelection.bottom + h * 0.75f;
    CRect man(right - 3.0f * r, cy + 1.5f * r, right,
              cy - 1.5f * r);
    DrawTwice(mSpriteRunningMan, man, alpha);

    CRect back(mAdvancedSelection.right - h * 0.75f,
               mAdvancedSelection.top, mAdvancedSelection.right,
               mAdvancedSelection.top - h * 0.75f);
    CRGBA colour(255, 255, 255, (uint8)(int32)(alphaFrac * 100.0f));
    tlsext::SpriteDraw(&mSpriteRunningManBack, back, colour);
}

// 0x386D58. Quirk (TERAMATI): GetTouchPosition is fetched again
// for the advanced test instead of reusing the first result.
void CWidgetRegionTouchLayoutSelection::OnInitialTouch() {
    CVector2D pos =
        CTouchInterface::GetTouchPosition(m_nTouchIndex);
    if (Inside(mClassicSelection, pos)) {
        m_nInitialSelection = 0;
        return;
    }
    pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
    m_nInitialSelection = Inside(mAdvancedSelection, pos) ? 1 : -1;
}

// 0x3870B0
bool CWidgetRegionTouchLayoutSelection::IsReleased(
    CVector2D* coords) {
    if (CWidget::IsReleased(coords))
        return true;
    return CHID::Implements(HID_MAPPING_ACCEPT) &&
           CHID::IsReleased(HID_MAPPING_ACCEPT);
}

// 0x386DFC
void CWidgetRegionTouchLayoutSelection::Update() {
    BuildRects(); // inlined in the original
    ManageAlpha();
    CWidgetRegion::Update();
    if (!m_bEnabled)
        return;

    if (m_pInitialTouchWidget[m_nTouchIndex] == this) {
        if (IsTouched(nullptr)) {
            // Touch selection follows the initial selection's
            // panel only (TERAMATI control flow).
            if (m_nInitialSelection == 0) {
                CVector2D pos = CTouchInterface::GetTouchPosition(
                    m_nTouchIndex);
                m_nCurrentSelection =
                    Inside(mClassicSelection, pos) ? 0 : -1;
            } else if (m_nInitialSelection == 1) {
                CVector2D pos = CTouchInterface::GetTouchPosition(
                    m_nTouchIndex);
                m_nCurrentSelection =
                    Inside(mAdvancedSelection, pos) ? 1 : -1;
            } else {
                m_nCurrentSelection = -1;
            }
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
        static float fLastAnalogtime; // 0x8EA1FC
        if (CHID::IsReleased(HID_MAPPING_MENU_UP) ||
            (tlsext::OS_TimeAccurate() - (double)fLastAnalogtime >
                 0.25 &&
             tlsext::HIDIsPressedNegative(
                 HID_MAPPING_PED_MOVE_Y))) {
            m_nCurrentSelection--;
            fLastAnalogtime = (float)tlsext::OS_TimeAccurate();
            if (m_nCurrentSelection < 0)
                m_nCurrentSelection = 1;
        }
        if (CHID::IsReleased(HID_MAPPING_MENU_DOWN) ||
            (tlsext::OS_TimeAccurate() - (double)fLastAnalogtime >
                 0.25 &&
             tlsext::HIDIsPressedPositive(
                 HID_MAPPING_PED_MOVE_Y))) {
            m_nCurrentSelection++;
            fLastAnalogtime = (float)tlsext::OS_TimeAccurate();
            if (m_nCurrentSelection >= 2)
                m_nCurrentSelection = 0;
        }
    }
}
