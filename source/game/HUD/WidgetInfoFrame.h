#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetInfoFrame — FrontEnd/WidgetInfoFrame.cpp in the original
// (DWARF WidgetInfoFrame.h:6, byte_size 0xD0). All 11 ledger
// symbols reimplemented in WidgetInfoFrame.cpp from the arm64
// disassembly at 0x378C34..0x379390 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout, enum values and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Members are public here so VALIDATE_OFFSET and the host test
// can name them (layout/mangling unaffected); RenderRowText has
// no DWARF accessibility, i.e. private in the original, kept
// public here for the same reason. m_nColorType is plain int in
// DWARF (not ColorTypes), TERAMATI.
//
// NOTE (integration/dedupe, coordinator): CFont/CSprite2d
// declarations come from HUD/Widget.h (minimal); the methods it
// lacks (SetRightJustifyWrap, GetHeight, GetStringWidth,
// RenderFontBuffer, 4-colour DrawRect) plus CText/TheText,
// CHud::bDrawingVitalStats, RsGlobal and AsciiToGxtChar are
// reached through asm-labelled externals in WidgetInfoFrame.cpp
// until the canonical headers are deduped.

class CWidgetInfoFrame : public CWidget {
public:
    static CWidgetInfoFrame* m_pChainHead; // 0x8D8EC8
    static CWidgetInfoFrame* m_pChainTail; // 0x8D8ED0

    CWidgetInfoFrame* m_pPrev; // 0xA8
    CWidgetInfoFrame* m_pNext; // 0xB0
    char TextLabel[10];        // 0xB8 (pad 0xC2..0xC3)
    int32 m_nValue;            // 0xC4
    bool m_bHasTitle;          // 0xC8
    bool m_bIsPercentage;      // 0xC9
    bool m_bIsTime;            // 0xCA
    bool m_bIsNumber;          // 0xCB
    int32 m_nColorType;        // 0xCC

    // DWARF WidgetInfoFrame.h:23 (TERAMATI).
    enum ColorTypes {
        WHITE = 0,
        BLUE = 1,
        GREEN = 2,
        RED = 3,
        MONEY = 4,
    };

    // Private in the original (DWARF line 27, no accessibility).
    void RenderRowText(CRect rect, char const* text,
                       float scale); // 0x379060

    CWidgetInfoFrame(char const* textureName,
                     WidgetPosition const& pos); // 0x378C34
    ~CWidgetInfoFrame() override;                // 0x378CA4

    void Draw() override;      // 0x378DA0
    char const* GetName() override; // 0x379384
    void SetWidgetInfo(char* name, float value, bool hasTitle,
                       bool isPercentage, bool isTime,
                       bool isNumber, int32 colorType) override;
                               // 0x3792A4
    void Update() override;    // 0x378D5C

    static bool AnyObjectEnabled(); // 0x37933C
};
VALIDATE_SIZE(CWidgetInfoFrame, 0xD0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetInfoFrame, m_pPrev, 0xA8);
VALIDATE_OFFSET(CWidgetInfoFrame, m_pNext, 0xB0);
VALIDATE_OFFSET(CWidgetInfoFrame, TextLabel, 0xB8);
VALIDATE_OFFSET(CWidgetInfoFrame, m_nValue, 0xC4);
VALIDATE_OFFSET(CWidgetInfoFrame, m_bHasTitle, 0xC8);
VALIDATE_OFFSET(CWidgetInfoFrame, m_bIsPercentage, 0xC9);
VALIDATE_OFFSET(CWidgetInfoFrame, m_bIsTime, 0xCA);
VALIDATE_OFFSET(CWidgetInfoFrame, m_bIsNumber, 0xCB);
VALIDATE_OFFSET(CWidgetInfoFrame, m_nColorType, 0xCC);
#pragma GCC diagnostic pop
