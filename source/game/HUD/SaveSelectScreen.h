#pragma once

#include "LoadScreen.h" // SaveSelectScreen + SaveSelection
                        // (minimal definition there, reused
                        // as-is), CharSelectScreen (minimal
                        // via AudioScreen.h), SelectScreen,
                        // MenuScreen (minimal via
                        // MobileMenu.h), CRGBA, GxtChar

// SaveSelectScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3342 (DWARF; no separate header in
// the original), size 0x60, public CharSelectScreen, no own
// data members. All 5 ledger SaveSelectScreen symbols
// reimplemented in SaveSelectScreen.cpp from the arm64
// disassembly at 0x366270..0x3664F4 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// Layout (TERAMATI): SaveSelectScreen 0x60 = CharSelectScreen
// exactly; SaveSelection (MobileMenu.cpp:3344) 0x18 =
// MenuSelection (0x10) + slotNum int32 at 0x10 + autosave bool
// at 0x14. VALIDATE_SIZE/OFFSET for both live with the reused
// definition in LoadScreen.h and are repeated below.
//
// NOTE (integration/dedupe, coordinator):
// - The class definition itself is the minimal one LoadScreen.h
//   already carries; it is reused, not redefined here. Moving
//   that definition into this header (and having LoadScreen.h
//   include it) is a coordinator dedupe step. Until then this
//   header also drags in LoadScreen/ConfirmationScreen/
//   YesNoScreen/OkScreen from LoadScreen.h.
// - The ctor (const char* title) is inline in LoadScreen.h
//   (CharSelectScreen(title, true) + Menu_PopulateSaves(false))
//   and has no symbol in the locked build (inlined at the
//   LoadScreen/SaveScreen constructions, TERAMATI); likewise
//   SaveSelection(bool, int32) (tag "") and the implicit
//   SaveSelection destructor. SaveSelection stays abstract
//   (MenuSelection::HandleInput is pure), so the original has
//   no SaveSelection vtable/typeinfo/D0 (TERAMATI); our TU
//   nevertheless emits all three (vtable 0x58, weak D0) when
//   defining GetColor/GetTitle, same as SelectScreen.cpp does
//   for MenuSelection.
// - Because ~SaveSelectScreen is declared in LoadScreen.h (not
//   implicit as in the original), defining it in
//   SaveSelectScreen.cpp also emits weak D1/D2 aliases and
//   calls CharSelectScreen::~CharSelectScreen, where the
//   original D0 (0x36627C) calls SelectScreen::~SelectScreen
//   directly (the CharSelectScreen destructor is implicit
//   there; vtable D1 slot is SelectScreen::~SelectScreen,
//   TERAMATI). The declared destructor is the key function, so
//   our TU also emits the vtable (original _ZTV16SaveSelect-
//   Screen, 0xB8 bytes, TERAMATI) and, unless built with
//   -fno-rtti, a typeinfo the locked build does not have
//   (no _ZTI symbols at all there, TERAMATI).
// - SaveSelection::GetSaveName (DWARF, MobileMenu.cpp:3371) is
//   declared in the original but has no symbol: it is inlined
//   twice inside GetTitle (TERAMATI, DWARF inlined-subroutine
//   ranges), so it is not declared in the reused definition
//   and is a file-local helper in SaveSelectScreen.cpp; its
//   exact source shape is INFERENSI.

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_SIZE(SaveSelectScreen, 0x60);
VALIDATE_SIZE(SaveSelectScreen::SaveSelection, 0x18);
VALIDATE_OFFSET(SaveSelectScreen::SaveSelection, slotNum, 0x10);
VALIDATE_OFFSET(SaveSelectScreen::SaveSelection, autosave, 0x14);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
