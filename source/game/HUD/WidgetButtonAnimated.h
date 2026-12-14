#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonAnimated — FrontEnd/WidgetButtonAnimated.cpp in
// the original (DWARF WidgetButtonAnimated.h:13, byte_size
// 0x1F0). All 12 ledger symbols reimplemented in
// WidgetButtonAnimated.cpp from the arm64 disassembly at
// 0x373BE4..0x3742D8 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. Members
// are protected in the original; public here so VALIDATE_OFFSET
// and the host test can name them (layout/mangling unaffected).
// Every instance links itself into the static
// m_pChainHead/m_pChainTail list (append at tail in the ctor,
// unlink in the dtor, TERAMATI).
//
// NOTE (integration/dedupe, coordinator): CRGBA/CSprite2d/CFont/
// CHID declarations come from HUD/Widget.h via WidgetButton.h
// (minimal); the methods it lacks (CSprite2d::Draw,
// CFont::GetHeight/GetStringWidth, CText::Get) are reached
// through asm-labelled externals in WidgetButtonAnimated.cpp
// until the canonical headers are deduped (same pattern as
// WidgetButton.cpp / WidgetHelpText.cpp). The two chain statics
// ARE defined in WidgetButtonAnimated.cpp (original BSS at
// 0x8D8E98/0x8D8EA0), so this TU defines the 12 ledger
// functions plus those 2 data symbols.

class CWidgetButtonAnimated : public CWidgetButton {
public:
    static CWidgetButtonAnimated* m_pChainHead; // 0x8D8E98
    static CWidgetButtonAnimated* m_pChainTail; // 0x8D8EA0

    CWidgetButtonAnimated* m_pPrev; // 0xC8
    CWidgetButtonAnimated* m_pNext; // 0xD0
    CSprite2d m_SpriteDepressed;    // 0xD8
    char m_szText[256];             // 0xE0
    CRGBA m_TextColor;              // 0x1E0
    float m_fTextPctY;              // 0x1E4
    HIDMapping m_HIDMappingInitial; // 0x1E8 (pad 0x1EC)

    // Parameter names INFERENSI from their use (DWARF carries
    // none): textureName -> base sprite, textureNameDepressed
    // -> m_SpriteDepressed (may be nullptr), buttonFlags ->
    // m_nButtonFlags, widgetFlags -> base CWidget flags, text
    // -> m_szText (may be nullptr).
    CWidgetButtonAnimated(char const* textureName,
                          char const* textureNameDepressed,
                          WidgetPosition const& pos,
                          uint32 buttonFlags, uint32 widgetFlags,
                          char const* text, HIDMapping mapping);
    ~CWidgetButtonAnimated() override; // 0x373CFC (D2) /
                                        // 0x373D84 (D0)

    void Draw() override;           // 0x373E88, vtable slot 5
    char const* GetName() override; // 0x3742CC, slot 2, "BTN AN"
    float GetWidgetValue() override; // 0x3742B4, slot 7
    void SetWidgetValue(float value) override;
                                    // 0x374294, slot 0x1C
    void SetWidgetValue2(float a, float b) override;
                                    // 0x37421C, slot 0x1D
    void Update() override;         // 0x373E14, slot 0x21

    // Static in the original (TERAMATI: no this in DWARF formal
    // parameters or in the disassembly).
    static bool AnyObjectEnabled(); // 0x3741D4
};
VALIDATE_SIZE(CWidgetButtonAnimated, 0x1F0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetButtonAnimated, m_pPrev, 0xC8);
VALIDATE_OFFSET(CWidgetButtonAnimated, m_pNext, 0xD0);
VALIDATE_OFFSET(CWidgetButtonAnimated, m_SpriteDepressed, 0xD8);
VALIDATE_OFFSET(CWidgetButtonAnimated, m_szText, 0xE0);
VALIDATE_OFFSET(CWidgetButtonAnimated, m_TextColor, 0x1E0);
VALIDATE_OFFSET(CWidgetButtonAnimated, m_fTextPctY, 0x1E4);
VALIDATE_OFFSET(CWidgetButtonAnimated, m_HIDMappingInitial, 0x1E8);
#pragma GCC diagnostic pop
