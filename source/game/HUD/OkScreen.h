#pragma once

#include "LoadScreen.h" // OkScreen + ConfirmationScreen
                        // (minimal definitions there, reused
                        // as-is), CharSelectScreen (minimal
                        // via AudioScreen.h), SelectScreen,
                        // MenuScreen (minimal via
                        // MobileMenu.h), CRGBA, GxtChar

// OkScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:2143 (DWARF; no separate header in
// the original), size 0x78, public ConfirmationScreen. Both
// ledger OkScreen symbols reimplemented in OkScreen.cpp
// from the arm64 disassembly at 0x3679A0..0x367A34 (locked
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims TERAMATI (DWARF/disassembly) unless
// marked otherwise.
//
// Layout (TERAMATI, DWARF members + disassembly offsets):
// OkScreen 0x78 = ConfirmationScreen (0x68: CharSelectScreen
// 0x60 + subtitle const char* at 0x60) + okFunc
// void (*)(void*) at 0x68 + okData void* at 0x70.
// VALIDATE_SIZE/OFFSET for these live with the reused
// definition in LoadScreen.h (OkScreenLayoutCheck) and the
// size is repeated below.
//
// NOTE (integration/dedupe, coordinator):
// - The class definition itself is the minimal one
//   LoadScreen.h already carries; it is reused, not
//   redefined here. Moving that definition into this header
//   (and having LoadScreen.h include it) is a coordinator
//   dedupe step. Until then this header also drags in
//   LoadScreen/SaveSelectScreen/YesNoScreen.
// - The canonical MenuScreen.h cannot be included here: its
//   MenuScreen conflicts with the minimal one MobileMenu.h
//   still carries (reached via SelectScreen.h).
// - The ctor (MobileMenu.cpp:2158, DWARF) is inline in
//   LoadScreen.h and has no symbol in the locked build
//   (inlined at call sites, TERAMATI): withBack always
//   true, no CachePlayerControls call (unlike YesNoScreen),
//   one FEM_OK ActionSelection with data 0.
// - Because ~OkScreen is declared in LoadScreen.h (not
//   implicit as in the original), defining it in
//   OkScreen.cpp also emits weak D1/D2 aliases and calls
//   ConfirmationScreen::~ConfirmationScreen, where the
//   original D0 (0x367A10) calls SelectScreen::
//   ~SelectScreen directly (the ConfirmationScreen/Char-
//   SelectScreen destructors are implicit there; vtable
//   _ZTV8OkScreen at 0x826B00). The declared destructor is
//   the key function, so our TU also emits the vtable and,
//   unless built with -fno-rtti, a typeinfo the locked
//   build does not have (no _ZTI symbols there, TERAMATI).
// - Member access in the reused definition is widened to
//   protected; the original accessibility of okFunc/okData
//   is BELUM TERBUKTI (DWARF member DIEs carry no
//   accessibility; OkFunc/ctor/dtor are public, TERAMATI).
// - Render/GetStartY are ConfirmationScreen's (vtable
//   slots, TERAMATI); OkScreen adds no virtuals.

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_SIZE(OkScreen, 0x78);
VALIDATE_SIZE(ConfirmationScreen, 0x68);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
