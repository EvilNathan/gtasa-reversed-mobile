// LoadScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 3512). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor always adds the autosave item (slot 8) first,
//   then slots 0..(8-GameToSKip-1); GameToSKip is re-read on
//   every iteration, so a negative value creates slot numbers
//   past ms_Slots[9], which HandleInput then indexes
//   unchecked. GameToSKip > 7 adds no numbered slots.
// - HandleInput ignores both arguments. The pointerState
//   gate is bypassed only when CHID both implements and has
//   released HID_MAPPING_MENU_ACCEPT (64); lastDevice indexes
//   pointerState[4] unchecked. A non-zero ms_Slots[slotNum]
//   (empty/unavailable slot) returns before the audio event.
// - ConfirmLoad(void*) tail-calls Load() on its data pointer;
//   LoadFailed(void*) is empty and is registered as the
//   OkScreen callback with nullptr data.
// - Load() success: pendingScreen is cleared without
//   ProcessPending, the whole screen stack is popped and
//   deleted top-down (numEntries decremented before each
//   delete, null entries skipped), and skipFrame is set to 2
//   only when a game is playing. Menu_DrawLoadScreen(false,
//   30) likewise only runs when playing, before Unload.
#include "LoadScreen.h"

// ---- external types/functions (minimal, asm-labelled) ----
extern uint8 audioEngineRaw[] asm("AudioEngine"); // 0xBB65F8
extern int32 lastDevice asm("lastDevice");        // 0x8BE850
extern int32 gameToSkip asm("GameToSKip");        // 0x8BE758
extern int32 skipFrame asm("skipFrame");          // 0xBC287C
extern int32 msSlots[] asm("_ZN19CGenericGameStorage8ms_SlotsE");
// 0xC99488, int32[9]

namespace {

extern "C" {
// CHID (HID.h cannot be included next to the SelectScreen
// chain; HID_MAPPING_MENU_ACCEPT = 64, TERAMATI).
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping");
bool CHIDIsReleased(int32 mapping)
    asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool NeedsAmazonDownload() asm("_Z19NeedsAmazonDownloadv");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void MobileMenuProcessPending(void* self)
    asm("_ZN10MobileMenu14ProcessPendingEv");
bool MenuLoadSlot(int32 slot) asm("_Z13Menu_LoadSloti");
bool MenuIsPlayingGame(bool a) asm("_Z18Menu_IsPlayingGameb");
void MenuDrawLoadScreen(bool a, int32 b)
    asm("_Z19Menu_DrawLoadScreenbi");
void MenuSwitchOffToGame() asm("_Z20Menu_SwitchOffToGamev");
} // extern "C"


// gMobileMenu's screenStack/pendingScreen are protected in
// MobileMenu.h; reach them through this overlay (offsets
// TERAMATI). This is MenuScreen::PushScreen(screen, false)
// inlined at both call sites in the original.
struct RawMobileMenuStack {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;  // 0x20
    uint32 stackNumEntries;  // 0x24
    MenuScreen** stackData;  // 0x28
    MenuScreen* pendingScreen; // 0x30
};

RawMobileMenuStack& RawMenu() {
    return *reinterpret_cast<RawMobileMenuStack*>(&gMobileMenu);
}

void PushPending(MenuScreen* screen) {
    RawMobileMenuStack& menu = RawMenu();
    if (menu.stackNumEntries != 0)
        screen->SetPreviousScreen(
            menu.stackData[menu.stackNumEntries - 1]);
    if (menu.pendingScreen)
        MobileMenuProcessPending(&gMobileMenu);
    menu.pendingScreen = screen;
}

} // namespace

// 0x366140
LoadScreen::LoadScreen(bool shouldConfirm)
    : SaveSelectScreen("FET_LG") {
    AddItem(new LoadScreenSelection(true, shouldConfirm, 8));
    for (int32 i = 0; i < 8 - gameToSkip; i++)
        AddItem(new LoadScreenSelection(false, shouldConfirm, i));
}

// 0x366694
void LoadScreen::LoadScreenSelection::ConfirmLoad(void* data) {
    static_cast<LoadScreenSelection*>(data)->Load();
}

// 0x36680C
void LoadScreen::LoadScreenSelection::LoadFailed(void*) {}

// 0x3664F4
void LoadScreen::LoadScreenSelection::HandleInput(SelectScreen*,
                                                  float) {
    if (!CHIDImplements(64) || !CHIDIsReleased(64)) {
        if (gMobileMenu.pointerState[lastDevice] != 0)
            return;
    }
    if (msSlots[slotNum] != 0)
        return;
    if (!NeedsAmazonDownload())
        CAudioEngineReportFrontendAudioEvent(audioEngineRaw, 1,
                                             0.0f, 1.0f);
    if (shouldConfirm)
        PushPending(new YesNoScreen("FET_LG", "FESZ_QL",
                                    ConfirmLoad, this, nullptr,
                                    true));
    else
        Load();
}

// 0x366698
void LoadScreen::LoadScreenSelection::Load() {
    if (MenuLoadSlot(slotNum)) {
        if (MenuIsPlayingGame(true))
            MenuDrawLoadScreen(false, 30);
        gMobileMenu.Unload();
        gMobileMenu.isMapMode = false;
        RawMobileMenuStack& menu = RawMenu();
        menu.pendingScreen = nullptr;
        while (menu.stackNumEntries != 0) {
            uint32 top = menu.stackNumEntries - 1;
            MenuScreen* screen = menu.stackData[top];
            menu.stackNumEntries = top;
            delete screen;
        }
        MenuSwitchOffToGame();
        if (MenuIsPlayingGame(true))
            skipFrame = 2;
        gMobileMenu.CurrentGameNotResumable = false;
    } else {
        PushPending(new OkScreen("FET_LG", "FES_LCE", LoadFailed,
                                 nullptr));
    }
}
