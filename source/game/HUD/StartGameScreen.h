#pragma once

#include "FlowScreen.h" // canonical MenuScreen (MenuScreen.h),
                        // FlowScreen, OSArray, CRGBA, CVector2D

// StartGameScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:4662 (DWARF; no separate header in
// the original), size 0x78, public FlowScreen, no own data
// members (TERAMATI: DWARF class DIE has only the FlowScreen
// inheritance and methods; size equals FlowScreen's). All 4
// ledger symbols reimplemented in StartGameScreen.cpp from
// the arm64 disassembly at 0x365EA0..0x366140 (locked
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims TERAMATI (DWARF/disassembly) unless
// marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - MobileMenu.h / LoadScreen.h / DeleteScreen.h cannot be
//   included here: they still carry a minimal MenuScreen
//   that conflicts with the canonical MenuScreen.h (which
//   FlowScreen.h includes). This TU picks the layout-true
//   MenuScreen.h/FlowScreen.h chain and reaches gMobileMenu,
//   LoadScreen, DeleteScreen and SelectScreen::AddItem
//   through raw structs / asm-labelled externs, like
//   MainMenuScreen.cpp. Once MobileMenu.h includes
//   MenuScreen.h, OnLoadGame/OnDeleteGame should become
//   `new LoadScreen(...)` / `new DeleteScreen()` and
//   MainMenuScreen's StartGameScreenShell can be dropped.
// - The ctor (C2Ev) is inlined at its only call site
//   (MainMenuScreen::OnStartGame, no symbol, TERAMATI):
//   FlowScreen(true, false) + the three AddItem calls below.
//   The destructor is implicit: the vtable D2 slot points
//   at FlowScreen::~FlowScreen and only the deleting D0
//   (0x36611C) exists. The declared destructor here makes
//   this TU also emit D1/D2 aliases the original lacks.
// - OnNewGameConfirm(void*) (4668) and OnNewGame() (4682)
//   are declared in DWARF but have no symbol in the locked
//   build: OnNewGame is inlined whole into OnNewGameCheck
//   (DWARF inlined-subroutine ranges, call line 4678), and
//   no inlined copy of OnNewGameConfirm was found, so
//   whether it is dead or inlined elsewhere is BELUM
//   TERBUKTI. Both are declared here, not defined. Despite
//   the name, OnNewGameCheck asks for no confirmation in
//   the locked build (quirk kept).

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class StartGameScreen : public FlowScreen {
public:
    // Inline in the original (no symbol, TERAMATI).
    StartGameScreen() : FlowScreen(true, false) {
        AddItem("menu_mainplay", "FES_NGA", &OnNewGameCheck);
        AddItem("menu_mainresume", "FET_LG", &OnLoadGame);
        AddItem("menu_maindelete", "FES_DEL", &OnDeleteGame);
    }
    ~StartGameScreen() override; // D0 0x36611C only

    // Static in the original (no this in DWARF, stored as
    // MenuItem callbacks, TERAMATI).
    static void OnNewGameConfirm(void*); // DWARF only, no symbol
    static void OnNewGameCheck(); // 0x365EA0
    static void OnNewGame();      // DWARF only, inlined above
    static void OnLoadGame();     // 0x365F40
    static void OnDeleteGame();   // 0x365FD4
};

VALIDATE_SIZE(StartGameScreen, 0x78);
// Inherited protected members this class relies on.
struct StartGameScreenLayoutCheck : StartGameScreen {
    static void Check() {
        VALIDATE_OFFSET(StartGameScreenLayoutCheck,
                        isPauseScreen, 0x15);
        VALIDATE_OFFSET(StartGameScreenLayoutCheck, items, 0x58);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
