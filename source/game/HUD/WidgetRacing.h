#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetRacing — FrontEnd/WidgetRacing.cpp in the original
// (DWARF WidgetRacing.h:13, byte_size 0xB8, vtable 0x8295D0).
// All 9 ledger symbols (C1/C2 share 0x37F71C) reimplemented in
// WidgetRacing.cpp from the arm64 disassembly at
// 0x37F71C..0x37FCE0 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members are public
// here so VALIDATE_OFFSET and the host test can name them
// (layout/mangling unaffected). m_nPlace sits at 0xA4, inside
// the base class tail padding (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): HUD/Font.h,
// HUD/TouchInterface.h and Renderer/Sprite2d.h carry their own
// CRGBA/CRect/CSprite2d copies and cannot be included next to
// HUD/Widget.h; the CFont/CSprite2d/CTouchInterface methods
// Widget.h lacks are reached through asm-labelled externals in
// WidgetRacing.cpp until the canonical headers are deduped
// (same pattern as WidgetWager.cpp). The destructor and
// GetName are inline in the original (weak symbols 0x37FCB0 D0
// / 0x37FCD4, TERAMATI; no D1/D2 symbol), so they are inline
// here too.

class CWidgetRacing : public CWidget {
public:
    int32 m_nPlace;         // 0xA4
    int32 m_nOpponents;     // 0xA8
    int32 m_nCurrentLap;    // 0xAC
    int32 m_nMaxLaps;       // 0xB0
    int32 m_nTimeInSeconds; // 0xB4

    CWidgetRacing(char const* pszSprite,
                  WidgetPosition const& widgetPos);
    // 0x37F71C (C1 and C2 aliases)
    ~CWidgetRacing() override {} // 0x37FCB0 (D0 only)

    void Draw() override; // 0x37F7A4, slot 5
    char const* GetName() override { return "Race"; }
    // 0x37FCD4, slot 2
    void RenderRowText(char const* pszLabelKey, CRect rectCell,
                       char const* pszValue, float fScale);
    // 0x37FB60
    void SetWidgetValue2(float fCurrentLap,
                         float fMaxLaps) override;
    // 0x37FC88, slot 29
    void SetWidgetValue3(float fPlace, float fOpponents,
                         float fTimeInSeconds) override;
    // 0x37FC98, slot 30
    void Update() override; // 0x37F760, slot 33
};
VALIDATE_SIZE(CWidgetRacing, 0xB8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRacing, m_nPlace, 0xA4);
VALIDATE_OFFSET(CWidgetRacing, m_nOpponents, 0xA8);
VALIDATE_OFFSET(CWidgetRacing, m_nCurrentLap, 0xAC);
VALIDATE_OFFSET(CWidgetRacing, m_nMaxLaps, 0xB0);
VALIDATE_OFFSET(CWidgetRacing, m_nTimeInSeconds, 0xB4);
#pragma GCC diagnostic pop
