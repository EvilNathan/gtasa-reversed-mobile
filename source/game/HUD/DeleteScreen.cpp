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

// DeleteScreen has no key function (no own virtual
// override, inline ctor, implicit dtor), so its vtable is
// weak and only emitted where the class is instantiated --
// and no TU instantiates it (StartGameScreen raw-builds it
// and stamps the vptr from an asm external). The SaveScreen
// anchor (new SaveScreen in its owning TU) cannot be copied
// here: this TU also defines the strong asm-labelled D0
// above, and host GCC emits the implicit weak D0 in the
// same TU, which the assembler rejects as a duplicate
// _ZN12DeleteScreenD0Ev (clang/arm64 does not emit it).
// So the vtable is defined manually, slot for slot from the
// original relocations (_ZTV12DeleteScreen 0x8266B8, 184
// bytes, weak): offset-to-top and RTTI are both 0 (original
// -fno-rtti), the D1 slot is SelectScreen D2 directly
// (bypassing SaveSelectScreen, as in the original), the D0
// slot is the asm-labelled deleting destructor above, and
// every other slot is the inherited override the original
// points at. Weak, like the original, so a strong test fake
// still wins; used so it is never dropped from this TU.
// If the MenuScreen/SelectScreen virtual order ever
// changes, this table must change with it.
namespace {
extern "C" {
void DeleteScreenVTableUpdate(float)
    asm("_ZN16CharSelectScreen6UpdateEf"); // 0x35B510
void DeleteScreenVTableRender(int)
    asm("_ZN16SaveSelectScreen6RenderEi"); // 0x366270
void DeleteScreenVTableGainedFocus()
    asm("_ZN10MenuScreen11GainedFocusEv"); // 0x357E0C
void DeleteScreenVTableSetPreviousScreen(void*)
    asm("_ZN10MenuScreen17SetPreviousScreenEPS_"); // 0x357E10
bool DeleteScreenVTableIsFlowScreen()
    asm("_ZN10MenuScreen12IsFlowScreenEv"); // 0x357E14
bool DeleteScreenVTableIsPauseScreen()
    asm("_ZN10MenuScreen13IsPauseScreenEv"); // 0x357E1C
bool DeleteScreenVTableIsSaveLoadDeleteScreen()
    asm("_ZN16SaveSelectScreen22IsSaveLoadDeleteScreenEv");
    // 0x366274
void DeleteScreenVTableOnBack()
    asm("_ZN10MenuScreen6OnBackEv"); // 0x355AFC
void DeleteScreenVTableDrawBack(bool)
    asm("_ZN10MenuScreen8DrawBackEb"); // 0x3539BC
bool DeleteScreenVTableIsFlow()
    asm("_ZN10MenuScreen6IsFlowEv"); // 0x357E2C
void DeleteScreenVTableGetMenuLeft()
    asm("_ZN16CharSelectScreen11GetMenuLeftEv"); // 0x35B8E8
void DeleteScreenVTableGetMenuRight()
    asm("_ZN12SelectScreen12GetMenuRightEv"); // 0x35B8F4
void DeleteScreenVTableLoopSelections()
    asm("_ZN12SelectScreen14LoopSelectionsEv"); // 0x35B94C
void DeleteScreenVTableGetScrollY()
    asm("_ZN12SelectScreen10GetScrollYEv"); // 0x35B954
void DeleteScreenVTableGetStartY()
    asm("_ZN12SelectScreen9GetStartYEv"); // 0x35B95C
void DeleteScreenVTableGetYSize(int)
    asm("_ZN12SelectScreen8GetYSizeEi"); // 0x35B968
void DeleteScreenVTableGetEndY()
    asm("_ZN12SelectScreen7GetEndYEv"); // 0x35B9C8
void DeleteScreenVTableGetScissorRect()
    asm("_ZN12SelectScreen14GetScissorRectEv"); // 0x35B9D4
bool DeleteScreenVTableIsScrolling()
    asm("_ZN12SelectScreen11IsScrollingEv"); // 0x35B9E8
} // extern "C"
} // namespace

extern "C" __attribute__((weak)) void* const
    DeleteScreenVTable[23] asm("_ZTV12DeleteScreen");
extern "C" __attribute__((weak)) void* const
    DeleteScreenVTable[23] = {
        nullptr, // offset-to-top
        nullptr, // RTTI (original -fno-rtti)
        reinterpret_cast<void*>(&DeleteScreenSelectD2),
        reinterpret_cast<void*>(&DeleteScreenDeletingDtor),
        reinterpret_cast<void*>(&DeleteScreenVTableUpdate),
        reinterpret_cast<void*>(&DeleteScreenVTableRender),
        reinterpret_cast<void*>(&DeleteScreenVTableGainedFocus),
        reinterpret_cast<void*>(
            &DeleteScreenVTableSetPreviousScreen),
        reinterpret_cast<void*>(&DeleteScreenVTableIsFlowScreen),
        reinterpret_cast<void*>(
            &DeleteScreenVTableIsPauseScreen),
        reinterpret_cast<void*>(
            &DeleteScreenVTableIsSaveLoadDeleteScreen),
        reinterpret_cast<void*>(&DeleteScreenVTableOnBack),
        reinterpret_cast<void*>(&DeleteScreenVTableDrawBack),
        reinterpret_cast<void*>(&DeleteScreenVTableIsFlow),
        reinterpret_cast<void*>(&DeleteScreenVTableGetMenuLeft),
        reinterpret_cast<void*>(&DeleteScreenVTableGetMenuRight),
        reinterpret_cast<void*>(
            &DeleteScreenVTableLoopSelections),
        reinterpret_cast<void*>(&DeleteScreenVTableGetScrollY),
        reinterpret_cast<void*>(&DeleteScreenVTableGetStartY),
        reinterpret_cast<void*>(&DeleteScreenVTableGetYSize),
        reinterpret_cast<void*>(&DeleteScreenVTableGetEndY),
        reinterpret_cast<void*>(
            &DeleteScreenVTableGetScissorRect),
        reinterpret_cast<void*>(&DeleteScreenVTableIsScrolling),
};
