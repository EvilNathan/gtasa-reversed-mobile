// StartGameScreen — FrontEnd/MobileMenu.cpp (class defined
// in the .cpp at line 4662). Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - OnNewGameCheck starts a new game unconditionally: no
//   confirmation screen, despite the name and the DWARF-only
//   OnNewGameConfirm. Menu_IsPlayingGame(true) is queried
//   twice (before Menu_DrawLoadScreen(true, 0) and again
//   for skipFrame = 2), not cached. Leaving to the game
//   unloads the menu, clears isMapMode/pendingScreen and
//   deletes every stacked screen top-down (null entries are
//   skipped but still popped), then Menu_SwitchOffToGame;
//   currentGameNotResumable is cleared last.
// - OnLoadGame: UpdateCloudSaves, Menu_PopulateSaves(false),
//   AddMenuStat(6, 1), then a LoadScreen(playing) pushed as
//   the pending screen (PushScreen(screen, false) inlined:
//   SetPreviousScreen(stack top) via vtable slot 5, then
//   ProcessPending if a pending screen already exists).
// - OnDeleteGame: AddMenuStat(8, 1), then the inlined
//   DeleteScreen ctor (CharSelectScreen("FES_DEL", true),
//   vtable raised to SaveSelectScreen, Menu_PopulateSaves
//   (false), vtable raised to DeleteScreen) with one
//   non-autosave DeleteScreenSelection per slot
//   0..(8-GameToSKip-1), skipping the cloud slots 6/7
//   ((i|1)==7) while UseCloudSaves is non-zero so cloud
//   saves cannot be deleted here. Unlike LoadScreen there
//   is no autosave item. GameToSKip is re-read on every
//   iteration; > 7 adds no items, a negative value creates
//   slot numbers past ms_Slots[9] (unchecked downstream).
//   The screen is then pushed as pending, like OnLoadGame.
#include "StartGameScreen.h"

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
void UpdateCloudSaves() asm("_Z16UpdateCloudSavesv");
void MenuPopulateSaves(bool a) asm("_Z18Menu_PopulateSavesb");
bool MenuIsPlayingGame(bool a) asm("_Z18Menu_IsPlayingGameb");
void MenuNewGame() asm("_Z12Menu_NewGamev");
void MenuDrawLoadScreen(bool a, int32 b)
    asm("_Z19Menu_DrawLoadScreenbi");
void MenuSwitchOffToGame() asm("_Z20Menu_SwitchOffToGamev");
void MobileMenuUnload(void* self) asm("_ZN10MobileMenu6UnloadEv");
void MobileMenuProcessPending(void* self)
    asm("_ZN10MobileMenu14ProcessPendingEv");
void LoadScreenCtor(void* self, bool shouldConfirm)
    asm("_ZN10LoadScreenC2Eb");
void CharSelectScreenCtor(void* self, const char* title,
                          bool withBack)
    asm("_ZN16CharSelectScreenC2EPKcb");
void SelectScreenAddItem(void* self, void* item)
    asm("_ZN12SelectScreen7AddItemEPNS_13MenuSelectionE");
} // extern "C"

} // namespace

extern RawMobileMenu gMobileMenuRaw asm("gMobileMenu");
extern int32 skipFrame asm("skipFrame");
extern int32 gameToSkip asm("GameToSKip");
// bool8 in the original; any non-zero byte counts (TERAMATI).
extern uint8 useCloudSaves asm("UseCloudSaves");
extern uint8 vtblSaveSelectScreen[] asm("_ZTV16SaveSelectScreen");
extern uint8 vtblDeleteScreen[] asm("_ZTV12DeleteScreen");
extern uint8 vtblDeleteScreenSelection[]
    asm("_ZTVN12DeleteScreen21DeleteScreenSelectionE");

namespace {

// DeleteScreen::DeleteScreenSelection (MobileMenu.cpp:3593,
// size 0x18 = SaveSelection: MenuSelection + slotNum +
// autosave), built raw because DeleteScreen.h cannot be
// included here (see header note).
struct DeleteSelectionRaw {
    void* vtbl;      // 0x00
    const char* tag; // 0x08 (always "")
    int32 slotNum;   // 0x10
    bool autosave;   // 0x14 (always false)
};
VALIDATE_SIZE(DeleteSelectionRaw, 0x18);
VALIDATE_OFFSET(DeleteSelectionRaw, tag, 0x8);
VALIDATE_OFFSET(DeleteSelectionRaw, slotNum, 0x10);
VALIDATE_OFFSET(DeleteSelectionRaw, autosave, 0x14);

// MenuScreen::PushScreen(screen, false) inlined at both
// call sites in the original (TERAMATI): link the previous
// screen through vtable slot 5, flush any pending screen,
// then park this one as pending.
void PushPending(void* screen) {
    RawMobileMenu& menu = gMobileMenuRaw;
    if (menu.stackNumEntries != 0) {
        void** vtbl = *reinterpret_cast<void***>(screen);
        reinterpret_cast<void (*)(void*, MenuScreen*)>(vtbl[5])(
            screen, menu.stackData[menu.stackNumEntries - 1]);
    }
    if (menu.pendingScreen)
        MobileMenuProcessPending(&menu);
    menu.pendingScreen = static_cast<MenuScreen*>(screen);
}

} // namespace

// 0x36611C (deleting destructor D0 only in the locked
// build; the D1/D2 aliases and the vtable this TU emits
// are the usual declared-destructor difference, see header)
StartGameScreen::~StartGameScreen() = default;

// 0x365EA0 (OnNewGame inlined whole, DWARF call line 4678)
void StartGameScreen::OnNewGameCheck() {
    MenuNewGame();
    if (MenuIsPlayingGame(true))
        MenuDrawLoadScreen(true, 0);
    RawMobileMenu& menu = gMobileMenuRaw;
    MobileMenuUnload(&menu);
    menu.isMapMode = false;
    menu.pendingScreen = nullptr;
    while (menu.stackNumEntries != 0) {
        MenuScreen* screen =
            menu.stackData[--menu.stackNumEntries];
        if (screen) {
            // Deleting destructor via vtable slot 1, as in
            // the original (MenuScreen's dtor is protected
            // here).
            void** vtbl = *reinterpret_cast<void***>(screen);
            reinterpret_cast<void (*)(MenuScreen*)>(vtbl[1])(
                screen);
        }
    }
    MenuSwitchOffToGame();
    if (MenuIsPlayingGame(true))
        skipFrame = 2;
    menu.currentGameNotResumable = false;
}

// 0x365F40
void StartGameScreen::OnLoadGame() {
    UpdateCloudSaves();
    MenuPopulateSaves(false);
    AddMenuStat(6, 1);
    void* screen = operator new(0x60); // LoadScreen size
    LoadScreenCtor(screen, MenuIsPlayingGame(true));
    PushPending(screen);
}

// 0x365FD4
void StartGameScreen::OnDeleteGame() {
    AddMenuStat(8, 1);
    void* screen = operator new(0x60); // DeleteScreen size
    // Inlined DeleteScreen/SaveSelectScreen ctors, exactly
    // as in the locked build (see header note).
    CharSelectScreenCtor(screen, "FES_DEL", true);
    *reinterpret_cast<uint8**>(screen) =
        vtblSaveSelectScreen + 0x10;
    MenuPopulateSaves(false);
    *reinterpret_cast<uint8**>(screen) = vtblDeleteScreen + 0x10;
    for (int32 i = 0; i < 8 - gameToSkip; i++) {
        if ((i | 1) == 7 && useCloudSaves != 0)
            continue;
        DeleteSelectionRaw* item = static_cast<DeleteSelectionRaw*>(
            operator new(sizeof(DeleteSelectionRaw)));
        item->vtbl = vtblDeleteScreenSelection + 0x10;
        item->tag = "";
        item->slotNum = i;
        item->autosave = false;
        SelectScreenAddItem(screen, item);
    }
    PushPending(screen);
}
