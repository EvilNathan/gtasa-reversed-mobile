#pragma once

#include "../Renderer/Sprite2d.h" // CRGBA/CRect/CSprite2d/RwIm2DVertex

// CHoldEffect — FrontEnd/HoldEffect.cpp in the original (DWARF
// HoldEffect.h:18, byte_size 0x578 = 1400). All 8 ledger symbols
// (ctor C1/C2 and dtor D1/D2 are aliases at one address each)
// reimplemented in HoldEffect.cpp from the arm64 disassembly at
// 0x352060..0x3524F4 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Layout/names/signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - HUD/Widget.h and HUD/TouchInterface.h carry a minimal
//   CHoldEffect (same size/offsets, pad instead of maVertices,
//   only ctor/dtor declared) plus their own CRGBA/CRect/CSprite2d
//   copies, so including this header next to either is a
//   redefinition until the coordinator replaces the minimal
//   copies with an include of this header (and of Sprite2d.h).
//   Their declared ctor/dtor signatures match these; CWidget
//   also writes m_RectScreen/m_fProgress directly, both public
//   here as in the minimal copy.
// - Renderer/Sprite2d.h declares ~CRGBA() external ("inlined")
//   but Sprite2d.cpp never defines it, so ~CHoldEffect here
//   references _ZN5CRGBAD1Ev; the original inlines the empty
//   destructor (TERAMATI: no call at 0x35212C). Coordinator:
//   inline ~CRGBA in Sprite2d.h like Widget.h does.
// - Hud.cpp/WidgetPlayerInfo.cpp/TouchInterface.cpp declare
//   Draw/UpdateAll/DrawAll through asm labels; those resolve to
//   the definitions here once linked together.
//
// A doubly-linked chain (m_pChainHead/m_pChainTail) of every
// live effect: the ctor appends at the tail, the dtor unlinks.
// Draw renders a triangle fan (centre, outer(i+1), outer(i) per
// segment) sweeping clockwise from the top as m_fProgress goes
// 0 -> 1 over 16 segments; DrawAll skips explicit-render
// effects, which their owner draws itself (ExplicitRender).

class CHoldEffect {
public:
    static CHoldEffect* m_pChainHead; // 0x8BE740
    static CHoldEffect* m_pChainTail; // 0x8BE748

    CHoldEffect* m_pPrev;   // 0x00
    CHoldEffect* m_pNext;   // 0x08
    CSprite2d m_Sprite;     // 0x10
    CRect m_RectScreen;     // 0x18
    float m_fProgress;      // 0x28
    bool m_bSquare;         // 0x2C
    CRGBA m_Color;          // 0x2D
    bool m_bExplicitRender; // 0x31
    uint8 pad32[2];         // 0x32 (TERAMATI gap before maVertices)
    RwIm2DVertex maVertices[48]; // 0x34, ends 0x574 (pad to 0x578)

    // No symbol in the binary (inline in the original).
    // Update: empty body TERAMATI — UpdateAll walks the whole
    // chain and calls nothing. The other three are INFERENSI
    // from the names/members (BELUM TERBUKTI bodies).
    void Update() {}
    void ExplicitRender() {
        if (m_bExplicitRender)
            Draw();
    }
    void SetScreenCoords(CRect const& rect) { m_RectScreen = rect; }
    void SetProgress(float progress) { m_fProgress = progress; }

    void Draw(); // 0x352164

    CHoldEffect(char const* name, bool square, CRGBA colour,
                bool explicitRender); // 0x352060 (C1/C2)
    ~CHoldEffect();                   // 0x35212C (D1/D2)

    static void UpdateAll(); // 0x352490
    static void DrawAll();   // 0x3524A8

    // Fills maVertices[0..count) from interleaved x/y and u/v
    // pairs. No clamp to 48 (quirk, TERAMATI).
    void SetVertices(int32 count, float* pos, float* uv,
                     CRGBA const& colour); // 0x352400
};
VALIDATE_SIZE(CHoldEffect, 1400);
VALIDATE_OFFSET(CHoldEffect, m_pPrev, 0x00);
VALIDATE_OFFSET(CHoldEffect, m_pNext, 0x08);
VALIDATE_OFFSET(CHoldEffect, m_Sprite, 0x10);
VALIDATE_OFFSET(CHoldEffect, m_RectScreen, 0x18);
VALIDATE_OFFSET(CHoldEffect, m_fProgress, 0x28);
VALIDATE_OFFSET(CHoldEffect, m_bSquare, 0x2C);
VALIDATE_OFFSET(CHoldEffect, m_Color, 0x2D);
VALIDATE_OFFSET(CHoldEffect, m_bExplicitRender, 0x31);
VALIDATE_OFFSET(CHoldEffect, maVertices, 0x34);
