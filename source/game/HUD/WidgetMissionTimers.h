#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetMissionTimers — FrontEnd/WidgetMissionTimers.cpp in the
// original (DWARF WidgetMissionTimers.h:13, byte_size 0xA8, i.e.
// no members beyond the CWidget base, TERAMATI). All 6 ledger
// symbols (C1/C2 alias, Update, Draw, D0, GetName) reimplemented
// in WidgetMissionTimers.cpp from the arm64 disassembly at
// 0x37C274..0x37CCDC of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Signatures are DWARF/mangling of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. The destructor is
// inline in the original (vtable D1 slot points at CWidget's D2,
// only D0 is its own symbol, TERAMATI), hence = default here.
//
// NOTE (integration/dedupe, coordinator): CFont/CSprite2d/
// CTouchInterface declarations come from HUD/Widget.h (minimal);
// the methods it lacks plus CText/TheText, HudColour, RsGlobal,
// CHud::bDrawingVitalStats, CTheScripts::pActiveScripts and
// CUserDisplay::OnscnTimer are reached through asm-labelled
// externals in WidgetMissionTimers.cpp until the canonical
// headers are deduped. COnscreenTimer layout is the canonical
// HUD/OnscreenTimer.h.

class CWidgetMissionTimers : public CWidget {
public:
    CWidgetMissionTimers(char const* textureName,
                         WidgetPosition const& pos); // 0x37C274
    ~CWidgetMissionTimers() override = default;      // D0 0x37CCB0

    void Draw() override;           // 0x37C3C4
    char const* GetName() override; // 0x37CCD4
    void Update() override;         // 0x37C2AC
};
VALIDATE_SIZE(CWidgetMissionTimers, 0xA8);
