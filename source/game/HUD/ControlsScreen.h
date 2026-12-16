#pragma once

// ControlsScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3022 (DWARF; no separate header in
// the original), size 0x60, public CharSelectScreen, no own
// members (INFERENSI from the size and the ctor, which only
// adds items to the SelectScreen base; the limited DWARF has
// no inheritance/member DIEs for this class). All 4 ledger
// symbols reimplemented in ControlsScreen.cpp from the arm64
// disassembly at 0x35AE0C..0x35B510 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - CharSelectScreen comes from CharSelectScreen.h, which
//   still pulls AudioScreen.h for the class definition (see
//   its note); that chain uses MobileMenu.h's minimal
//   MenuScreen, so do NOT include the canonical MenuScreen.h
//   alongside this header.
// - SettingsScreen.cpp reaches the ctor through an
//   asm-labelled extern (ControlsScreenCtor) and
//   tests/collision_stubs.cpp carries a weak stub for it;
//   both can point at this header / be dropped on integration.
// - The original destructor is implicit: only D0 exists in
//   the ledger (SelectScreen::~SelectScreen + operator
//   delete; the vtable D1 slot is SelectScreen's D2), and
//   curCharTex/newCharTex are NOT destroyed there (quirk,
//   inherited from CharSelectScreen). The declared
//   ~CharSelectScreen in AudioScreen.h makes our D0/vtable
//   D1 slot call CharSelectScreen::~CharSelectScreen where
//   the original calls SelectScreen::~SelectScreen directly.
// - Ctor has only C2 in the locked build; the compiler here
//   also emits a C1 alias.

#include "CharSelectScreen.h" // CharSelectScreen, SelectScreen

class ControlsScreen : public CharSelectScreen {
public:
    ControlsScreen(); // 0x35AE0C (C2 only)
    // Implicit destructor: D0 0x35B4EC only in the locked
    // build (vtable D1 slot is SelectScreen::~SelectScreen).

    // ActionSelection callbacks (static: stored in the
    // void (*)(SelectScreen*, int32) OnSelect slot, TERAMATI;
    // both ignore their arguments).
    static void DoAdjustableHUD(SelectScreen* screen, int32 data);
    // 0x35B424, tail-calls CAdjustableHUD::Toggle()
    static void OnKeyboardControls(SelectScreen* screen,
                                   int32 data); // 0x35B3B8
};

VALIDATE_SIZE(ControlsScreen, 0x60);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
// Inherited protected members this TU writes: validate
// through a derived shell.
struct ControlsScreenLayoutCheck : ControlsScreen {
    static void Check() {
        VALIDATE_OFFSET(ControlsScreenLayoutCheck, titleTag, 0x18);
        VALIDATE_OFFSET(ControlsScreenLayoutCheck, items, 0x20);
        VALIDATE_OFFSET(ControlsScreenLayoutCheck,
                        renderLastAtBottom, 0x44);
        VALIDATE_OFFSET(ControlsScreenLayoutCheck, curCharTex,
                        0x48);
        VALIDATE_OFFSET(ControlsScreenLayoutCheck, panelFlip,
                        0x5C);
    }
};
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
