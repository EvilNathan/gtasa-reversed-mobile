#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CRect, HIDMapping

// CHIDJoystickMogaPro — FrontEnd/HIDJoystickMogaPro.cpp in
// the original (DWARF HIDJoystickMogaPro.h:16, byte_size
// 0x28 = base size, no new members; vtable 0x825568, 22
// slots: CHIDJoystick's plus FindUVsFromMapping 21
// overridden). All 4 ledger CHIDJoystickMogaPro symbols
// reimplemented in HIDJoystickMogaPro.cpp from the arm64
// disassembly at 0x34A100..0x34A920 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the
// weak deleting destructor D0 (0x34A8D8), no D1/D2 symbol,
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
// - FindUVsFromMapping ignores negated, scans the whole
//   mapping list without breaking (the last matching entry
//   whose button id has a cell wins), and matching entries
//   with button ids 14..63, above 69 or negative leave the
//   current cell untouched instead of resetting it. No
//   match yields cell (0, 0). Cells are 0.125f of an 8x8
//   atlas and top > bottom (V flipped): CRect(col*c,
//   (row+1)*c, (col+1)*c, row*c).
// - After the scan, a non-null name overrides the cell by
//   strstr, in this exact order: widget_ped_move_left and
//   widget_vehicle_steer_left give (2, 5),
//   widget_ped_move_right and widget_vehicle_steer_right
//   give (3, 5), widget_ped_move_up gives (4, 5), but
//   widget_ped_move_down only sets row 5 and keeps the
//   scanned column, and a name matching none of them keeps
//   the scanned cell (r17 hud _w: orig col 3, rev col 1).

class CHIDJoystickMogaPro : public CHIDJoystick {
public:
    explicit CHIDJoystickMogaPro(const char* name); // 0x34A100 (C1/C2)
    ~CHIDJoystickMogaPro() override {}              // D0 0x34A8D8 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x34A6CC, slot 21
};

VALIDATE_SIZE(CHIDJoystickMogaPro, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickMogaPro, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickMogaPro, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickMogaPro, m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
