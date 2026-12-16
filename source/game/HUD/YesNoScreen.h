#pragma once

#include "LoadScreen.h" // YesNoScreen + ConfirmationScreen
                        // (minimal definitions there, reused
                        // as-is), CharSelectScreen (minimal
                        // via AudioScreen.h), SelectScreen,
                        // MenuScreen (minimal via
                        // MobileMenu.h), CRGBA, GxtChar

// YesNoScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:2077 (DWARF; no separate header in
// the original), size 0x80, public ConfirmationScreen. All 4
// ledger YesNoScreen symbols reimplemented in
// YesNoScreen.cpp from the arm64 disassembly at
// 0x367660..0x3679A0 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// Layout (TERAMATI, DWARF byte_size + disassembly offsets):
// YesNoScreen 0x80 = ConfirmationScreen (0x68: CharSelect-
// Screen 0x60 + subtitle const char* at 0x60) + yesFunc
// void (*)(void*) at 0x68 + yesData void* at 0x70 + noFunc
// void (*)(void*) at 0x78. hasBack (MenuScreen) at 0x14.
// VALIDATE_SIZE/OFFSET for these live with the reused
// definition in LoadScreen.h (YesNoScreenLayoutCheck) and
// the size is repeated below.
//
// NOTE (integration/dedupe, coordinator):
// - The class definition itself is the minimal one
//   LoadScreen.h already carries; it is reused, not
//   redefined here. Moving that definition into this header
//   (and having LoadScreen.h include it) is a coordinator
//   dedupe step; do not merge it into MobileMenu.h. Until
//   then this header also drags in LoadScreen/SaveSelect-
//   Screen/OkScreen from LoadScreen.h.
// - The canonical MenuScreen.h cannot be included here: its
//   MenuScreen conflicts with the minimal one MobileMenu.h
//   still carries (reached via SelectScreen.h). The
//   DrawTextDirect/DrawSprite signatures used in the .cpp
//   are the canonical MenuScreen.h ones (TextAlign TA_Left=0,
//   TA_Right=2), reached via asm-labelled externs like
//   CharSelectScreen.cpp does. Drop them once MobileMenu.h
//   includes MenuScreen.h.
// - ConfirmationScreen (the base) is not reversed yet: its
//   GetStartY (0x367538, returns 140.0f) and Render
//   (0x367544, the subtitle half of YesNoScreen::Render
//   without the help sprite) stay external; YesNoScreen::
//   Render does not call it, it duplicates the subtitle
//   draw (TERAMATI).
// - The ctor (MobileMenu.cpp:2104, DWARF) is inline in
//   LoadScreen.h and has no symbol in the locked build
//   (inlined at call sites, TERAMATI): CachePlayerControls(),
//   then FEM_NO before FEM_YES ActionSelections with data 0.
// - Because ~YesNoScreen is declared in LoadScreen.h (not
//   implicit as in the original), defining it in
//   YesNoScreen.cpp also emits weak D1/D2 aliases and calls
//   ConfirmationScreen::~ConfirmationScreen, where the
//   original D0 (0x36774C) calls SelectScreen::
//   ~SelectScreen directly (the ConfirmationScreen/Char-
//   SelectScreen destructors are implicit there; vtable D1
//   slot is SelectScreen::~SelectScreen, TERAMATI, vtable
//   _ZTV11YesNoScreen at 0x826A48). The declared destructor
//   is the key function, so our TU also emits the vtable
//   and, unless built with -fno-rtti, a typeinfo the locked
//   build does not have (no _ZTI symbols there, TERAMATI).
// - Member access in the reused definition is widened to
//   protected; the original accessibility of yesFunc/
//   yesData/noFunc is BELUM TERBUKTI (limited DWARF: the
//   class DIE at 0x2C806C carries only name/size/decl line,
//   no members).

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_SIZE(YesNoScreen, 0x80);
VALIDATE_SIZE(ConfirmationScreen, 0x68);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
