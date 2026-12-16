#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CRect, HIDMapping

// CHIDJoystickMogaPocket — FrontEnd/HIDJoystickMogaPocket.cpp
// in the original (DWARF HIDJoystickMogaPocket.h:16,
// byte_size 0x28 = base size, no new members; vtable
// 0x8254A8, 22 slots: CHIDJoystick's plus FindUVsFromMapping
// 21 overridden). All 3 ledger CHIDJoystickMogaPocket
// functions (C1/C2 share 0x349B8C) reimplemented in
// HIDJoystickMogaPocket.cpp from the arm64 disassembly at
// 0x349B8C..0x34A100 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the
// weak deleting destructor D0 (0x34A0B8), no D1/D2 symbol,
// and vtable slot 19 points at CHIDJoystick's D2 (TERAMATI
// from relocations); an inline empty destructor reproduces
// exactly that. D0 sets the CHIDJoystick vptr, runs
// CSprite2d's destructor, zeroes m_Mappings.numEntries,
// frees m_Mappings.dataPtr when non-null, then operator
// delete (TERAMATI); it does not clear dataPtr/numAlloced
// (unobservable after delete, not reproduced).
//
// NOTE (integration/dedupe, coordinator): HUD/HID.cpp reaches
// the ctor through an asm label and tests/test_hid.cpp
// defines a stub for it; collision_stubs.cpp carries a weak
// inert stub. The real definition here wins over the weak
// stub; the test_hid.cpp stub will duplicate at integration.
//
// Quirks kept (TERAMATI):
// - FindUVsFromMapping ignores both name and negated (unlike
//   the MogaPro sibling there is no widget-name override),
//   scans the whole mapping list without breaking (the last
//   matching entry whose button id has a cell wins), and
//   matching entries with button ids 8..63, above 67 or
//   negative leave the current cell untouched instead of
//   resetting it — so the ctor's own id-9 LOCK_HYDRAULICS
//   entry never yields a cell. No match yields cell (0, 0).
//   Cells are 0.25f of a 4x4 atlas and top > bottom (V
//   flipped): CRect(col*c, (row+1)*c, (col+1)*c, row*c).

class CHIDJoystickMogaPocket : public CHIDJoystick {
public:
    explicit CHIDJoystickMogaPocket(const char* name); // 0x349B8C (C1/C2)
    ~CHIDJoystickMogaPocket() override {}              // D0 0x34A0B8 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x349FD8, slot 21
};

VALIDATE_SIZE(CHIDJoystickMogaPocket, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickMogaPocket, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickMogaPocket, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickMogaPocket, m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
