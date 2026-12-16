#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CPedStuckChecker — original declared in Peds/PedIntelligence.h:53
// (DWARF, byte_size 0x10), bodies in Peds/PedIntelligence.cpp.
// All 3 ledger rows (C1/C2 ctor share the 8-byte body at 0x5B53E4;
// TestPedStuck at 0x5B53EC, 2144 bytes) are reimplemented in
// PedStuckChecker.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF also declares IsPedStuck() (h:59, returns uint16) and
// ClearPedStuck() (h:60); neither has an out-of-line symbol in
// the locked build (inlined at every call site, INFERENSI), so
// they are not declared here rather than inventing bodies.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/PedIntelligence.h and the stand-in in Peds/Ped.h carry
//   the checker as an opaque uint8[0x10] at intelligence+0x404;
//   replace with this class when integrating.
// - tests/collision_stubs.cpp weak-stubs TestPedStuck and
//   tests/test_ped_intelligence.cpp stubs it too; the real
//   definition here must win / the stubs be dropped.

class CPed;
class CEventGroup;

class CPedStuckChecker {
public:
    // Anonymous union so the ctor leaves it uninitialised,
    // as in the original (CVector's NSDMIs would zero it).
    union { CVector m_vecPreviousPos; }; // 0x00 (h:70)
    uint16 m_nStuckCounter;   // 0x0C (h:71)
    uint16 m_nStuck;          // 0x0E (h:72)

    // 0x5B53E4. Quirk TERAMATI: only the counter/stuck pair is
    // zeroed (one 32-bit store at +0xC); m_vecPreviousPos is
    // left uninitialised.
    CPedStuckChecker();

    // 0x5B53EC. Samples the ped position against
    // m_vecPreviousPos (only refreshed when the counter resets,
    // quirk TERAMATI); when the ped looks stuck it either
    // repositions it / applies a move force and/or queues a
    // CEventStuckInAir on the group and returns true. See the
    // .cpp for the exact gate order and thresholds.
    bool TestPedStuck(CPed* ped, CEventGroup* eventGroup);
};

VALIDATE_SIZE(CPedStuckChecker, 0x10);
VALIDATE_OFFSET(CPedStuckChecker, m_vecPreviousPos, 0x0);
VALIDATE_OFFSET(CPedStuckChecker, m_nStuckCounter, 0xC);
VALIDATE_OFFSET(CPedStuckChecker, m_nStuck, 0xE);
