#include "WidgetList.h"

#include "../Core/Pad.h" // CPad::GetPad, NewMouseControllerState

#include <cmath>
#include <cstdlib>
#include <cstring>

// CWidgetList, reversed from libGTASA.so arm64
// 0x379390..0x37AC04 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
int32 HIDGetInputType() asm("_ZN4CHID12GetInputTypeEv"); // 0x3472C8
bool HIDIsPressedPositive(HIDMapping mapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping"); // 0x3469C0
bool HIDIsPressedNegative(HIDMapping mapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping"); // 0x346A0C
bool LIB_KeyboardPressed(int32 key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey"); // 0x327114
bool IsCheatMenuOpen() asm("_Z15IsCheatMenuOpenv"); // 0x3C1240
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh"); // 0x6CE760
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
extern char TheText asm("TheText"); // 0xCA0888
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc"); // 0x66DB9C

// RsGlobal (0xC9B320): only the screen size fields are claimed.
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

namespace {
// Row colour with the widget alpha and the edge fade applied, as
// in Draw (TERAMATI: truncating float->int, no clamping).
CRGBA Faded(CRGBA const& colour, float fade, uint8 widgetAlpha) {
    return CRGBA(colour.r, colour.g, colour.b,
                 (uint8)(int32)(fade * colour.a *
                                (widgetAlpha / 255.0f)));
}
} // namespace

// 0x379390. Note: no C1 alias symbol exists in the binary, and
// m_fTextScale is left uninitialised (quirk, TERAMATI).
CWidgetList::CWidgetList(char const* textureName,
                         WidgetPosition const& pos,
                         char const** entries, int32 numEntries,
                         bool alphabetize, bool localize,
                         bool showNumbers)
    : CWidget(textureName, pos, 0, HID_MAPPING_UNKNOWN),
      m_ColorBorder(255, 255, 255, 255),
      m_ColorSelectedItemLeft(192, 192, 192, 192),
      m_ColorSelectedItemRight(192, 192, 192, 192),
      m_ColorEvenItem(255, 0, 0, 192),
      m_ColorOddItem(192, 0, 0, 192),
      m_ColorEquippedItem(192, 192, 0, 255) { // TERAMATI 0x3798AC; r8 @0x12105 orig=c0
    // m_ItemData[256] default-constructed, m_RectClient and
    // m_RectScissor hold the CRect defaults (TERAMATI).
    m_nEntries = (int32)std::fmin((float)numEntries, 256.0f);
    m_bLocalize = localize;
    m_bAlwaysHasSelection = false;
    m_bScrolling = false;
    m_bShowNumbers = showNumbers;
    m_fLastPressTime = 0.0f;
    m_fLastTouchPositionY = 0.0f;
    if (alphabetize) {
        Alphebetize(entries, numEntries);
    } else {
        for (int32 i = 0; i < m_nEntries; i++)
            m_ItemData[i] =
                ItemData(entries[i], "0", CRect(0.0f, 1.0f, 1.0f, 0.0f),
                         CRGBA(255, 255, 255, 255), false);
    }
    m_fRowHeight = ext::RsGlobal.maximumHeight / 448.0f * 15.0f;
    m_fScroll = 0.0f;
    m_fScrollVelocity = 0.0f;
    m_nSelectedItem = -1;
    m_nEquippedItem = -1;
}

// 0x37AB34 (item sprites destruct in reverse, then the base).
CWidgetList::~CWidgetList() {}

// 0x379930 (sic). Quirk: numEntries strings are copied into a
// fixed 256x128 stack buffer and m_nEntries names copied back,
// with no check that the two counts agree (TERAMATI).
void CWidgetList::Alphebetize(char const** entries,
                              int32 numEntries) {
    char sorted[256][128];
    for (int32 i = 0; i < numEntries; i++)
        std::strcpy(sorted[i], entries[i]);
    std::qsort(sorted, numEntries, 128, AlphabetizeSort);
    for (int32 i = 0; i < m_nEntries; i++)
        std::strcpy(m_ItemData[i].m_szItemName, sorted[i]);
}

// 0x37A838. Quirk: never returns 0; equal strings sort as -1.
int32 CWidgetList::AlphabetizeSort(void const* a, void const* b) {
    return std::strcmp((char const*)a, (char const*)b) <= 0 ? -1 : 1;
}

// 0x3799F4
void CWidgetList::Update() {
    static bool isLastInputJoystick; // 0x8D8ED8

    if (ext::HIDGetInputType() == 1 && m_nSelectedItem == -1)
        m_nSelectedItem = 0;
    CWidget::Update();
    ManageAlpha();

    m_RectClient.left = m_RectScreen.left + 2.0f;
    m_RectClient.bottom = m_RectScreen.bottom - m_fScroll + 2.0f;
    m_RectClient.top =
        m_RectClient.bottom + m_fRowHeight * m_nEntries;
    m_RectClient.right = m_RectScreen.right - 2.0f;
    m_RectScissor = m_RectScreen;
    float const maxScroll =
        std::fmax(m_fRowHeight * m_nEntries -
                      std::fabs(m_RectScreen.top - m_RectScreen.bottom) +
                      4.0f,
                  0.0f);

    if (CHID::IsReleased(HID_MAPPING_MENU_DOWN) ||
        (ext::HIDIsPressedPositive(HID_MAPPING_PED_MOVE_Y) &&
         m_fTime - m_fLastPressTime > 0.25)) {
        m_fLastPressTime = (float)m_fTime;
        int32 const old = m_nSelectedItem;
        m_nSelectedItem = old + 1;
        if (m_RectClient.bottom + m_fRowHeight * (old + 2) >
            m_RectScreen.top + 2.0f)
            m_fScrollVelocity = m_fRowHeight * 10.0f;
        if (m_nSelectedItem >= m_nEntries) {
            m_nSelectedItem = 0;
            m_fScroll = 0.0f;
            m_fScrollVelocity = 0.0f;
        }
    }
    if (CHID::IsReleased(HID_MAPPING_MENU_UP) ||
        (ext::HIDIsPressedNegative(HID_MAPPING_PED_MOVE_Y) &&
         m_fTime - m_fLastPressTime > 0.25)) {
        m_fLastPressTime = (float)m_fTime;
        int32 const old = m_nSelectedItem;
        m_nSelectedItem = old - 1;
        if (m_RectClient.bottom + m_fRowHeight * m_nSelectedItem <
            m_RectScreen.bottom + 2.0f)
            m_fScrollVelocity = m_fRowHeight * -10.0f;
        if (old <= 0) {
            m_nSelectedItem = m_nEntries - 1;
            m_fScroll = maxScroll;
            m_fScrollVelocity = 0.0f;
        }
    }

    if (CTouchInterface::IsTouchDown(m_nTouchIndex) &&
        m_pInitialTouchWidget[m_nTouchIndex] == this) {
        isLastInputJoystick = false;
        CVector2D const pos =
            CTouchInterface::GetTouchPosition(m_nTouchIndex);
        float const deltaY = pos.y - m_fLastTouchPositionY;
        if (std::fabs(deltaY) >
                ext::RsGlobal.maximumHeight * 0.01f ||
            m_bScrolling) {
            if (m_bScrolling)
                m_fScroll -= deltaY;
            m_fLastTouchPositionY =
                CTouchInterface::GetTouchPosition(m_nTouchIndex).y;
            m_bScrolling = true;
            if (!m_bAlwaysHasSelection)
                m_nSelectedItem = -1;
        }
    }

    CPad::GetPad(0); // result unused in the original (TERAMATI)
    if (CPad::NewMouseControllerState.m_fWheelMoved != 0.0f) {
        CPad::GetPad(0);
        m_fScrollVelocity +=
            CPad::NewMouseControllerState.m_fWheelMoved / -120.0f *
            m_fRowHeight * 10.0f;
    }

    float const halfHeight =
        std::fabs(m_RectScreen.top - m_RectScreen.bottom) * 0.5f;
    CPad::GetPad(0);
    if (ext::LIB_KeyboardPressed(79)) {
        m_fScroll -= halfHeight;
    } else if (ext::IsCheatMenuOpen()) {
        CPad* const pad = CPad::GetPad(0);
        if (pad->NewState.LeftShoulder1 &&
            !pad->OldState.LeftShoulder1)
            m_fScroll -= halfHeight;
    }
    CPad::GetPad(0);
    if (ext::LIB_KeyboardPressed(80)) {
        m_fScroll += halfHeight;
    } else if (ext::IsCheatMenuOpen()) {
        CPad* const pad = CPad::GetPad(0);
        if (pad->NewState.LeftShoulder2 &&
            !pad->OldState.LeftShoulder2)
            m_fScroll += halfHeight;
    }

    m_fScrollVelocity =
        std::fmin(std::fmax(m_fScrollVelocity, m_fRowHeight * -50.0f),
                  m_fRowHeight * 50.0f);
    if (m_fScrollVelocity > 0.0f)
        m_fScrollVelocity = std::fmax(
            (float)((double)m_fScrollVelocity +
                    m_fElapsedTime * (double)(m_fRowHeight * -35.0f)),
            0.0f);
    else if (m_fScrollVelocity < 0.0f)
        m_fScrollVelocity = std::fmin(
            (float)((double)m_fScrollVelocity +
                    m_fElapsedTime * (double)(m_fRowHeight * 35.0f)),
            0.0f);
    m_fScroll = std::fmin(
        std::fmax((float)((double)m_fScroll +
                          m_fElapsedTime * (double)m_fScrollVelocity),
                  0.0f),
        maxScroll);
    if (m_fScroll == 0.0f || m_fScroll == maxScroll)
        m_fScrollVelocity = 0.0f;

    if (ext::IsCheatMenuOpen()) {
        CPad* pad = CPad::GetPad(0);
        bool pressed = pad->NewState.LeftShoulder1 &&
                       !pad->OldState.LeftShoulder1;
        if (!pressed) {
            pad = CPad::GetPad(0);
            pressed = pad->NewState.LeftShoulder2 &&
                      !pad->OldState.LeftShoulder2;
        }
        if (pressed)
            isLastInputJoystick = true;
    }

    if (ext::HIDGetInputType() == 1 && ext::IsCheatMenuOpen() &&
        isLastInputJoystick) {
        // Keep the selected row visible; the +-2 row offsets are
        // as in the original (TERAMATI).
        if (m_RectClient.bottom + m_fRowHeight * m_nSelectedItem <
            m_RectScreen.bottom - m_fRowHeight + 2.0f)
            m_nSelectedItem =
                (int32)((m_RectScreen.bottom - m_fRowHeight + 2.0f -
                         m_RectClient.bottom) /
                            m_fRowHeight +
                        2.0f);
        else if (m_RectClient.bottom +
                     m_fRowHeight * (m_nSelectedItem + 1) >
                 m_RectScreen.top + m_fRowHeight - 2.0f)
            m_nSelectedItem =
                (int32)((m_RectScreen.top + m_fRowHeight - 2.0f -
                         m_RectClient.bottom) /
                            m_fRowHeight -
                        2.0f);
    }
}

// 0x37A078. Background rows only; the text is drawn by the
// subclasses. Quirk: the equipped row is filled with
// m_ColorSelectedItemLeft, m_ColorEquippedItem is never read
// here (TERAMATI).
void CWidgetList::Draw() {
    SetScissor(m_RectScissor);
    if (m_ColorBorder.a && m_Color.a)
        CSprite2d::DrawRect(
            m_RectScreen,
            CRGBA(m_ColorBorder.r, m_ColorBorder.g, m_ColorBorder.b,
                  (uint8)(int32)(m_Color.a / 255.0f *
                                 m_ColorBorder.a)));
    CRect scissor(m_RectScissor.left + 2.0f, m_RectScissor.top - 2.0f,
                  m_RectScissor.right - 2.0f,
                  m_RectScissor.bottom + 2.0f);
    SetScissor(scissor);
    for (int32 i = 0; i < m_nEntries; i++) {
        float const rowBottom = m_RectClient.bottom + m_fRowHeight * i;
        float const rowTop =
            m_RectClient.bottom + m_fRowHeight * (i + 1);
        if (rowBottom <= m_RectScreen.bottom - m_fRowHeight + 2.0f ||
            rowTop >= m_RectScreen.top + m_fRowHeight - 2.0f)
            continue;
        float const fade = GetAlphaAtIndex(i);
        CRect const rect(m_RectClient.left, rowTop, m_RectClient.right,
                         rowBottom);
        if (i == m_nEquippedItem)
            CSprite2d::DrawRect(
                rect, Faded(m_ColorSelectedItemLeft, fade, m_Color.a));
        CRGBA const left =
            Faded(i == m_nSelectedItem
                      ? m_ColorSelectedItemLeft
                      : (i % 2 == 0 ? m_ColorEvenItem : m_ColorOddItem),
                  fade, m_Color.a);
        CRGBA const right =
            i == m_nSelectedItem
                ? Faded(m_ColorSelectedItemRight, fade, m_Color.a)
                : left;
        CRect const inner(m_RectClient.left + 1.0f, rowTop - 1.0f,
                          m_RectClient.right - 1.0f, rowBottom + 1.0f);
        ext::DrawRect4(inner, left, right, left, right);
    }
    CRect empty(0.0f, 0.0f, 0.0f, 0.0f);
    SetScissor(empty);
}

// 0x37A59C
float CWidgetList::GetAlphaAtIndex(int32 index) {
    float const rowBottom = m_RectClient.bottom + m_fRowHeight * index;
    float overflow;
    if (rowBottom < m_RectScreen.bottom)
        overflow = m_RectScreen.bottom - rowBottom;
    else if (m_RectClient.bottom + m_fRowHeight * (index + 1) >
             m_RectScreen.top)
        overflow = m_RectClient.bottom + m_fRowHeight * (index + 1) -
                   m_RectScreen.top;
    else
        return 1.0f;
    return std::fmax(1.0f - overflow / m_fRowHeight, 0.0f);
}

// 0x37A60C
void CWidgetList::OnInitialTouch() {
    CWidget::OnInitialTouch();
    for (int32 i = 0; i < m_nEntries; i++) {
        CVector2D const anchor = m_vecTouchAnchor[m_nTouchIndex];
        if (anchor.x < m_RectClient.left ||
            anchor.x > m_RectClient.right)
            continue;
        if (anchor.y >=
                std::fmax(m_RectClient.bottom + m_fRowHeight * i,
                          m_RectScreen.bottom + 2.0f) &&
            anchor.y <=
                std::fmin(m_RectClient.bottom + m_fRowHeight * (i + 1),
                          m_RectScreen.top - 2.0f)) {
            m_nSelectedItem = i;
            break;
        }
    }
    m_fLastTouchPositionY =
        CTouchInterface::GetTouchPosition(m_nTouchIndex).y;
    m_bScrolling = false;
}

// 0x37A728
bool CWidgetList::IsSwipedLeft() {
    return CWidget::IsSwipedLeft() &&
           !CoordsAreInsideWidget(
               CTouchInterface::GetTouchPosition(m_nTouchIndex), false);
}

// 0x37A788
bool CWidgetList::IsSwipedRight() {
    return CWidget::IsSwipedRight() &&
           !CoordsAreInsideWidget(
               CTouchInterface::GetTouchPosition(m_nTouchIndex), false);
}

// 0x37A7E8
int32 CWidgetList::GetSelectedEntry(char* buffer) {
    if (buffer && m_nSelectedItem != -1)
        std::strcpy(buffer, m_ItemData[m_nSelectedItem].m_szItemName);
    return m_nSelectedItem;
}

// 0x37A858. Quirk: a missing localized string measures 0 wide,
// and m_fTextScale is only ever shrunk, never reset (TERAMATI).
void CWidgetList::ShrinkTextToFit(float maxWidth) {
    for (int32 i = 0; i < m_nEntries; i++) {
        float width;
        if (m_bLocalize) {
            uint16* const text =
                ext::TextGet(&ext::TheText, m_ItemData[i].m_szItemName);
            width = text ? ext::FontGetStringWidth(text, 1, 0) : 0.0f;
        } else {
            uint16 buffer[128];
            AsciiToGxtChar(m_ItemData[i].m_szItemName, buffer);
            width = ext::FontGetStringWidth(buffer, 1, 0);
        }
        if (width > maxWidth) {
            m_fTextScale = maxWidth / width * m_fTextScale;
            CFont::SetScale(m_fTextScale);
        }
    }
}

// 0x37A950. Quirk: no bounds check on m_nEntries (TERAMATI).
void CWidgetList::AddItem(char const* name, char const* price) {
    m_ItemData[m_nEntries] =
        ItemData(name, price, CRect(0.0f, 1.0f, 1.0f, 0.0f),
                 CRGBA(255, 255, 255, 255), false);
    m_nEntries++;
}

// 0x37AAC4
bool CWidgetList::IsReleased(CVector2D* coords) {
    return m_nSelectedItem != -1 && CWidget::IsReleased(coords);
}

// 0x37AAE4
void CWidgetList::Visualize() {
    CWidget::Visualize();
    CSprite2d::DrawRect(m_RectClient, CRGBA(0, 0, 0, 128));
}

// 0x37AB84
float CWidgetList::GetWidgetValue() { return (float)m_nSelectedItem; }

// 0x37AB98 (virtual dispatch to the left/right overrides)
bool CWidgetList::IsSwiped() {
    return IsSwipedLeft() || IsSwipedRight();
}

// 0x37ABE0
void CWidgetList::SetEquippedItem(int32 item) {
    m_nEquippedItem = item;
}

// 0x37ABF0
void CWidgetList::SetWidgetValue(float value) {
    m_nSelectedItem = (int32)value;
}
