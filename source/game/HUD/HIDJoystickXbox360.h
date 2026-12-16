#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CRect, HIDMapping

// CHIDJoystickXbox360 — FrontEnd/HIDJoystickXbox360.cpp in
// the original (DWARF HIDJoystickXbox360.h:16, byte_size
// 0x28 = base size, no new members; vtable 0x8256E8, 22
// slots: CHIDJoystick's plus FindUVsFromMapping 21). All 4
// ledger CHIDJoystickXbox360 symbols reimplemented in
// HIDJoystickXbox360.cpp from the arm64 disassembly at
// 0x34B140..0x34B9FC of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the
// weak deleting destructor D0 (0x34B9B8), no D1/D2 symbol,
// and vtable slot 19 points at CHIDJoystick's D2 (TERAMATI
// from relocations); an inline empty destructor reproduces
// exactly that. D0 runs the base destructor body (CSprite2d
// dtor, free m_Mappings.dataPtr) then operator delete
// (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): HUD/HID.cpp reaches
// the ctor through an asm label and tests/test_hid.cpp defines
// a stub for it; collision_stubs.cpp carries a weak inert
// stub. The real definition here wins over the weak stub;
// the test_hid.cpp stub will duplicate at integration.
//
// Quirks kept (TERAMATI):
// - The ctor installs exactly 100 AddMapping entries and
//   nothing else; a few pairs are out of enum order
//   (ARCADE_RESET before ARCADE_POWER_OFF, PREV_TARGET
//   before NEXT_TARGET).
// - FindUVsFromMapping scans the whole list without
//   breaking; the last entry for the mapping whose button
//   id has a cell (0..13, 64..69) wins, while matching
//   entries with other ids (14..63, >69, negative) leave
//   the cell untouched. No effective match yields (0, 0).
//   Cells are 0.125f of an 8x8 atlas, top > bottom (V
//   flipped): CRect(col*c, (row+1)*c, (col+1)*c, row*c).
//   negated is unused.
// - A non-null name then overrides the cell by strstr, in
//   this order: widget_ped_move_left /
//   widget_vehicle_steer_left -> (2,5), widget_ped_move_
//   right / widget_vehicle_steer_right -> (3,5),
//   widget_ped_move_up -> (4,5), widget_ped_move_down ->
//   (1,5). If none of the six substrings matches, col is
//   incremented by one (row unchanged) instead of keeping
//   the scanned cell.

class CHIDJoystickXbox360 : public CHIDJoystick {
public:
    explicit CHIDJoystickXbox360(const char* name); // 0x34B140 (C1/C2)
    ~CHIDJoystickXbox360() override {}              // D0 0x34B9B8 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x34B7AC, slot 21
};

VALIDATE_SIZE(CHIDJoystickXbox360, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickXbox360, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickXbox360, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickXbox360, m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
