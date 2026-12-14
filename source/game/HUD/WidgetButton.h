#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetButton — FrontEnd/WidgetButton.cpp in the original
// (DWARF WidgetButton.h:13, byte_size 0xC8). All 12 ledger
// symbols reimplemented in WidgetButton.cpp from the arm64
// disassembly at 0x3735D8..0x373BE4 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout, flag values and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Members are protected in the original; public here so
// VALIDATE_OFFSET and the host test can name them
// (layout/mangling unaffected). m_nButtonFlags sits at 0xA4,
// reusing the CWidget tail padding (TERAMATI).
//
// NOTE (integration/dedupe, coordinator):
// - CRGBA/CRect/CSprite2d/CHID declarations come from
//   HUD/Widget.h (minimal); the CSprite2d::Draw overloads it
//   lacks are reached through asm-labelled externals in
//   WidgetButton.cpp until the canonical headers are deduped
//   (same pattern as WidgetSlider.cpp).
// - m_StaticSprite (0x8D8E90 in the original) is declared but
//   NOT defined here, to keep this TU's defined-symbol set
//   exactly the 12 ledger functions; its definition (a plain
//   CSprite2d, BSS) still has to be added at integration.
// - GetButtonFlags/SetButtonFlags are declared in DWARF with
//   no symbol in the binary, so they are header-inline here;
//   bodies INFERENSI from the member name.
// - GetFillSpriteTextureName likewise has no symbol; body
//   BELUM TERBUKTI (probably the fill sprite's texture name),
//   so it is declared only, like CWidget::GetSpriteTextureName.

class CWidgetButton : public CWidget {
public:
    static CSprite2d m_StaticSprite; // 0x8D8E90, see note above

    uint32 m_nButtonFlags;  // 0xA4 (base tail padding)
    float m_fPulssateTime;  // 0xA8 (sic, DWARF spelling)
    // pad 0xAC
    CSprite2d m_SpriteFill; // 0xB0
    float m_fFillLevel;     // 0xB8
    float m_fTVTop;         // 0xBC
    float m_fTVBottom;      // 0xC0
    // pad 0xC4

    // DWARF WidgetButton.h:29-33 (const int, TERAMATI).
    static const int32 BUTTON_FLAGS_TURNS_RED = 1;
    static const int32 BUTTON_FLAG_CAN_STICK_DOWN = 2;
    static const int32 BUTTON_FLAG_IS_STUCK_DOWN = 4;
    static const int32 BUTTON_FLAG_IS_HIGHLIGHTED = 8;
    static const int32 BUTTON_FLAG_MAPPING_DISABLED = 16;

    // Parameter names INFERENSI from their use (DWARF carries
    // none): buttonFlags -> m_nButtonFlags, widgetFlags -> base
    // CWidget flags (with CIRCULAR|PRESERVE_ASPECT forced on).
    CWidgetButton(char const* textureName,
                  WidgetPosition const& pos, uint32 buttonFlags,
                  uint32 widgetFlags, HIDMapping mapping);
    // 0x373B60 (D2) / 0x373B94 (D0): m_SpriteFill destructs,
    // then the base. Defined inline because the original emits
    // only weak D2/D0 and no D1 symbol (TERAMATI); an
    // out-of-line definition here would add a strong D1.
    ~CWidgetButton() override {}

    void Draw() override; // 0x373698, vtable slot 5
    void DrawHelpIcon(char const* name, float x, float y,
                      float z, int32 type) override;
                          // 0x37396C, slot 4
    // Static in the original (TERAMATI: no this in DWARF formal
    // parameters or in the disassembly).
    static void DrawHelpIconExplicit(HIDMapping mapping,
                                     char const* name, float x,
                                     float y, float z, int32 type);
                          // 0x373A84
    char const* GetName() override; // 0x373BD0, slot 2, "BTN"
    bool IsButton() override;       // 0x373BDC, slot 9
    void Pulsate() override;        // 0x373848, slot 0x19
    void SetFillSprite(char const* name, float tvTop,
                       float tvBottom); // 0x373954
    void Update() override;             // 0x37362C, slot 0x21

    // Header-inline in the original (DWARF decl, no symbol);
    // bodies INFERENSI from the member name.
    uint32 GetButtonFlags() { return m_nButtonFlags; }
    void SetButtonFlags(uint32 flags) { m_nButtonFlags = flags; }
    // Declared in DWARF, no symbol, body BELUM TERBUKTI; not
    // defined here.
    char const* GetFillSpriteTextureName();
};
VALIDATE_SIZE(CWidgetButton, 0xC8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetButton, m_nButtonFlags, 0xA4);
VALIDATE_OFFSET(CWidgetButton, m_fPulssateTime, 0xA8);
VALIDATE_OFFSET(CWidgetButton, m_SpriteFill, 0xB0);
VALIDATE_OFFSET(CWidgetButton, m_fFillLevel, 0xB8);
VALIDATE_OFFSET(CWidgetButton, m_fTVTop, 0xBC);
VALIDATE_OFFSET(CWidgetButton, m_fTVBottom, 0xC0);
#pragma GCC diagnostic pop
