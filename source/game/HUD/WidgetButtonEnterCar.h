#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)
#include "../Core/Vector.h" // CVector

// CWidgetButtonEnterCar — FrontEnd/WidgetButtonEnterCar.cpp in
// the original (DWARF WidgetButtonEnterCar.h:13, byte_size 0xE0,
// public CWidgetButton). All 7 ledger symbols reimplemented in
// WidgetButtonEnterCar.cpp from the arm64 disassembly at
// 0x375734..0x375CD8 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members are private
// in the original (declared before the public section); public
// here so VALIDATE_OFFSET and the host test can name them
// (layout/mangling unaffected). m_fRadians reuses the
// CWidgetButton tail padding at 0xC4 (TERAMATI).

class CWidgetButtonEnterCar : public CWidgetButton {
public:
    float m_fRadians;          // 0xC4 (base tail padding)
    CRect m_RectDot;           // 0xC8
    CSprite2d m_SpriteIndicator; // 0xD8

    // Parameter names INFERENSI from their use (DWARF carries
    // none): textureName -> base sprite, pos -> base position.
    // 0x375734 (C1=C2, one address).
    CWidgetButtonEnterCar(char const* textureName,
                          WidgetPosition const& pos);
    // Inline in the original (only weak D2 0x375C2C / D0
    // 0x375C78, no D1 symbol, TERAMATI). Defined inline here
    // too; m_SpriteIndicator destructs, then the base.
    ~CWidgetButtonEnterCar() override {}

    // Inline in the original (weak 0x375CCC, TERAMATI).
    char const* GetName() override { return "BTN EC"; } // slot 2
    void Draw() override; // 0x375BB4, vtable slot 5
    // 0x3757D8. Parameter names/semantics INFERENSI from use:
    // vehicleType selects the icon texture (-1..11),
    // vehicleFlags bit 17 selects the hydraulic icon for
    // type 0, inVehicle (BELUM TERBUKTI) picks the branch,
    // targetPos is the arrow target, modelIndex is compared
    // against 539 (the boat model, INFERENSI).
    void SetEnterCarVehicleType(int32 vehicleType,
                                int32 vehicleFlags, bool inVehicle,
                                CVector const& targetPos,
                                int32 modelIndex);
};
VALIDATE_SIZE(CWidgetButtonEnterCar, 0xE0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetButtonEnterCar, m_fRadians, 0xC4);
VALIDATE_OFFSET(CWidgetButtonEnterCar, m_RectDot, 0xC8);
VALIDATE_OFFSET(CWidgetButtonEnterCar, m_SpriteIndicator, 0xD8);
#pragma GCC diagnostic pop
