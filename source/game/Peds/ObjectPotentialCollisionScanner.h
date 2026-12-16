#pragma once

#include "../../core/Types.h"
#include "../Task/TaskComplexFollowNodeRoute.h" // CTaskTimer

// CObjectPotentialCollisionScanner -- original decl
// Peds/PedIntelligence.h:333 (DWARF, size 0xC), body in
// Peds/PedIntelligence.cpp. The single ledger row is
// reimplemented in ObjectPotentialCollisionScanner.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Timer-gated (ms_iPeriod): when the gate opens and the ped
// is a non-player whose simplest active task is a go-to task
// with move state != 1, a stack CObjectScanner looks for the
// closest object; a close, collision-using, non-pickup,
// non-shattered object blocking the line of sight to the
// go-to target queues a CEventPotentialWalkIntoObject.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - EventScanner.h carries a layout-only stand-in of this
//   class (m_timer only) inside CEventScanner at +0x10;
//   delete it and include this header when integrating.
// - Task/TaskComplexAvoidEntity.cpp reaches
//   ms_fObjectAvoidDistance through an asm-labelled external;
//   the definition lives here now. tests/collision_stubs.cpp
//   carries weak stubs of that static and of the scan
//   function, which the real definitions supersede.
// - CTaskTimer comes from Task/TaskComplexFollowNodeRoute.h
//   (as in AttractorScanner.h /
//   BuildingPotentialCollisionScanner.h); other headers carry
//   duplicates -- do not include those in the same TU.
// - The DWARF inline-only ctor (decl line 341), dtor (342)
//   and GetTimer (346, returns CTaskTimer*) emitted no ledger
//   symbol and are not declared here; their exact bodies are
//   BELUM TERBUKTI from this batch. There is no
//   vtable/typeinfo symbol for this class in the locked
//   build (TERAMATI via nm).
// - DWARF gives no accessibility for m_timer (private by
//   default); it is public here for the host tests. Access
//   does not affect ABI/mangling. CPed is forward-declared
//   only; the .cpp reaches ped fields by raw offset (each
//   offset noted there).

class CPed;

class CObjectPotentialCollisionScanner {
public:
    // Statics (DWARF decl lines 337-339, public const;
    // values TERAMATI from .rodata of the locked build).
    static const float ms_fObjectAvoidDistance;     // 0x75D788, 7.5
    static const float ms_fMinIntersectionLength;   // 0x75D78C, 0.5
    static const int32 ms_iPeriod;                  // 0x75D790, 500

    CTaskTimer m_timer; // 0x00

    // 0x5B7A8C (852 bytes). Quirks TERAMATI: the timer is
    // (re)started before the expiry test, so a fresh or
    // stopped timer never scans on that call; the simplest
    // active task is fetched twice and IsGoToTask tested
    // twice; a go-to task with move state 1 (and every
    // non-go-to task) returns before the object scan; the
    // stack scanner's in-vehicle/alive checks are the
    // inlined CObjectScanner::ScanForObjectsInRange gate,
    // after which the base scan is called directly with
    // OBJECT_SCAN.
    void ScanForObjectPotentialCollisionEvents(const CPed& ped);
};

VALIDATE_SIZE(CObjectPotentialCollisionScanner, 0xC);
VALIDATE_OFFSET(CObjectPotentialCollisionScanner, m_timer, 0x0);
