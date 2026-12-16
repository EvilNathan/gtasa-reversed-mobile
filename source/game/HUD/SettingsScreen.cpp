// SettingsScreen — FrontEnd/MobileMenu.cpp (class defined in
// the .cpp at line 4617). Reversed from the arm64 disassembly
// of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor is FlowScreen(true, false) plus five items in
//   the order controls/game/display/sound/language; the text
//   tags are FEC_RED, FEH_LOA, FEO_DIS, FEO_AUD, FEO_LAN
//   (FEH_LOA on the game-options item, as in the binary).
// - Every On* handler first reports AddMenuStat(9..13, 1),
//   then allocates its 0x60 sub-screen and pushes it
//   non-immediately: PushScreen(screen, false) is inlined in
//   the locked build (SetPreviousScreen(top) when the stack
//   is non-empty, ProcessPending when a screen is pending,
//   then pendingScreen = screen). The source-level call form
//   is INFERENSI; the inlined behaviour matches
//   MenuScreen::PushScreen exactly, so it is called here.
// - OnBack saves settings FIRST (Menu_SaveSettings, `this`
//   unused), then links stack[n-2]->SetPreviousScreen(
//   stack[n-1]) when the stack holds at least 2 screens,
//   then RemoveTopScreen(false, false). It does not call
//   FlowScreen::OnBack.
#include "SettingsScreen.h"

#include <new>

// gMobileMenu fields this TU touches (offsets TERAMATI; the
// canonical MobileMenu definition is in MobileMenu.h, which
// cannot be included here — see header note).
struct RawMobileMenu {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;    // 0x20
    uint32 stackNumEntries;    // 0x24
    MenuScreen** stackData;    // 0x28
    MenuScreen* pendingScreen; // 0x30
};

namespace {

extern "C" {
void AddMenuStat(int32 stat, int32 value)
    asm("_Z11AddMenuStat8MenuStati"); // 0x36BC08
void MenuSaveSettings() asm("_Z17Menu_SaveSettingsv"); // 0x367CC4
void MobileMenuRemoveTopScreen(void* self, bool onlyTop,
                               bool keepPending)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb"); // 0x354738
// Sub-screen constructors (all 0x60, C2 only); reached via
// asm externs, see header note.
void ControlsScreenCtor(void* self)
    asm("_ZN14ControlsScreenC2Ev"); // 0x35AE0C
void GameScreenCtor(void* self)
    asm("_ZN10GameScreenC2Ev"); // 0x36334C
void DisplayScreenCtor(void* self)
    asm("_ZN13DisplayScreenC2Ev"); // 0x363560
void AudioScreenCtor(void* self)
    asm("_ZN11AudioScreenC2Ev"); // 0x363768
void LanguageScreenCtor(void* self)
    asm("_ZN14LanguageScreenC2Ev"); // 0x364710
} // extern "C"

// PushScreen is protected, so the push itself stays in the
// member handlers below (as in MainMenuScreen).
MenuScreen* MakeSubScreen(int32 stat, void (*ctor)(void*)) {
    AddMenuStat(stat, 1);
    void* mem = operator new(0x60); // sub-screen size
    ctor(mem);
    return static_cast<MenuScreen*>(mem);
}

} // namespace

extern RawMobileMenu gMobileMenuRaw asm("gMobileMenu");

// 0x35A76C
SettingsScreen::SettingsScreen() : FlowScreen(true, false) {
    AddItem("menu_maincontrols", "FEC_RED", &OnAdjustControls);
    AddItem("menu_mainsettings", "FEH_LOA", &OnGameOptions);
    AddItem("menu_maindisplay", "FEO_DIS", &OnDisplayOptions);
    AddItem("menu_mainaudio", "FEO_AUD", &OnSoundOptions);
    AddItem("menu_mainlanguage", "FEO_LAN", &OnLanguageOptions);
}

// 0x35AB3C
void SettingsScreen::OnAdjustControls() {
    PushScreen(MakeSubScreen(9, &ControlsScreenCtor), false);
}

// 0x35ABB4
void SettingsScreen::OnGameOptions() {
    PushScreen(MakeSubScreen(10, &GameScreenCtor), false);
}

// 0x35AC2C
void SettingsScreen::OnDisplayOptions() {
    PushScreen(MakeSubScreen(11, &DisplayScreenCtor), false);
}

// 0x35ACA4
void SettingsScreen::OnSoundOptions() {
    PushScreen(MakeSubScreen(12, &AudioScreenCtor), false);
}

// 0x35AD1C
void SettingsScreen::OnLanguageOptions() {
    PushScreen(MakeSubScreen(13, &LanguageScreenCtor), false);
}

// 0x35ADB8 — `this` unused (TERAMATI).
void SettingsScreen::OnBack() {
    MenuSaveSettings();
    RawMobileMenu& menu = gMobileMenuRaw;
    if (menu.stackNumEntries >= 2)
        menu.stackData[menu.stackNumEntries - 2]
            ->SetPreviousScreen(
                menu.stackData[menu.stackNumEntries - 1]);
    MobileMenuRemoveTopScreen(&menu, false, false);
}
