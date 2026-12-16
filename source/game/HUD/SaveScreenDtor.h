#pragma once

#include "SaveScreen.h" // canonical SaveScreen definition
                        // (Wave M): size 0x68, public
                        // SaveSelectScreen (0x60),
                        // deferredSelection at 0x60

// SaveScreen::~SaveScreen — the one ledger SaveScreen symbol
// SaveScreen.cpp does not cover: the deleting destructor
// _ZN10SaveScreenD0Ev at 0x366F14 (36 bytes), reversed from
// the arm64 disassembly of the locked target (SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
// Claims TERAMATI (disassembly/vtable relocations) unless
// marked otherwise.
//
// Body (TERAMATI): save this, call
// SelectScreen::~SelectScreen (base-object D2, via PLT
// 0x22B630), then tail-call operator delete (PLT 0x2209A0).
// Nothing else: deferredSelection (0x60) is NOT deleted, and
// neither SaveSelectScreen nor CharSelectScreen has a
// destructor call here — both destructors are implicit in
// the original (their own D0s at 0x36627C / 0x35B9F0 are
// byte-identical in shape: SelectScreen D2 + operator
// delete). There is no SaveScreen D1/D2 symbol in the locked
// build; the vtable (0x826880) D1 slot points at
// SelectScreen::~SelectScreen and the D0 slot at this
// function (TERAMATI, .rela.dyn). No brk (that is
// MenuScreen's D0 at 0x35390C, a different class).
//
// Why an asm-labelled free function instead of
// SaveScreen::~SaveScreen() {}: the canonical SaveScreen.h
// (reused as-is, not edited here) leaves the destructor
// implicit, and C++ forbids defining an implicitly-declared
// destructor out-of-line. Defining the exact D0 symbol this
// way also matches the original symbol set (D0 only, no
// weak D1/D2 aliases) and call chain (SelectScreen D2
// directly, skipping the intermediate declared destructors
// LoadScreen.h/AudioScreen.h carry). Conflict for the
// coordinator: TUs that use the inline ctor still emit the
// implicit weak D0/D1/D2; the strong D0 below wins at link
// time, but a stack/complete-object destruction still runs
// the implicit D1 (SaveSelectScreen -> CharSelectScreen ->
// SelectScreen) where the original vtable D1 is
// SelectScreen D2 alone. Declaring ~SaveScreen in
// SaveScreen.h later would let this TU become an empty
// out-of-line definition, at the cost of weak D1/D2 aliases
// and the intermediate-destructor chain (the same trade-off
// SaveSelectScreen.h documents). Which shape integration
// prefers is BELUM TERBUKTI / coordinator's call.
void SaveScreenDeletingDestructor(SaveScreen* self)
    asm("_ZN10SaveScreenD0Ev"); // 0x366F14
