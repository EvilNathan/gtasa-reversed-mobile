#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetVitalStats — FrontEnd/WidgetVitalStats.cpp in the
// original (DWARF WidgetVitalStats.h:13, byte_size 0xA8, exactly
// the CWidget base size: no members of its own, TERAMATI). All 6
// ledger symbols (C1/C2 alias, Update, Draw, D0, GetName)
// reimplemented in WidgetVitalStats.cpp from the arm64
// disassembly at 0x3893BC..0x389BFC of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Vtable slots (DWARF):
// dtor 0/1, GetName 2, Draw 5, Update 0x21. The destructor is
// inline in the original (only D0 is its own symbol, calling
// CWidget's D2 then operator delete, TERAMATI), hence = default.
//
// NOTE (integration/dedupe, coordinator): CFont/CSprite2d/CRGBA/
// CRect declarations come from HUD/Widget.h (minimal); the
// methods and globals it lacks (CFont::GetStringWidth/GetHeight/
// RenderFontBuffer, CSprite2d 4-colour DrawRect/DrawBarChart,
// CText/TheText, gString, CWorld::Players/PlayerInFocus,
// CClock::CurrentDay, CStats::GetStatValue/StatReactionValue,
// CWeaponInfo::GetSkillStatIndex, CPedIntelligence::GetTaskSwim,
// FindPlayerPed/Vehicle) are reached through asm-labelled
// externals in WidgetVitalStats.cpp until the canonical headers
// are deduped.

class CWidgetVitalStats : public CWidget {
public:
    CWidgetVitalStats(char const* textureName,
                      WidgetPosition const& pos); // 0x3893BC
    ~CWidgetVitalStats() override = default;      // D0 0x389BCC

    void Draw() override;           // 0x389420
    char const* GetName() override; // 0x389BF0
    void Update() override;         // 0x3893FC
};
VALIDATE_SIZE(CWidgetVitalStats, 0xA8);
