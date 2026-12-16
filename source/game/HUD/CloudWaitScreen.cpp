// CloudWaitScreen — FrontEnd/MobileMenu.cpp (class defined
// in the .cpp at line 2167). Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - Render draws the subtitle itself (the Confirmation-
//   Screen::Render body duplicated, like YesNoScreen)
//   instead of calling the base, and calls the virtual
//   GetMenuLeft() twice (pos.x and the 630.0f - left width).
// - GetCloudUploadResult() runs every Render, after the
//   draw. Only a 0 result consults the clock: the screen
//   stays while startTime + 20.0 >= OS_TimeAccurate(), so
//   the timeout fires strictly after 20 s, and a NaN
//   startTime/now falls through to the timeout path (the
//   original b.ge is not taken on unordered). A non-zero
//   result never calls OS_TimeAccurate().
// - Result 1 shows the success OkScreen (FET_SG/FES_SSC);
//   every other outcome — other non-zero results and the
//   timeout alike — shows FES_SVF. This screen is popped
//   (MenuScreen::PopScreen(false) inlined) BEFORE the
//   OkScreen is allocated, and nothing touches this
//   afterwards, so RemoveTopScreen may delete it.
// - doneFunc/doneData are never read here: the OkScreen
//   callback is hard-wired to CloudWaitScreen::SaveDone
//   with nullptr data, so the callback handed to the ctor
//   (SaveScreenSelection::SaveDone in the save flow) is
//   not invoked on this path.
// - The destructor is implicit in the original: D0 is just
//   SelectScreen::~SelectScreen + operator delete.
#include "CloudWaitScreen.h"

// ---- external types/functions (minimal, asm-labelled) ----
extern uint8 theTextRaw[] asm("TheText"); // 0xCA0888

namespace {

extern "C" {
GxtChar* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc");
// Undefined import in the locked build (TERAMATI, nm U);
// return semantics beyond ==0 / ==1 / other are BELUM
// TERBUKTI.
int32 GetCloudUploadResult() asm("GetCloudUploadResult");
// Not declared on the reused definition (see header note);
// external 0x367610, not reversed in this TU.
void CloudWaitSaveDone(void* data)
    asm("_ZN15CloudWaitScreen8SaveDoneEPv");
void MobileMenuRemoveTopScreen(void* self, bool onlyTop, bool keep)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
void MobileMenuProcessPending(void* self)
    asm("_ZN10MobileMenu14ProcessPendingEv");
// MenuScreen::DrawTextDirect (canonical MenuScreen.h
// signature) — not declared on the minimal MenuScreen in
// MobileMenu.h, so reached via an asm-labelled extern
// (same as YesNoScreen.cpp).
CVector2D MenuScreenDrawTextDirect(void* screen, GxtChar* text,
                                   int32 align, int32 font,
                                   CRGBA colour, bool shadow,
                                   CVector2D pos, CVector2D size,
                                   bool wrap, int32* numLines)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi");
} // extern "C"

// gMobileMenu's screenStack/pendingScreen are protected in
// MobileMenu.h; reach them through this overlay (offsets
// TERAMATI). Pop()/PushPending() are MenuScreen::
// PopScreen(false) / PushScreen(screen, false) inlined at
// the Render call sites in the original.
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

void Pop() {
    RawMobileMenuStack& menu = RawMenu();
    if (menu.stackNumEntries >= 2)
        menu.stackData[menu.stackNumEntries - 2]
            ->SetPreviousScreen(
                menu.stackData[menu.stackNumEntries - 1]);
    MobileMenuRemoveTopScreen(&gMobileMenu, false, false);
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

// Implicit in the original: D0 at 0x367308 is just
// SelectScreen::~SelectScreen + operator delete (TERAMATI).
CloudWaitScreen::~CloudWaitScreen() {}

// 0x36732C
void CloudWaitScreen::Render(int arg) {
    CharSelectScreen::Render(arg);
    const char* sub = subtitle;
    CRGBA colour(240, 240, 240, 255);
    float left = GetMenuLeft();
    float width = 630.0f - GetMenuLeft();
    MenuScreenDrawTextDirect(
        this, CTextGet(theTextRaw, sub), 0 /* TA_Left */, 1,
        colour, true, CVector2D(left, 70.0f),
        CVector2D(width, 18.0f), true, nullptr);

    int32 result = GetCloudUploadResult();
    if (result == 0 && startTime + 20.0 >= OS_TimeAccurate())
        return;
    Pop();
    // doneFunc/doneData ignored (quirk, see top note).
    PushPending(new OkScreen("FET_SG",
                             result == 1 ? "FES_SSC" : "FES_SVF",
                             &CloudWaitSaveDone, nullptr));
}
