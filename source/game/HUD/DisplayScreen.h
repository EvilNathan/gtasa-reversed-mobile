#pragma once

#include "AudioScreen.h" // CharSelectScreen (minimal, defined
                         // there), SelectScreen, MenuScreen
                         // (minimal), MobileSettingsEntry

// DisplayScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3076 (DWARF; no separate header in
// the original), size 0x60, public CharSelectScreen, no own
// members. Both ledger symbols reimplemented in
// DisplayScreen.cpp from the arm64 disassembly at
// 0x363560..0x363768 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - CharSelectScreen's minimal declaration lives in
//   AudioScreen.h, so that header is included instead of
//   redefining the class here (two definitions would clash
//   in any TU including both). Point this include at
//   CharSelectScreen.h once that header owns the definition.
// - The canonical MenuScreen.h cannot be included here: its
//   MenuScreen conflicts with the minimal one MobileMenu.h
//   still carries (reached via AudioScreen.h/SelectScreen.h).
//   This TU needs no MenuScreen method beyond the base
//   declaration, so no asm-labelled extern is required.
// - No virtual overrides (TERAMATI from the _ZTV13DisplayScreen
//   relocations): Update/Render/GetMenuLeft are
//   CharSelectScreen's, OnBack/DrawBack/MenuScreen's, the
//   rest SelectScreen's. As in AudioScreen/LanguageScreen,
//   the implicit destructor here calls
//   CharSelectScreen::~CharSelectScreen where the original
//   D0 (0x363744) calls SelectScreen::~SelectScreen directly
//   (the CharSelectScreen destructor is implicit there;
//   vtable D1 slot is SelectScreen::~SelectScreen).
// - The ctor has only C2 in the locked build; the compiler
//   here also emits a C1 alias. The implicit destructor
//   emits only the weak D0 in the arm64 TU (host g++ also
//   emits weak D1/D2 aliases).

class DisplayScreen : public CharSelectScreen {
public:
    DisplayScreen(); // 0x363560 (C2 only)
    // Implicit destructor: D0 0x363744 only in the locked
    // build (vtable D1 slot is SelectScreen::~SelectScreen).
};
VALIDATE_SIZE(DisplayScreen, 0x60);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
// Inherited layout (no own members): validate through a
// derived shell.
struct DisplayScreenLayoutCheck : DisplayScreen {
    static void Check() {
        VALIDATE_OFFSET(DisplayScreenLayoutCheck, titleTag, 0x18);
        VALIDATE_OFFSET(DisplayScreenLayoutCheck, items, 0x20);
        VALIDATE_OFFSET(DisplayScreenLayoutCheck, selectedItem,
                        0x40);
        VALIDATE_OFFSET(DisplayScreenLayoutCheck,
                        renderLastAtBottom, 0x44);
        VALIDATE_OFFSET(DisplayScreenLayoutCheck, curCharTex,
                        0x48);
        VALIDATE_OFFSET(DisplayScreenLayoutCheck, panelFlip,
                        0x5C);
    }
};
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
