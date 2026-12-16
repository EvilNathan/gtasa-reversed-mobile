#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CRect, HIDMapping

// CHIDJoystickXbox360Standard —
// FrontEnd/HIDJoystickXbox360Standard.cpp in the original
// (DWARF HIDJoystickXbox360Standard.h:16, byte_size 0x28 =
// base size, no new members; vtable 0x8257A8, 22 slots:
// CHIDJoystick's plus FindUVsFromMapping 21 overridden).
// All 4 ledger symbols reimplemented in
// HIDJoystickXbox360Standard.cpp from the arm64 disassembly
// at 0x34BA00..0x34C2C0 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the
// weak deleting destructor D0 (0x34C278), no D1/D2 symbol,
// and vtable slot 19 points at CHIDJoystick's D2 (TERAMATI
// from relocations); an inline empty destructor reproduces
// exactly that with the NDK clang. D0 sets the vptr to
// CHIDJoystick's, runs the CSprite2d destructor, zeroes
// m_Mappings.numEntries, frees m_Mappings.dataPtr (without
// nulling it or resetting numAlloced — unobservable, the
// object is deleted right after) and tail-calls operator
// delete (TERAMATI).
//
// Quirks kept (TERAMATI):
// - The ctor installs exactly 100 mappings, including
//   duplicates (e.g. CAMERA_CLOSER and CAMERA_FARTHER both
//   on button 5, RHYTHM_UP and RHYTHM_DOWN both on axis 65)
//   and analog ids 64..69 alongside digital 0..13.
// - FindUVsFromMapping ignores negated and scans the whole
//   mapping list without breaking: the last matching entry
//   with a known button id wins, while matching entries
//   with button 14..63, > 69 or negative leave the cell
//   unchanged (they do not reset it). Buttons 0..3 map to
//   row 1, column = button id. No match yields the (0, 0)
//   cell. Cells are 0.125f of an 8x8 atlas and top > bottom
//   (V flipped): CRect(col*c, (row+1)*c, (col+1)*c, row*c).
// - After the scan, a non-null name overrides the cell via
//   strstr substring tests in this exact order:
//   widget_ped_move_left / widget_vehicle_steer_left ->
//   (col 2, row 5), widget_ped_move_right /
//   widget_vehicle_steer_right -> (3, 5),
//   widget_ped_move_up -> (4, 5), widget_ped_move_down ->
//   (1, 5). The name tests run even with no mappings.

class CHIDJoystickXbox360Standard : public CHIDJoystick {
public:
    explicit CHIDJoystickXbox360Standard(const char* name);
    // 0x34BA00 (C1/C2)
    ~CHIDJoystickXbox360Standard() override {} // D0 0x34C278 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override;
    // 0x34C06C, slot 21
};

VALIDATE_SIZE(CHIDJoystickXbox360Standard, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickXbox360Standard, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickXbox360Standard, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickXbox360Standard,
                m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
