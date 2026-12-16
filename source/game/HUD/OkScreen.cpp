// OkScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 2143). Reversed from the arm64 disassembly
// of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - OkFunc reads okFunc/okData BEFORE popping, because
//   RemoveTopScreen(false, false) can delete this screen;
//   the callback then runs after the pop, tail-called with
//   okData and NO null check (a null okFunc would crash,
//   same as YesNoScreen::YesFunc; NoFunc is the one that
//   null-checks). The int data argument is unused.
// - The pop is MenuScreen::PopScreen(false) inlined:
//   with >= 2 screens stacked, stack[n-2] gets
//   SetPreviousScreen(stack[n-1]) (virtual slot 5), then
//   gMobileMenu.RemoveTopScreen(false, false) runs
//   unconditionally, even on an empty stack.
// - The destructor is implicit in the original: D0 is just
//   SelectScreen::~SelectScreen + operator delete.
#include "OkScreen.h"

namespace {

extern "C" {
void MobileMenuRemoveTopScreen(void* self, bool onlyTop, bool keep)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
} // extern "C"

// gMobileMenu's screenStack is protected in MobileMenu.h;
// reach it through this overlay (offsets TERAMATI).
struct RawMobileMenuStack {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;  // 0x20
    uint32 stackNumEntries;  // 0x24
    MenuScreen** stackData;  // 0x28
    MenuScreen* pendingScreen; // 0x30
};

void Pop() {
    RawMobileMenuStack& menu =
        *reinterpret_cast<RawMobileMenuStack*>(&gMobileMenu);
    if (menu.stackNumEntries >= 2)
        menu.stackData[menu.stackNumEntries - 2]
            ->SetPreviousScreen(
                menu.stackData[menu.stackNumEntries - 1]);
    MobileMenuRemoveTopScreen(&gMobileMenu, false, false);
}

} // namespace

// 0x3679A0 — screen is really an OkScreen*, data unused.
void OkScreen::OkFunc(SelectScreen* screen, int32) {
    OkScreen* self = static_cast<OkScreen*>(screen);
    void (*func)(void*) = self->okFunc;
    void* data = self->okData;
    Pop();
    func(data); // no null check in the original (quirk)
}

// Implicit in the original: D0 at 0x367A10 is just
// SelectScreen::~SelectScreen + operator delete (TERAMATI).
OkScreen::~OkScreen() {}
