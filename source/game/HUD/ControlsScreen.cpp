// ControlsScreen — FrontEnd/MobileMenu.cpp (class defined in
// the .cpp at line 3022). Reversed from the arm64 disassembly
// of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor is CharSelectScreen("FEC_RED", true) plus items:
//   one ActionSelection, SettingSelections for MS_TouchLayout,
//   MS_SteerType, MS_Accelerometer and MS_InvertLook, an
//   input-type-dependent pair, MS_HRTF, and a "MOB_RTD"
//   ActionSelection bound to SelectScreen::OnRestoreDefaults;
//   renderLastAtBottom is set last.
// - CHID::GetInputType() is called once up front for the
//   first item (2 = keyboard: "FEC_KEY"/OnKeyboardControls,
//   anything else: "FEC_ADJ"/DoAdjustableHUD) and then
//   RE-CALLED for every branch of the pair selection
//   (1 = joypad: MS_JoypadLookX/Y, 2 = keyboard:
//   MS_MouseSensitivityX/Y, 0 = touch: MS_BikeControl +
//   MS_SteerAnalogScale, anything else: no pair), so a type
//   change mid-ctor can mix the first item with another
//   type's pair. Total calls: 2 (joypad), 3 (keyboard) or
//   4 (touch/unknown).
// - OnKeyboardControls pushes a new KeyboardControlsScreen
//   (0x2B0) non-immediately: MenuScreen::PushScreen(screen,
//   false) inlined (SetPreviousScreen(top) when the stack is
//   non-empty, ProcessPending when a screen is pending, then
//   pendingScreen = screen). The source-level call form is
//   INFERENSI; the minimal MenuScreen in MobileMenu.h does
//   not declare PushScreen, so the inlined form is written
//   out here (same as DownloadScreen/LoadScreen).
// - DoAdjustableHUD is a bare tail branch to
//   CAdjustableHUD::Toggle(); both callbacks ignore their
//   screen/data arguments.
#include "ControlsScreen.h"

#include <new>

// ---- external functions (minimal, asm-labelled) ----
namespace {

extern "C" {
int32 CHIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
// 0x3472C8; HIDInputType: 0 touch, 1 joypad, 2 keyboard
void CAdjustableHUDToggle() asm("_ZN14CAdjustableHUD6ToggleEv");
// 0x33D350
void KeyboardControlsScreenCtor(void* self)
    asm("_ZN22KeyboardControlsScreenC2Ev"); // 0x35C524
void MobileMenuProcessPending(void* self)
    asm("_ZN10MobileMenu14ProcessPendingEv"); // 0x356920
} // extern "C"

// gMobileMenu's screenStack/pendingScreen are protected in
// MobileMenu.h; reach them through this overlay (offsets
// TERAMATI).
struct RawMobileMenuStack {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;    // 0x20
    uint32 stackNumEntries;    // 0x24
    MenuScreen** stackData;    // 0x28
    MenuScreen* pendingScreen; // 0x30
};

} // namespace

// 0x35AE0C (C2 only in the locked build)
ControlsScreen::ControlsScreen()
    : CharSelectScreen("FEC_RED", true) {
    if (CHIDGetInputType() == 2) // HID_INPUT_TYPE_KEYBOARD
        AddItem(new ActionSelection("FEC_KEY",
                                    &OnKeyboardControls, 0));
    else
        AddItem(new ActionSelection("FEC_ADJ", &DoAdjustableHUD,
                                    0));
    AddItem(new SettingSelection(MS_TouchLayout));
    AddItem(new SettingSelection(MS_SteerType));
    AddItem(new SettingSelection(MS_Accelerometer));
    AddItem(new SettingSelection(MS_InvertLook));
    if (CHIDGetInputType() == 1) { // HID_INPUT_TYPE_JOYPAD
        AddItem(new SettingSelection(MS_JoypadLookX));
        AddItem(new SettingSelection(MS_JoypadLookY));
    } else if (CHIDGetInputType() == 2) {
        AddItem(new SettingSelection(MS_MouseSensitivityX));
        AddItem(new SettingSelection(MS_MouseSensitivityY));
    } else if (CHIDGetInputType() == 0) { // HID_INPUT_TYPE_TOUCH
        AddItem(new SettingSelection(MS_BikeControl));
        AddItem(new SettingSelection(MS_SteerAnalogScale));
    }
    AddItem(new SettingSelection(MS_HRTF));
    AddItem(new ActionSelection(
        "MOB_RTD", &ControlsScreen::OnRestoreDefaults, 0));
    renderLastAtBottom = true;
}

// 0x35B3B8 — screen/data unused (TERAMATI).
void ControlsScreen::OnKeyboardControls(SelectScreen*, int32) {
    void* mem = operator new(0x2B0); // KeyboardControlsScreen
    KeyboardControlsScreenCtor(mem);
    MenuScreen* screen = static_cast<MenuScreen*>(mem);
    RawMobileMenuStack& menu =
        *reinterpret_cast<RawMobileMenuStack*>(&gMobileMenu);
    if (menu.stackNumEntries != 0)
        screen->SetPreviousScreen(
            menu.stackData[menu.stackNumEntries - 1]);
    if (menu.pendingScreen)
        MobileMenuProcessPending(&gMobileMenu);
    menu.pendingScreen = screen;
}

// 0x35B424 — screen/data unused (TERAMATI).
void ControlsScreen::DoAdjustableHUD(SelectScreen*, int32) {
    CAdjustableHUDToggle();
}

// Implicit destructor: D0 at 0x35B4EC is just
// SelectScreen::~SelectScreen + operator delete (TERAMATI).
