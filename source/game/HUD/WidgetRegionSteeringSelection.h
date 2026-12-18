#pragma once

#include "WidgetRegionLook.h" // CWidgetRegion minimal decl + CWidget

// CWidgetRegionSteeringSelection —
// FrontEnd/WidgetRegionSteeringSelection.cpp in the original
// (DWARF WidgetRegionSteeringSelection.h:6, byte_size 0x130).
// All 11 ledger rows (10 unique functions; C1/C2 share 0x384804)
// reimplemented in WidgetRegionSteeringSelection.cpp from the
// arm64 disassembly at 0x384804..0x385EAC of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. m_nCurrentSelection
// reuses the base tail padding at 0xA4 (TERAMATI). GetName is
// inline in the original (weak symbol 0x385EA4, TERAMATI) and
// GetCurrentSelection has no symbol (inline, INFERENSI body), so
// both are inline here too. The destructor is NOT inline
// (D2 0x385DD4 / D0 0x385E38, TERAMATI; no D1 symbol in the
// binary/ledger): it destroys the six sprites in reverse order,
// then tail-calls ~CWidget, skipping CWidgetRegion
// (inline-empty there).
//
// NOTE (integration/dedupe, coordinator): the direct base
// CWidgetRegion is not reversed yet; its minimal declaration is
// reused from HUD/WidgetRegionLook.h. Replace that include with
// HUD/WidgetRegion.h when that batch lands.

class CWidgetRegionSteeringSelection : public CWidgetRegion {
public:
    int32 m_nCurrentSelection;   // 0xA4 (base tail padding)
    int32 m_nInitialSelection;   // 0xA8
    CRect mTitle;                // 0xAC
    CSprite2d mSpriteOverlay;    // 0xC0
    CRect mInfo;                 // 0xC8
    CRect mAnalogSelection;      // 0xD8
    CSprite2d mSpriteNub;        // 0xE8
    CSprite2d mSpriteCircle;     // 0xF0
    CRect mDigitalSelection;     // 0xF8
    CSprite2d mSpriteLeft;       // 0x108
    CSprite2d mSpriteRight;      // 0x110
    CRect mFlickSelection;       // 0x118
    CSprite2d mSpriteArrow;      // 0x128

    CWidgetRegionSteeringSelection(
        char const* textureName,
        WidgetPosition const& pos); // 0x384804
    ~CWidgetRegionSteeringSelection() override; // 0x385DD4

    void BuildRects();     // 0x384A44, non-virtual
    void Draw() override;  // 0x384B04
    void DrawButtons();    // 0x385564, non-virtual
    char const* GetName() override { // 0x385EA4
        return "Steering Selection";
    }
    // Inline in the original, no symbol; body INFERENSI.
    // DWARF return type is const int32; top-level const
    // dropped (ignored-qualifier, no ABI/codegen effect).
    int32 GetCurrentSelection() {
        return m_nCurrentSelection;
    }
    bool IsReleased(CVector2D* coords) override; // 0x385D70
    void OnInitialTouch() override;              // 0x385938
    void Update() override;                      // 0x385A1C
};
VALIDATE_SIZE(CWidgetRegionSteeringSelection, 0x130);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionSteeringSelection,
                m_nCurrentSelection, 0xA4);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection,
                m_nInitialSelection, 0xA8);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection, mTitle, 0xAC);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection,
                mSpriteOverlay, 0xC0);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection, mInfo, 0xC8);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection,
                mAnalogSelection, 0xD8);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection, mSpriteNub,
                0xE8);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection, mSpriteCircle,
                0xF0);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection,
                mDigitalSelection, 0xF8);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection, mSpriteLeft,
                0x108);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection, mSpriteRight,
                0x110);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection,
                mFlickSelection, 0x118);
VALIDATE_OFFSET(CWidgetRegionSteeringSelection, mSpriteArrow,
                0x128);
#pragma GCC diagnostic pop
