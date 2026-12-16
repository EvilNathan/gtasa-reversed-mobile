#pragma once

#include "WidgetRegion.h" // CWidgetRegion base (canonical)

// CWidgetRegionArcadeStick — FrontEnd/WidgetRegionArcadeStick.cpp
// in the original (DWARF WidgetRegionArcadeStick.h:13, byte_size
// 0xB0). All 8 ledger rows (7 unique functions; C1/C2 share
// 0x380298) reimplemented in WidgetRegionArcadeStick.cpp from the
// arm64 disassembly at 0x380298..0x380588 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. m_nCellX reuses the
// base tail padding at 0xA4 (TERAMATI). GetName and the
// destructor are inline in the original (weak symbols
// 0x38057C/0x380558, TERAMATI; no D1/D2 symbol), so they are
// inline here too. Parameter names are INFERENSI (DWARF carries
// types only).

class CWidgetRegionArcadeStick : public CWidgetRegion {
public:
    int32 m_nCellX; // 0xA4
    int32 m_nCellY; // 0xA8 (pad 0xAC)

    CWidgetRegionArcadeStick(char const* textureName,
                             WidgetPosition const& pos, int32 flags,
                             HIDMapping mapping); // 0x380298
    ~CWidgetRegionArcadeStick() override {}       // 0x380558 (D0, weak)

    char const* GetName() override { return "STICK"; } // 0x38057C
    void Draw() override;                    // 0x3802F4, slot 5
    void GetWidgetValue2(float* a, float* b) override; // 0x38047C
    void SetWidgetValue(float value) override;         // 0x380498
    void Update() override;                  // 0x3802D0, slot 33
};
VALIDATE_SIZE(CWidgetRegionArcadeStick, 0xB0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionArcadeStick, m_nCellX, 0xA4);
VALIDATE_OFFSET(CWidgetRegionArcadeStick, m_nCellY, 0xA8);
#pragma GCC diagnostic pop
