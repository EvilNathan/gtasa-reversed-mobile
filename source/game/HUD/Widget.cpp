#include "Widget.h"

#include <cmath>
#include <cstring>
#include <strings.h>

// CWidget, reversed from libGTASA.so arm64 0x371BDC..0x3735D8
// (locked SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.

namespace widgetext { // external symbols, original mangled names
void CorrectAspect(float& x, float& y, float& sx, float& sy)
    asm("_Z13CorrectAspectRfS_S_S_"); // 0x3F891C
int32 LIB_KeyboardState(int32 key)
    asm("_Z17LIB_KeyboardState13OSKeyboardKey"); // 0x327104
extern int32 skipFrame asm("skipFrame");         // 0xBC287C
void AsciiToGxtChar(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");              // 0x6CBEF0
uint32 OS_ScreenGetWidth() asm("_Z17OS_ScreenGetWidthv"); // 0x31E0B8
double OS_TimeAccurate() asm("_Z15OS_TimeAccuratev");     // 0x31FA84
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
extern void* renderQueue asm("renderQueue"); // 0x89A238, points to
                                             // the RenderQueue
void RenderQueue_Process(void* queue)
    asm("_ZN11RenderQueue7ProcessEv"); // 0x2677D4
void RenderQueue_Flush(void* queue)
    asm("_ZN11RenderQueue5FlushEv"); // 0x267878
void HelpConditionSatisfied(uint32 condition)
    asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj");

// RsGlobal (0xC9B320): only the screen size fields are claimed.
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace widgetext

namespace {
template <typename T> T& Field(void* p, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// Texture name compare shared by the ctor and SetTexture: the
// RwTexture name sits at +0x20 (TERAMATI from the strcasecmp).
bool TextureNameMatches(CSprite2d& sprite, char const* name) {
    return sprite.m_pTexture &&
           strcasecmp(static_cast<char*>(sprite.m_pTexture) + 0x20,
                      name) == 0;
}

void LoadAndSetTexture(CSprite2d& sprite, char* name) {
    TextureDatabaseRuntime* db = CTouchInterface::LoadTextureDB();
    sprite.SetTexture(name);
    CTouchInterface::UnloadTextureDB(db);
}
} // namespace

float CWidget::SWIPE_DISTANCE;
CWidget* CWidget::m_pInitialTouchWidget[4];
CWidget* CWidget::m_pReleasedWidget[4];
CWidget* CWidget::m_pSwipedWidget[4];
CWidget* CWidget::m_pPinchZoomWidget;
CVector2D CWidget::m_vecTouchAnchor[4];
double CWidget::m_fTime;
double CWidget::m_fElapsedTime;
bool CWidget::m_bInsidePause;

// 0x371BDC. Note: no C1 alias symbol exists in the binary.
CWidget::CWidget(char const* textureName, WidgetPosition const& pos,
                 uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(255, 255, 255, 0),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {
    if (textureName && !TextureNameMatches(m_Sprite, textureName))
        LoadAndSetTexture(m_Sprite, const_cast<char*>(textureName));
    ClearTapHistory(); // already zero; the original does it anyway
}

// 0x371DAC (D1/D2). Unregisters itself from every static slot.
CWidget::~CWidget() {
    for (int i = 0; i < 4; i++) {
        if (m_pInitialTouchWidget[i] == this)
            m_pInitialTouchWidget[i] = nullptr;
        if (m_pReleasedWidget[i] == this)
            m_pReleasedWidget[i] = nullptr;
        if (m_pSwipedWidget[i] == this)
            m_pSwipedWidget[i] = nullptr;
    }
    if (m_pPinchZoomWidget == this)
        m_pPinchZoomWidget = nullptr;
    delete m_pHoldEffect;
    m_pHoldEffect = nullptr;
}

// 0x371D08. Quirk: gated on this widget's enabled flag even though
// the sprite is external; a null name clears the texture without
// loading the texture DB.
void CWidget::SetTexture(CSprite2d& sprite, char* name, bool force) {
    if (!m_bEnabled && !force)
        return;
    if (!name) {
        sprite.SetTexture(nullptr);
        return;
    }
    if (TextureNameMatches(sprite, name))
        return;
    LoadAndSetTexture(sprite, name);
}

// 0x371D98
void CWidget::ClearTapHistory() {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}

// 0x371EF8
void CWidget::Update() {
    bool accumulate = false;
    if (m_bTaphold &&
        m_pInitialTouchWidget[m_nTouchIndex] == this) {
        // Held near the touch anchor (GetTouchPosition is called
        // twice in the original, once per axis).
        CVector2D pos =
            CTouchInterface::GetTouchPosition(m_nTouchIndex);
        if (std::fabs(pos.x - m_vecTouchAnchor[m_nTouchIndex].x) <
            10.0f) {
            pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
            if (std::fabs(pos.y -
                          m_vecTouchAnchor[m_nTouchIndex].y) < 10.0f)
                accumulate = true;
        }
    }
    if (!accumulate) {
        if (CHID::Implements(m_HIDMapping) &&
            CHID::IsPressed(m_HIDMapping, nullptr)) {
            m_bTaphold = true;
            accumulate = true;
        } else {
            m_bTaphold = false;
            m_fTapHoldTime = 0.0f;
        }
    }
    if (accumulate)
        m_fTapHoldTime =
            (float)(m_fElapsedTime + (double)m_fTapHoldTime);

    float cx, cy, sx, sy;
    if (m_nFlags & WIDGET_FLAG_640_448_ASPECT) {
        cx = m_fOriginX;
        cy = m_fOriginY;
        sx = m_fScaleX;
        sy = m_fScaleY;
        widgetext::CorrectAspect(cx, cy, sx, sy);
    } else {
        float xScale =
            (float)widgetext::RsGlobal.maximumWidth / 640.0f;
        float yOriginScale =
            (float)widgetext::RsGlobal.maximumHeight / 448.0f;
        // Preserve-aspect scales y by the x factor; the y origin
        // always uses the height factor (quirk kept).
        float yScale = (m_nFlags & WIDGET_FLAG_PRESERVE_ASPECT)
                           ? xScale
                           : yOriginScale;
        cx = m_fOriginX * xScale;
        sx = m_fScaleX * xScale;
        cy = m_fOriginY * yOriginScale;
        sy = m_fScaleY * yScale;
    }
    m_RectScreen = CRect(cx - sx, cy + sy, cx + sx, cy - sy);
    m_RectPaddedScreen =
        CRect(cx - m_fExtraPaddingScale * sx,
              cy + m_fExtraPaddingScale * sy,
              cx + m_fExtraPaddingScale * sx,
              cy - m_fExtraPaddingScale * sy);

    if (m_nFlags & WIDGET_FLAG_ALLLOW_SLIDING_TOUCH) {
        for (int i = 0; i < 4; i++) {
            if (CTouchInterface::IsTouchDown(i) &&
                CoordsAreInsideWidget(
                    CTouchInterface::GetTouchPosition(i), true))
                m_nTouchIndex = i; // last matching touch wins
        }
    }
    if (m_nFlags & WIDGET_FLAG_PULSATE)
        Pulsate();

    if (m_pHoldEffect) {
        float progress =
            m_fTapHoldTime - 0.25f * m_fHoldEffectPeriod;
        progress = std::fmax(progress, 0.0f) /
                   (m_fHoldEffectPeriod * 0.625f);
        progress = std::fmin(progress, 1.0f);
        if (m_bEnabled)
            progress = 0.0f; // quirk kept
        m_pHoldEffect->m_fProgress = progress;
        m_pHoldEffect->m_RectScreen = m_RectScreen;
    }
}

// 0x372288. Debug visualisation.
void CWidget::Visualize() {
    float screenW = (float)widgetext::RsGlobal.maximumWidth;
    float screenH = (float)widgetext::RsGlobal.maximumHeight;
    CRGBA enabledColour = m_bEnabled ? CRGBA(0, 255, 0, 128)
                                     : CRGBA(255, 0, 0, 128);
    if (m_nFlags & WIDGET_FLAG_CIRCULAR) {
        CVector2D centre((m_RectScreen.left + m_RectScreen.right) *
                             0.5f,
                         (m_RectScreen.top + m_RectScreen.bottom) *
                             0.5f);
        float radius = 2.0f * (screenW / 640.0f - m_fScaleX);
        if (m_fExtraPaddingScale > 1.0f)
            CSprite2d::DrawCircleAtNearClip(
                centre, m_fExtraPaddingScale * radius,
                CRGBA(255, 255, 0, 128), 15);
        CSprite2d::DrawCircleAtNearClip(centre, radius,
                                        enabledColour, 15);
    } else {
        if (m_fExtraPaddingScale > 1.0f)
            CSprite2d::DrawRect(m_RectPaddedScreen,
                                CRGBA(255, 255, 0, 128));
        CSprite2d::DrawRect(m_RectScreen, CRGBA(255, 255, 255, 128));
        CRect inset(m_RectScreen.left + 2.0f,
                    m_RectScreen.top - 2.0f,
                    m_RectScreen.right - 2.0f,
                    m_RectScreen.bottom + 2.0f);
        CSprite2d::DrawRect(inset, enabledColour);
    }

    CFont::SetFontStyle(3);
    CFont::SetBackground(0, 0);
    CFont::SetWrapx(screenW);
    CFont::SetScale(0.75f);
    CFont::SetOrientation(0);
    CFont::SetCentreSize((screenW / 640.0f) * screenW);
    CFont::SetProportional(1);
    CFont::SetColor(CRGBA(0, 0, 0, 255));
    CFont::SetDropColor(CRGBA(255, 255, 255, 255));
    CFont::SetEdge(0);
    uint16 text[256];
    widgetext::AsciiToGxtChar(GetName(), text);
    CFont::PrintString(m_fOriginX * (screenW / 640.0f),
                       m_fOriginY * (screenH / 448.0f), text);
}

// 0x372580
bool CWidget::AndroidBackEnabled() {
    if (!m_bEnabled || !(m_nFlags & WIDGET_FLAG_ALT_INPUT_BACK))
        return false;
    CWidget* radar =
        CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_RADAR];
    if (radar)
        return !radar->m_bEnabled;
    return true;
}

// 0x3725C8
bool CWidget::GetEnabled() { return m_bEnabled; }

// 0x3725D0. The coords out-param is never written (quirk kept).
bool CWidget::IsTouched(CVector2D* /*coords*/) {
    if (m_bEnabled && (m_nFlags & WIDGET_FLAG_ALT_INPUT_BACK)) {
        CWidget* radar = CTouchInterface::m_pWidgets
            [CTouchInterface::WIDGET_RADAR];
        if (!radar || !radar->m_bEnabled) {
            int32 key = widgetext::LIB_KeyboardState(0);
            if (key == 2 || key == 3) {
                if (!widgetext::skipFrame)
                    return true;
            }
        }
    }
    if (CHID::Replaces(m_HIDMapping))
        return CHID::IsPressed(m_HIDMapping, nullptr);
    if (CHID::Implements(m_HIDMapping) &&
        CHID::IsPressed(m_HIDMapping, nullptr))
        return true;
    if ((m_nFlags & WIDGET_FLAG_ALLLOW_SLIDING_TOUCH) &&
        CTouchInterface::IsTouchDown(m_nTouchIndex) &&
        CoordsAreInsideWidget(
            CTouchInterface::GetTouchPosition(m_nTouchIndex), true))
        return true;
    if (m_nFlags & WIDGET_FLAG_ALLOW_EARLY_TOUCH) {
        CWidget* initial = m_pInitialTouchWidget[m_nTouchIndex];
        if (initial && initial->IsButton())
            return false;
        if (initial == this)
            return true;
        return CTouchInterface::IsTouchDown(m_nTouchIndex) &&
               CoordsAreInsideWidget(
                   m_vecTouchAnchor[m_nTouchIndex], true);
    }
    if (m_pInitialTouchWidget[m_nTouchIndex] != this)
        return false;
    return CTouchInterface::IsTouchDown(m_nTouchIndex) &&
           CoordsAreInsideWidget(
               CTouchInterface::GetTouchPosition(m_nTouchIndex),
               true);
}

// 0x372794. The coords out-param is never written (quirk kept).
bool CWidget::IsReleased(CVector2D* /*coords*/) {
    bool released = false;
    if (m_bEnabled && (m_nFlags & WIDGET_FLAG_ALT_INPUT_BACK)) {
        CWidget* radar = CTouchInterface::m_pWidgets
            [CTouchInterface::WIDGET_RADAR];
        if (!radar || !radar->m_bEnabled) {
            if ((widgetext::LIB_KeyboardState(0) |
                 widgetext::skipFrame) == 0)
                released = true;
        }
    }
    if (!released) {
        if (CHID::Replaces(m_HIDMapping)) {
            // Quirk: a replacing HID mapping skips the touch check.
            if (!CHID::IsReleased(m_HIDMapping))
                return false;
        } else if (CHID::Implements(m_HIDMapping) &&
                   CHID::IsReleased(m_HIDMapping)) {
            // released via HID
        } else if (m_pReleasedWidget[m_nTouchIndex] != this) {
            return false;
        }
    }
    // Help-text condition side effect, by widget identity.
    uint32 condition = 0;
    if (this == CTouchInterface::m_pWidgets
                    [CTouchInterface::WIDGET_PHONE])
        condition = 0x80;
    else if (this == CTouchInterface::m_pWidgets
                         [CTouchInterface::WIDGET_ATTACK])
        condition = 0x100;
    else if (this == CTouchInterface::m_pWidgets
                         [CTouchInterface::WIDGET_GRAB])
        condition = 0x2000;
    if (condition)
        widgetext::HelpConditionSatisfied(condition);
    return true;
}

// 0x37288C
bool CWidget::IsPinchZooming(CVector2D* /*coords*/) {
    return m_pPinchZoomWidget == this;
}

// 0x3728A4 / 0x372910 / 0x37297C / 0x3729E8
bool CWidget::IsSwipedLeft() {
    if (m_pSwipedWidget[m_nTouchIndex] != this)
        return false;
    return CTouchInterface::GetTouchPosition(m_nTouchIndex).x <
           m_vecTouchAnchor[m_nTouchIndex].x - SWIPE_DISTANCE;
}
bool CWidget::IsSwipedRight() {
    if (m_pSwipedWidget[m_nTouchIndex] != this)
        return false;
    return CTouchInterface::GetTouchPosition(m_nTouchIndex).x >
           m_vecTouchAnchor[m_nTouchIndex].x + SWIPE_DISTANCE;
}
bool CWidget::IsSwipedDown() {
    if (m_pSwipedWidget[m_nTouchIndex] != this)
        return false;
    return CTouchInterface::GetTouchPosition(m_nTouchIndex).y >
           m_vecTouchAnchor[m_nTouchIndex].y + SWIPE_DISTANCE;
}
bool CWidget::IsSwipedUp() {
    if (m_pSwipedWidget[m_nTouchIndex] != this)
        return false;
    return CTouchInterface::GetTouchPosition(m_nTouchIndex).y <
           m_vecTouchAnchor[m_nTouchIndex].y - SWIPE_DISTANCE;
}

// 0x372A54
bool CWidget::CoordsAreInsideWidget(CVector2D const& coords,
                                    bool padded) {
    if (m_nFlags & WIDGET_FLAG_CIRCULAR) {
        float xScale =
            (float)widgetext::RsGlobal.maximumWidth / 640.0f;
        float yScale =
            (float)widgetext::RsGlobal.maximumHeight / 448.0f;
        // fnmsub in the original: centre - coords, squared below.
        float dx = m_fOriginX * xScale - coords.x;
        float dy = m_fOriginY * yScale - coords.y;
        float radius = m_fScaleX;
        if (padded)
            radius *= m_fExtraPaddingScale;
        return std::sqrt(dx * dx + dy * dy) < radius * xScale;
    }
    CRect const& rect = padded ? m_RectPaddedScreen : m_RectScreen;
    return coords.x >= rect.left && coords.x <= rect.right &&
           coords.y >= rect.bottom && coords.y <= rect.top;
}

// 0x372B74
void CWidget::SetInitialTouchWidget(int32 index, CWidget* widget) {
    m_pInitialTouchWidget[index] = widget;
    if (widget) {
        widget->m_nTouchIndex = index;
        widget->OnInitialTouch();
    }
}

// 0x372BA0
void CWidget::SetReleasedWidget(int32 index, CWidget* widget) {
    m_pReleasedWidget[index] = widget;
    if (widget)
        widget->OnReleasedTouch();
}

// 0x372BC4. Only sticks when exactly two touches started on it.
void CWidget::SetPinchZoomWidget(CWidget* widget) {
    int count = 0;
    for (int i = 0; i < 4; i++)
        if (m_pInitialTouchWidget[i] == widget)
            count++;
    m_pPinchZoomWidget = (count == 2) ? widget : nullptr;
    if (m_pPinchZoomWidget)
        m_pPinchZoomWidget->OnPinchZoomStart();
}

// 0x372C24
void CWidget::SetSwipedWidget(int32 index, CWidget* widget) {
    m_pSwipedWidget[index] = widget;
    if (widget)
        widget->OnSwipeTouch();
}

// 0x372C48
void CWidget::OnInitialTouch() {
    m_fTapHoldTime = 0.0f;
    m_bTaphold = true;
    for (int i = 9; i > 0; i--)
        m_fTapHistory[i] = m_fTapHistory[i - 1];
    m_fTapHistory[0] = (float)m_fTime;
}

// 0x372C80. Distance between the first two touches that started
// on the pinch-zoom widget; 0 when there are not two. `this` is
// otherwise unused (quirk kept).
float CWidget::GetPinchDistance() {
    int first = -1, second = -1;
    for (int i = 0; i < 4; i++) {
        if (m_pInitialTouchWidget[i] == m_pPinchZoomWidget) {
            if (first < 0)
                first = i;
            else if (second < 0)
                second = i;
        }
    }
    if (first < 0 || second < 0)
        return 0.0f;
    CVector2D a = CTouchInterface::GetTouchPosition(first);
    CVector2D b = CTouchInterface::GetTouchPosition(second);
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

// 0x372D78. Consecutive taps (newest first) younger than `time`;
// stops at the first empty/stale entry.
int32 CWidget::GetNumTapsInTime(float time) {
    for (int i = 0; i < 10; i++) {
        if (m_fTapHistory[i] <= 0.0f)
            return i;
        double age = m_fTime - (double)m_fTapHistory[i];
        if (age <= 0.0 || age >= (double)time)
            return i;
    }
    return 10;
}

// 0x372F88
void CWidget::DrawHelpIcon(char const* name, float x, float y,
                           float z, int32 type) {
    if (CHID::Implements(m_HIDMapping))
        CHID::DrawHelpIcon(name, m_HIDMapping, x, y, z, type, false);
}

// 0x373010
bool CWidget::IsDoubleTapped() {
    if (CHID::Replaces(m_HIDMapping))
        return CHID::IsDoubleTapped(m_HIDMapping);
    if (CHID::Implements(m_HIDMapping) &&
        CHID::IsDoubleTapped(m_HIDMapping))
        return true;
    return GetNumTapsInTime(0.33f) > 1;
}

// 0x373084. Float round-trip in the original (quirk kept).
void CWidget::DecrementFrameCount() {
    m_nFrameCount =
        (int32)std::fmax((float)(m_nFrameCount - 1), 0.0f);
    if (m_nFrameCount == 0)
        m_bEnabled = false;
}

// 0x3730B0
void CWidget::SetEnabled(bool enabled) { m_bEnabled = enabled; }

// 0x3730BC
uint32 CWidget::GetScreenWidth() {
    return widgetext::OS_ScreenGetWidth();
}

// 0x3730C0. fmsub in the original: 255 - max(value-0.5,0)*255.
CRGBA CWidget::GetGradientColor(float value, int32 alpha) {
    float r = 255.0f - std::fmax(value - 0.5f, 0.0f) * 255.0f;
    float g = std::fmin(value + value, 1.0f) * 255.0f;
    return CRGBA((uint8)(int32)r, (uint8)(int32)g, 0, (uint8)alpha);
}

// 0x373108. Inverse of Update's rect computation; with
// PRESERVE_ASPECT the y scale is forced to the x scale.
void CWidget::SetScreenRect(CRect const& rect) {
    m_RectScreen = rect;
    float xScale = (float)widgetext::RsGlobal.maximumWidth / 640.0f;
    float yScale =
        (float)widgetext::RsGlobal.maximumHeight / 448.0f;
    float centreX = (rect.left + rect.right) * 0.5f;
    float centreY = (rect.top + rect.bottom) * 0.5f;
    m_fOriginX = centreX / xScale;
    m_fOriginY = centreY / yScale;
    m_fScaleX = std::fabs(rect.right - rect.left) / xScale * 0.5f;
    float scaleY =
        std::fabs(rect.top - rect.bottom) / yScale * 0.5f;
    m_fScaleY = (m_nFlags & WIDGET_FLAG_PRESERVE_ASPECT) ? m_fScaleX
                                                         : scaleY;
    // Quirk: the padded rect adds the unscaled scale*padding to
    // the pixel centre (no xScale/yScale factor).
    m_RectPaddedScreen =
        CRect(centreX - m_fExtraPaddingScale * m_fScaleX,
              centreY + m_fExtraPaddingScale * m_fScaleY,
              centreX + m_fExtraPaddingScale * m_fScaleX,
              centreY - m_fExtraPaddingScale * m_fScaleY);
}

// 0x3731D0. Alpha fades toward 255 while enabled, 0 while not;
// double math, truncated (quirk kept).
void CWidget::ManageAlpha() {
    double alpha = (double)m_Color.a;
    double delta = m_fElapsedTime * (double)m_fFadeRate;
    float next = m_bEnabled
                     ? std::fmin((float)(alpha + delta), 255.0f)
                     : std::fmax((float)(alpha - delta), 0.0f);
    m_Color.a = (uint8)(int32)next;
}

// 0x373228. OS_TimeAccurate is called twice (quirk kept).
void CWidget::UpdateTiming() {
    SWIPE_DISTANCE =
        (float)widgetext::RsGlobal.maximumWidth * 0.015f;
    m_fElapsedTime = widgetext::OS_TimeAccurate() - m_fTime;
    m_fTime = widgetext::OS_TimeAccurate();
}

// 0x373290. Inlined RenderQueue push of command 31 (scissor);
// field offsets/widths TERAMATI, names BELUM TERBUKTI.
void CWidget::SetScissor(CRect& rect) {
    void* queue = widgetext::renderQueue;
    Field<int32>(queue, 0x428) = 31;
    auto push = [queue](uint32 value) {
        uint32*& cursor = Field<uint32*>(queue, 0x420);
        *cursor++ = value;
    };
    push(31);
    push((uint32)rect.left);
    push((uint32)rect.bottom);
    push((uint32)std::fabs(rect.right - rect.left));
    push((uint32)std::fabs(rect.top - rect.bottom));
    if (Field<uint8>(queue, 0x3E9))
        widgetext::OS_MutexObtain(Field<void*>(queue, 0x3F0));
    // Atomic add of (cursor - committed) into the committed
    // pointer, as in the original ldaxr/stlxr loop.
    int64 delta = (int64)Field<char*>(queue, 0x420) -
                  (int64)Field<char*>(queue, 0x418);
    __atomic_fetch_add(&Field<int64>(queue, 0x418), delta,
                       __ATOMIC_ACQ_REL);
    if (Field<uint8>(queue, 0x3E9))
        widgetext::OS_MutexRelease(Field<void*>(queue, 0x3F0));
    if (!Field<uint8>(queue, 0x3E8))
        widgetext::RenderQueue_Process(queue);
    if (Field<char*>(queue, 0x418) + 0x400 >
        Field<char*>(queue, 0x400))
        widgetext::RenderQueue_Flush(queue);
}

// 0x3733E0. No enabled/name checks, unlike SetTexture.
void CWidget::SetTextureStatic(CSprite2d& sprite, char* name) {
    LoadAndSetTexture(sprite, name);
}

// 0x373420
void CWidget::CreateHoldEffect(char const* name, bool square,
                               CRGBA colour, bool explicitRender) {
    delete m_pHoldEffect;
    m_pHoldEffect = nullptr;
    m_pHoldEffect =
        new CHoldEffect(name, square, colour, explicitRender);
}

// 0x3734AC. Strict on every side.
bool CWidget::IsInsideRect(CVector2D coords, CRect rect) {
    return coords.y > rect.bottom && coords.x > rect.left &&
           coords.x < rect.right && coords.y < rect.top;
}

// 0x3734D4. Radius from the rect width only (quirk kept).
// fcmp/cset lt in the original: equality is false but a NaN
// distance/radius yields true (TERAMATI), hence the negated >=.
bool CWidget::IsInsideCircle(CVector2D coords, CRect rect) {
    float dx = coords.x - (rect.left + rect.right) * 0.5f;
    float dy = coords.y - (rect.top + rect.bottom) * 0.5f;
    return !(std::sqrt(dx * dx + dy * dy) >=
             std::fabs(rect.right - rect.left) * 0.5f);
}

// 0x37350C
void CWidget::DrawTitleSafeArea() {}

// 0x373510
void CWidget::Draw() {}

// 0x373514
float CWidget::GetWidgetValue() { return m_fUserData; }

// 0x37351C
void CWidget::GetWidgetValue2(float*, float*) {}

// 0x373520
bool CWidget::IsButton() { return false; }

// 0x373528
bool CWidget::IsHeldDown() { return false; }

// 0x373530
bool CWidget::IsRegion() { return false; }

// 0x373538. Order in the original: Left, Right, Up, Down.
bool CWidget::IsSwiped() {
    return IsSwipedLeft() || IsSwipedRight() || IsSwipedUp() ||
           IsSwipedDown();
}

// 0x3735A8
void CWidget::OnPinchZoomStart() {}

// 0x3735AC
void CWidget::OnReleasedTouch() {}

// 0x3735B0
void CWidget::OnSwipeTouch() {}

// 0x3735B4
void CWidget::Pulsate() {}

// 0x3735B8
void CWidget::SetEquippedItem(int32) {}

// 0x3735BC
void CWidget::SetSliderRange(float, float) {}

// 0x3735C0
void CWidget::SetWidgetValue(float value) { m_fUserData = value; }

// 0x3735C8
void CWidget::SetWidgetValue2(float, float) {}

// 0x3735CC
void CWidget::SetWidgetValue3(float, float, float) {}

// 0x3735D0
void CWidget::SetWidgetInfo(char*, float, bool, bool, bool, bool,
                            int32) {}

// 0x3735D4
void CWidget::SetWidgetInfo2(int32, int32, int32, int32, char*,
                             char*) {}
