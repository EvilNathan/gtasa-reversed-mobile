#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CRect, HIDMapping

// CHIDJoystickIOSExtended — FrontEnd/HIDJoystickIOSExtended.cpp
// in the original (DWARF HIDJoystickIOSExtended.h:16, byte_size
// 0x28 = base size, no new members; vtable 0x825328, 22 slots:
// CHIDJoystick's plus FindUVsFromMapping 21). All 3 ledger
// CHIDJoystickIOSExtended functions (ctor C1/C2, FindUVsFromMapping,
// D0) reimplemented in HIDJoystickIOSExtended.cpp from the arm64
// disassembly at 0x348F98..0x349674 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout and signatures are DWARF/disassembly of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. The
// destructor is inline here: the original has only the weak
// deleting destructor D0 (0x34962C), no D1/D2 symbol, and vtable
// slot 19 points at CHIDJoystick's D2 (TERAMATI from relocations);
// an inline empty destructor reproduces exactly that. D0 installs
// the CHIDJoystick vptr, runs CSprite2d's dtor on m_Sprite, frees
// m_Mappings.dataPtr (zeroing numEntries first), then operator
// delete (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): HUD/HID.cpp reaches the
// ctor through an asm label and tests/test_hid.cpp defines a stub
// for it; collision_stubs.cpp carries a weak inert stub. The real
// definition here wins over the weak stub; the test_hid.cpp stub
// will duplicate at integration.
//
// Quirks kept (TERAMATI):
// - The ctor installs exactly 85 AddMapping entries and nothing
//   else. Unlike the Xbox360 pad there are no CAMERA_CLOSER/
//   FARTHER, VITAL_STATS, PED_LOOK_BACK, VEHICLE_LOOK_BACK,
//   VEHICLE_STEER_LEFT/RIGHT, ARCADE_RESET, NEXT/PREV_TARGET,
//   FLIGHT_ASCEND/DESCEND, BUNNY_HOP, ALT_ATTACK, BLOCK,
//   TOGGLE_LANDING_GEAR or DANCING_* entries; ACCELERATE and
//   ENTER_AND_EXIT_TARGETING sit on analog id 69, BRAKE on 68,
//   PREV/NEXT_WEAPON on digital 6/7, HANDBRAKE on 2, CROUCH on 9.
// - FindUVsFromMapping ignores name and negated entirely (no
//   strstr override, unlike Xbox360). It scans the whole list
//   without breaking; the last entry for the mapping whose button
//   id has a cell (0..4, 6..11, 64..69) wins, while matching
//   entries with other ids (5, 12..63, >69, negative) leave the
//   cell untouched. No effective match yields (0, 0). Cells are
//   0.25f of a 4x4 atlas, top > bottom (V flipped):
//   CRect(col*c, (row+1)*c, (col+1)*c, row*c).

class CHIDJoystickIOSExtended : public CHIDJoystick {
public:
    explicit CHIDJoystickIOSExtended(const char* name); // 0x348F98 (C1/C2)
    ~CHIDJoystickIOSExtended() override {}              // D0 0x34962C only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x349514, slot 21
};

VALIDATE_SIZE(CHIDJoystickIOSExtended, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickIOSExtended, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickIOSExtended, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickIOSExtended, m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
