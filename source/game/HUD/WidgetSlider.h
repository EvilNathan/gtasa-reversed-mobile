#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetSlider — FrontEnd/WidgetSlider.cpp in the original
// (DWARF WidgetSlider.h:16, byte_size 0x278). All 13 ledger
// symbols (12 unique addresses; C1/C2 ctor aliases share
// 0x387B20) reimplemented in WidgetSlider.cpp from the arm64
// disassembly at 0x387B20..0x388768 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout, flag values and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Members are protected in the original; public here so
// VALIDATE_OFFSET and the host test can name them
// (layout/mangling unaffected). Note m_nNotches sits at 0xA4,
// reusing the CWidget tail padding (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): CRGBA/CRect/CSprite2d/
// CFont/CTouchInterface declarations come from HUD/Widget.h
// (minimal); the methods it lacks (CSprite2d::Draw,
// CTouchInterface::IsTouched) are reached through asm-labelled
// externals in WidgetSlider.cpp until the canonical headers are
// deduped. SetColors is declared in DWARF with no symbol in the
// binary, so it is header-inline here; its body is INFERENSI
// from the member names.

class CWidgetSlider : public CWidget {
public:
    int32 m_nNotches;            // 0x0A4 (base tail padding)
    float m_fNotchValues[100];   // 0x0A8
    float m_fSliderPosition;     // 0x238, 0..1
    int32 m_nCurrentNotch;       // 0x23C
    uint32 m_nSliderFlags;       // 0x240 (pad 0x244)
    CSprite2d m_SpriteThumb;     // 0x248
    CSprite2d m_SpriteNotch;     // 0x250
    CRect m_RectBar;             // 0x258
    CTouchInterface::WidgetIDs m_LeftControlButtonID;  // 0x268
    CTouchInterface::WidgetIDs m_RightControlButtonID; // 0x26C
    CRGBA m_ColorBar;            // 0x270
    CRGBA m_ColorThumb;          // 0x274

    // DWARF WidgetSlider.h:54-60 (const int, TERAMATI).
    static const int32 SLIDER_FLAGS_SHOW_NOTCHES = 1;
    static const int32 SLIDER_FLAGS_ALLOW_RANDOM_ACCESS = 2;
    static const int32 SLIDER_FLAGS_SHOW_FLOATS = 4;
    static const int32 SLIDER_FLAGS_SHOW_INTS = 8;
    static const int32 SLIDER_FLAGS_SHOW_PCT = 16;
    static const int32 SLIDER_FLAGS_SHOW_NONE = 32;
    static const int32 SLIDER_FLAGS_HAS_CONTROL_BUTTONS = 64;

    // Parameter names INFERENSI from their use (DWARF carries
    // none): sliderFlags -> m_nSliderFlags, widgetFlags -> base
    // CWidget flags, numNotches -> m_nNotches.
    CWidgetSlider(char const* textureName,
                  WidgetPosition const& pos, uint32 sliderFlags,
                  uint32 widgetFlags, uint32 numNotches,
                  CTouchInterface::WidgetIDs leftControlButtonID,
                  CTouchInterface::WidgetIDs rightControlButtonID);
    ~CWidgetSlider() override; // 0x388648 (D2) / 0x388688 (D0)

    void Draw() override;            // 0x387F04, vtable slot 5
    char const* GetName() override;  // 0x3886D0, slot 2
    float GetNotchedValue();         // 0x38852C
    float GetTweenedValue();         // 0x3884B0
    float GetWidgetValue() override; // 0x3886DC, slot 7
    void SetupNotches(int32 numNotches, float min, float max);
                                     // 0x387CB4
    void Update() override;          // 0x387CF4, slot 0x21
    // Header-inline in the original (DWARF decl, no symbol);
    // body INFERENSI from the member names.
    void SetColors(CRGBA colourBar, CRGBA colourThumb) {
        m_ColorBar = colourBar;
        m_ColorThumb = colourThumb;
    }
    void SetSliderRange(float min, float max) override;
                                     // 0x3885C4, slot 0x1B
    void SetWidgetValue(float value) override;
                                     // 0x388558, slot 0x1C
};
VALIDATE_SIZE(CWidgetSlider, 0x278);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetSlider, m_nNotches, 0xA4);
VALIDATE_OFFSET(CWidgetSlider, m_fNotchValues, 0xA8);
VALIDATE_OFFSET(CWidgetSlider, m_fSliderPosition, 0x238);
VALIDATE_OFFSET(CWidgetSlider, m_nCurrentNotch, 0x23C);
VALIDATE_OFFSET(CWidgetSlider, m_nSliderFlags, 0x240);
VALIDATE_OFFSET(CWidgetSlider, m_SpriteThumb, 0x248);
VALIDATE_OFFSET(CWidgetSlider, m_SpriteNotch, 0x250);
VALIDATE_OFFSET(CWidgetSlider, m_RectBar, 0x258);
VALIDATE_OFFSET(CWidgetSlider, m_LeftControlButtonID, 0x268);
VALIDATE_OFFSET(CWidgetSlider, m_RightControlButtonID, 0x26C);
VALIDATE_OFFSET(CWidgetSlider, m_ColorBar, 0x270);
VALIDATE_OFFSET(CWidgetSlider, m_ColorThumb, 0x274);
#pragma GCC diagnostic pop
