#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonHydraulics — FrontEnd/WidgetButtonHydraulics.cpp
// in the original (DWARF WidgetButtonHydraulics.h:6, byte_size
// 0xF0, public CWidgetButton). All 7 ledger rows (6 unique
// addresses; C1/C2 share 0x3748A8) reimplemented in
// WidgetButtonHydraulics.cpp from the arm64 disassembly at
// 0x3748A8..0x374E34 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout, enum values and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// m_eHydraulicState is a plain int in DWARF, not the enum, and
// reuses the CWidgetButton tail padding at 0xC4 (TERAMATI).
// Members have no DWARF accessibility (private in the
// original); public here so VALIDATE_OFFSET and the host test
// can name them (layout/mangling unaffected).
//
// GetName is weak/inline in the original (0x374E28, TERAMATI),
// so it is inline here too. The destructor likewise only
// emits weak D2 (0x374D88) / D0 (0x374DD4) with no D1 symbol
// (TERAMATI), so it is defined inline; an out-of-line
// definition would add a strong D1. GetHydraulicState is
// declared in DWARF (line 45, returns const int) but has no
// symbol in the binary (TERAMATI); the inline body returning
// m_eHydraulicState is INFERENSI.

class CWidgetButtonHydraulics : public CWidgetButton {
public:
    // HydraulicStates (DWARF WidgetButtonHydraulics.h:10,
    // values TERAMATI; same values as CWidgetRegionHydraulics).
    enum HydraulicStates {
        INACTIVE = 0,
        FRONT_2_ACTIVE = 1,
        BACK_2_ACTIVE = 2,
        LEFT_2_ACTIVE = 3,
        RIGHT_2_ACTIVE = 4,
        FRONT_LEFT_ACTIVE = 5,
        FRONT_RIGHT_ACTIVE = 6,
        BACK_LEFT_ACTIVE = 7,
        BACK_RIGHT_ACTIVE = 8,
        NUM_STATES = 9,
    };

    int32 m_eHydraulicState;  // 0xC4 (base tail padding)
    bool m_bLocked;           // 0xC8
    bool m_bHasHydraulics;    // 0xC9 (pad 0xCA..0xCB)
    float fRadians;           // 0xCC
    float fCurRadians;        // 0xD0
    CVector2D vCurrAnchor;    // 0xD4
    CVector2D vCurrPoint;     // 0xDC (pad 0xE4..0xE7)
    CSprite2d m_SpriteLock;   // 0xE8

    // Parameter names INFERENSI from their use (DWARF carries
    // none): textureName -> base sprite, pos -> base position.
    CWidgetButtonHydraulics(char const* textureName,
                            WidgetPosition const& pos);
    // 0x3748A8 (C1=C2, one address)
    ~CWidgetButtonHydraulics() override {} // weak D2/D0, above

    char const* GetName() override { return "Hydraulics"; }
    // 0x374E28, vtable slot 2
    void Draw() override;   // 0x374920, slot 5
    void Update() override; // 0x3749D0, slot 0x21

    int32 GetHydraulicState() { return m_eHydraulicState; }
    // DWARF decl only, no symbol; body INFERENSI
};
VALIDATE_SIZE(CWidgetButtonHydraulics, 0xF0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetButtonHydraulics, m_eHydraulicState, 0xC4);
VALIDATE_OFFSET(CWidgetButtonHydraulics, m_bLocked, 0xC8);
VALIDATE_OFFSET(CWidgetButtonHydraulics, m_bHasHydraulics, 0xC9);
VALIDATE_OFFSET(CWidgetButtonHydraulics, fRadians, 0xCC);
VALIDATE_OFFSET(CWidgetButtonHydraulics, fCurRadians, 0xD0);
VALIDATE_OFFSET(CWidgetButtonHydraulics, vCurrAnchor, 0xD4);
VALIDATE_OFFSET(CWidgetButtonHydraulics, vCurrPoint, 0xDC);
VALIDATE_OFFSET(CWidgetButtonHydraulics, m_SpriteLock, 0xE8);
#pragma GCC diagnostic pop
