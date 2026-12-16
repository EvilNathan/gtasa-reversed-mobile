#pragma once

#include "SelectScreen.h" // SelectScreen, MenuScreen (minimal),
                          // OSArray, gMobileMenu, CRGBA,
                          // CVector2D (via MobileMenu.h)

// StatsScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3815 (DWARF; no separate header in
// the original), size 0x58, public SelectScreen. All 6 ledger
// symbols reimplemented in StatsScreen.cpp from the arm64
// disassembly at 0x364A80..0x36578C (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - SelectScreen.h pulls in MobileMenu.h's minimal MenuScreen,
//   which conflicts with the canonical MenuScreen.h, so this
//   TU reaches MenuScreen::DrawTextDirect/DrawSlider through
//   asm-labelled externs in the .cpp (same as SelectScreen.cpp)
//   instead of including MenuScreen.h. Drop them once
//   MobileMenu.h includes the canonical header.
// - Core/Stats.h, HUD/Font.h and HUD/Messages.h cannot be
//   included here either: they redefine GxtChar/bool8 already
//   defined by SelectScreen.h/MobileMenu.h. CStats/CFont/
//   CMessages/CText entry points are asm-labelled externs in
//   the .cpp; their signatures match those headers.
// - The data members have no DW_AT_accessibility in DWARF, so
//   they are private in the original (class default,
//   TERAMATI); protected here so VALIDATE_OFFSET and tests can
//   name them (layout/mangling unaffected). StatsCat is
//   static in the original (no this in DWARF) yet reads/writes
//   scrollPos/currentCategory through its SelectScreen*
//   argument, which is really the StatsScreen (TERAMATI).
// - The ctor has only C2 in the locked build; the compiler
//   here also emits a C1 alias. The implicit destructor emits
//   the weak D0 (0x364CE0: SelectScreen::~SelectScreen +
//   operator delete), matching the ledger; the vtable D1 slot
//   is SelectScreen::~SelectScreen in the original.

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class StatsScreen : public SelectScreen {
protected:
    float scrollPos;       // 0x48
    int32 currentCategory; // 0x4C
    CVector2D lastCoords;  // 0x50

public:
    StatsScreen(); // 0x364A80 (C2 only)
    // Implicit destructor: D0 0x364CE0 only in the locked build.

    // Static in the original (see header note); screen is the
    // StatsScreen itself, data is the category index.
    static void StatsCat(SelectScreen* screen, int32 data);
    // 0x364CB4

    void Update(float dt) override; // 0x364D04, slot 2
    void Render(int) override;      // 0x364E30, slot 3
    float GetMenuRight() override;  // 0x365780, slot 13 (200.0f)
};

VALIDATE_SIZE(StatsScreen, 0x58);
// Protected members: validate through a derived shell.
struct StatsScreenLayoutCheck : StatsScreen {
    static void Check() {
        VALIDATE_OFFSET(StatsScreenLayoutCheck, scrollPos, 0x48);
        VALIDATE_OFFSET(StatsScreenLayoutCheck, currentCategory,
                        0x4C);
        VALIDATE_OFFSET(StatsScreenLayoutCheck, lastCoords, 0x50);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
