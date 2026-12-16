#pragma once

#include "AudioScreen.h" // CharSelectScreen (minimal, defined
                         // there), SelectScreen, MenuScreen
                         // (minimal via MobileMenu.h),
                         // gMobileMenu, CRGBA, CVector2D

// BriefScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3682 (DWARF; no separate header in
// the original), size 0x70, public CharSelectScreen. All 6
// ledger BriefScreen symbols reimplemented in BriefScreen.cpp
// from the arm64 disassembly at 0x36578C..0x365EA0 (locked
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims TERAMATI (DWARF/disassembly) unless marked
// otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - CharSelectScreen is the minimal declaration in
//   AudioScreen.h (layout/vtable order TERAMATI); the class
//   itself (5 ledger symbols) is not reversed yet. Its worker
//   should take over that definition. Because
//   ~CharSelectScreen is declared there (implicit in the
//   original), BriefScreen's implicit deleting destructor
//   calls it where the original D0 (0x365AB4) calls
//   SelectScreen::~SelectScreen directly; the vtable D1 slot
//   in the original is likewise SelectScreen::~SelectScreen
//   (TERAMATI from the _ZTV11BriefScreen relocations).
// - MenuScreen.h (canonical) cannot be included here: its
//   MenuScreen conflicts with the minimal one MobileMenu.h
//   still carries (reached via AudioScreen.h/SelectScreen.h),
//   so DrawTextDirect is reached via an asm-labelled extern
//   in the .cpp (same as SelectScreen.cpp). Drop it once
//   MobileMenu.h includes MenuScreen.h.
// - The ctor has only C2 in the locked build; the compiler
//   here also emits a C1 alias, and the implicit destructor
//   emits D1/D2 aliases next to the ledger D0.
// - Member access below is widened to protected where the
//   original is private (DWARF shows no accessibility for the
//   members); layout and mangling are unaffected.

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class BriefScreen : public CharSelectScreen {
protected:
    float fBriefDisplay;  // 0x60 (scroll Y of the first brief)
    int32 numBriefs;      // 0x64
    CVector2D lastCoords; // 0x68 (not initialised by the ctor)

public:
    BriefScreen(); // 0x36578C (C2 only)
    // Implicit destructor: D0 0x365AB4 is SelectScreen::~
    // SelectScreen + operator delete (TERAMATI).
    void Update(float dt) override;   // 0x365AD8, slot 2
    void Render(int) override;        // 0x365C84, slot 3
    float ComputeTotalHeight();       // 0x365930
    void DrawBack(bool) override;     // 0x365E98, slot 10
                                      // (arg ignored, see .cpp)
};

VALIDATE_SIZE(BriefScreen, 0x70);
// Protected members: validate through a derived shell.
struct BriefScreenLayoutCheck : BriefScreen {
    static void Check() {
        VALIDATE_OFFSET(BriefScreenLayoutCheck, fBriefDisplay, 0x60);
        VALIDATE_OFFSET(BriefScreenLayoutCheck, numBriefs, 0x64);
        VALIDATE_OFFSET(BriefScreenLayoutCheck, lastCoords, 0x68);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
