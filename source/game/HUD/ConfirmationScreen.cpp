// ConfirmationScreen — FrontEnd/MobileMenu.cpp (class
// defined in the .cpp at line 2058). Reversed from the
// arm64 disassembly of the locked target; NOT verified on
// device.
//
// Quirks preserved (TERAMATI):
// - Render is the subtitle half that YesNoScreen::Render
//   duplicates instead of calling this (no help text/sprite
//   here, and no hasBack/CHID check at all).
// - The virtual GetMenuLeft() is called twice: the first
//   result is pos.x, the second feeds the 630.0f - left
//   width, so a stateful override would skew the box.
// - subtitle is read and the CRGBA(240,240,240,255) built
//   before those GetMenuLeft() calls; CText::Get runs after
//   them. DrawTextDirect gets TA_Left, font 1, shadow and
//   wrap true, pos.y 70.0f, size.y 18.0f, numLines nullptr,
//   and its CVector2D return is discarded.
// - GetStartY ignores this and returns the constant 140.0f.
#include "ConfirmationScreen.h"

// ---- external types/functions (minimal, asm-labelled) ----
extern uint8 theTextRaw[] asm("TheText"); // 0xCA0888

namespace {

extern "C" {
GxtChar* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc");
// MenuScreen::DrawTextDirect (canonical MenuScreen.h
// signature) — not declared on the minimal MenuScreen in
// MobileMenu.h, so reached via an asm-labelled extern
// (same as YesNoScreen.cpp).
CVector2D MenuScreenDrawTextDirect(void* screen, GxtChar* text,
                                   int32 align, int32 font,
                                   CRGBA colour, bool shadow,
                                   CVector2D pos, CVector2D size,
                                   bool wrap, int32* numLines)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi");
} // extern "C"

} // namespace

// Implicit in the original (no ctor/dtor/vtable/typeinfo
// symbol, TERAMATI): the derived D0s call
// SelectScreen::~SelectScreen directly. Defined empty here
// (same pattern as CharSelectScreen/YesNoScreen/OkScreen)
// because LoadScreen.h declares it, which makes it the key
// function: without a definition no TU emits the vtable or
// typeinfo, and UBSan vptr instrumentation of the inline
// ctor then fails to link (batch22 ASan audit, 29 tests).
// The generated body only chains to
// CharSelectScreen::~CharSelectScreen (empty) and thus
// SelectScreen::~SelectScreen -- the same net destruction
// as the original derived D0s, no behaviour change.
ConfirmationScreen::~ConfirmationScreen() {}

// 0x367538
float ConfirmationScreen::GetStartY() { return 140.0f; }

// 0x367544
void ConfirmationScreen::Render(int arg) {
    CharSelectScreen::Render(arg);
    const char* sub = subtitle;
    CRGBA colour(240, 240, 240, 255);
    float left = GetMenuLeft();
    float width = 630.0f - GetMenuLeft();
    MenuScreenDrawTextDirect(
        this, CTextGet(theTextRaw, sub), 0 /* TA_Left */, 1,
        colour, true, CVector2D(left, 70.0f),
        CVector2D(width, 18.0f), true, nullptr);
}
