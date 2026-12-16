#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonAutoHydraulics —
// FrontEnd/WidgetButtonAutoHydraulics.cpp in the original
// (DWARF WidgetButtonAutoHydraulics.h:13, byte_size 0xC8,
// public CWidgetButton). All 5 ledger rows (4 unique
// addresses; C1/C2 share 0x375EBC) reimplemented in
// WidgetButtonAutoHydraulics.cpp from the arm64 disassembly
// at 0x375EBC..0x375FF8 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. The
// sole member reuses the CWidgetButton tail padding at 0xC4
// (TERAMATI); DWARF types it Bool8, i.e. uint8 here (same
// convention as Font.h/Messages.h), not bool. It is public
// here so VALIDATE_OFFSET and the host test can name it
// (layout/mangling unaffected); DWARF carries no
// accessibility for it.
//
// GetName is weak/inline in the original (0x375FEC,
// TERAMATI), so it is inline here too. The destructor
// likewise only emits weak D0 (0x375FB0) with no D1/D2
// symbol (TERAMATI; vtable slot 0 points at CWidgetButton's
// D2), so it is defined inline; an out-of-line definition
// would add a strong D1.

class CWidgetButtonAutoHydraulics : public CWidgetButton {
public:
    uint8 m_bIsPlayerOnAMission; // 0xC4 (base tail padding,
                                 // DWARF Bool8, line 17)

    // Parameter names INFERENSI from their use (DWARF carries
    // none): textureName -> base sprite, pos -> base position.
    CWidgetButtonAutoHydraulics(char const* textureName,
                                WidgetPosition const& pos);
    // 0x375EBC (C1=C2, one address)
    ~CWidgetButtonAutoHydraulics() override {} // weak D0, above

    char const* GetName() override { return "Auto Hydraulics"; }
    // 0x375FEC, vtable slot 2
    void Update() override; // 0x375EFC, vtable slot 0x21
};
VALIDATE_SIZE(CWidgetButtonAutoHydraulics, 0xC8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetButtonAutoHydraulics,
                m_bIsPlayerOnAMission, 0xC4);
#pragma GCC diagnostic pop
