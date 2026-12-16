#pragma once

#include "HIDJoystick.h" // CHIDJoystick, CRect, HIDMapping

// CHIDJoystickPS3 — FrontEnd/HIDJoystickPS3.cpp in the
// original (DWARF HIDJoystickPS3.h:16, byte_size 0x28 = base
// size, no new members; vtable 0x825628, 22 slots:
// CHIDJoystick's plus FindUVsFromMapping 21 overridden).
// All 4 ledger CHIDJoystickPS3 symbols reimplemented in
// HIDJoystickPS3.cpp from the arm64 disassembly at
// 0x34A920..0x34B140 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF/disassembly of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The destructor is inline here: the original has only the
// weak deleting destructor D0 (0x34B0F8), no D1/D2 symbol,
// and vtable slot 19 points at CHIDJoystick's D2 (TERAMATI
// from relocations); an inline empty destructor reproduces
// exactly that with the NDK clang. D0 runs the base
// destructor body (CSprite2d dtor, free m_Mappings.dataPtr)
// then operator delete (TERAMATI).
//
// Quirks kept (TERAMATI):
// - The ctor is the base ctor plus 90 AddMapping calls in a
//   fixed order, duplicates included (e.g. SKIP_CUTSCENE and
//   MENU_ACCEPT each get two buttons; RHYTHM_UP and
//   RHYTHM_DOWN share button 65, RHYTHM_LEFT/RIGHT share 64).
// - FindUVsFromMapping ignores negated and scans the whole
//   mapping list without breaking (the last entry whose
//   button id has an atlas cell wins). Buttons 14..63, ids
//   above 69 and negative ids never update the result; no
//   match yields the (0, 0) cell. Cells are 0.125f of an
//   8x8 atlas and top > bottom (V flipped):
//   CRect(col*c, (row+1)*c, (col+1)*c, row*c).
// - A non-null name is then substring-matched (strstr, in
//   this order) against widget_ped_move_left,
//   widget_ped_move_right, widget_vehicle_steer_left,
//   widget_vehicle_steer_right, widget_ped_move_up and
//   widget_ped_move_down; a hit overrides the scanned cell
//   with (2,5), (3,5), (2,5), (3,5), (4,5) or (1,5). If the
//   name matches none of them, col is incremented by 1
//   (row kept) — so any other non-null name, even "",
//   shifts the cell one column right versus a null name.

class CHIDJoystickPS3 : public CHIDJoystick {
public:
    explicit CHIDJoystickPS3(const char* name); // 0x34A920 (C1/C2)
    ~CHIDJoystickPS3() override {}              // D0 0x34B0F8 only

    CRect FindUVsFromMapping(const char* name, HIDMapping mapping,
                             bool negated) override; // 0x34AEEC, slot 21
};

VALIDATE_SIZE(CHIDJoystickPS3, 0x28);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
VALIDATE_OFFSET(CHIDJoystickPS3, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystickPS3, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystickPS3, m_bContextButtonActive, 0x20);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
