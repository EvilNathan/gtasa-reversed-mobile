#pragma once

#include "SaveScreen.h" // CloudWaitScreen (minimal definition
                        // there, reused as-is),
                        // ConfirmationScreen/OkScreen
                        // (minimal in LoadScreen.h),
                        // CharSelectScreen (minimal via
                        // AudioScreen.h), SelectScreen,
                        // MenuScreen (minimal via
                        // MobileMenu.h), gMobileMenu, CRGBA,
                        // GxtChar, OS_TimeAccurate

// CloudWaitScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:2167 (DWARF; no separate header in
// the original), size 0x80, public ConfirmationScreen. Both
// game-scope ledger CloudWaitScreen symbols reimplemented in
// CloudWaitScreen.cpp from the arm64 disassembly at
// 0x367308..0x367538 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// Layout (TERAMATI, DWARF byte_size + disassembly offsets):
// CloudWaitScreen 0x80 = ConfirmationScreen (0x68:
// CharSelectScreen 0x60 + subtitle const char* at 0x60) +
// doneFunc void (*)(void*) at 0x68 + doneData void* at 0x70
// + startTime double at 0x78 (read at Render+0xC8).
// VALIDATE_SIZE/OFFSET for these live with the reused
// definition in SaveScreen.h (CloudWaitScreenLayoutCheck)
// and the size is repeated below. Member names are
// INFERENSI: the class DIE (0x2DEBD0) carries only
// name/size/decl line, no members (limited DWARF).
//
// NOTE (integration/dedupe, coordinator):
// - The class definition itself is the minimal one
//   SaveScreen.h already carries; it is reused, not
//   redefined here. Moving that definition into this header
//   (and having SaveScreen.h include it) is a coordinator
//   dedupe step; do not merge it into MobileMenu.h. Until
//   then this header also drags in SaveScreen/LoadScreen/
//   SaveSelectScreen/YesNoScreen.
// - The canonical MenuScreen.h cannot be included here: its
//   MenuScreen conflicts with the minimal one MobileMenu.h
//   still carries (reached via SelectScreen.h). The
//   DrawTextDirect signature used in the .cpp is the
//   canonical MenuScreen.h one (TextAlign TA_Left=0),
//   reached via an asm-labelled extern like
//   YesNoScreen.cpp/ConfirmationScreen.cpp do. Drop it once
//   MobileMenu.h includes MenuScreen.h.
// - The ctor (MobileMenu.cpp:2172, DWARF) is inline in
//   SaveScreen.h and has no symbol in the locked build
//   (inlined at the Save() call site, TERAMATI):
//   ConfirmationScreen(title, subtitle, false), then
//   doneFunc/doneData/startTime = OS_TimeAccurate(). No
//   items are added.
// - A third symbol, CloudWaitScreen::SaveDone(void*)
//   0x367610, sits in the ledger under Library/CRT scope
//   (source file misattributed to LIBArray.h); it is NOT
//   one of the two game-scope functions reversed here and
//   stays external, reached via an asm-labelled extern in
//   the .cpp because the reused definition does not declare
//   it. Its body (TERAMATI) is MenuScreen::PopScreen(false)
//   inlined, identical to SaveScreenSelection::SaveDone.
// - Because ~CloudWaitScreen is declared in SaveScreen.h
//   (not implicit as in the original), defining it in
//   CloudWaitScreen.cpp also emits weak D1/D2 aliases and
//   calls ConfirmationScreen::~ConfirmationScreen, where
//   the original D0 (0x367308) calls SelectScreen::
//   ~SelectScreen directly (the ConfirmationScreen/Char-
//   SelectScreen destructors are implicit there; vtable D1
//   slot is SelectScreen::~SelectScreen, TERAMATI, vtable
//   _ZTV15CloudWaitScreen at 0x826990). The declared
//   destructor is the key function, so our TU also emits
//   the vtable and, unless built with -fno-rtti, a typeinfo
//   the locked build does not have (no _ZTI symbols there,
//   TERAMATI).
// - Member access in the reused definition is widened to
//   protected; the original accessibility of doneFunc/
//   doneData/startTime is BELUM TERBUKTI (limited DWARF).

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_SIZE(CloudWaitScreen, 0x80);
VALIDATE_SIZE(ConfirmationScreen, 0x68);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
