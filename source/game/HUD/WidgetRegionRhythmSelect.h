#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetRegionRhythmSelect —
// FrontEnd/WidgetRegionRhythmSelect.cpp in the original
// (DWARF WidgetRegionRhythmSelect.h:8, byte_size 0x110).
// All 7 ledger rows (6 unique functions; C1/C2 share
// 0x382B08) reimplemented in WidgetRegionRhythmSelect.cpp
// from the arm64 disassembly at 0x382B08..0x383514 of the
// locked target build (SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Despite the name the direct base is CWidgetButton, not
// CWidgetRegion (DWARF inheritance, TERAMATI), so IsButton
// comes from the button and IsRegion stays the CWidget
// false. nCurrDir reuses the base tail padding at 0xC4
// (TERAMATI). Members are public here so VALIDATE_OFFSET
// and the host test can name them (layout/mangling
// unaffected; original access BELUM TERBUKTI).
//
// GetName and the destructor are inline in the original
// (weak symbols 0x383508 / D2 0x383438 / D0 0x38349C, no
// D1, TERAMATI), so they are inline here too.
// GetCurrDir/GetPrevDir/GetIsRhythm are declared in DWARF
// with no symbol in the binary (inline in the original);
// bodies INFERENSI from the member names. fCurRadians is
// written by the ctor and never read by Update/Draw
// (TERAMATI in this TU; any other reader BELUM TERBUKTI).

class CWidgetRegionRhythmSelect : public CWidgetButton {
public:
    int32 nCurrDir;         // 0xC4 (base tail padding)
    int32 nPrevDir;         // 0xC8
    int32 nSpritePrevAlpha; // 0xCC
    bool bRhythm;           // 0xD0 (pad 0xD1..0xD3)
    float fRadians;         // 0xD4
    float fCurRadians;      // 0xD8
    CRGBA SpriteNextColor;  // 0xDC
    CRGBA SpritePrevColor;  // 0xE0
    CVector2D vCurrAnchor;  // 0xE4
    CVector2D vCurrPoint;   // 0xEC (pad 0xF4)
    CSprite2d mSpriteNext;    // 0xF8
    CSprite2d mSpritePrev;    // 0x100
    CSprite2d mSpriteCurrent; // 0x108

    CWidgetRegionRhythmSelect(
        char const* textureName,
        WidgetPosition const& pos); // 0x382B08
    ~CWidgetRegionRhythmSelect() override {} // 0x383438

    // Inline in the original, no symbols; bodies INFERENSI.
    // DWARF return types are const int/const bool; the
    // qualifier is dropped here (mangling unaffected).
    int32 GetCurrDir() { return nCurrDir; }
    int32 GetPrevDir() { return nPrevDir; }
    bool GetIsRhythm() { return bRhythm; }

    char const* GetName() override { // 0x383508
        return "Rhythm";
    }
    void Update() override; // 0x382C50, slot 0x21
    void Draw() override;   // 0x38333C, slot 5
};
VALIDATE_SIZE(CWidgetRegionRhythmSelect, 0x110);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, nCurrDir, 0xC4);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, nPrevDir, 0xC8);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, nSpritePrevAlpha,
                0xCC);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, bRhythm, 0xD0);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, fRadians, 0xD4);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, fCurRadians, 0xD8);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, SpriteNextColor,
                0xDC);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, SpritePrevColor,
                0xE0);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, vCurrAnchor, 0xE4);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, vCurrPoint, 0xEC);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, mSpriteNext, 0xF8);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, mSpritePrev, 0x100);
VALIDATE_OFFSET(CWidgetRegionRhythmSelect, mSpriteCurrent,
                0x108);
#pragma GCC diagnostic pop
