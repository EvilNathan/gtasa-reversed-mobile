#pragma once

#include "LoadScreen.h" // ConfirmationScreen (minimal
                        // definition there, reused as-is),
                        // CharSelectScreen (minimal via
                        // AudioScreen.h), SelectScreen,
                        // MenuScreen (minimal via
                        // MobileMenu.h), CRGBA, GxtChar

// ConfirmationScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:2058 (DWARF; no separate header in
// the original), size 0x68, public CharSelectScreen. Both
// ledger ConfirmationScreen symbols reimplemented in
// ConfirmationScreen.cpp from the arm64 disassembly at
// 0x367538..0x367610 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// Layout (TERAMATI, DWARF byte_size + disassembly offsets):
// ConfirmationScreen 0x68 = CharSelectScreen (0x60) +
// subtitle const char* at 0x60 (read at Render+0x1C).
// VALIDATE_SIZE/OFFSET below; LoadScreen.h carries the same
// checks for the reused definition.
//
// NOTE (integration/dedupe, coordinator):
// - The class definition itself is the minimal one
//   LoadScreen.h already carries; it is reused, not
//   redefined here. Moving that definition into this header
//   (and having LoadScreen.h include it) is a coordinator
//   dedupe step. Until then this header also drags in
//   LoadScreen/SaveSelectScreen/YesNoScreen/OkScreen.
// - The canonical MenuScreen.h cannot be included here: its
//   MenuScreen conflicts with the minimal one MobileMenu.h
//   still carries (reached via SelectScreen.h). The
//   DrawTextDirect signature used in the .cpp is the
//   canonical MenuScreen.h one (TextAlign TA_Left=0),
//   reached via an asm-labelled extern like
//   YesNoScreen.cpp does. Drop it once MobileMenu.h
//   includes MenuScreen.h.
// - Both ledger symbols are weak (W) in the locked build,
//   i.e. defined inline in the class in the original
//   (INFERENSI); there is no ctor/dtor/vtable/typeinfo
//   symbol for ConfirmationScreen at all (TERAMATI, nm):
//   the ctor (MobileMenu.cpp:2062, DWARF) is inlined at
//   call sites and the destructor is implicit, so the
//   class is never instantiated directly — only through
//   YesNoScreen/OkScreen/CloudWaitScreen. This TU defines
//   Render/GetStartY out-of-line (strong) and, since batch23,
//   an empty ~ConfirmationScreen: LoadScreen.h's declaration
//   makes the destructor the key function, so without a
//   definition no TU emitted the vtable/typeinfo and UBSan
//   vptr builds failed to link (batch22 ASan audit). The
//   vtable/typeinfo/D1/D2/D0 this TU now emits have no
//   counterpart symbol in the original (same accepted
//   pattern as CharSelectScreen/YesNoScreen/OkScreen);
//   destruction still nets out to
//   SelectScreen::~SelectScreen, as in the original.
// - Member access in the reused definition is widened to
//   protected; the original accessibility of subtitle is
//   BELUM TERBUKTI (limited DWARF: the class DIE at
//   0x2C8139 carries only name/size/decl line, no members).

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_SIZE(ConfirmationScreen, 0x68);
// Protected member: validate through a derived shell (name
// differs from LoadScreen.h's ConfirmationScreenLayoutCheck
// so both headers can coexist).
struct ConfirmationScreenOffsetCheck : ConfirmationScreen {
    static void Check() {
        VALIDATE_OFFSET(ConfirmationScreenOffsetCheck, subtitle,
                        0x60);
    }
};
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
