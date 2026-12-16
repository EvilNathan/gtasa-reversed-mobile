#pragma once

// CAcquaintance -- original decl Peds/PedType.h:107 (DWARF,
// TERAMATI), bodies in Peds/PedType.cpp in the original; here
// the 5 ledger rows are reimplemented in Acquaintance.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The canonical class definition already lives in PedType.h
// (CPedType holds CAcquaintance by value, and PedType.h is its
// original header), so this header reuses it instead of
// redefining the class. Layout (TERAMATI, DWARF + disasm):
// size 0x14, one member uint32 m_nAcquaintances[5] at 0x00 --
// five acquaintance slots (Respect/Like/?/Dislike/Hate; slot 2
// name BELUM TERBUKTI, see PedType.h), each a bitmask of ped
// type flags. No vtable, no other members.
//
// Ledger rows implemented in Acquaintance.cpp (5/5):
//   SetAcquaintances   0x5C0788  (int, uint32)
//   GetAcquaintances   0x5C0940  (int) const -> uint32
//   SetAsAcquaintance  0x5C0948  (int, uint32)
//   ClearAsAcquaintance 0x5C09F0 (int, uint32)
//   ClearAcquaintances 0x5C0A0C  (int)
// Mangling TERAMATI: int=i, uint32=j (unsigned int); no
// bool/uint8 parameters in this class.
//
// Quirks preserved (TERAMATI):
// - No bounds check anywhere: the slot index is sign-extended
//   and scaled by 4 unchecked, so out-of-range slots read/write
//   outside the object exactly as the original does.
// - SetAsAcquaintance is a whole-call no-op if ANY bit of the
//   flag already overlaps the target slot (partial overlap
//   included); otherwise it sets the bits in the target slot
//   and clears them from every other slot 0..4.
// - ClearAsAcquaintance only stores when the overlap is
//   non-zero (conditional store, value-identical otherwise).
//
// Inline ctor/copy-ctor/dtor/operator=/Initialise/From
// (PedType.h:111-146, DWARF) have no out-of-line symbol and no
// ledger row; bodies BELUM TERBUKTI, not declared here or in
// PedType.h.
//
// Integration conflicts (do not edit those files from here):
// - PedType.h still describes these 5 bodies as external/
//   unmapped; that comment is stale once Acquaintance.cpp is
//   integrated, but the declarations there are the ones used.
// - Peds/Ped.h carries a stand-in CAcquaintance (member only);
//   including Ped.h together with this header/PedType.h
//   redefines the class until Ped.h drops its stand-in.
// - tests/collision_stubs.cpp has weak inert stubs for 4 of
//   the 5 symbols (all but ClearAcquaintances) and
//   tests/test_ped_type.cpp strong-stubs Get/SetAcquaintances;
//   the real definitions here override the weak ones at link
//   time, the strong test stub would collide if both link.

#include "PedType.h"

VALIDATE_SIZE(CAcquaintance, 0x14);
VALIDATE_OFFSET(CAcquaintance, m_nAcquaintances, 0x0);
