// MainMenuScreen — FrontEnd/MobileMenu.cpp (class defined in
// the .cpp at line 4792). Reversed from the arm64 disassembly
// of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - Update: on the non-pause main menu, keyboard state 3 for
//   key 0 sets the RsGlobal int32 at +0x14 to 1 and returns
//   WITHOUT FlowScreen::Update. OnBack on the non-pause menu
//   sets the same field (that is also all OnExit does).
// - AddAllItems: pause menu gets Resume/Settings/Stats/
//   [Briefs if PreviousBriefs[0].pMessage]/Start/Quit; the
//   title menu gets [Resume if HasCPSave()]/Start/Settings/
//   Quit. Quit is unconditional after the branch (disasm
//   0x358480 pause Start jumps to the shared Quit add at
//   0x358624; batch59 InitForPause _ap orig log ends
//   GetTexture(menu_mainplay);GetTexture(menu_mainquit),
//   rev lacked Quit).
// - OnStartGame shows the StartGameScreen when playing a
//   resumable game OR when any of the first 9-GameToSKip save
//   slots is empty; otherwise it starts a new game directly.
//   A negative GameToSKip widens the slot scan past ms_Slots[9]
//   (loop bound is 9 - GameToSKip, unchecked).
// - HasCPSave picks slot 9 only when its file date is strictly
//   newer than slot 8's and at least one date is non-zero;
//   equal/zero dates fall back to slot 8. The result is cached
//   in lastSaveForResume (only recomputed while it is -1).
// - Leaving to the game (OnBack-pause/OnResume/OnStartGame-
//   new) unloads the menu, clears isMapMode/pendingScreen and
//   deletes every stacked screen top-down (null entries are
//   skipped but still popped), then Menu_SwitchOffToGame and
//   skipFrame = 2 when a game is playing.
#include "MainMenuScreen.h"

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
    uint8 pad38[0x74 - 0x38];
    bool currentGameNotResumable; // 0x74
    uint8 pad75[0x8D - 0x75];
    bool isMapMode; // 0x8D
};

namespace {

extern "C" {
void AddMenuStat(int32 stat, int32 value)
    asm("_Z11AddMenuStat8MenuStati");
bool MenuIsPlayingGame(bool a) asm("_Z18Menu_IsPlayingGameb");
void MenuPopulateSaves(bool a) asm("_Z18Menu_PopulateSavesb");
void MenuNewGame() asm("_Z12Menu_NewGamev");
void MenuLoadSlot(int32 slot) asm("_Z13Menu_LoadSloti");
void MenuSwitchOffToGame() asm("_Z20Menu_SwitchOffToGamev");
void MobileMenuUnload(void* self) asm("_ZN10MobileMenu6UnloadEv");
int32 LIBKeyboardState(int32 key)
    asm("_Z17LIB_KeyboardState13OSKeyboardKey");
bool CheckSlotDataValid(int32 slot, bool deleteRwObjects)
    asm("_ZN19CGenericGameStorage18CheckSlotDataValidEib");
void GenerateGameFilename(void* self, int32 slot, char* name)
    asm("_ZN8C_PcSave20GenerateGameFilenameEiPc");
int64 OSFileGetDate(int32 area, const char* name)
    asm("_Z14OS_FileGetDate14OSFileDataAreaPKc");
// Static in the original despite FlowScreen.h (see header).
void FlowOnStats() asm("_ZN10FlowScreen7OnStatsEv");
void FlowOnBriefs() asm("_ZN10FlowScreen8OnBriefsEv");
void SettingsScreenCtor(void* self) asm("_ZN14SettingsScreenC2Ev");
void StartGameOnNewGameCheck()
    asm("_ZN15StartGameScreen14OnNewGameCheckEv");
void StartGameOnLoadGame() asm("_ZN15StartGameScreen10OnLoadGameEv");
void StartGameOnDeleteGame()
    asm("_ZN15StartGameScreen12OnDeleteGameEv");
} // extern "C"

} // namespace

extern RawMobileMenu gMobileMenuRaw asm("gMobileMenu");
extern uint8 rsGlobalRaw[] asm("RsGlobal");
extern int32 skipFrame asm("skipFrame");
extern int32 lastSaveForResume asm("lastSaveForResume");
extern int32 gameToSkip asm("GameToSKip");
extern int32 msSlots[] asm("_ZN19CGenericGameStorage8ms_SlotsE");
extern uint8 previousBriefsRaw[]
    asm("_ZN9CMessages14PreviousBriefsE");
extern uint8 pcSaveHelperRaw[] asm("PcSaveHelper");
extern uint8 vtblStartGameScreen[] asm("_ZTV15StartGameScreen");

namespace {

// StartGameScreen (not reversed yet): FlowScreen(true, false)
// plus its real vtable; items are added by OnStartGame below,
// exactly as the inlined ctor does in the locked build.
struct StartGameScreenShell : FlowScreen {
    StartGameScreenShell() : FlowScreen(true, false) {
        *reinterpret_cast<uint8**>(this) =
            vtblStartGameScreen + 0x10;
    }
    using FlowScreen::AddItem;
};

// RsGlobal +0x14 (int32): set to 1 to quit (name BELUM
// TERBUKTI; width/height live at +0x8/+0xC).
void RequestQuit() {
    *reinterpret_cast<int32*>(rsGlobalRaw + 0x14) = 1;
}

// Unload + pop/delete all screens + switch off to the game,
// as inlined in OnBack/OnResume/OnStartGame (TERAMATI).
void ExitToGame() {
    MobileMenuUnload(&gMobileMenuRaw);
    gMobileMenuRaw.isMapMode = false;
    gMobileMenuRaw.pendingScreen = nullptr;
    while (gMobileMenuRaw.stackNumEntries != 0) {
        MenuScreen* screen =
            gMobileMenuRaw.stackData[--gMobileMenuRaw
                                          .stackNumEntries];
        if (screen) {
            // Deleting destructor via vtable slot 1, as in the
            // original (MenuScreen's dtor is protected here).
            void** vtbl = *reinterpret_cast<void***>(screen);
            reinterpret_cast<void (*)(MenuScreen*)>(vtbl[1])(
                screen);
        }
    }
    MenuSwitchOffToGame();
    if (MenuIsPlayingGame(true))
        skipFrame = 2;
}

} // namespace

// 0x358010
void MainMenuScreen::AddAllItems() {
    if (isPauseScreen) {
        AddItem("menu_mainresume", "FEP_RES", &OnResume);
        AddItem("menu_mainsettings", "FEP_OPT", &OnSettings);
        AddItem("menu_mainstats", "FEH_STA", &FlowOnStats);
        // PreviousBriefs[0].pMessage at +8 (TERAMATI).
        if (*reinterpret_cast<void**>(previousBriefsRaw + 8))
            AddItem("menu_mainbriefs", "FEH_BRI", &FlowOnBriefs);
        AddItem("menu_mainplay", "FEP_STG", &OnStartGame);
    } else {
        if (HasCPSave())
            AddItem("menu_mainresume", "FEP_RES", &OnResume);
        AddItem("menu_mainplay", "FEP_STG", &OnStartGame);
        AddItem("menu_mainsettings", "FEP_OPT", &OnSettings);
    }
    AddItem("menu_mainquit", "FEP_QUI", &OnExit);
}

// 0x35872C
void MainMenuScreen::Update(float dt) {
    if (!isPauseScreen && LIBKeyboardState(0) == 3) {
        RequestQuit();
        return;
    }
    FlowScreen::Update(dt);
}

// 0x35996C
void MainMenuScreen::OnBack() {
    if (isPauseScreen)
        ExitToGame();
    else
        RequestQuit();
}

// 0x35A0F8
void MainMenuScreen::OnResume() {
    AddMenuStat(1, 1);
    if (!MenuIsPlayingGame(true) &&
        CheckSlotDataValid(lastSaveForResume, true))
        MenuLoadSlot(lastSaveForResume);
    ExitToGame();
    gMobileMenuRaw.currentGameNotResumable = false;
}

// 0x35A208
void MainMenuScreen::OnSettings() {
    AddMenuStat(2, 1);
    void* mem = operator new(0x78); // SettingsScreen size
    SettingsScreenCtor(mem);
    PushScreen(static_cast<MenuScreen*>(mem), true);
}

// 0x35A31C
void MainMenuScreen::OnStartGame() {
    AddMenuStat(5, 1);
    MenuPopulateSaves(false);
    bool playing = MenuIsPlayingGame(true);
    bool resumable = !gMobileMenuRaw.currentGameNotResumable;
    bool anyEmptySlot = false;
    if (gameToSkip <= 8) {
        for (int64 i = 0; i < 9 - static_cast<int64>(gameToSkip);
             i++) {
            if (msSlots[i] == 0) {
                anyEmptySlot = true;
                break;
            }
        }
    }
    if (!anyEmptySlot && !(playing && resumable)) {
        MenuNewGame();
        ExitToGame();
        return;
    }
    StartGameScreenShell* screen = new StartGameScreenShell();
    screen->AddItem("menu_mainplay", "FES_NGA",
                    &StartGameOnNewGameCheck);
    screen->AddItem("menu_mainresume", "FET_LG",
                    &StartGameOnLoadGame);
    screen->AddItem("menu_maindelete", "FES_DEL",
                    &StartGameOnDeleteGame);
    PushScreen(screen, true);
}

// 0x35A680
bool MainMenuScreen::HasCPSave() {
    if (lastSaveForResume == -1) {
        char name[256]; // size BELUM TERBUKTI, ample
        GenerateGameFilename(pcSaveHelperRaw, 9, name);
        int64 date9 = OSFileGetDate(1, name);
        GenerateGameFilename(pcSaveHelperRaw, 8, name);
        int64 date8 = OSFileGetDate(1, name);
        lastSaveForResume =
            ((date9 | date8) != 0 && date9 > date8) ? 9 : 8;
    }
    return CheckSlotDataValid(lastSaveForResume, true);
}

// 0x35A758
void MainMenuScreen::OnExit() { RequestQuit(); }
