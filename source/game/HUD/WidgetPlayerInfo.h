#pragma once

#include "Widget.h" // CWidget base (canonical)

class CPed;

// CWidgetPlayerInfo — FrontEnd/WidgetPlayerInfo.cpp in the
// original (DWARF WidgetPlayerInfo.h:15, byte_size 0xD8). All 19
// ledger symbols reimplemented in WidgetPlayerInfo.cpp from the
// arm64 disassembly at 0x37CCE0..0x37E784 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members are private in
// the original; public here so VALIDATE_OFFSET and the host test
// can name them (layout/mangling unaffected). The first derived
// member reuses the base tail padding at 0xA4 (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): CPed/CPlayerInfo/CWanted
// and friends are reached from WidgetPlayerInfo.cpp through raw
// offsets + asm-labelled externals, so including this header next
// to Peds/Ped.h or Core/PlayerInfo.h introduces no second class
// definition. CFont/CSprite2d/CHID declarations come from
// HUD/Widget.h (minimal); the methods it lacks are asm-labelled
// externals in the .cpp.

class CWidgetPlayerInfo : public CWidget {
public:
    int32 m_LastWanted;       // 0xA4 (base tail padding)
    uint32 m_LastBreathTime;  // 0xA8
    CRect m_RectWeapon;       // 0xAC
    float m_fSwipeLeftTime;   // 0xBC
    float m_fSwipeRightTime;  // 0xC0
    // 0xC4..0xC7 padding
    CSprite2d m_SpriteSwipe;  // 0xC8
    bool m_bAltDrawingMode;   // 0xD0
    // 0xD1..0xD7 tail padding

    CWidgetPlayerInfo(char const* textureName,
                      WidgetPosition const& pos); // 0x37CCE0
    ~CWidgetPlayerInfo() override;                // 0x37E708

    bool CoordsAreInsideWidget(CVector2D const& coords,
                               bool padded) override; // 0x37CE9C
    void Draw() override;                             // 0x37CEFC
    void DrawAmmo(CPed* ped, CRect rect, float alpha); // 0x37DE18
    void DrawHelpIcon(char const* name, float x, float y, float z,
                      int32 type) override;           // 0x37E644
    void DrawWanted();                                // 0x37E118
    void DrawWeaponIcon(CPed* ped, CRect rect,
                        float alpha);                 // 0x37DC3C
    char const* GetName() override;                   // 0x37E778
    bool IsHeldDown() override;                       // 0x37E528
    bool IsSwipedLeft() override;                     // 0x37E55C
    bool IsSwipedRight() override;                    // 0x37E5C0
    bool PassesDisplayConditions();                   // 0x37E458
    void RenderArmorBar(int32 player, float y);       // 0x37D93C
    void RenderBreathBar(int32 player, float y);      // 0x37DAE4
    void RenderHealthBar(int32 player, float y);      // 0x37D770
    void Update() override;                           // 0x37CD98
};
VALIDATE_SIZE(CWidgetPlayerInfo, 0xD8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetPlayerInfo, m_LastWanted, 0xA4);
VALIDATE_OFFSET(CWidgetPlayerInfo, m_LastBreathTime, 0xA8);
VALIDATE_OFFSET(CWidgetPlayerInfo, m_RectWeapon, 0xAC);
VALIDATE_OFFSET(CWidgetPlayerInfo, m_fSwipeLeftTime, 0xBC);
VALIDATE_OFFSET(CWidgetPlayerInfo, m_fSwipeRightTime, 0xC0);
VALIDATE_OFFSET(CWidgetPlayerInfo, m_SpriteSwipe, 0xC8);
VALIDATE_OFFSET(CWidgetPlayerInfo, m_bAltDrawingMode, 0xD0);
#pragma GCC diagnostic pop
