#pragma once

#include "WidgetRegion.h" // CWidgetRegion canonical base + CWidget

// CWidgetRegionGang — FrontEnd/WidgetRegionGang.cpp in the
// original (DWARF WidgetRegionGang.h:13, byte_size 0xC8,
// vtable 0x829F10). All 8 ledger rows (7 unique addresses;
// C1/C2 share 0x381144) reimplemented in WidgetRegionGang.cpp
// from the arm64 disassembly at 0x381144..0x3815DC of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device.
//
// Layout, member names and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// mTitle reuses the base tail padding at 0xA4 (TERAMATI, same
// trick as CWidgetRegionSprint::m_bTouched). GetName and the
// destructor are inline in the original (weak symbols
// 0x3815D0 / 0x381540 D2 / 0x381584 D0, TERAMATI; no D1
// symbol), so they are inline here too; Draw is the key
// function. BuildRects is non-virtual (DWARF, TERAMATI).
// Members are public here so VALIDATE_OFFSET can name them
// (layout/mangling unaffected); parameter names pszSprite /
// WidgetPos are DWARF (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): the canonical
// HUD/WidgetRegion.h is used for the base, NOT the minimal
// declaration in HUD/WidgetRegionLook.h, so this header must
// not be included together with WidgetRegionLook.h (or the
// headers reusing it) until that declaration is replaced.
// HUD/TouchInterface.h is deliberately not included: its
// CRGBA/CRect/CSprite2d copies conflict with HUD/Widget.h;
// the widget indices used in the .cpp are literals whose
// names come from that header's DWARF enum (TERAMATI there).

class CWidgetRegionGang : public CWidgetRegion {
public:
    CRect mTitle;           // 0xA4 (base tail padding)
    CSprite2d mGangTitle;   // 0xB8
    CSprite2d mSpriteOverlay; // 0xC0

    CWidgetRegionGang(char const* pszSprite,
                      WidgetPosition const& WidgetPos); // 0x381144
    ~CWidgetRegionGang() override {}                    // 0x381540

    char const* GetName() override { return "Gang"; }   // 0x3815D0
    void Draw() override;                               // 0x381444
    void Update() override;                             // 0x38138C
    void BuildRects();                                  // 0x3811DC
};
VALIDATE_SIZE(CWidgetRegionGang, 0xC8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionGang, mTitle, 0xA4);
VALIDATE_OFFSET(CWidgetRegionGang, mGangTitle, 0xB8);
VALIDATE_OFFSET(CWidgetRegionGang, mSpriteOverlay, 0xC0);
#pragma GCC diagnostic pop
