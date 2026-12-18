#pragma once

#include "WidgetRegionLook.h" // CWidgetRegion minimal decl + CWidget

// CWidgetRegionTouchLayoutSelection —
// FrontEnd/WidgetRegionTouchLayoutSelection.cpp in the original
// (DWARF WidgetRegionTouchLayoutSelection.h:6, byte_size 0x118).
// All 12 ledger rows (11 unique functions; C1/C2 share 0x386054)
// reimplemented in WidgetRegionTouchLayoutSelection.cpp from the
// arm64 disassembly at 0x386054..0x3871E8 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. m_nCurrentSelection
// reuses the base tail padding at 0xA4 (TERAMATI). GetName is
// inline in the original (weak symbol 0x3871DC, TERAMATI) and
// GetCurrentSelection has no symbol (inline, INFERENSI body), so
// both are inline here too. The destructor is NOT inline
// (D2 0x3870FC / D0 0x387168, TERAMATI): it destroys the seven
// sprites in reverse order, then tail-calls ~CWidget, skipping
// CWidgetRegion (inline-empty there).
//
// NOTE (integration/dedupe, coordinator): the direct base
// CWidgetRegion is not reversed yet; its minimal declaration is
// reused from HUD/WidgetRegionLook.h. Replace that include with
// HUD/WidgetRegion.h when that batch lands.

class CWidgetRegionTouchLayoutSelection : public CWidgetRegion {
public:
    int32 m_nCurrentSelection;      // 0xA4 (base tail padding)
    int32 m_nInitialSelection;      // 0xA8
    CRect mTitle;                   // 0xAC
    CSprite2d mSpriteOverlay;       // 0xC0
    CRect mClassicSelection;        // 0xC8
    CSprite2d mSpriteCrouch;        // 0xD8
    CSprite2d mSpriteSprint;        // 0xE0
    CSprite2d mSpriteSprintRim;     // 0xE8
    CRect mAdvancedSelection;       // 0xF0
    CSprite2d mSpriteRunningMan;    // 0x100
    CSprite2d mSpriteRunningManBack; // 0x108
    CSprite2d mSpriteAttack;        // 0x110

    CWidgetRegionTouchLayoutSelection(
        char const* textureName,
        WidgetPosition const& pos); // 0x386054
    ~CWidgetRegionTouchLayoutSelection() override; // 0x3870FC

    void BuildRects();          // 0x386240, non-virtual
    void Draw() override;       // 0x3862AC
    void DrawAdaptedButtons();  // 0x386B60, non-virtual
    void DrawClassicButtons();  // 0x386900, non-virtual
    char const* GetName() override { // 0x3871DC
        return "Touch Layout Selection";
    }
    // Inline in the original, no symbol; body INFERENSI.
    // DWARF return type is const int32; top-level const
    // dropped (ignored-qualifier, no ABI/codegen effect).
    int32 GetCurrentSelection() {
        return m_nCurrentSelection;
    }
    bool IsReleased(CVector2D* coords) override; // 0x3870B0
    void OnInitialTouch() override;              // 0x386D58
    void Update() override;                      // 0x386DFC
};
VALIDATE_SIZE(CWidgetRegionTouchLayoutSelection, 0x118);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                m_nCurrentSelection, 0xA4);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                m_nInitialSelection, 0xA8);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection, mTitle, 0xAC);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mSpriteOverlay, 0xC0);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mClassicSelection, 0xC8);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mSpriteCrouch, 0xD8);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mSpriteSprint, 0xE0);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mSpriteSprintRim, 0xE8);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mAdvancedSelection, 0xF0);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mSpriteRunningMan, 0x100);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mSpriteRunningManBack, 0x108);
VALIDATE_OFFSET(CWidgetRegionTouchLayoutSelection,
                mSpriteAttack, 0x110);
#pragma GCC diagnostic pop
