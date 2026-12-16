#pragma once

#include "../../core/Types.h"
#include "../Task/TaskComplexFollowNodeRoute.h" // CTaskTimer

// CBuildingPotentialCollisionScanner -- original decl
// Peds/PedIntelligence.h:307 (DWARF, size 0xC), body in
// Peds/PedIntelligence.cpp. The single ledger row is
// reimplemented in BuildingPotentialCollisionScanner.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirk TERAMATI: ScanForBuildingPotentialCollisionEvents is
// a bare `ret` (4 bytes at 0x5B7A88) -- the whole building
// scan is compiled out / stubbed in this build, even though
// the class, its m_timer and its four statics all still
// exist, and ms_fNormalZThreshold is still read by the
// building-collision event code. Why it is empty (disabled
// feature vs. mobile cut) is BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskTimer comes from Task/TaskComplexFollowNodeRoute.h
//   (as in AttractorScanner.h / PedAcquaintanceScanner.h);
//   TaskSimpleCarDrive.h/TaskSimpleInAir.h/TaskSimpleSay.h
//   carry duplicates -- do not include those in the same TU.
// - Events/EventHandler.cpp and
//   Events/EventBuildingCollision.cpp reach
//   ms_fNormalZThreshold through asm-labelled externals;
//   the definition lives here now. tests/collision_stubs.cpp
//   carries a weak stub of the same symbol, which the real
//   definition supersedes when linked.
// - No member of this type appears in the reversed
//   CEventScanner (0x130) or CPedIntelligence (0x440)
//   layouts, unlike the vehicle/object sub-scanners; where
//   (or whether) an instance lives in this build is
//   BELUM TERBUKTI.
// - The DWARF inline-only ctor (decl line 316), dtor (317),
//   SetTimer(const int) (319) and GetTimer (322, returns
//   CTaskTimer*) emitted no ledger symbol and are not
//   declared here; their exact bodies are BELUM TERBUKTI
//   from this batch. There is no vtable/typeinfo symbol
//   for this class in the locked build (TERAMATI via nm).
// - DWARF gives no accessibility for m_timer (private by
//   default); it is public here for the host tests. Access
//   does not affect ABI/mangling. CPed is forward-declared
//   only; the empty body never touches it.

class CPed;

class CBuildingPotentialCollisionScanner {
public:
    // Statics (DWARF decl lines 311-314, public const;
    // values TERAMATI from .rodata of the locked build).
    static const float ms_fLookAheadDistanceWalking; // 0x75D778, 4
    static const float ms_fLookAheadDistanceRunning; // 0x75D77C, 8
    static const float ms_fNormalZThreshold;         // 0x75D780, 0.707f
    static const int32 ms_iPeriod;                   // 0x75D784, 500

    CTaskTimer m_timer; // 0x00

    // 0x5B7A88. Empty (bare ret): neither `this` (m_timer
    // included) nor the ped is read or written (TERAMATI).
    void ScanForBuildingPotentialCollisionEvents(const CPed& ped);
};

VALIDATE_SIZE(CBuildingPotentialCollisionScanner, 0xC);
VALIDATE_OFFSET(CBuildingPotentialCollisionScanner, m_timer, 0x0);
