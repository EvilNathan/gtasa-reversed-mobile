// DeleteScreen — FrontEnd/MobileMenu.cpp (class defined in
// the .cpp at line 3591). Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor (inline, see header) never adds an autosave
//   item and skips cloud slots 6/7 while UseCloudSaves is
//   set; GameToSKip is re-read on every iteration, so a
//   negative value creates slot numbers past ms_Slots[9],
//   which HandleInput then indexes unchecked.
// - HandleInput ignores both arguments. The pointerState
//   gate is bypassed only when CHID both implements and has
//   released HID_MAPPING_MENU_ACCEPT (64); lastDevice
//   indexes pointerState[4] unchecked. A non-zero
//   ms_Slots[slotNum] (empty/unavailable slot) returns
//   before the audio event. Otherwise a YesNoScreen
//   ("FES_DEL"/"FESZ_QD", ConfirmDelete, this, nullptr,
//   withBack) is always pushed pending — there is no
//   no-confirm path, unlike LoadScreen.
// - ConfirmDelete(void*) reads slotNum straight off the
//   data pointer (nullptr would crash) and calls
//   Menu_PopulateSaves(true) only when Menu_DeleteSlot
//   succeeds; on failure nothing else happens (no error
//   screen, unlike LoadScreen's OkScreen).
#include "DeleteScreen.h"

#include <cstddef> // ::operator delete declaration

// ---- external globals (asm-labelled to original symbols) ----
extern uint8 audioEngineRaw[] asm("AudioEngine"); // 0xBB65F8
extern int32 lastDevice asm("lastDevice");        // 0x8BE850
extern int32 msSlots[] asm("_ZN19CGenericGameStorage8ms_SlotsE");
// 0xC99488, int32[9]

namespace {

extern "C" {
// CHID (HID.h cannot be included next to the SelectScreen
// chain; HID_MAPPING_MENU_ACCEPT = 64, TERAMATI).
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping"); // 0x3466F0
bool CHIDIsReleased(int32 mapping)
    asm("_ZN4CHID10IsReleasedE10HIDMapping"); // 0x3468A0
bool NeedsAmazonDownload() asm("_Z19NeedsAmazonDownloadv");
// 0x35250C
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
// 0x49AADC
void MobileMenuProcessPending(void* self)
    asm("_ZN10MobileMenu14ProcessPendingEv"); // 0x356920
bool MenuDeleteSlot(int32 slot) asm("_Z15Menu_DeleteSloti");
// 0x368464
} // extern "C"

// gMobileMenu's screenStack/pendingScreen are protected in
// MobileMenu.h; reach them through this overlay (offsets
// TERAMATI). This is MenuScreen::PushScreen(screen, false)
// inlined at the call site in the original (same helper as
// LoadScreen.cpp).
struct RawMobileMenuStack {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;    // 0x20
    uint32 stackNumEntries;    // 0x24
    MenuScreen** stackData;    // 0x28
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

// 0x3669C0
void DeleteScreen::DeleteScreenSelection::ConfirmDelete(
    void* data) {
    if (MenuDeleteSlot(
            static_cast<DeleteScreenSelection*>(data)->slotNum))
        Menu_PopulateSaves(true);
}

// 0x366838
void DeleteScreen::DeleteScreenSelection::HandleInput(
    SelectScreen*, float) {
    if (!CHIDImplements(64) || !CHIDIsReleased(64)) {
        if (gMobileMenu.pointerState[lastDevice] != 0)
            return;
    }
    if (msSlots[slotNum] != 0)
        return;
    if (!NeedsAmazonDownload())
        CAudioEngineReportFrontendAudioEvent(audioEngineRaw, 1,
                                             0.0f, 1.0f);
    PushPending(new YesNoScreen("FES_DEL", "FESZ_QD",
                                ConfirmDelete, this, nullptr,
                                true));
}

// DeleteScreen::~DeleteScreen D0 (0x366810): only the deleting
// destructor exists in the original; it calls
// SelectScreen::~SelectScreen (D2, 0x366B5C) directly --
// bypassing SaveSelectScreen -- then operator delete (TERAMATI,
// see DeleteScreen.h). No TU emitted it before because the ctor
// is only raw-built in StartGameScreen, so the vtable/D0 were
// never instantiated. Explicit entry with the exact symbol.
extern "C" void DeleteScreenSelectD2(void* self)
    asm("_ZN12SelectScreenD2Ev");
extern "C" void DeleteScreenDeletingDtor(void* self)
    asm("_ZN12DeleteScreenD0Ev");
extern "C" void DeleteScreenDeletingDtor(void* self) {
    DeleteScreenSelectD2(self);
    ::operator delete(self);
}
