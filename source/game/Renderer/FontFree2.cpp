// FontFree2 — see FontFree2.h for scope/status. Bodies follow
// the arm64 disassembly of the locked target build function by
// function; addresses in comments are the original entry
// points. Status: reversed, NOT verified.
#include "FontFree2.h"

// CSprite2d::~CSprite2d (0x6ECC8C, reversed in Sprite2d.cpp).
// The canonical Sprite2d.h cannot be included here (it defines
// a second CSprite2d next to the minimal one in HUD/Font.h, and
// that minimal copy declares no destructor), so the destructor
// is declared by its original mangled name and called on each
// element (size/stride 0x08, TERAMATI).
extern void CSprite2dDtor(void* self) asm("_ZN9CSprite2dD1Ev");

// Layout pins for the stride/counts the original loops use
// (TERAMATI: 0x08 element stride, 3 / 15 elements; symtab
// object sizes 24 / 120 bytes at 0xCCC398 / 0xCCC3B0).
VALIDATE_SIZE(CSprite2d, 0x8);
VALIDATE_OFFSET(CSprite2d, m_pTexture, 0x0);
static_assert(sizeof(CFont::Sprite) == 3 * 0x8, "Sprite[3]");
static_assert(sizeof(CFont::PS2Sprite) == 15 * 0x8, "PS2Sprite[15]");

// 0x239094: ~CSprite2d on Sprite[2], Sprite[1], Sprite[0]
// (unrolled in the original, last one a tail call).
extern "C" void FontFree2GlobalArrayDtor() {
    for (int32 i = 2; i >= 0; i--)
        CSprite2dDtor(&CFont::Sprite[i]);
}

// 0x2390C8: ~CSprite2d on PS2Sprite[14] down to PS2Sprite[0]
// (unrolled in the original, last one a tail call).
extern "C" void FontFree2GlobalArrayDtor4() {
    for (int32 i = 14; i >= 0; i--)
        CSprite2dDtor(&CFont::PS2Sprite[i]);
}
