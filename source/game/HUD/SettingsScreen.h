#pragma once

#include "FlowScreen.h" // canonical MenuScreen (MenuScreen.h),
                        // FlowScreen, OSArray, CRGBA, CVector2D

// SettingsScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:4617 (DWARF; no separate header in
// the original), size 0x78, public FlowScreen, no own data
// members (TERAMATI: DWARF class DIE has only the FlowScreen
// inheritance and methods; size equals FlowScreen's). All 8
// ledger symbols reimplemented in SettingsScreen.cpp from the
// arm64 disassembly at 0x35A76C..0x35AE0C (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - MobileMenu.h / SelectScreen.h cannot be included here:
//   MobileMenu.h still carries the minimal MenuScreen that
//   conflicts with the canonical MenuScreen.h (which
//   FlowScreen.h includes), and FlowScreen.h's OSArray would
//   be redefined. This TU picks the layout-true
//   MenuScreen.h/FlowScreen.h chain and reaches gMobileMenu
//   through a raw struct, like FlowScreen.cpp /
//   MainMenuScreen.cpp. The five sub-screen constructors
//   (Controls/Game/Display/Audio/Language, all 0x60) are
//   reached via asm-labelled externs in the .cpp instead of
//   their headers (AudioScreen.h/LanguageScreen.h pull in
//   the SelectScreen.h/MobileMenu.h chain; the other three
//   have no header yet) — no class is redefined here.
// - The On* handlers are static in the original (no this in
//   DWARF, stored as MenuItem void (*)() callbacks,
//   TERAMATI). OnBack is the only override (DWARF vtable
//   element 9).
// - The ctor has only C2 in the locked build; the compiler
//   here also emits a C1 alias. The implicit destructor
//   emits only the weak D0 (0x35AD94: FlowScreen::~FlowScreen
//   + operator delete), matching the ledger.

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class SettingsScreen : public FlowScreen {
public:
    SettingsScreen(); // 0x35A76C (C2 only)
    ~SettingsScreen() override = default; // D0 0x35AD94 only

    // Static in the original (see header note).
    static void OnAdjustControls();  // 0x35AB3C
    static void OnGameOptions();     // 0x35ABB4
    static void OnDisplayOptions();  // 0x35AC2C
    static void OnSoundOptions();    // 0x35ACA4
    static void OnLanguageOptions(); // 0x35AD1C

    void OnBack() override; // 0x35ADB8
};

VALIDATE_SIZE(SettingsScreen, 0x78);
// Inherited protected members this class relies on.
struct SettingsScreenLayoutCheck : SettingsScreen {
    static void Check() {
        VALIDATE_OFFSET(SettingsScreenLayoutCheck, isPauseScreen,
                        0x15);
        VALIDATE_OFFSET(SettingsScreenLayoutCheck, items, 0x58);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
