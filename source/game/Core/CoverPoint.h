#pragma once

// CCoverPoint — original in Task/cover.cpp (DWARF decl
// Task/cover.h:32, byte_size 0x28). The canonical layout and
// method declarations already live in Task/Cover.h (reused
// here, not redefined): m_Type int8 +0x00, m_Usage int8 +0x01,
// m_CoverDirection uint8 +0x02, m_Coors CVector +0x04,
// m_pEntity +0x10, m_pPedsUsingThisCover[2] +0x18, with
// VALIDATE_SIZE/VALIDATE_OFFSET pinned there. All 3 ledger
// CCoverPoint symbols are reimplemented in CoverPoint.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting): CanAccomodateAnotherPed 0x5D676C (72 bytes),
// ReserveCoverPointForPed 0x5D6800 (64 bytes),
// ReleaseCoverPointForPed 0x5D6B48 (108 bytes). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI, detail in CoverPoint.cpp):
// - Type 2 (vehicle) CanAccomodateAnotherPed is inverted for
//   an occupied slot 0: it reports room when slot 1 is also
//   occupied (full) and no room when slot 1 is free.
// - ReserveCoverPointForPed checks slot 0 for emptiness
//   before checking whether the ped already holds slot 1, so
//   a ped in slot 1 alone gets duplicated into slot 0; a null
//   ped is never stored (it "matches" the first empty slot).
// - ReleaseCoverPointForPed scans both slots independently,
//   so a duplicated ped is cleaned up and cleared twice.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task/Cover.h's note that the three methods are "only
//   declared here" is superseded by CoverPoint.cpp; its
//   inlined copies inside CCover::FindAndReserveCoverPoint
//   (Cover.cpp) keep their own behaviour and are untouched.
// - Peds/Ped.cpp reaches ReleaseCoverPointForPed through an
//   asm-label external; it can include this header instead.
// - CEntity::RegisterReference/CleanUpOldReference are
//   already reversed (Core/Entity.cpp) and are reached from
//   CoverPoint.cpp by asm label, because CPed is only
//   forward-declared in the canonical header and Peds/Ped.h
//   cannot be included with it (its own stand-ins).

#include "../Task/Cover.h"
