#include "WidgetHelpText.h"

#include "../Core/Stats.h" // CStats::GetStatValue

#include <cmath>
#include <cstdio>

// CWidgetHelpText, reversed from libGTASA.so arm64
// 0x3766C4..0x3781FC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
bool InfoFrameAnyObjectEnabled()
    asm("_ZN16CWidgetInfoFrame16AnyObjectEnabledEv");
bool ButtonAnimatedAnyObjectEnabled()
    asm("_ZN21CWidgetButtonAnimated16AnyObjectEnabledEv");
void GetWidgetPosition(int32 id, float& x, float& y, float& sx,
                       float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
bool TouchIsReleased(int32 id, CVector2D* coords, int32 priority)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
void FontSetJustify(uint8 on) asm("_ZN5CFont10SetJustifyEh");
void FontSetDropShadowPosition(int8 pos)
    asm("_ZN5CFont21SetDropShadowPositionEa");
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");
int16 FontGetNumberLines(float x, float y, uint16* text)
    asm("_ZN5CFont14GetNumberLinesEffPt");
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
void DrawBarChart(float x, float y, uint16 width, uint8 height,
                  float percentage, int8 progressAdd,
                  uint8 drawPercentage, uint8 drawBorder,
                  CRGBA colour1, CRGBA colour2)
    asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
extern char AudioEngine asm("AudioEngine");
void ReportFrontendAudioEvent(void* self, int32 event, float a,
                              float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
extern char TheText asm("TheText");
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");
extern char HudColour asm("HudColour");
CRGBA HudColoursGetRGB(void* self, uint8 index, uint8 alpha)
    asm("_ZN11CHudColours6GetRGBEhh");
extern char gString[] asm("gString");
extern uint16 gGxtString[] asm("gGxtString");
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
extern char PedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
int32 CountMembersExcludingLeader(void const* self)
    asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");

// RsGlobal: only the screen size fields are claimed (TERAMATI).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

namespace {
float AdvanceStateTime(float stateTime, float cap) {
    return std::fmin(
        (float)(CWidget::m_fElapsedTime + (double)stateTime), cap);
}
uint8 AlphaByte(float alpha) {
    return (uint8)(int32)(alpha * 255.0f);
}
void PlayHelpSound() {
    ext::ReportFrontendAudioEvent(&ext::AudioEngine, 0x20, 0.0f,
                                  1.0f);
}
// Font setup shared by SetFontProps and ProcessMidScreenStyle
// (inlined in both in the original, TERAMATI).
float SetHelpFont(float textAlpha, float textHeight) {
    CFont::SetProportional(1);
    CFont::SetOrientation(1);
    ext::FontSetJustify(0);
    CFont::SetFontStyle(1);
    CFont::SetBackground(0, 0);
    ext::FontSetDropShadowPosition(0);
    CFont::SetColor(CRGBA(255, 255, 255, AlphaByte(textAlpha)));
    CFont::SetScale(1.0f);
    float scale = textHeight /
                  std::fmax(ext::FontGetHeight(false), 1.0f) * 0.75f;
    CFont::SetScale(scale);
    return scale;
}
} // namespace

CWidgetHelpText* CWidgetHelpText::m_pInstance;

// 0x3766C4. Base flags 4 (unnamed in DWARF), HID mapping unknown.
CWidgetHelpText::CWidgetHelpText(char const* textureName,
                                 WidgetPosition const& pos)
    : CWidget(textureName, pos, 4, HID_MAPPING_UNKNOWN),
      m_fTextAlpha(0.0f),
      m_fBackdropAlpha(0.0f),
      m_fStateTime(0.0f),
      m_nState(STATE_IDLE),
      m_fTextHeight(0.0f),
      m_fYOffset(0.0f) {
    m_pInstance = this;
    float x = 0.0f, y = 0.0f, sx = 0.0f, sy = 0.0f;
    ext::GetWidgetPosition(114, x, y, sx, sy);
    m_fTextHeight =
        sy * ((float)ext::RsGlobal.maximumHeight / 448.0f);
}

// 0x3768A4 (D1/D2). Quirk: clears m_pInstance unconditionally,
// even if another instance replaced it.
CWidgetHelpText::~CWidgetHelpText() { m_pInstance = nullptr; }

// 0x376904. Quirk: a full queue (last slot occupied) drops the
// message silently; duplicates are only rejected for non-stat
// messages.
void CWidgetHelpText::AddMessageToQueue(uint16* text,
                                        bool longDisplay,
                                        uint16 statID, float statRate,
                                        float statMaxValue,
                                        uint32 conditionFlag) {
    if (CMessages::GetGxtStringLength(m_messages[9].m_GxtString))
        return;
    if (!statID && IsStringQueued(text))
        return;
    for (int i = 0; i < 10; i++) {
        if (!CMessages::GetGxtStringLength(
                m_messages[i].m_GxtString)) {
            // In-place (triage r15, A/B diff @206): assigning a
            // QueuedMessage temporary copied the uninitialised
            // GxtString tail past the terminator into the queue
            // slot; the original leaves the destination tail.
            QueuedMessage& msg = m_messages[i];
            msg.Clear();
            CMessages::GxtStringCopy(msg.m_GxtString, text, 400);
            msg.m_fDisplayPeriod = longDisplay ? 9.0f : 5.0f;
            msg.m_nStatID = statID;
            msg.m_fStatRate = statRate;
            msg.m_fStatMaxValue = statMaxValue;
            msg.m_nConditionFlag = conditionFlag;
            return;
        }
    }
}

// 0x376AC4
bool CWidgetHelpText::IsStringQueued(uint16* text) {
    for (int i = 0; i < 10; i++)
        if (CMessages::GxtStringCompare(text,
                                        m_messages[i].m_GxtString,
                                        400))
            return true;
    return false;
}

// 0x376BF0
void CWidgetHelpText::Process() {
    if (UseTopStyle())
        ProcessTopStyle();
    else
        ProcessMidScreenStyle();
}

// 0x376C28. Widget indices TERAMATI; names from the
// CTouchInterface batch (64/65 steering/touch-layout selection,
// 180/177/181/176/183 wager/racing/pool/mission-timers/
// vital-stats, 156 shop).
bool CWidgetHelpText::UseTopStyle() {
    if (ext::InfoFrameAnyObjectEnabled())
        return true;
    if (ext::ButtonAnimatedAnyObjectEnabled())
        return true;
    static const int32 ids[] = {64, 65, 180, 177,
                                181, 176, 183, 156};
    for (int32 id : ids) {
        CWidget* widget = CTouchInterface::m_pWidgets[id];
        if (widget && widget->GetEnabled())
            return true;
    }
    return false;
}

// 0x376CE4. State machine over m_messages[0]; transitions out of
// the animating states also require m_fYOffset to have reached
// its target exactly (float equality, quirk kept).
void CWidgetHelpText::ProcessTopStyle() {
    int32 lines = SetFontProps(
        m_messages[m_nState == STATE_TRANSITION_OUT ? 1 : 0]
            .m_GxtString);
    float targetY = 0.0f;
    switch (m_nState) {
    case STATE_IDLE:
        m_fTextAlpha = 0.0f;
        m_fBackdropAlpha = 0.0f;
        if (CMessages::GetGxtStringLength(
                m_messages[0].m_GxtString)) {
            m_fStateTime = 0.0f;
            m_nState = STATE_ANIMATING_IN;
            PlayHelpSound();
        }
        break;
    case STATE_ANIMATING_IN:
    case STATE_TRANSITION_IN: {
        m_fStateTime = AdvanceStateTime(m_fStateTime, 0.325f);
        float ratio =
            std::fmin(m_fStateTime / 0.325f, 1.0f);
        m_fTextAlpha = ratio;
        if (m_nState == STATE_ANIMATING_IN)
            m_fBackdropAlpha = ratio;
        else
            m_fBackdropAlpha = 1.0f;
        targetY = m_fTextHeight * (float)lines;
        if (ratio == 1.0f && m_fYOffset == targetY) {
            m_fStateTime = 0.0f;
            m_nState = STATE_WAITING;
        }
        break;
    }
    case STATE_WAITING: {
        m_fStateTime = AdvanceStateTime(
            m_fStateTime, m_messages[0].m_fDisplayPeriod);
        m_fTextAlpha = 1.0f;
        m_fBackdropAlpha = 1.0f;
        targetY = m_fTextHeight * (float)lines;
        if (ext::TouchIsReleased(162, nullptr, 1))
            m_fStateTime = m_messages[0].m_fDisplayPeriod;
        if (m_fStateTime == m_messages[0].m_fDisplayPeriod) {
            m_nState = CMessages::GetGxtStringLength(
                           m_messages[1].m_GxtString)
                           ? STATE_TRANSITION_OUT
                           : STATE_ANIMATING_OUT;
            m_fStateTime = 0.0f;
        }
        break;
    }
    case STATE_TRANSITION_OUT: {
        m_fStateTime = AdvanceStateTime(m_fStateTime, 0.325f);
        m_fBackdropAlpha = 1.0f;
        m_fTextAlpha =
            1.0f - std::fmin(m_fStateTime / 0.325f, 1.0f);
        targetY = m_fTextHeight * (float)lines;
        if (m_fTextAlpha == 0.0f && m_fYOffset == targetY) {
            for (int i = 0; i < 9; i++)
                m_messages[i] = m_messages[i + 1];
            m_messages[9].Clear();
            m_fStateTime = 0.0f;
            m_nState = STATE_TRANSITION_IN;
            PlayHelpSound();
        }
        break;
    }
    case STATE_ANIMATING_OUT: {
        m_fStateTime = AdvanceStateTime(m_fStateTime, 0.325f);
        m_fTextAlpha = m_fBackdropAlpha =
            1.0f - std::fmin(m_fStateTime / 0.325f, 1.0f);
        if (m_fTextAlpha == 0.0f && m_fYOffset == 0.0f) {
            // Quirk: only the string is cleared, fields stay.
            AsciiToGxtChar("", m_messages[0].m_GxtString);
            m_fStateTime = 0.0f;
            m_nState = STATE_IDLE;
        }
        break;
    }
    default:
        break;
    }
    if (targetY > m_fYOffset)
        m_fYOffset = std::fmin(
            targetY,
            (float)((double)m_fYOffset +
                    CWidget::m_fElapsedTime * 0.225 *
                        (double)ext::RsGlobal.maximumHeight));
    else if (targetY < m_fYOffset)
        m_fYOffset = std::fmax(
            targetY,
            (float)((double)m_fYOffset +
                    CWidget::m_fElapsedTime * -0.225 *
                        (double)ext::RsGlobal.maximumHeight));
    m_RectScreen.top = m_RectScreen.bottom + m_fYOffset;
    if (m_nState != STATE_IDLE)
        RenderTopStyle();
}

// 0x377174. Same state machine, rendered mid-screen; unlike the
// top style it renders in every state (including idle with a
// queued message) and returns early only on an empty queue head.
void CWidgetHelpText::ProcessMidScreenStyle() {
    float inset =
        std::fabs(m_RectScreen.right - m_RectScreen.left) * 0.025f;
    m_RectClient.left = m_RectScreen.left + inset;
    m_RectClient.top = m_RectScreen.top - inset;
    m_RectClient.right = m_RectScreen.right - inset;
    m_RectClient.bottom = m_RectScreen.bottom + inset;
    if (!CMessages::GetGxtStringLength(m_messages[0].m_GxtString))
        return;
    switch (m_nState) {
    case STATE_IDLE:
        m_fTextAlpha = 0.0f;
        m_fBackdropAlpha = 0.0f;
        if (CMessages::GetGxtStringLength(
                m_messages[0].m_GxtString)) {
            m_fStateTime = 0.0f;
            m_nState = STATE_ANIMATING_IN;
            PlayHelpSound();
        }
        break;
    case STATE_ANIMATING_IN:
    case STATE_TRANSITION_IN: {
        m_fStateTime = AdvanceStateTime(m_fStateTime, 0.325f);
        float ratio = std::fmin(m_fStateTime / 0.325f, 1.0f);
        m_fTextAlpha = ratio;
        m_fBackdropAlpha =
            m_nState == STATE_ANIMATING_IN ? ratio : 1.0f;
        if (ratio == 1.0f) {
            m_fStateTime = 0.0f;
            m_nState = STATE_WAITING;
        }
        break;
    }
    case STATE_WAITING: {
        m_fTextAlpha = 1.0f;
        m_fBackdropAlpha = 1.0f;
        float oldStateTime = m_fStateTime;
        m_fStateTime = AdvanceStateTime(
            m_fStateTime, m_messages[0].m_fDisplayPeriod);
        if (ext::TouchIsReleased(162, nullptr, 1)) {
            m_fStateTime = m_messages[0].m_fDisplayPeriod;
            // Quirk: compares the pre-update state time, so a
            // tap only takes effect on the following frame.
            if (oldStateTime != m_messages[0].m_fDisplayPeriod)
                break;
        } else if (m_fStateTime !=
                   m_messages[0].m_fDisplayPeriod) {
            break;
        }
        m_nState = CMessages::GetGxtStringLength(
                       m_messages[1].m_GxtString)
                       ? STATE_TRANSITION_OUT
                       : STATE_ANIMATING_OUT;
        m_fStateTime = 0.0f;
        break;
    }
    case STATE_TRANSITION_OUT: {
        m_fStateTime = AdvanceStateTime(m_fStateTime, 0.325f);
        m_fBackdropAlpha = 1.0f;
        m_fTextAlpha =
            1.0f - std::fmin(m_fStateTime / 0.325f, 1.0f);
        if (m_fTextAlpha == 0.0f) {
            for (int i = 0; i < 9; i++)
                m_messages[i] = m_messages[i + 1];
            m_messages[9].Clear();
            m_fStateTime = 0.0f;
            m_nState = STATE_TRANSITION_IN;
            PlayHelpSound();
        }
        break;
    }
    case STATE_ANIMATING_OUT:
        m_fStateTime = AdvanceStateTime(m_fStateTime, 0.325f);
        m_fTextAlpha = m_fBackdropAlpha =
            1.0f - std::fmin(m_fStateTime / 0.325f, 1.0f);
        if (m_fTextAlpha == 0.0f) {
            AsciiToGxtChar("", m_messages[0].m_GxtString);
            m_fStateTime = 0.0f;
            m_nState = STATE_IDLE;
        }
        break;
    default:
        break;
    }

    float scale = SetHelpFont(m_fTextAlpha, m_fTextHeight);
    float lines;
    if (m_messages[0].m_nStatID) {
        CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);
        lines = 2.0f;
    } else {
        CFont::SetWrapx(m_RectClient.right);
        lines = (float)ext::FontGetNumberLines(
            m_RectClient.left, m_RectClient.bottom,
            m_messages[0].m_GxtString);
        while (ext::FontGetHeight(false) * lines >=
               std::fabs(m_RectClient.top - m_RectClient.bottom)) {
            scale *= 0.98f;
            CFont::SetScale(scale);
            lines = (float)ext::FontGetNumberLines(
                m_RectClient.left, m_RectClient.bottom,
                m_messages[0].m_GxtString);
        }
    }
    m_RectClient.top =
        lines * ext::FontGetHeight(false) + m_RectClient.bottom;
    m_RectScreen.top = inset + m_RectClient.top;
    uint8 halfAlpha = (uint8)(int32)(m_fBackdropAlpha * 128.0f);
    uint8 fullAlpha = AlphaByte(m_fBackdropAlpha);
    ext::DrawRect4(m_RectScreen, CRGBA(0, 0, 0, halfAlpha),
                   CRGBA(0, 0, 0, halfAlpha),
                   CRGBA(0, 0, 0, fullAlpha),
                   CRGBA(0, 0, 0, fullAlpha));
    if (m_messages[0].m_nStatID)
        RenderStat(m_RectClient.left, m_RectClient.bottom, true,
                   scale);
    else
        CFont::PrintString(m_RectClient.left, m_RectClient.bottom,
                           m_messages[0].m_GxtString);
}

// 0x377780. Renders m_messages[0] as a stat bar; the message
// string itself is printed after the bar (a "+" prefix in the
// original data marks an increase, TERAMATI from the compare).
void CWidgetHelpText::RenderStat(float x, float y, bool midScreen,
                                float scale) {
    uint16 statID = m_messages[0].m_nStatID;
    std::sprintf(ext::gString,
                 statID <= 9 ? "STAT00%d"
                             : (statID <= 99 ? "STAT0%d" : "STAT%d"),
                 statID);
    uint16* text = ext::TextGet(&ext::TheText, ext::gString);
    float barX = x;
    float barY;
    if (midScreen) {
        float width = ext::FontGetStringWidth(text, 1, 0);
        float clientWidth =
            std::fabs(m_RectClient.right - m_RectClient.left);
        if (width > clientWidth)
            CFont::SetScale(clientWidth / width * scale);
        float height = ext::FontGetHeight(false);
        // Formula TERAMATI as-is (signs included).
        float textY = ext::FontGetHeight(false) -
                      (m_RectClient.top + m_RectClient.bottom) *
                          0.5f -
                      height * 0.1f;
        CFont::PrintString(
            x, textY, ext::TextGet(&ext::TheText, ext::gString));
    } else {
        CFont::PrintString(x, y, text);
    }
    float value;
    if (statID == 336) {
        // Gang members: group id via ped+0x540 -> +0x4C,
        // CPedGroups::ms_groups stride 0x4A0, membership +0x10
        // (offsets TERAMATI, field names BELUM TERBUKTI).
        char* ped = (char*)ext::FindPlayerPed(-1);
        int32 group = *(int32*)(*(char**)(ped + 0x540) + 0x4C);
        value = (float)ext::CountMembersExcludingLeader(
            ext::PedGroups + group * 0x4A0 + 0x10);
    } else {
        value = CStats::GetStatValue(statID);
    }
    float textWidth = ext::FontGetStringWidth(
        ext::TextGet(&ext::TheText, ext::gString), 1, 0);
    if (midScreen) {
        barY = ext::FontGetHeight(false) * 0.1f +
               (m_RectClient.top + m_RectClient.bottom) * 0.5f;
    } else {
        barX = (float)ext::RsGlobal.maximumWidth / 640.0f * 5.0f +
               (textWidth + x);
        barY = (m_RectScreen.top + m_RectScreen.bottom) * 0.5f +
               m_fTextHeight * -0.7f * 0.5f;
    }
    float screenScale = (float)ext::RsGlobal.maximumWidth / 640.0f;
    float barWidth = std::fmin(
        75.0f * screenScale,
        screenScale * -14.0f + (m_RectScreen.right - barX));
    AsciiToGxtChar("+", ext::gGxtString);
    bool increase = CMessages::GxtStringCompare(
        ext::gGxtString, m_messages[0].m_GxtString, 400);
    float percentage = std::fmax(
        value / m_messages[0].m_fStatMaxValue * 100.0f, 2.0f);
    float segments = std::fmax(m_messages[0].m_fStatRate /
                                   m_messages[0].m_fStatMaxValue,
                               3.0f);
    uint8 alpha = AlphaByte(m_fTextAlpha);
    ext::DrawBarChart(
        barX, barY, (uint16)(int32)barWidth,
        (uint8)(int32)(m_fTextHeight * 0.7f), percentage,
        (int8)(int32)segments, 0, 1,
        ext::HudColoursGetRGB(&ext::HudColour, 5, alpha),
        ext::HudColoursGetRGB(&ext::HudColour, increase ? 1 : 0,
                              alpha));
    CFont::PrintString(barX + barWidth + screenScale * 2.0f, barY,
                       m_messages[0].m_GxtString);
}

// 0x377AF4. Returns the wrapped line count. Widget 41 (skip
// cutscene) shrinks the wrap width while it is cached-enabled.
int32 CWidgetHelpText::SetFontProps(uint16* text) {
    float offsetWidth = 0.0f;
    CWidget* widget = CTouchInterface::m_pWidgets[41];
    if (widget && widget->m_bCachedEnabled)
        offsetWidth = std::fabs(widget->m_RectScreen.right -
                                widget->m_RectScreen.left);
    float width = std::fabs(m_RectScreen.right - m_RectScreen.left);
    CFont::SetWrapx(m_RectScreen.right - width * 0.0125f -
                    offsetWidth);
    SetHelpFont(m_fTextAlpha, m_fTextHeight);
    return ext::FontGetNumberLines(
        m_RectScreen.left + width * 0.0125f, m_RectScreen.top,
        text);
}

// 0x377C24
void CWidgetHelpText::RenderTopStyle() {
    CSprite2d::DrawRect(
        m_RectScreen,
        CRGBA(0, 0, 0, AlphaByte(m_fBackdropAlpha)));
    int32 lines = SetFontProps(m_messages[0].m_GxtString);
    float y = m_RectScreen.top +
              ext::FontGetHeight(false) * (float)lines * -1.2f;
    float x = m_RectScreen.left +
              std::fabs(m_RectScreen.right - m_RectScreen.left) *
                  0.0125f;
    if (m_messages[0].m_nStatID)
        RenderStat(x, y, false, 1.0f);
    else
        CFont::PrintString(x, y, m_messages[0].m_GxtString);
}

// 0x377CFC
void CWidgetHelpText::Visualize() {
    CSprite2d::DrawRect(m_RectScreen, CRGBA(255, 255, 255, 255));
    CSprite2d::DrawRect(m_RectClient, CRGBA(128, 128, 128, 255));
}

// 0x377D70
int32 CWidgetHelpText::GetNumQueuedMessages() {
    int32 count = 0;
    for (int i = 0; i < 10; i++)
        if (CMessages::GetGxtStringLength(
                m_messages[i].m_GxtString))
            count++;
    return count;
}

// 0x377E4C. Quirk: duplicated body instead of delegating to
// ConditionSatisfiedInstance; matching messages get their
// display period reset to 5 seconds.
void CWidgetHelpText::ConditionSatisfied(uint32 conditionFlag) {
    if (!m_pInstance)
        return;
    for (int i = 0; i < 10; i++)
        if (m_pInstance->m_messages[i].m_nConditionFlag ==
            conditionFlag)
            m_pInstance->m_messages[i].m_fDisplayPeriod = 5.0f;
}

// 0x377F28
void CWidgetHelpText::ConditionSatisfiedInstance(
    uint32 conditionFlag) {
    for (int i = 0; i < 10; i++)
        if (m_messages[i].m_nConditionFlag == conditionFlag)
            m_messages[i].m_fDisplayPeriod = 5.0f;
}

// 0x377FF4
void CWidgetHelpText::ClearQueue(bool clearCurrent) {
    for (int i = 1; i < 10; i++)
        m_messages[i].Clear();
    if (!clearCurrent &&
        CMessages::GetGxtStringLength(m_messages[0].m_GxtString)) {
        if (m_nState == STATE_WAITING)
            m_fStateTime = std::fmax(
                m_fStateTime,
                m_messages[0].m_fDisplayPeriod - 0.125f);
        else
            m_messages[0].m_fDisplayPeriod = 0.125f;
        return;
    }
    m_messages[0].Clear();
    m_fStateTime = 0.0f;
    m_nState = STATE_IDLE;
}

// 0x3781A8. Position ids 114 (top) / 115 (alt) TERAMATI.
void CWidgetHelpText::Update() {
    ext::GetWidgetPosition(UseTopStyle() ? 114 : 115, m_fOriginX,
                           m_fOriginY, m_fScaleX, m_fScaleY);
    CWidget::Update();
}

// 0x3781F0
char const* CWidgetHelpText::GetName() { return "Help"; }
