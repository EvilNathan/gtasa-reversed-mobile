#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CRect, HIDMapping

// CHIDJoystickAmazon — FrontEnd/HIDJoystickAmazon.cpp in the
// original (DWARF HIDJoystickAmazon.h:16, byte_size 0x28 =
// base size, no new members; vtable 0x8251A8, 22 slots:
// CHIDJoystick's plus FindUVsFromMapping 21 overridden).
// All 4 ledger CHIDJoystickAmazon symbols reimplemented in
// HIDJoystickAmazon.cpp from the arm64 disassembly at
// 0x347F08..0x3486FC of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the
// weak deleting destructor D0 (0x3486B4), no D1/D2 symbol,
// and vtable slot 19 points at CHIDJoystick's D2 (TERAMATI
// from relocations); an inline empty destructor reproduces
// exactly that. D0 runs the base destructor body (CSprite2d
// dtor, free m_Mappings.dataPtr) then operator delete
// (TERAMATI). Only the C2 ctor has a DWARF subprogram; C1
// and C2 share 0x347F08 in the binary (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): HUD/HID.cpp reaches
// the ctor through an asm label and tests/test_hid.cpp
// defines a stub for it; collision_stubs.cpp carries a weak
// inert stub. The real definition here wins over the weak
// stub; the test_hid.cpp stub will duplicate at integration.
//
// Quirks kept (TERAMATI):
// - The ctor installs 88 mappings, duplicates included
//   (SKIP_CUTSCENE and MENU_ACCEPT each on buttons 4 and 0;
//   RHYTHM_UP/DOWN both on analog 65, RHYTHM_LEFT/RIGHT
//   both on analog 64).
// - FindUVsFromMapping ignores negated, scans the whole
//   mapping list without breaking (last matching entry with
//   a recognised button id wins), and entries with button
//   ids 5, 14..63, >= 70 or negative never update the
//   result. No match yields the (0, 0) cell. Cells are
//   0.125f of an 8x8 atlas and top > bottom (V flipped):
//   CRect(col*c, (row+1)*c, (col+1)*c, row*c).
// - After the scan, a non-null name containing one of six
//   widget substrings overrides the cell entirely (first
//   substring in the fixed check order wins, strstr
//   semantics); a non-matching or null name leaves the
//   scanned cell untouched. The name check runs even when
//   the mapping list is empty.

class CHIDJoystickAmazon : public CHIDJoystick {
public:
    explicit CHIDJoystickAmazon(const char* name); // 0x347F08 (C1/C2)
    ~CHIDJoystickAmazon() override {}              // D0 0x3486B4 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x3484B4, slot 21
};

VALIDATE_SIZE(CHIDJoystickAmazon, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickAmazon, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickAmazon, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickAmazon, m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
