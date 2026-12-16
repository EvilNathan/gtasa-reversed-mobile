#pragma once

#include "WidgetRegion.h" // CWidgetRegion base (canonical)

// CWidgetRegionHydraulics — FrontEnd/WidgetRegionHydraulics.cpp
// in the original (DWARF WidgetRegionHydraulics.h:12, byte_size
// 0xF0). All 8 ledger rows (7 unique addresses; C1/C2 share
// 0x384024) reimplemented in WidgetRegionHydraulics.cpp from the
// arm64 disassembly at 0x384024..0x384804 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout, enum values and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// m_bActive reuses the base tail padding at 0xA4 (TERAMATI).
// m_eHydraulicState is a plain int in DWARF, not the enum
// (TERAMATI). GetName is weak/inline in the original (0x3847F8,
// TERAMATI), so it is inline here too. GetHydraulicState is
// declared in DWARF (line 60, returns const int) but has no
// symbol in the binary (TERAMATI); the inline body returning
// m_eHydraulicState is INFERENSI. The destructor is NOT inline
// (D2 0x384788 / D0 0x3847BC, TERAMATI): it destroys
// m_SpriteLock, then tail-calls ~CWidget, skipping
// CWidgetRegion (inline-empty there).

class CWidgetRegionHydraulics : public CWidgetRegion {
public:
    // HydraulicStates (DWARF WidgetRegionHydraulics.h:16,
    // values TERAMATI).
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

    bool m_bActive;              // 0xA4 (pad 0xA5..0xA7)
    int32 m_eHydraulicState;     // 0xA8
    float m_fDeltaX;             // 0xAC
    float m_fDeltaY;             // 0xB0
    float m_fFade;               // 0xB4
    CVector2D OldTouchPosition;  // 0xB8
    bool m_bLocked;              // 0xC0 (pad 0xC1..0xC3)
    CRect m_RectLock;            // 0xC4
    CSprite2d m_SpriteLock;      // 0xD8
    CVector2D vLastTouchPos[2];  // 0xE0

    CWidgetRegionHydraulics(char const* textureName,
                            WidgetPosition const& pos); // 0x384024
    ~CWidgetRegionHydraulics() override;                // 0x384788

    char const* GetName() override { return "Hydraulics"; }
    // 0x3847F8
    void Draw() override;   // 0x384144, slot 5
    void Update() override; // 0x38426C, slot 33

    void ResetHydraulicRegion(); // 0x3840F4, non-virtual
    int32 GetHydraulicState() { return m_eHydraulicState; }
    // DWARF decl only, no symbol; body INFERENSI
};
VALIDATE_SIZE(CWidgetRegionHydraulics, 0xF0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionHydraulics, m_bActive, 0xA4);
VALIDATE_OFFSET(CWidgetRegionHydraulics, m_eHydraulicState, 0xA8);
VALIDATE_OFFSET(CWidgetRegionHydraulics, m_fDeltaX, 0xAC);
VALIDATE_OFFSET(CWidgetRegionHydraulics, m_fDeltaY, 0xB0);
VALIDATE_OFFSET(CWidgetRegionHydraulics, m_fFade, 0xB4);
VALIDATE_OFFSET(CWidgetRegionHydraulics, OldTouchPosition, 0xB8);
VALIDATE_OFFSET(CWidgetRegionHydraulics, m_bLocked, 0xC0);
VALIDATE_OFFSET(CWidgetRegionHydraulics, m_RectLock, 0xC4);
VALIDATE_OFFSET(CWidgetRegionHydraulics, m_SpriteLock, 0xD8);
VALIDATE_OFFSET(CWidgetRegionHydraulics, vLastTouchPos, 0xE0);
#pragma GCC diagnostic pop
