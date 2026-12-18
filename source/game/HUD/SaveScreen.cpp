// SaveScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 3410). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - HandleInput ignores both arguments. The pointerState
//   gate is bypassed only when CHID both implements and has
//   released HID_MAPPING_MENU_ACCEPT (64); lastDevice indexes
//   pointerState[4] unchecked. Slots 6 and 7 ((slotNum|1)==7)
//   additionally require IsSCCloudAvailable() when
//   UseCloudSaves is set, otherwise the input is dropped
//   before the audio event. A non-zero ms_Slots[slotNum]
//   (occupied slot) saves immediately with no confirmation;
//   an empty slot asks first (YesNoScreen FESZ_QO).
// - ConfirmSave(void*) tail-calls Save() on its data pointer;
//   SaveFailed(void*) is empty and is registered as the
//   OkScreen callback with nullptr data. SaveDone(void*)
//   ignores its data pointer entirely (it is also registered
//   with nullptr) and pops the top screen regardless.
// - Save() sets SaveGameStateType = 6 and calls
//   C_PcSave::SaveSlot((int8)slotNum, false) before any
//   branching. For slots 6/7 with UseCloudSaves set, the
//   SaveSlot result is then IGNORED and a CloudWaitScreen
//   (FESZ_WR, SaveDone/this) is pushed pending. Otherwise a
//   non-zero SaveSlot result shows the failure OkScreen
//   (FES_SVF/SaveFailed) and zero shows success
//   (FES_SSC/SaveDone), both with nullptr callback data; the
//   exact meaning of the result byte is BELUM TERBUKTI
//   beyond this branch.
#include "SaveScreen.h"

// ---- external types/functions (minimal, asm-labelled) ----
extern uint8 audioEngineRaw[] asm("AudioEngine"); // 0xBB65F8
extern int32 lastDevice asm("lastDevice");        // 0x8BE850
extern uint8 useCloudSaves asm("UseCloudSaves");  // 0x85DDF8
extern int32 saveGameStateType asm("SaveGameStateType");
// 0x88F850
extern uint8 pcSaveHelperRaw[] asm("PcSaveHelper"); // 0xC9B318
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
bool IsSCCloudAvailable() asm("_Z18IsSCCloudAvailablev");
bool NeedsAmazonDownload() asm("_Z19NeedsAmazonDownloadv");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void MobileMenuProcessPending(void* self)
    asm("_ZN10MobileMenu14ProcessPendingEv");
void MobileMenuRemoveTopScreen(void* self, bool popAll,
                               bool keepPending)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
// C_PcSave::SaveSlot(signed char, bool), 0x5D4338.
bool CPcSaveSaveSlot(void* self, int8 slot, bool a)
    asm("_ZN8C_PcSave8SaveSlotEab");
} // extern "C"

// gMobileMenu's screenStack/pendingScreen are protected in
// MobileMenu.h; reach them through this overlay (offsets
// TERAMATI). PushPending is MenuScreen::PushScreen(screen,
// false) inlined at every call site in the original.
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

bool IsCloudSlot(int32 slotNum) {
    return (slotNum | 1) == 7 && useCloudSaves != 0;
}

} // namespace

// 0x3670FC
void SaveScreen::SaveScreenSelection::ConfirmSave(void* data) {
    static_cast<SaveScreenSelection*>(data)->Save();
}

// 0x367304
void SaveScreen::SaveScreenSelection::SaveFailed(void*) {}

// 0x3672B4
void SaveScreen::SaveScreenSelection::SaveDone(void*) {
    RawMobileMenuStack& menu = RawMenu();
    if (menu.stackNumEntries >= 2)
        menu.stackData[menu.stackNumEntries - 2]
            ->SetPreviousScreen(
                menu.stackData[menu.stackNumEntries - 1]);
    MobileMenuRemoveTopScreen(&gMobileMenu, false, false);
}

// 0x366F3C
void SaveScreen::SaveScreenSelection::HandleInput(SelectScreen*,
                                                  float) {
    if (!CHIDImplements(64) || !CHIDIsReleased(64)) {
        if (gMobileMenu.pointerState[lastDevice] != 0)
            return;
    }
    if (IsCloudSlot(slotNum) && !IsSCCloudAvailable())
        return;
    if (!NeedsAmazonDownload())
        CAudioEngineReportFrontendAudioEvent(audioEngineRaw, 1,
                                             0.0f, 1.0f);
    if (msSlots[slotNum] != 0)
        Save();
    else
        PushPending(new YesNoScreen("FET_SG", "FESZ_QO",
                                    ConfirmSave, this, nullptr,
                                    true));
}

// 0x367100
void SaveScreen::SaveScreenSelection::Save() {
    saveGameStateType = 6;
    bool failed = CPcSaveSaveSlot(pcSaveHelperRaw,
                                  static_cast<int8>(slotNum),
                                  false);
    if (IsCloudSlot(slotNum)) {
        // SaveSlot result ignored on this path (quirk kept).
        PushPending(new CloudWaitScreen("FET_SG", "FESZ_WR",
                                        SaveDone, this));
    } else if (failed) {
        PushPending(new OkScreen("FET_SG", "FES_SVF", SaveFailed,
                                 nullptr));
    } else {
        PushPending(new OkScreen("FET_SG", "FES_SSC", SaveDone,
                                 nullptr));
    }
}

// SaveScreen has no key function (no own virtual override,
// inline ctor, implicit dtor), so its vtable is weak and
// only emitted where the class is instantiated -- and no TU
// instantiates it (MobileMenu raw-builds it and stamps the
// vptr from an asm external). This never-called anchor
// forces the weak vtable emission here, in the owning TU,
// matching the original weak _ZTV10SaveScreen (0x826880,
// 184 bytes). Slot order/targets match the original
// relocations except the D1 slot (our declared intermediate
// destructors, see SaveScreen.h) and the host RTTI slot.
namespace {
__attribute__((used)) SaveScreen* EmitSaveScreenVTable() {
    return new SaveScreen;
}
} // namespace
