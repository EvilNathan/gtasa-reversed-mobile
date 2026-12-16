#pragma once

#include "FlowScreen.h" // canonical MenuScreen (MenuScreen.h),
                        // FlowScreen, OSArray, CRGBA, CVector2D

// MainMenuScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:4792 (DWARF; no separate header in
// the original), size 0x78, public FlowScreen, no own data
// members (TERAMATI: DWARF class DIE has only the FlowScreen
// inheritance and methods; size equals FlowScreen's). All 9
// ledger symbols reimplemented in MainMenuScreen.cpp from the
// arm64 disassembly at 0x358010..0x35A768 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - MobileMenu.h cannot be included here: it still carries a
//   minimal MenuScreen that conflicts with the canonical
//   MenuScreen.h (which FlowScreen.h includes). This TU picks
//   the layout-true MenuScreen.h/FlowScreen.h chain and
//   reaches gMobileMenu through a raw struct, like
//   FlowScreen.cpp. SelectScreen.h is not needed (it includes
//   MobileMenu.h and would clash the same way).
// - FlowScreen.h declares OnStats/OnBriefs as non-static, but
//   their DWARF DIEs have no artificial this parameter and
//   AddAllItems stores them as plain void (*)() callbacks:
//   they are static in the original (TERAMATI). This TU
//   reaches them via asm-labelled externs; FlowScreen.h
//   should gain `static` on both.
// - The ctor (C2Eb) is inlined at every call site (no symbol,
//   TERAMATI): FlowScreen(pause, pause) + AddAllItems(). The
//   parameter name is INFERENSI. The destructor is implicit:
//   the vtable D2 slot points at FlowScreen::~FlowScreen and
//   only the deleting D0 (0x358708) exists.
// - OnConfirmExit/OnExitGame are declared in DWARF (4865/4871)
//   but have no symbol in the locked build (inlined or dead,
//   BELUM TERBUKTI which); declared here, not defined.

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class MainMenuScreen : public FlowScreen {
public:
    // Inline in the original (no symbol, TERAMATI).
    MainMenuScreen(bool isPauseScreen_)
        : FlowScreen(isPauseScreen_, isPauseScreen_) {
        AddAllItems();
    }
    ~MainMenuScreen() override = default; // D0 0x358708 only

    void AddAllItems();            // 0x358010
    void Update(float dt) override; // 0x35872C, vtable slot 2
    void OnBack() override;         // 0x35996C, vtable slot 10
    bool HasCPSave();               // 0x35A680 (non-static)

    // Static in the original (no this in DWARF, stored as
    // MenuItem callbacks, TERAMATI).
    static void OnResume();    // 0x35A0F8
    static void OnStartGame(); // 0x35A31C
    static void OnSettings();  // 0x35A208
    static void OnConfirmExit();       // DWARF only, no symbol
    static void OnExitGame(void*);     // DWARF only, no symbol
    static void OnExit();      // 0x35A758
};

VALIDATE_SIZE(MainMenuScreen, 0x78);
// Inherited protected members this class relies on.
struct MainMenuScreenLayoutCheck : MainMenuScreen {
    static void Check() {
        VALIDATE_OFFSET(MainMenuScreenLayoutCheck, isPauseScreen,
                        0x15);
        VALIDATE_OFFSET(MainMenuScreenLayoutCheck, items, 0x58);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
