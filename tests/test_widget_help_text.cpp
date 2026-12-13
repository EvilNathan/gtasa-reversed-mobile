// Host tests for CWidgetHelpText (reversed, not device-verified).
// Stubs for symbols already reversed in the repo are weak; no
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#include "../source/game/HUD/WidgetHelpText.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static bool g_infoFrame, g_buttonAnimated, g_touchReleased;
static int g_audioCount, g_printCount, g_drawRectCount;
static int g_drawRect4Count, g_barChartCount, g_baseUpdateCount;
static int32 g_positionId;
static float g_wrapx, g_fontHeight = 10.0f, g_stringWidth = 50.0f;
static float g_fontScale = 1.0f;
static int16 g_lines = 1;
static float g_statValue = 25.0f;
static char g_lastTextKey[64];
static float g_barX, g_barY, g_barPercent;
static int g_barWidth, g_barHeight, g_barSegments;
static uint8 g_rect4Alpha[4];
static uint16 g_textBuffer[64];

static void ToGxt(char const* ascii, uint16* out) {
    int i = 0;
    while (ascii[i]) {
        out[i] = (uint8)ascii[i];
        i++;
    }
    out[i] = 0;
}
static bool GxtEq(uint16* a, char const* b) {
    int i = 0;
    while (b[i]) {
        if (a[i] != (uint8)b[i])
            return false;
        i++;
    }
    return a[i] == 0;
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
WEAK void CSprite2d::SetTexture(char*) {}
WEAK void CSprite2d::DrawRect(CRect const&, CRGBA const&) {
    g_drawRectCount++;
}
WEAK void CSprite2d::DrawCircleAtNearClip(CVector2D const&, float,
                                          CRGBA const&, int32) {}

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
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
      m_fHoldEffectPeriod(1.2f) {}
WEAK CWidget::~CWidget() {}
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK bool CWidget::CoordsAreInsideWidget(CVector2D const&, bool) {
    return false;
}
WEAK void CWidget::DrawHelpIcon(char const*, float, float, float,
                                int32) {}
WEAK void CWidget::Draw() {}
WEAK float CWidget::GetPinchDistance() { return 0.0f; }
WEAK float CWidget::GetWidgetValue() { return 0.0f; }
WEAK void CWidget::GetWidgetValue2(float*, float*) {}
WEAK bool CWidget::IsButton() { return false; }
WEAK bool CWidget::IsDoubleTapped() { return false; }
WEAK bool CWidget::IsHeldDown() { return false; }
WEAK bool CWidget::IsPinchZooming(CVector2D*) { return false; }
WEAK bool CWidget::IsReleased(CVector2D*) { return false; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return false; }
WEAK bool CWidget::IsSwipedRight() { return false; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D*) { return false; }
WEAK void CWidget::OnInitialTouch() {}
WEAK void CWidget::OnPinchZoomStart() {}
WEAK void CWidget::OnReleasedTouch() {}
WEAK void CWidget::OnSwipeTouch() {}
WEAK void CWidget::Pulsate() {}
WEAK void CWidget::SetEquippedItem(int32) {}
WEAK void CWidget::SetSliderRange(float, float) {}
WEAK void CWidget::SetWidgetValue(float) {}
WEAK void CWidget::SetWidgetValue2(float, float) {}
WEAK void CWidget::SetWidgetValue3(float, float, float) {}
WEAK void CWidget::SetWidgetInfo(char*, float, bool, bool, bool,
                                 bool, int32) {}
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32, char*,
                                  char*) {}
WEAK void CWidget::Visualize() {}
WEAK double CWidget::m_fElapsedTime = 0.0;

WEAK CWidget* CTouchInterface::m_pWidgets[190];
WEAK TextureDatabaseRuntime* CTouchInterface::LoadTextureDB() {
    return nullptr;
}
WEAK void CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*) {}
WEAK CVector2D CTouchInterface::GetTouchPosition(int32) {
    return CVector2D();
}
WEAK bool CTouchInterface::IsTouchDown(int32) { return false; }

WEAK void CFont::SetFontStyle(uint8) {}
WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetScale(float scale) { g_fontScale = scale; }
WEAK void CFont::SetOrientation(uint8) {}
WEAK void CFont::SetCentreSize(float) {}
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetColor(CRGBA) {}
WEAK void CFont::SetDropColor(CRGBA) {}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::PrintString(float, float, uint16*) {
    g_printCount++;
}

WEAK void AsciiToGxtChar(char const* ascii, uint16* gxt) {
    ToGxt(ascii, gxt);
}
WEAK uint16 CMessages::GetGxtStringLength(uint16* str) {
    uint16 n = 0;
    while (str[n])
        n++;
    return n;
}
WEAK void CMessages::GxtStringCopy(uint16* dst, uint16* src,
                                   uint16 len) {
    for (uint16 i = 0; i < len; i++) {
        dst[i] = src[i];
        if (!src[i])
            break;
    }
}
WEAK uint8 CMessages::GxtStringCompare(uint16* a, uint16* b,
                                       uint16 len) {
    for (uint16 i = 0; i < len; i++) {
        if (a[i] != b[i])
            return 0;
        if (!a[i])
            return 1;
    }
    return 1;
}

// ---- weak stubs: asm-labelled externals ---------------------------
WEAK bool InfoFrameAny() asm(
    "_ZN16CWidgetInfoFrame16AnyObjectEnabledEv");
WEAK bool InfoFrameAny() { return g_infoFrame; }
WEAK bool ButtonAnimatedAny() asm(
    "_ZN21CWidgetButtonAnimated16AnyObjectEnabledEv");
WEAK bool ButtonAnimatedAny() { return g_buttonAnimated; }
WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy) {
    g_positionId = id;
    x = 1.0f;
    y = 2.0f;
    sx = 3.0f;
    sy = 20.0f;
}
WEAK bool TouchIsReleasedStub(int32, CVector2D*, int32)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
WEAK bool TouchIsReleasedStub(int32, CVector2D*, int32) {
    return g_touchReleased;
}
WEAK void FontSetJustifyStub(uint8) asm("_ZN5CFont10SetJustifyEh");
WEAK void FontSetJustifyStub(uint8) {}
WEAK void FontSetDropShadowStub(int8)
    asm("_ZN5CFont21SetDropShadowPositionEa");
WEAK void FontSetDropShadowStub(int8) {}
WEAK float FontGetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
// Height shrinks with scale, like the real CFont (the
// mid-screen shrink loop relies on it).
WEAK float FontGetHeightStub(bool) {
    return g_fontHeight * g_fontScale;
}
WEAK int16 FontGetNumberLinesStub(float, float, uint16*)
    asm("_ZN5CFont14GetNumberLinesEffPt");
WEAK int16 FontGetNumberLinesStub(float, float, uint16*) {
    return g_lines;
}
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8) {
    return g_stringWidth;
}
WEAK void DrawRect4Stub(CRect const&, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const&, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4) {
    g_drawRect4Count++;
    g_rect4Alpha[0] = c1.a;
    g_rect4Alpha[1] = c2.a;
    g_rect4Alpha[2] = c3.a;
    g_rect4Alpha[3] = c4.a;
}
WEAK void DrawBarChartStub(float x, float y, uint16 width,
                           uint8 height, float percentage,
                           int8 progressAdd, uint8, uint8, CRGBA,
                           CRGBA)
    asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
WEAK void DrawBarChartStub(float x, float y, uint16 width,
                           uint8 height, float percentage,
                           int8 progressAdd, uint8, uint8, CRGBA,
                           CRGBA) {
    g_barChartCount++;
    g_barX = x;
    g_barY = y;
    g_barWidth = width;
    g_barHeight = height;
    g_barPercent = percentage;
    g_barSegments = progressAdd;
}
WEAK void ReportAudioStub(void*, int32, float, float)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
WEAK void ReportAudioStub(void*, int32, float, float) {
    g_audioCount++;
}
WEAK uint16* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const* key) {
    std::strncpy(g_lastTextKey, key, sizeof(g_lastTextKey) - 1);
    ToGxt("stat", g_textBuffer);
    return g_textBuffer;
}
WEAK CRGBA HudColoursGetRGBStub(void*, uint8 index, uint8 alpha)
    asm("_ZN11CHudColours6GetRGBEhh");
WEAK CRGBA HudColoursGetRGBStub(void*, uint8 index, uint8 alpha) {
    return CRGBA(index, 0, 0, alpha);
}
WEAK float GetStatValueStub(uint16) asm("_ZN6CStats12GetStatValueEt");
WEAK float GetStatValueStub(uint16) { return g_statValue; }
static char g_fakePed[0x600];
static char g_fakePedInfo[0x60];
WEAK void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
WEAK void* FindPlayerPedStub(int32) {
    *(char**)(g_fakePed + 0x540) = g_fakePedInfo;
    *(int32*)(g_fakePedInfo + 0x4C) = 1;
    return g_fakePed;
}
WEAK int32 CountMembersStub(void const*)
    asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");
WEAK int32 CountMembersStub(void const*) { return 7; }

WEAK char AudioEngine asm("AudioEngine");
WEAK char TheText asm("TheText");
WEAK char HudColour asm("HudColour");
WEAK char gString[256] asm("gString");
WEAK uint16 gGxtString[400] asm("gGxtString");
WEAK char PedGroups[0x4A0 * 4] asm("_ZN10CPedGroups9ms_groupsE");
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalType RsGlobal asm("RsGlobal") = {{}, 640, 448};

int main() {
    uint16 msg[64], msg2[64];
    ToGxt("hello", msg);
    ToGxt("world", msg2);

    CWidgetHelpText::ConditionSatisfied(1); // no instance: no-op
    {
        CWidgetHelpText help(nullptr,
                             WidgetPosition(0, 0, 100, 50));
        CHECK(CWidgetHelpText::m_pInstance == &help);
        CHECK(help.m_nState == CWidgetHelpText::STATE_IDLE);
        CHECK(help.m_nFlags == 4);
        CHECK_F(help.m_fTextHeight, 20.0f); // sy 20 * 448/448
        CHECK(std::strcmp(help.GetName(), "Help") == 0);
        CHECK(help.GetNumQueuedMessages() == 0);

        help.AddMessageToQueue(msg, false, 0, 0, 0, 1);
        help.AddMessageToQueue(msg, false, 0, 0, 0, 1); // dup
        CHECK(help.GetNumQueuedMessages() == 1);
        CHECK_F(help.m_messages[0].m_fDisplayPeriod, 5.0f);
        help.AddMessageToQueue(msg, true, 42, 10, 100, 2);
        CHECK(help.GetNumQueuedMessages() == 2); // stat dup ok
        CHECK_F(help.m_messages[1].m_fDisplayPeriod, 9.0f);
        CHECK(help.IsStringQueued(msg2) == false);
        CHECK(help.IsStringQueued(msg) == true);

        CWidgetHelpText::ConditionSatisfied(2);
        CHECK_F(help.m_messages[1].m_fDisplayPeriod, 5.0f);
        help.m_messages[0].m_fDisplayPeriod = 9.0f;
        help.ConditionSatisfiedInstance(1);
        CHECK_F(help.m_messages[0].m_fDisplayPeriod, 5.0f);

        // Fill the queue; the 11th message is dropped.
        for (int i = 0; i < 8; i++) {
            uint16 buf[64];
            char text[16];
            std::snprintf(text, sizeof(text), "m%d", i);
            ToGxt(text, buf);
            help.AddMessageToQueue(buf, false, 0, 0, 0, 0);
        }
        CHECK(help.GetNumQueuedMessages() == 10);
        help.AddMessageToQueue(msg2, false, 0, 0, 0, 0);
        CHECK(help.GetNumQueuedMessages() == 10);
        CHECK(help.IsStringQueued(msg2) == false);

        // ClearQueue(false) keeps the current message, shortens it.
        help.ClearQueue(false);
        CHECK(help.GetNumQueuedMessages() == 1);
        CHECK_F(help.m_messages[0].m_fDisplayPeriod, 0.125f);
        help.m_nState = CWidgetHelpText::STATE_WAITING;
        help.m_messages[0].m_fDisplayPeriod = 5.0f;
        help.m_fStateTime = 1.0f;
        help.ClearQueue(false);
        CHECK_F(help.m_fStateTime, 4.875f);
        help.ClearQueue(true);
        CHECK(help.GetNumQueuedMessages() == 0);
        CHECK(help.m_nState == CWidgetHelpText::STATE_IDLE);

        // Top-style state machine.
        help.m_RectScreen = CRect(0, 100, 640, 0);
        help.AddMessageToQueue(msg, false, 0, 0, 0, 0);
        help.AddMessageToQueue(msg2, false, 0, 0, 0, 0);
        CWidget::m_fElapsedTime = 0.0;
        int audio = g_audioCount;
        help.ProcessTopStyle(); // idle -> animating in
        CHECK(help.m_nState ==
              CWidgetHelpText::STATE_ANIMATING_IN);
        CHECK(g_audioCount == audio + 1);
        CWidget::m_fElapsedTime = 10.0;
        help.ProcessTopStyle(); // ratio 1; y-offset moves to 20
        help.ProcessTopStyle(); // y-offset at target -> waiting
        CHECK(help.m_nState == CWidgetHelpText::STATE_WAITING);
        CHECK_F(help.m_fYOffset, 20.0f);
        CHECK_F(help.m_RectScreen.top, 20.0f);
        g_touchReleased = true;
        help.ProcessTopStyle(); // tap ends the wait
        CHECK(help.m_nState ==
              CWidgetHelpText::STATE_TRANSITION_OUT);
        g_touchReleased = false;
        help.ProcessTopStyle(); // shift queue -> transition in
        CHECK(help.m_nState ==
              CWidgetHelpText::STATE_TRANSITION_IN);
        CHECK(GxtEq(help.m_messages[0].m_GxtString, "world"));
        CHECK(help.GetNumQueuedMessages() == 1);
        help.ProcessTopStyle(); // -> waiting
        CHECK(help.m_nState == CWidgetHelpText::STATE_WAITING);
        help.ProcessTopStyle(); // period over -> animating out
        CHECK(help.m_nState ==
              CWidgetHelpText::STATE_ANIMATING_OUT);
        help.ProcessTopStyle(); // y-offset back to 0
        help.ProcessTopStyle(); // -> idle, string cleared
        CHECK(help.m_nState == CWidgetHelpText::STATE_IDLE);
        CHECK(help.GetNumQueuedMessages() == 0);

        // Mid-screen style + client rect + backdrop alphas.
        help.m_RectScreen = CRect(100, 300, 500, 100);
        help.m_fYOffset = 0.0f;
        help.AddMessageToQueue(msg, false, 0, 0, 0, 0);
        CWidget::m_fElapsedTime = 10.0;
        int prints = g_printCount;
        help.ProcessMidScreenStyle(); // idle -> animating, renders
        CHECK(help.m_nState ==
              CWidgetHelpText::STATE_ANIMATING_IN);
        CHECK_F(help.m_RectClient.left, 110.0f);  // inset 10
        CHECK_F(help.m_RectClient.right, 490.0f);
        CHECK_F(help.m_RectClient.bottom, 110.0f);
        CHECK(g_printCount == prints + 1);
        CHECK(g_drawRect4Count >= 1);
        help.ProcessMidScreenStyle(); // -> waiting
        CHECK(help.m_nState == CWidgetHelpText::STATE_WAITING);
        CHECK(g_rect4Alpha[0] == 128); // backdrop fully in
        help.ProcessMidScreenStyle(); // period over -> out
        CHECK(help.m_nState ==
              CWidgetHelpText::STATE_ANIMATING_OUT);
        CHECK(g_rect4Alpha[0] == 128);
        CHECK(g_rect4Alpha[2] == 255);

        // Stat message through mid-screen render.
        help.ClearQueue(true);
        ToGxt("+", msg);
        help.AddMessageToQueue(msg, false, 42, 10, 100, 0);
        help.m_nState = CWidgetHelpText::STATE_WAITING;
        int bars = g_barChartCount;
        help.ProcessMidScreenStyle();
        CHECK(g_barChartCount == bars + 1);
        CHECK(std::strcmp(g_lastTextKey, "STAT042") == 0);
        CHECK_F(g_barPercent, 25.0f); // 25/100
        CHECK(g_barSegments == 3);    // max(10/100, 3) truncated
        CHECK(g_barHeight == 14);     // textHeight 20 * 0.7

        // Gang stat 336 uses the ped group count.
        help.ClearQueue(true);
        help.AddMessageToQueue(msg, false, 336, 1, 10, 0);
        help.RenderStat(0, 0, false, 1.0f);
        CHECK(std::strcmp(g_lastTextKey, "STAT336") == 0);
        CHECK_F(g_barPercent, 70.0f); // 7/10

        // UseTopStyle / Update position id.
        CHECK(help.UseTopStyle() == false);
        g_infoFrame = true;
        CHECK(help.UseTopStyle() == true);
        help.Update();
        CHECK(g_positionId == 114);
        g_infoFrame = false;
        CTouchInterface::m_pWidgets[156] = &help;
        help.m_bEnabled = true;
        CHECK(help.UseTopStyle() == true);
        help.m_bEnabled = false;
        CTouchInterface::m_pWidgets[156] = nullptr;
        help.Update();
        CHECK(g_positionId == 115);
        CHECK(g_baseUpdateCount >= 2);

        // SetFontProps wrap shrinks by widget 41 when enabled.
        help.m_RectScreen = CRect(0, 100, 640, 0);
        help.SetFontProps(msg);
        CHECK_F(g_wrapx, 640.0f - 640.0f * 0.0125f);
        CTouchInterface::m_pWidgets[41] = &help;
        help.m_bCachedEnabled = true;
        help.SetFontProps(msg);
        CHECK_F(g_wrapx, 640.0f - 8.0f - 640.0f);
        help.m_bCachedEnabled = false;
        CTouchInterface::m_pWidgets[41] = nullptr;

        int rects = g_drawRectCount;
        help.Visualize();
        CHECK(g_drawRectCount == rects + 2);
        help.Process(); // mid-screen (nothing enabled)
    }
    CHECK(CWidgetHelpText::m_pInstance == nullptr);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures != 0;
}
