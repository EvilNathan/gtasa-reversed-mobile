#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetRegionLook — FrontEnd/WidgetRegionLook.cpp in the
// original (DWARF WidgetRegionLook.h:13, byte_size 0xA8). All 14
// ledger symbols reimplemented in WidgetRegionLook.cpp from the
// arm64 disassembly at 0x3815DC..0x381EA0 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. The two bool members
// reuse the base tail padding at 0xA4/0xA5 (TERAMATI). GetName and
// the destructor are inline in the original (weak symbols
// 0x381E94/0x381E70, TERAMATI), so they are inline here too.
//
// NOTE (integration/dedupe, coordinator): the direct base
// CWidgetRegion is not reversed yet, so a minimal declaration is
// carried below (size 0xA8, no members, overrides Draw/GetName/
// IsRegion/Update — DWARF WidgetRegion.h, TERAMATI; its dtor is
// inline-empty, TERAMATI from the CWidget D2 call in
// ~CWidgetRegionLook). Replace it with HUD/WidgetRegion.h when
// that batch lands; including both is a redefinition until then.

class CWidgetRegion : public CWidget {
public:
    CWidgetRegion(char const* textureName,
                  WidgetPosition const& pos, int32 flags,
                  HIDMapping mapping); // external 0x37FED4
    ~CWidgetRegion() override {}       // inline in the original
    void Draw() override;              // external 0x37FF08
    char const* GetName() override;    // external 0x380284
    bool IsRegion() override;          // external 0x380290
    void Update() override;            // external 0x37FF04
};
VALIDATE_SIZE(CWidgetRegion, 0xA8);

class CWidgetRegionLook : public CWidgetRegion {
public:
    bool m_bLookBack;        // 0xA4
    bool m_bDisableLookBack; // 0xA5
    // 0xA6..0xA7 tail padding

    CWidgetRegionLook(char const* textureName,
                      WidgetPosition const& pos); // 0x3815DC
    ~CWidgetRegionLook() override {}              // 0x381E70 (D0)

    void DrawHelpIcon(char const* name, float x, float y, float z,
                      int32 type) override; // 0x381DFC
    char const* GetName() override { return "Look"; } // 0x381E94
    void GetWidgetValue2(float* a, float* b) override; // 0x381BC4
    bool IsHeldDown() override;                        // 0x381C7C
    bool IsPinchZooming(CVector2D* coords) override;   // 0x381C08
    bool IsSwipedLeft() override;                      // 0x381D34
    bool IsSwipedRight() override;                     // 0x381D98
    bool IsTouched(CVector2D* coords) override;        // 0x3818A4
    void OnInitialTouch() override;                    // 0x3819EC
    void OnReleasedTouch() override;                   // 0x381AC8
    void Update() override;                            // 0x381654
};
VALIDATE_SIZE(CWidgetRegionLook, 0xA8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRegionLook, m_bLookBack, 0xA4);
VALIDATE_OFFSET(CWidgetRegionLook, m_bDisableLookBack, 0xA5);
#pragma GCC diagnostic pop
