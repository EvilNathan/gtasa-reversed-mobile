// SaveScreen::~SaveScreen (deleting destructor D0,
// 0x366F14) — FrontEnd/MobileMenu.cpp. Reversed from the
// arm64 disassembly of the locked target; NOT verified on
// device. See SaveScreenDtor.h for why this is an
// asm-labelled definition of the exact D0 symbol rather
// than an out-of-line SaveScreen::~SaveScreen().
//
// Quirks preserved (TERAMATI):
// - The intermediate SaveSelectScreen/CharSelectScreen
//   destructors do not exist in the original and are not
//   called; SelectScreen::~SelectScreen (D2) runs directly,
//   which deletes the items and frees the arrays.
// - deferredSelection is not deleted (nor nulled); whoever
//   set it owns it. Who sets/reads it is BELUM TERBUKTI
//   from this TU (same note as SaveScreen.h).
#include "SaveScreenDtor.h"

#include <cstddef> // ::operator delete declaration

namespace {

// SelectScreen::~SelectScreen, base-object D2 (0x366B5C).
// Declared via asm label because SelectScreen.h declares
// the destructor without distinguishing D1/D2, and calling
// it through the class would also be a virtual dispatch
// candidate; the original calls D2 directly (TERAMATI).
extern "C" void SelectScreenBaseDestructor(void* self)
    asm("_ZN12SelectScreenD2Ev");

} // namespace

// 0x366F14: SelectScreen D2, then tail operator delete.
void SaveScreenDeletingDestructor(SaveScreen* self) {
    SelectScreenBaseDestructor(self);
    ::operator delete(static_cast<void*>(self));
}

// Wave AO: anchor so host test pulls this TU (implicit weak D0 in
// test TU would otherwise satisfy the reference locally).
extern "C" { int wave_ao_save_screen_dtor_anchor = 1; }
