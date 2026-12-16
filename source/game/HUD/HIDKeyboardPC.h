#pragma once

#include "HIDKeyboard.h" // CHIDKeyboard, CRect, OSKeyboardKey, MouseButtons

// CHIDKeyboardPC — FrontEnd/HIDKeyboardPC.cpp in the original
// (DWARF HIDKeyboardPC.h:16, byte_size 0x988 = base size, no
// new members; vtable 0x825968, 23 slots: CHIDKeyboard's plus
// FindUVsFromMapping 21 and DoDefaultMappings 22 overridden).
// All 5 ledger CHIDKeyboardPC symbols reimplemented in
// HIDKeyboardPC.cpp from the arm64 disassembly at
// 0x351620..0x352060 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the
// weak deleting destructor D0 (0x352018), no D1/D2 symbol,
// and vtable slot 19 points at CHIDKeyboard's D2 (TERAMATI
// from relocations); an inline empty destructor reproduces
// exactly that with the NDK clang. D0 runs the base
// destructor body (CSprite2d dtor, free m_Mappings.dataPtr)
// then operator delete (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): HUD/HID.cpp reaches
// the ctor through an asm label and tests/test_hid.cpp defines
// a stub for it; collision_stubs.cpp carries a weak inert
// stub. The real definition here wins over the weak stub;
// the test_hid.cpp stub will duplicate at integration.
//
// Quirks kept (TERAMATI):
// - The ctor calls DoDefaultMappings, then
//   LoadMappingsFromDisk(true); a mappings file on disk
//   therefore replaces the defaults just installed.
// - DoDefaultMappings only resets m_Mappings.numEntries
//   before adding; the old allocation is reused, not freed.
// - FindUVsFromMapping ignores name and negated, scans the
//   whole mapping list without breaking (last valid mouse
//   entry for the mapping wins), and entries whose
//   MouseButton is outside 0..4 (e.g. -1 for keyboard
//   entries) never update the result. No match yields the
//   (0, 0) cell. Cells are 0.33333f of a 3x3 atlas and
//   top > bottom (V flipped): CRect(col*c, (row+1)*c,
//   (col+1)*c, row*c).

class CHIDKeyboardPC : public CHIDKeyboard {
public:
    explicit CHIDKeyboardPC(const char* name); // 0x351620 (C1/C2)
    ~CHIDKeyboardPC() override {}              // D0 0x352018 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x351F78, slot 21
    void DoDefaultMappings() override;               // 0x351660, slot 22
};

VALIDATE_SIZE(CHIDKeyboardPC, 0x988);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDKeyboardPC, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDKeyboardPC, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDKeyboardPC, m_nNumTextQueued, 0x20);
VALIDATE_OFFSET(CHIDKeyboardPC, m_QueuedText, 0x24);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
