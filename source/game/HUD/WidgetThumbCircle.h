#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetThumbCircle — FrontEnd/WidgetThumbCircle.cpp in the
// original (DWARF WidgetThumbCircle.h:13, byte_size 0x108).
// All 10 ledger symbols (8 unique functions; C1/C2 ctor aliases
// share 0x388C9C, D2/D0 are the inline destructor) reimplemented
// from the arm64 disassembly at 0x388C9C..0x3893BC of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members are protected
// in the original; public here so VALIDATE_OFFSET and the host
// test can name them (layout/mangling unaffected).
//
// NOTE (integration/dedupe, coordinator): CRGBA/CRect/CSprite2d/
// CVector2D/CTouchInterface declarations come from HUD/Widget.h
// (minimal copies); the methods it lacks (CSprite2d::Draw, the
// four-colour CSprite2d::DrawRect, CHID::GetInputType) are
// reached through asm-labelled externals in WidgetThumbCircle.cpp
// until the canonical headers are deduped (same pattern as
// WidgetSlider.cpp). Including Renderer/Sprite2d.h or HUD/HID.h
// next to Widget.h would redefine those classes.
//
// The destructor, GetName and OnInitialTouch are weak symbols in
// the original (TERAMATI, nm 'W'; no D1), i.e. defined inline in
// the header there; they are inline here for the same symbol set.

class CWidgetThumbCircle : public CWidget {
public:
    CSprite2d m_SpriteIndicator;    // 0xA8
    CVector2D m_vecIndicatorOrigin; // 0xB0
    CVector2D m_vecMouseToOrigin;   // 0xB8
    CRect m_RectClient;             // 0xC0
    CRect m_RectTop;                // 0xD0
    CRect m_RectBottom;             // 0xE0
    float m_fPower;                 // 0xF0
    float m_fLosePowerRate;         // 0xF4
    float m_fGainPowerRate;         // 0xF8
    float m_fDragDirection;         // 0xFC
    int32 m_nLastSubsection;        // 0x100 (pad 0x104)

    // Parameter names TERAMATI from DWARF (pszSprite, WidgetPos).
    CWidgetThumbCircle(char const* pszSprite,
                       WidgetPosition const& WidgetPos);
    // 0x389300 (D2) / 0x389334 (D0): indicator sprite destructs,
    // then the base (compiler-generated here, same order).
    ~CWidgetThumbCircle() override {}

    void Draw() override; // 0x388F34, vtable slot 5
    // 0x389370, slot 2.
    char const* GetName() override { return "Circle"; }
    float GetWidgetValue() override; // 0x3892E4, slot 7
    // 0x38937C, slot 0x15: base first, then the touch anchor of
    // the (possibly base-updated) touch index is copied verbatim
    // (TERAMATI; no bounds check on the index, quirk kept).
    void OnInitialTouch() override {
        CWidget::OnInitialTouch();
        m_vecIndicatorOrigin =
            CWidget::m_vecTouchAnchor[m_nTouchIndex];
    }
    void SetWidgetValue(float value) override; // 0x3892EC, 0x1C
    void Update() override;                    // 0x388D24, 0x21
};
VALIDATE_SIZE(CWidgetThumbCircle, 0x108);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetThumbCircle, m_SpriteIndicator, 0xA8);
VALIDATE_OFFSET(CWidgetThumbCircle, m_vecIndicatorOrigin, 0xB0);
VALIDATE_OFFSET(CWidgetThumbCircle, m_vecMouseToOrigin, 0xB8);
VALIDATE_OFFSET(CWidgetThumbCircle, m_RectClient, 0xC0);
VALIDATE_OFFSET(CWidgetThumbCircle, m_RectTop, 0xD0);
VALIDATE_OFFSET(CWidgetThumbCircle, m_RectBottom, 0xE0);
VALIDATE_OFFSET(CWidgetThumbCircle, m_fPower, 0xF0);
VALIDATE_OFFSET(CWidgetThumbCircle, m_fLosePowerRate, 0xF4);
VALIDATE_OFFSET(CWidgetThumbCircle, m_fGainPowerRate, 0xF8);
VALIDATE_OFFSET(CWidgetThumbCircle, m_fDragDirection, 0xFC);
VALIDATE_OFFSET(CWidgetThumbCircle, m_nLastSubsection, 0x100);
#pragma GCC diagnostic pop
