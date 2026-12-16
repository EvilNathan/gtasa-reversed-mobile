#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetRouletteSpin — FrontEnd/WidgetRouletteSpin.cpp in the
// original (DWARF WidgetRouletteSpin.h:13, byte_size 0xB8,
// vtable 0x82AF40). All 8 ledger symbols (C1/C2 share
// 0x3874F8) reimplemented in WidgetRouletteSpin.cpp from the
// arm64 disassembly at 0x3874F8..0x3877F8 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Members are public here so VALIDATE_OFFSET and the host
// test can name them (layout/mangling unaffected).
//
// NOTE (integration/dedupe, coordinator): HUD/Font.h and
// Renderer/Sprite2d.h carry their own copies of the types in
// HUD/Widget.h and cannot be included next to it; the
// CFont/CSprite2d methods Widget.h lacks are reached through
// asm-labelled externals in WidgetRouletteSpin.cpp until the
// canonical headers are deduped (same pattern as
// WidgetTapMeter.cpp). The destructor and GetName are inline
// in the original (weak symbols 0x38777C D2 / 0x3877B0 D0 /
// 0x3877EC, TERAMATI; no D1 symbol), so they are inline here
// too; an out-of-line destructor would add a strong D1.

class CWidgetRouletteSpin : public CWidget {
public:
    CSprite2d m_SpriteBallColor; // 0xA8
    int32 m_nBallNumber;         // 0xB0
    // pad 0xB4

    CWidgetRouletteSpin(); // 0x3874F8 (C1 and C2 aliases)
    ~CWidgetRouletteSpin() override {} // 0x38777C D2 / 0x3877B0 D0

    void Draw() override; // 0x387598, slot 5
    // Quirk (TERAMATI): the name string at 0x73E5E0 is
    // literally "Rte Spin", not "Roulette Spin".
    char const* GetName() override { return "Rte Spin"; }
    // 0x3877EC, slot 2
    void SetWidgetValue2(float a, float b) override;
    // 0x3876DC, slot 0x1D
    void Update() override; // 0x387574, slot 0x21
};
VALIDATE_SIZE(CWidgetRouletteSpin, 0xB8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRouletteSpin, m_SpriteBallColor, 0xA8);
VALIDATE_OFFSET(CWidgetRouletteSpin, m_nBallNumber, 0xB0);
#pragma GCC diagnostic pop
