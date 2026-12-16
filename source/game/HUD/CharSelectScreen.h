#pragma once

// CharSelectScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:1945 (DWARF; no separate header in
// the original), size 0x60, public SelectScreen. All 5 ledger
// symbols reimplemented in CharSelectScreen.cpp from the
// arm64 disassembly at 0x35B124..0x35BA14 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - The class definition already exists (minimal declaration
//   in AudioScreen.h, on top of SelectScreen.h) and is reused
//   here, not redefined. Move that definition into this
//   header and point AudioScreen.h / LanguageScreen.h /
//   LoadScreen.h / BriefScreen.h / DownloadScreen.h at it;
//   until then including this header also pulls AudioScreen.
// - GetCharTex is declared in DWARF but has no symbol in the
//   locked build (inlined at both call sites, TERAMATI), so
//   it stays a file-local helper in the .cpp.
// - The original destructor is implicit: only D0 exists in
//   the ledger (SelectScreen::~SelectScreen + operator
//   delete); curCharTex/newCharTex are NOT destroyed there
//   (quirk). The declared ~CharSelectScreen in AudioScreen.h
//   makes this TU also emit D1/D2 aliases the original lacks.
// - Ctor has only C2 in the locked build; the compiler here
//   also emits a C1 alias.

#include "AudioScreen.h" // CharSelectScreen (existing minimal
                         // definition), SelectScreen

VALIDATE_SIZE(CharSelectScreen, 0x60);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
// Protected members: validate through a derived shell.
struct CharSelectScreenLayoutCheck : CharSelectScreen {
    static void Check() {
        VALIDATE_OFFSET(CharSelectScreenLayoutCheck, curCharTex,
                        0x48);
        VALIDATE_OFFSET(CharSelectScreenLayoutCheck, newCharTex,
                        0x50);
        VALIDATE_OFFSET(CharSelectScreenLayoutCheck,
                        charCountdown, 0x58);
        VALIDATE_OFFSET(CharSelectScreenLayoutCheck, panelFlip,
                        0x5C);
    }
};
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
