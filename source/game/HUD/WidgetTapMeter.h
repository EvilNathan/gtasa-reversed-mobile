#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetTapMeter — FrontEnd/WidgetTapMeter.cpp in the original
// (DWARF WidgetTapMeter.h:13, byte_size 0xD0, vtable 0x82B2B8).
// All 9 ledger symbols (C1/C2 share 0x388784) reimplemented in
// WidgetTapMeter.cpp from the arm64 disassembly at
// 0x388784..0x388C9C of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout, constants and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Members are public here so VALIDATE_OFFSET and the host test
// can name them (layout/mangling unaffected). m_nState sits at
// 0xA4, inside the base class tail padding (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): HUD/TouchInterface.h
// and Renderer/Sprite2d.h carry their own copies of the types
// in HUD/Widget.h and cannot be included next to it; the
// CTouchInterface/CSprite2d methods Widget.h lacks are reached
// through asm-labelled externals in WidgetTapMeter.cpp until
// the canonical headers are deduped (same pattern as
// WidgetWager.cpp). The destructor and GetName are inline in
// the original (weak symbols 0x388C6C D0 / 0x388C90, TERAMATI;
// no D1/D2 symbol), so they are inline here too.

class CWidgetTapMeter : public CWidget {
public:
    static const int STATE_ANIMATING = 0;
    static const int STATE_DISPLAYING_RESULTS = 1;

    int32 m_nState;            // 0xA4
    float m_fStateTime;        // 0xA8
    float m_fLevel;            // 0xAC
    float m_fLevelInc;         // 0xB0
    float m_fLevelRate;        // 0xB4
    float m_fSuccessLevelMin;  // 0xB8
    float m_fSuccessLevelMax;  // 0xBC
    CRect m_RectClient;        // 0xC0

    CWidgetTapMeter(char const* pszSprite,
                    WidgetPosition const& widgetPos);
    // 0x388784 (C1 and C2 aliases)
    ~CWidgetTapMeter() override {} // 0x388C6C (D0 only)

    void Draw() override; // 0x3888F4, slot 5
    char const* GetName() override { return "Tap"; }
    // 0x388C90, slot 2
    bool RespondToTap(); // 0x388B44, non-virtual
    bool IsReleased(CVector2D* coords) override;
    // 0x388BBC, slot 13
    void SetWidgetValue(float value) override; // 0x388C58, slot 28
    void Update() override;                    // 0x388804, slot 33
};
VALIDATE_SIZE(CWidgetTapMeter, 0xD0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetTapMeter, m_nState, 0xA4);
VALIDATE_OFFSET(CWidgetTapMeter, m_fStateTime, 0xA8);
VALIDATE_OFFSET(CWidgetTapMeter, m_fLevel, 0xAC);
VALIDATE_OFFSET(CWidgetTapMeter, m_fLevelInc, 0xB0);
VALIDATE_OFFSET(CWidgetTapMeter, m_fLevelRate, 0xB4);
VALIDATE_OFFSET(CWidgetTapMeter, m_fSuccessLevelMin, 0xB8);
VALIDATE_OFFSET(CWidgetTapMeter, m_fSuccessLevelMax, 0xBC);
VALIDATE_OFFSET(CWidgetTapMeter, m_RectClient, 0xC0);
#pragma GCC diagnostic pop
