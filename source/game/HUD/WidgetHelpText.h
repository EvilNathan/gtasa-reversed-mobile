#pragma once

#include "Messages.h" // CMessages Gxt helpers (QueuedMessage inline)
#include "Widget.h"   // CWidget base (canonical)

// CWidgetHelpText — FrontEnd/WidgetHelpText.cpp in the original
// (DWARF WidgetHelpText.h:71, byte_size 0x20D8). All 21 ledger
// symbols reimplemented in WidgetHelpText.cpp from the arm64
// disassembly at 0x3766C4..0x3781FC of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout, constants and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. Members are
// private in the original; public here so VALIDATE_OFFSET and the
// host test can name them (layout/mangling unaffected). The first
// derived member reuses the base tail padding at 0xA4 (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): CFont/CSprite2d/
// CTouchInterface declarations come from HUD/Widget.h (minimal);
// the methods it lacks are reached through asm-labelled externals
// in WidgetHelpText.cpp until the canonical headers are deduped.

void AsciiToGxtChar(char const* ascii, uint16* gxt); // external

// QueuedMessage (DWARF WidgetHelpText.h:19, size 0x334). Ctors and
// Clear are header-inline in the original (no symbols, TERAMATI);
// bodies INFERENSI from the inlined pattern at every call site
// (AsciiToGxtChar("", ...) plus zeroed fields).
struct QueuedMessage {
    uint16 m_GxtString[400]; // 0x000
    float m_fDisplayPeriod;  // 0x320
    uint16 m_nStatID;        // 0x324 (pad 0x326)
    float m_fStatRate;       // 0x328
    float m_fStatMaxValue;   // 0x32C
    uint32 m_nConditionFlag; // 0x330

    QueuedMessage() { Clear(); }
    QueuedMessage(uint16* text, float displayPeriod, uint16 statID,
                  float statRate, float statMaxValue,
                  uint32 conditionFlag) {
        Clear();
        CMessages::GxtStringCopy(m_GxtString, text, 400);
        m_fDisplayPeriod = displayPeriod;
        m_nStatID = statID;
        m_fStatRate = statRate;
        m_fStatMaxValue = statMaxValue;
        m_nConditionFlag = conditionFlag;
    }
    QueuedMessage(QueuedMessage const&) = default;
    QueuedMessage& operator=(QueuedMessage const&) = default;

    void Clear() {
        AsciiToGxtChar("", m_GxtString);
        m_fDisplayPeriod = 0.0f;
        m_nStatID = 0;
        m_fStatRate = 0.0f;
        m_fStatMaxValue = 0.0f;
        m_nConditionFlag = 0;
    }
};
VALIDATE_SIZE(QueuedMessage, 0x334);
VALIDATE_OFFSET(QueuedMessage, m_GxtString, 0x0);
VALIDATE_OFFSET(QueuedMessage, m_fDisplayPeriod, 0x320);
VALIDATE_OFFSET(QueuedMessage, m_nStatID, 0x324);
VALIDATE_OFFSET(QueuedMessage, m_fStatRate, 0x328);
VALIDATE_OFFSET(QueuedMessage, m_fStatMaxValue, 0x32C);
VALIDATE_OFFSET(QueuedMessage, m_nConditionFlag, 0x330);

class CWidgetHelpText : public CWidget {
public:
    // DWARF WidgetHelpText.h:75-80 (const int, TERAMATI).
    static const int32 STATE_IDLE = 0;
    static const int32 STATE_ANIMATING_IN = 1;
    static const int32 STATE_WAITING = 2;
    static const int32 STATE_TRANSITION_OUT = 3;
    static const int32 STATE_TRANSITION_IN = 4;
    static const int32 STATE_ANIMATING_OUT = 5;

    static CWidgetHelpText* m_pInstance; // 0x8D8EC0

    float m_fTextAlpha;     // 0xA4 (base tail padding)
    float m_fBackdropAlpha; // 0xA8
    float m_fStateTime;     // 0xAC
    int32 m_nState;         // 0xB0
    float m_fTextHeight;    // 0xB4
    float m_fYOffset;       // 0xB8
    CRect m_RectClient;     // 0xBC
    QueuedMessage m_messages[10]; // 0xCC

    // DWARF WidgetHelpText.h:109-122 (const int, TERAMATI).
    static const int32 CONDITION_FLAG_ENTER_CAR = 1;
    static const int32 CONDITION_FLAG_ACCELERATE = 2;
    static const int32 CONDITION_FLAG_MOVE_CARL = 4;
    static const int32 CONDITION_FLAG_BRAKE = 8;
    static const int32 CONDITION_FLAG_RECRUIT_GANG_MEMBER = 16;
    static const int32 CONDITION_FLAG_BUNNY_HOP = 32;
    static const int32 CONDITION_FLAG_RADIO_STATION = 64;
    static const int32 CONDITION_FLAG_ANSWER_PHONE = 128;
    static const int32 CONDITION_FLAG_ATTACK = 256;
    static const int32 CONDITION_FLAG_VIEW_STATS = 512;
    static const int32 CONDITION_FLAG_CLIMB = 1024;
    static const int32 CONDITION_FLAG_CYCLE_TARGETS = 2048;
    static const int32 CONDITION_FLAG_CROUCH = 4096;
    static const int32 CONDITION_FLAG_GRAB = 8192;

    CWidgetHelpText(char const* textureName,
                    WidgetPosition const& pos); // 0x3766C4
    ~CWidgetHelpText() override;                // 0x3768A4

    void AddMessageToQueue(uint16* text, bool longDisplay,
                           uint16 statID, float statRate,
                           float statMaxValue,
                           uint32 conditionFlag); // 0x376904
    static void ConditionSatisfied(uint32 conditionFlag); // 0x377E4C
    void ClearQueue(bool clearCurrent);                   // 0x377FF4
    char const* GetName() override;                       // 0x3781F0
    int32 GetNumQueuedMessages();                         // 0x377D70
    bool IsStringQueued(uint16* text);                    // 0x376AC4
    void Process();                                       // 0x376BF0
    void Update() override;                               // 0x3781A8
    void Visualize() override;                            // 0x377CFC

    // Private in the original (DWARF lines 96-102).
    void ConditionSatisfiedInstance(uint32 conditionFlag); // 0x377F28
    void RenderTopStyle();                                 // 0x377C24
    void ProcessMidScreenStyle();                          // 0x377174
    void ProcessTopStyle();                                // 0x376CE4
    void RenderStat(float x, float y, bool midScreen,
                    float scale);                          // 0x377780
    int32 SetFontProps(uint16* text);                      // 0x377AF4
    bool UseTopStyle();                                    // 0x376C28
};
VALIDATE_SIZE(CWidgetHelpText, 0x20D8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetHelpText, m_fTextAlpha, 0xA4);
VALIDATE_OFFSET(CWidgetHelpText, m_fBackdropAlpha, 0xA8);
VALIDATE_OFFSET(CWidgetHelpText, m_fStateTime, 0xAC);
VALIDATE_OFFSET(CWidgetHelpText, m_nState, 0xB0);
VALIDATE_OFFSET(CWidgetHelpText, m_fTextHeight, 0xB4);
VALIDATE_OFFSET(CWidgetHelpText, m_fYOffset, 0xB8);
VALIDATE_OFFSET(CWidgetHelpText, m_RectClient, 0xBC);
VALIDATE_OFFSET(CWidgetHelpText, m_messages, 0xCC);
#pragma GCC diagnostic pop
