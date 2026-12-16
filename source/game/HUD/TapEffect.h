#pragma once

#include "Widget.h" // CSprite2d/CRect/CRGBA/CWidget (canonical HUD)

// CTapEffect — FrontEnd/TapEffect.cpp in the original (DWARF
// TapEffect.h:16, byte_size 0x38, no vtable: m_pPrev sits at
// 0x00). All 8 ledger rows (6 unique bodies; C1/C2 share
// 0x36AE4C, D1/D2 share 0x36AF28) reimplemented in TapEffect.cpp
// from the arm64 disassembly at 0x36AE4C..0x36B1E4 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members are private
// in the original (DWARF: public section starts at the ctor,
// TapEffect.h:37); public here so VALIDATE_OFFSET and the host
// tests can name them (layout/mangling unaffected).
//
// The effect is a self-registering intrusive doubly-linked list
// node (appended at the tail on construction, unlinked on
// destruction); callers leak the allocation on purpose and
// Update() deletes the object itself once m_fScale passes 60
// (TERAMATI, see TapEffect.cpp).

class CTapEffect {
public:
    static CTapEffect* m_pChainHead; // 0x8BF108
    static CTapEffect* m_pChainTail; // 0x8BF110

    CTapEffect* m_pPrev;   // 0x00
    CTapEffect* m_pNext;   // 0x08
    CSprite2d m_Sprite;    // 0x10
    CVector2D m_vecScreen; // 0x18, in 640x448 reference space
    float m_fScale;        // 0x20, grows 0 -> 60 (half-extent, px)
    float m_fRate;         // 0x24, starts 200, decays, floor 25
    CRect m_RectScreen;    // 0x28

    // pszSprite may be nullptr (TERAMATI: null check before
    // CWidget::SetTextureStatic); vecScreen is in device pixels
    // and is converted to 640x448 reference space.
    CTapEffect(char const* pszSprite, CVector2D vecScreen);
    ~CTapEffect();

    void Update(); // 0x36AF60, may `delete this`
    void Draw();   // 0x36B06C

    static void UpdateAll(); // 0x36B0F4
    static void DrawAll();   // 0x36B12C
};
VALIDATE_SIZE(CTapEffect, 0x38);
VALIDATE_OFFSET(CTapEffect, m_pPrev, 0x00);
VALIDATE_OFFSET(CTapEffect, m_pNext, 0x08);
VALIDATE_OFFSET(CTapEffect, m_Sprite, 0x10);
VALIDATE_OFFSET(CTapEffect, m_vecScreen, 0x18);
VALIDATE_OFFSET(CTapEffect, m_fScale, 0x20);
VALIDATE_OFFSET(CTapEffect, m_fRate, 0x24);
VALIDATE_OFFSET(CTapEffect, m_RectScreen, 0x28);
