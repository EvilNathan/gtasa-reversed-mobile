#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonVehicleShoot — FrontEnd/WidgetButtonVehicleShoot.cpp
// in the original (DWARF WidgetButtonVehicleShoot.h:13, byte_size
// 0xC8, public CWidgetButton, no members of its own). All 8 ledger
// symbols reimplemented in WidgetButtonVehicleShoot.cpp from the
// arm64 disassembly at 0x375448..0x3756AC of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. UpdatePosition is
// private in the original (DWARF: no accessibility, declared
// before the public ctor, TERAMATI); it is public here so the
// host test can call it (layout/mangling unaffected).
//
// NOTE (integration/dedupe, coordinator): HUD/TouchInterface.h
// cannot be included next to WidgetButton.h/Widget.h (it carries
// its own copies of HIDMapping/WidgetPosition/CRGBA/CRect/
// CSprite2d/CHID/CWidget, see its dedupe note), so
// CTouchInterface::GetWidgetPosition(WidgetPositionIDs, ...) is
// reached through an asm-labelled external in the .cpp, using the
// WidgetPositionIDs values from TouchInterface.h (TERAMATI
// there). CHID comes from Widget.h's minimal declaration.

class CWidgetButtonVehicleShoot : public CWidgetButton {
public:
    // 0x37551C, private in the original (see note above).
    void UpdatePosition();

    // Parameter names INFERENSI from their use (DWARF carries
    // none): textureName -> base sprite, pos -> base position.
    // 0x375448 (C1=C2, one address).
    CWidgetButtonVehicleShoot(char const* textureName,
                              WidgetPosition const& pos,
                              HIDMapping mapping);
    // Inline in the original (only weak D0 0x375664, no D1/D2
    // symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonVehicleShoot() override {}

    void Update() override; // 0x375488, vtable slot 0x21
    bool IsTouched(CVector2D* coords) override;
                            // 0x3755AC, slot 0x14
    // Inline in the original (weak 0x3756A0, TERAMATI).
    char const* GetName() override { return "BTN VEH SHOOT"; }
                            // slot 2
    bool IsHeldDown() override; // 0x3755F4, slot 0xB
};
VALIDATE_SIZE(CWidgetButtonVehicleShoot, 0xC8);
// No members of its own (DWARF, TERAMATI), so no offsets to
// validate beyond the base's in WidgetButton.h/Widget.h.
