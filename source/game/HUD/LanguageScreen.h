#pragma once

#include "AudioScreen.h" // CharSelectScreen (minimal, defined
                         // there), SelectScreen, MenuScreen
                         // (minimal), MobileSettingsEntry

// LanguageScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3257 (DWARF; no separate header in
// the original), size 0x60, public CharSelectScreen, no own
// members. All 9 ledger symbols reimplemented in
// LanguageScreen.cpp from the arm64 disassembly at
// 0x364710..0x364A80 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - CharSelectScreen is not reversed yet; its minimal
//   declaration currently lives in AudioScreen.h, so that
//   header is included instead of redefining the class here
//   (two definitions would clash in any TU including both).
//   Point this include at CharSelectScreen.h once its worker
//   creates one. As in AudioScreen, the implicit destructor
//   here calls CharSelectScreen::~CharSelectScreen where the
//   original D0 (0x364A5C) calls SelectScreen::~SelectScreen
//   directly (the CharSelectScreen destructor is implicit
//   there; vtable D1 slot is SelectScreen::~SelectScreen).
// - The ctor has only C2 in the locked build; the compiler
//   here also emits a C1 alias. The implicit destructor
//   emits only the weak D0, matching the ledger.
// - "Japenese" is the original spelling (DWARF + mangling),
//   preserved deliberately.

class LanguageScreen : public CharSelectScreen {
public:
    LanguageScreen(); // 0x364710 (C2 only)
    // Implicit destructor: D0 0x364A5C only in the locked
    // build (vtable D1 slot is SelectScreen::~SelectScreen).

    static void English(SelectScreen* screen, int32 data);
    // 0x3648F4 (args unused, TERAMATI)
    static void French(SelectScreen* screen, int32 data);
    // 0x364958 (args unused, TERAMATI)
    static void Italian(SelectScreen* screen, int32 data);
    // 0x36498C (args unused, TERAMATI)
    static void German(SelectScreen* screen, int32 data);
    // 0x3649C0 (args unused, TERAMATI)
    static void Spanish(SelectScreen* screen, int32 data);
    // 0x3649F4 (args unused, TERAMATI)
    static void Japenese(SelectScreen* screen, int32 data);
    // 0x364924 (args unused, TERAMATI)
    static void Russian(SelectScreen* screen, int32 data);
    // 0x364A28 (args unused, TERAMATI)
};
VALIDATE_SIZE(LanguageScreen, 0x60);
