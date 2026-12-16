#pragma once

#include "../../core/Types.h"

// CPedPotentialCollisionScanner -- original decl
// Peds/PedIntelligence.h:250 (DWARF, byte_size 0x01), body in
// Peds/PedIntelligence.cpp:1016. The single ledger row is
// reimplemented in PedPotentialCollisionScanner.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class is empty (DWARF: no data members, no vtable or
// typeinfo symbol in nm -- only the scan and the static below
// exist). No instance of it appears in the reversed
// CEventScanner (0x130) or CPedIntelligence (0x440) layouts;
// the one known caller (CEventScanner::ScanForEvents) leaves
// `this` holding &m_vehicleCollisionScanner, which is safe
// only because the scan never reads `this` (TERAMATI, see
// EventScanner.cpp). Where an instance was meant to live is
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/EventScanner.cpp reaches the scan through an
//   asm-labelled external (PedCollisionScan); replace with
//   this header when integrating, keeping the caller's
//   vehicle-scanner `this` quirk or passing a real instance.
// - Task/TaskComplexAvoidOtherPedWhileWandering.cpp reaches
//   ms_fPedAvoidDistance through an asm-labelled external;
//   the definition lives here now. tests/collision_stubs.cpp
//   carries a weak stub of the same symbol, which the real
//   definition supersedes when linked.
// - The DWARF inline-only ctor (decl line 256) and dtor (257)
//   emitted no ledger symbol and are not declared here (as in
//   BuildingPotentialCollisionScanner.h); their exact bodies
//   are BELUM TERBUKTI, INFERENSI empty for an empty class.
//   CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset, like the other scanner TUs.

class CPed;

class CPedPotentialCollisionScanner {
public:
    // Static (DWARF decl line 254, public const; value
    // TERAMATI from .rodata 0x75D750 of the locked build).
    // Note the scan itself folds the squared value in as the
    // literal 6.25f and never reads this static (TERAMATI);
    // other code (avoid-other-ped task) does read it.
    static const float ms_fPedAvoidDistance; // 2.5f

    // 0x5B74C4, const. Finds the nearest ped from the ped
    // scanner's entity list that lies ahead of `ped` and
    // whose 0.7f sphere intersects the ped's go-to segment,
    // within ms_fPedAvoidDistance, and queues a
    // CEventPotentialWalkIntoPed for it unless the
    // facing/speed gates suppress it. Quirks TERAMATI:
    // `this` is never read, and the second argument is only
    // null-checked -- the queued ped comes from the scanner
    // list, never from that argument.
    void ScanForPedPotentialCollisionEvents(const CPed& ped,
                                            CPed* closestPed) const;
};

// Empty class: size is the only layout fact to pin; there is
// no member for VALIDATE_OFFSET.
VALIDATE_SIZE(CPedPotentialCollisionScanner, 0x1);
