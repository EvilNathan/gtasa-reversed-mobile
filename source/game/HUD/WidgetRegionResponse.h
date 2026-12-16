#pragma once

#include "WidgetRegion.h" // CWidgetRegion canonical base + CWidget

// CWidgetRegionResponse — FrontEnd/WidgetRegionResponse.cpp in
// the original (DWARF WidgetRegionResponse.h:6, byte_size
// 0xA8). All 6 ledger rows (5 unique addresses; C1/C2 share
// 0x3828DC) reimplemented in WidgetRegionResponse.cpp from
// the arm64 disassembly at 0x3828DC..0x382B08 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout, member names and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Both members reuse the base tail padding at 0xA4/0xA5
// (TERAMATI, same trick as CWidgetRegionGang::mTitle), so the
// size stays 0xA8. GetName and the destructor are inline in
// the original (weak symbols 0x382AFC / 0x382AD8 D0, TERAMATI;
// no D1/D2 symbol), so they are inline here too; Draw is the
// key function. GetTapped/GetDoubleTapped are declared in
// DWARF (lines 19-20) with no symbol in the binary, so they
// are inline here with bodies INFERENSI from the names.
// Members are public here so VALIDATE_OFFSET can name them
// (layout/mangling unaffected); parameter names are INFERENSI
// (DWARF carries types only).
//
// NOTE (integration/dedupe, coordinator): the canonical
// HUD/WidgetRegion.h is used for the base, NOT the minimal
// declaration in HUD/WidgetRegionLook.h, so this header must
// not be included together with WidgetRegionLook.h (or the
// headers reusing it) until that declaration is replaced.
// HUD/TouchInterface.h is deliberately not included: its
// CRGBA/CRect/CSprite2d copies conflict with HUD/Widget.h;
// the widget index used in the .cpp is a literal whose name
// comes from that header's DWARF enum (TERAMATI there).

class CWidgetRegionResponse : public CWidgetRegion {
public:
    bool m_bTapped;       // 0xA4 (base tail padding)
    bool m_bDoubleTapped; // 0xA5 (base tail padding)

    CWidgetRegionResponse(char const* textureName,
                          WidgetPosition const& pos); // 0x3828DC
    ~CWidgetRegionResponse() override {}              // 0x382AD8

    char const* GetName() override { return "Response"; }
    // 0x382AFC, slot 2
    void Update() override; // 0x382918, slot 0x21
    void Draw() override;   // 0x382AD4, slot 5 (empty)

    bool GetTapped() { return m_bTapped; }             // INFERENSI
    bool GetDoubleTapped() { return m_bDoubleTapped; } // INFERENSI
};
VALIDATE_SIZE(CWidgetRegionResponse, 0xA8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionResponse, m_bTapped, 0xA4);
VALIDATE_OFFSET(CWidgetRegionResponse, m_bDoubleTapped, 0xA5);
#pragma GCC diagnostic pop
