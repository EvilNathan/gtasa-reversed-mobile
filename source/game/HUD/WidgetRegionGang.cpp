#include "WidgetRegionGang.h"

#include "WidgetReplay.h" // GangWidgetActive at +0xB1 (canonical)

#include <cmath>

// CWidgetRegionGang, reversed from libGTASA.so arm64
// 0x381144..0x3815DC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.
//
// Widget indices (names from the CTouchInterface::WidgetIDs
// DWARF enum in HUD/TouchInterface.h, TERAMATI there; that
// header cannot be included here, see WidgetRegionGang.h):
// 106 WIDGET_GANG_RECRUIT, 107 WIDGET_GANG_IGNORE,
// 108 WIDGET_GANG_FOLLOW, 109 WIDGET_GANG_HOLD_POSITION,
// 110 WIDGET_POSITIVE, 111 WIDGET_NEGATIVE, 159 WIDGET_REPLAY.

namespace gangext {
// CSprite2d::Draw(CRect const&, CRGBA const&) and the static
// CSprite2d::DrawRectXLU(...); neither is declared on the
// minimal CSprite2d in HUD/Widget.h.
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
void DrawRectXLU(CRect const& rect, CRGBA const& c1,
                 CRGBA const& c2, CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d11DrawRectXLUERK5CRectRK5CRGBAS5_S5_S5_");
} // namespace gangext

// 0x381144. Flags 0xC0C, mapping HID_MAPPING_GANG_RECRUIT
// (TERAMATI immediates; the flag bits have no named constants
// in this TU's DWARF, BELUM TERBUKTI what 4/8/1024/2048 mean).
// mTitle starts as the default CRect (TERAMATI inlined ctor)
// and BuildRects immediately overwrites it (tail call).
CWidgetRegionGang::CWidgetRegionGang(
    char const* pszSprite, WidgetPosition const& WidgetPos)
    : CWidgetRegion(pszSprite, WidgetPos, 0xC0C,
                    HID_MAPPING_GANG_RECRUIT) {
    SetTexture(mSpriteOverlay, const_cast<char*>("white"), true);
    SetTexture(mGangTitle, const_cast<char*>("GangBackground"),
               true);
    BuildRects();
}

// 0x3811DC. Two small rects at the top corners of m_RectScreen
// (width 0.4*|width|, inset 0.05*|height|, TERAMATI constants)
// are pushed to the gang buttons alternating left/right
// (106/108/110 left, 107/109/111 right), but only when all six
// widgets exist (TERAMATI: one null skips the whole block,
// including the disable below). If WIDGET_NEGATIVE or
// WIDGET_POSITIVE is enabled (in that order, short-circuit),
// the four gang buttons are disabled (TERAMATI). mTitle is
// then rebuilt unconditionally: left inset by 0.45 of the
// 0.05 height inset, half the width wide, bottom at the
// inset, top 0.22*|height| above that (TERAMATI constants
// and operation order; the fmadd forms are kept as a*b+c).
void CWidgetRegionGang::BuildRects() {
    CRect const& rect = m_RectScreen;
    float cornerWidth = std::fabs(rect.right - rect.left) * 0.4f;
    float inset = std::fabs(rect.top - rect.bottom) * 0.05f;

    CRect leftRect(rect.left + inset, rect.top - inset,
                   cornerWidth + (inset + rect.left),
                   rect.top - (cornerWidth + inset));
    CRect rightRect(rect.right - inset - cornerWidth,
                    rect.top - inset, rect.right - inset,
                    rect.top - (cornerWidth + inset));

    CWidget** widgets = CTouchInterface::m_pWidgets;
    if (widgets[106] && widgets[107] && widgets[108] &&
        widgets[109] && widgets[110] && widgets[111]) {
        widgets[106]->SetScreenRect(leftRect);
        widgets[107]->SetScreenRect(rightRect);
        widgets[108]->SetScreenRect(leftRect);
        widgets[109]->SetScreenRect(rightRect);
        widgets[110]->SetScreenRect(leftRect);
        widgets[111]->SetScreenRect(rightRect);
        if (widgets[111]->GetEnabled() ||
            widgets[110]->GetEnabled()) {
            widgets[106]->SetEnabled(false);
            widgets[107]->SetEnabled(false);
            widgets[108]->SetEnabled(false);
            widgets[109]->SetEnabled(false);
        }
    }

    float titleLeft = inset * 0.45f + rect.left;
    float titleBottom = inset + rect.bottom;
    mTitle = CRect(titleLeft,
                   std::fabs(rect.top - rect.bottom) * 0.22f +
                       titleBottom,
                   std::fabs(rect.right - rect.left) * 0.5f +
                       titleLeft,
                   titleBottom);
}

// 0x38138C. The region enables itself only while at least one
// of the six gang/positive/negative widgets exists and is
// enabled (TERAMATI, short-circuit at the first hit), then
// the region update and alpha management run, the result is
// mirrored into the replay widget's GangWidgetActive with NO
// null check (quirk, TERAMATI: widgets[159] dereferenced
// unchecked), and the rects are rebuilt (tail call).
void CWidgetRegionGang::Update() {
    SetEnabled(false);

    CWidget** widgets = CTouchInterface::m_pWidgets;
    for (int32 i = 106; i <= 111; i++) {
        if (widgets[i] && widgets[i]->GetEnabled()) {
            SetEnabled(true);
            break;
        }
    }

    CWidgetRegion::Update();
    ManageAlpha();
    static_cast<CWidgetReplay*>(widgets[159])->GangWidgetActive =
        m_bEnabled;
    BuildRects();
}

// 0x381444. Nothing at alpha 0 (TERAMATI); the base/region
// Draw is NOT called and there is no texture check (quirks,
// TERAMATI). The screen rect is filled black with a vertical
// alpha gradient (half alpha, half alpha, full, full in
// argument order; which corners those are is INFERENSI from
// DrawRectXLU's vertex order), then the gang title sprite is
// drawn white over mTitle. mSpriteOverlay is never drawn
// here (TERAMATI: only its texture is set, in the ctor).
void CWidgetRegionGang::Draw() {
    if (!m_Color.a)
        return;

    uint8 halfAlpha =
        (uint8)(int32)((float)m_Color.a * 0.5f);
    gangext::DrawRectXLU(m_RectScreen, CRGBA(0, 0, 0, halfAlpha),
                         CRGBA(0, 0, 0, halfAlpha),
                         CRGBA(0, 0, 0, m_Color.a),
                         CRGBA(0, 0, 0, m_Color.a));
    gangext::SpriteDraw(mGangTitle, mTitle,
                        CRGBA(255, 255, 255, m_Color.a));
}
