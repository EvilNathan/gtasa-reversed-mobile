#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CHID, HIDMapping, CRect

// CHIDJoystickAndroidTV — FrontEnd/HIDJoystickAndroidTV.cpp in
// the original (DWARF HIDJoystickAndroidTV.h:16, byte_size
// 0x28 = base size, no new members; vtable 0x825268, 22 slots:
// CHIDJoystick's with FindUVsFromMapping 21 overridden, slot 19
// = CHIDJoystick D2, slot 20 = own D0). All 4 ledger
// CHIDJoystickAndroidTV symbols reimplemented in
// HIDJoystickAndroidTV.cpp from the arm64 disassembly at
// 0x3486FC..0x348F98 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the
// weak deleting destructor D0 (0x348F50), no D1/D2 symbol, and
// vtable slot 19 points at CHIDJoystick's D2 (TERAMATI from
// relocations); an inline empty destructor reproduces exactly
// that. D0 resets the vptr to CHIDJoystick's, runs the base
// destructor body (CSprite2d dtor, numEntries = 0, free
// m_Mappings.dataPtr) then operator delete (TERAMATI).
//
// Quirks kept (TERAMATI):
// - The ctor installs 99 AddMapping entries, duplicates
//   included (e.g. MENU_ACCEPT on buttons 4 and 0, MENU_BACK
//   on 1 and 3); nothing is deduplicated or reset first.
// - FindUVsFromMapping scans the whole mapping list without
//   breaking: the last entry for the mapping whose button id
//   has an atlas cell wins. Button ids 4, 5 and 14..63 and
//   ids > 69 (unsigned test, so negatives too) never update
//   the result; no match yields the (0, 0) cell. Cells are
//   0.125f of the atlas and top > bottom (V flipped):
//   CRect(col*c, (row+1)*c, (col+1)*c, row*c). negated is
//   unused.
// - A non-null name then overrides by strstr, checked in
//   this order: widget_ped_move_left -> (2, 5);
//   widget_ped_move_right -> (3, 5);
//   widget_vehicle_steer_left -> (2, 5);
//   widget_vehicle_steer_right -> (3, 5); widget_ped_move_up
//   -> (4, 5); widget_ped_move_down -> row 5 only, keeping
//   the column from the mapping scan; no substring match
//   keeps the scanned cell (r17 hud _w: orig col 3, rev 1).
//   The name check
//   runs even when the mapping list is empty.

class CHIDJoystickAndroidTV : public CHIDJoystick {
public:
    explicit CHIDJoystickAndroidTV(const char* name); // 0x3486FC (C1/C2)
    ~CHIDJoystickAndroidTV() override {}              // D0 0x348F50 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x348D58, slot 21
};

VALIDATE_SIZE(CHIDJoystickAndroidTV, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickAndroidTV, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickAndroidTV, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickAndroidTV, m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
