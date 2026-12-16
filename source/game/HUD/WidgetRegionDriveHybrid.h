#pragma once

#include "WidgetRegion.h" // CWidgetRegion base (canonical)

// CWidgetRegionDriveHybrid — FrontEnd/WidgetRegionDriveHybrid.cpp
// in the original (DWARF WidgetRegionDriveHybrid.h:6, byte_size
// 0xB8). All 8 ledger rows (C1/C2 share 0x380754) reimplemented
// in WidgetRegionDriveHybrid.cpp from the arm64 disassembly at
// 0x380754..0x380D5C of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout offsets/types are TERAMATI from the disassembly (the
// DWARF class DIE carries no member children); member names are
// INFERENSI from the textures/alpha behaviour. m_nAlpha reuses
// the base tail padding at 0xA4 (TERAMATI). GetName is inline
// in the original (weak symbol 0x380D50, TERAMATI), so it is
// inline here too. The destructor is NOT inline (D2 0x380CC0 /
// D0 0x380D04, TERAMATI): it destroys both sprites, then
// tail-calls ~CWidget, skipping CWidgetRegion (inline-empty).

class CWidgetRegionDriveHybrid : public CWidgetRegion {
public:
    int32 m_nAlpha;                    // 0xA4 (base tail padding)
    CSprite2d m_SpriteCornerGradient;  // 0xA8 "CornerGradient"
    CSprite2d m_SpriteAccelerate;      // 0xB0 "accelerate_solo"

    CWidgetRegionDriveHybrid(char const* textureName,
                             WidgetPosition const& pos); // 0x380754
    ~CWidgetRegionDriveHybrid() override;                // 0x380CC0

    void Draw() override;                                // 0x380B60
    char const* GetName() override { return "Drive Hybrid"; }
                                                         // 0x380D50
    bool IsTouched(CVector2D* coords) override;          // 0x380A84
    void Update() override;                              // 0x3807DC
};
VALIDATE_SIZE(CWidgetRegionDriveHybrid, 0xB8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionDriveHybrid, m_nAlpha, 0xA4);
VALIDATE_OFFSET(CWidgetRegionDriveHybrid, m_SpriteCornerGradient,
                0xA8);
VALIDATE_OFFSET(CWidgetRegionDriveHybrid, m_SpriteAccelerate, 0xB0);
#pragma GCC diagnostic pop
