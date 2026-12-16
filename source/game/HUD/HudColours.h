#pragma once

#include "../../core/Types.h"
#include "../Renderer/Sprite2d.h" // CRGBA (canonical)

// CHudColours — FrontEnd/hud_colour.cpp in the original (DWARF
// hud_colour.h:37, byte_size 0x40). All 7 ledger CHudColours
// symbols (C1/C2 alias, SetRGBAValue, GetRGBA, GetIntColour,
// GetRGB, D2) reimplemented in HudColours.cpp from the arm64
// disassembly at 0x51FE10..0x51FF50 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only after Farhan's real-device A/B test).
//
// Layout/signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. No index is ever
// bounds-checked (TERAMATI in every accessor): an index >= 16
// reads/writes past value[16] in the original, preserved here.
//
// NOTE (integration/dedupe, coordinator):
// - CRGBA comes from Renderer/Sprite2d.h; do not include
//   HUD/Font.h, HUD/Radar.h, HUD/MenuManager.h, HUD/Widget.h or
//   HUD/TouchInterface.h next to this header until their minimal
//   CRGBA copies are deduped (pre-existing conflict, not widened
//   here). Radar.cpp, Font.cpp and AERadioTrackManager.cpp carry
//   their own minimal CHudColours declarations plus
//   `extern CHudColours HudColour;`; Hud.cpp, MenuManager.cpp,
//   MenuSystem.cpp, WidgetHelpText.cpp, WidgetPlayerInfo.cpp,
//   LoadingScreen.cpp, Garages.cpp, 3dMarkers.cpp and Darkel.cpp
//   reach GetRGBA/GetRGB through asm-labelled externals or a raw
//   HudColour array. Replace those with this header when
//   integrating; the declared signatures already match.
// - The original CRGBA()/~CRGBA() are inlined empty (no symbol
//   in the locked build, TERAMATI), so the original ctor/dtor
//   make no calls. The canonical Sprite2d.h declares CRGBA()
//   external, so this TU emits calls to it for value[16]
//   (BELUM TERBUKTI until CRGBA itself is reversed and its
//   default ctor becomes inline/empty there). The dtor is
//   D2-only in the original, defined as such in the .cpp.

class CHudColours {
public:
    CRGBA value[16]; // 0x00, hud_colour.h:45 (TERAMATI)

    CHudColours();  // 0x51FE10 (C1/C2)
    ~CHudColours(); // 0x51FF4C (D2 only; no D1 symbol, TERAMATI)

    CRGBA GetRGBA(uint8 index);           // 0x51FED0
    CRGBA GetRGB(uint8 index, uint8 alpha); // 0x51FF28
    uint32 GetIntColour(uint8 index);     // 0x51FEF0, UInt32 DWARF

private:
    // hud_colour.h:48, no DWARF accessibility = private
    // (TERAMATI). Only the ctor uses it (INFERENSI: the ctor's
    // direct constant stores are this setter inlined).
    void SetRGBAValue(uint8 index, uint8 r, uint8 g, uint8 b,
                      uint8 a); // 0x51FEB4
};
VALIDATE_SIZE(CHudColours, 0x40);
VALIDATE_OFFSET(CHudColours, value, 0x0);

// The one instance, 0xC20E91 in the locked build (TERAMATI,
// odd address: it follows CHud's bool8 flags). Declared here,
// not defined: storage ownership at integration is BELUM
// TERBUKTI (tests/collision_stubs.cpp weak-stubs the symbol).
extern CHudColours HudColour;
