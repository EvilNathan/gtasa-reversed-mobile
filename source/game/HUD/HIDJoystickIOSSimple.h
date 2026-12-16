#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CRect, HIDMapping

// CHIDJoystickIOSSimple — FrontEnd/HIDJoystickIOSSimple.cpp in
// the original (DWARF HIDJoystickIOSSimple.h:16, byte_size
// 0x28 = base size, no new members; vtable 0x8253E8, 22 slots:
// CHIDJoystick's plus FindUVsFromMapping 21). All 3 ledger
// CHIDJoystickIOSSimple functions (ctor C1/C2, FindUVsFromMapping,
// D0) reimplemented in HIDJoystickIOSSimple.cpp from the arm64
// disassembly at 0x349674..0x349B8C of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the weak
// deleting destructor D0 (0x349B44), no D1/D2 symbol, and vtable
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
// - The ctor installs exactly 61 AddMapping entries and nothing
//   else. Only analog ids 64/65 exist (steer/move/rhythm/arcade
//   stick; no LOOK_X/Y 66/67, no triggers 68/69): ACCELERATE and
//   ENTER_AND_EXIT_TARGETING are digital id 7, BRAKE digital 6,
//   HANDBRAKE 2. There are no CROUCH, HORN, RADIO_*, PREV/NEXT_
//   WEAPON, VEHICLE_LOOK_*, CAMERA_*, VITAL_STATS, NEXT/PREV_
//   TARGET, FLIGHT_ASCEND/DESCEND, BUNNY_HOP, ALT_ATTACK, BLOCK,
//   TOGGLE_LANDING_GEAR or DANCING_* entries; LOCK_HYDRAULICS is
//   the sole id-9 entry.
// - FindUVsFromMapping ignores name and negated entirely (no
//   strstr override, unlike Xbox360). It scans the whole list
//   without breaking; the last entry for the mapping whose button
//   id has a cell (0..4, 6, 7, 64, 65) wins, while matching
//   entries with other ids (5, 8..63, >65, negative) leave the
//   cell untouched — so the ctor's own id-9 LOCK_HYDRAULICS has
//   no cell and yields the default (0, 0). Cells are 0.25f of a
//   4x4 atlas, top > bottom (V flipped):
//   CRect(col*c, (row+1)*c, (col+1)*c, row*c).

class CHIDJoystickIOSSimple : public CHIDJoystick {
public:
    explicit CHIDJoystickIOSSimple(const char* name); // 0x349674 (C1/C2)
    ~CHIDJoystickIOSSimple() override {}              // D0 0x349B44 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x349A70, slot 21
};

VALIDATE_SIZE(CHIDJoystickIOSSimple, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickIOSSimple, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickIOSSimple, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickIOSSimple, m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
