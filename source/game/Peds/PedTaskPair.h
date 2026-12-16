#pragma once

#include "PedAttractor.h" // canonical CPedTaskPair definition

// CPedTaskPair — original decl Peds/PedAttractor.h:13 (DWARF,
// size 0x20), body in Peds/PedAttractor.cpp in the original.
// The single ledger symbol Flush (0x59F838, 64 bytes) is
// reimplemented in PedTaskPair.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The class definition is NOT duplicated here: PedAttractor.h
// carries the canonical layout (m_pPed 0x00, m_pTask 0x08,
// m_iSlot 0x10 int, m_matchID 0x14 int, m_bUsedTask 0x18
// bool; DWARF PedAttractor.h:37-42) and already declares
// Flush(). The VALIDATE_* below re-assert that layout for
// this TU. DWARF also declares a constructor (h:17) with no
// ledger symbol in the locked build (inlined in the original,
// INFERENSI); it is not declared here, so the canonical
// header's default member initialisers stand (note: they set
// m_iSlot/m_matchID to 0, while PedGroupIntelligence.h's copy
// sets -1 — which default the original ctor used is
// BELUM TERBUKTI from Flush alone).
//
// Quirk kept (TERAMATI, see PedTaskPair.cpp): Flush clears
// m_pPed BEFORE deleting the task, and never touches
// m_matchID or m_bUsedTask.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - PedGroupIntelligence.h and PedAttractorManager.h each
//   carry their own CPedTaskPair definition (same layout);
//   only the PedAttractor.h one may survive. Their Flush()
//   declarations match this mangling, so the strong
//   definition in PedTaskPair.cpp satisfies them, and the
//   weak stub in tests/collision_stubs.cpp yields to it.
// - tests/test_ped_group_intelligence.cpp's strong Flush
//   stub also resets m_matchID/m_bUsedTask; the locked
//   disassembly does not (TERAMATI), so that stub diverges
//   from the original.

VALIDATE_SIZE(CPedTaskPair, 0x20);
VALIDATE_OFFSET(CPedTaskPair, m_pPed, 0x0);
VALIDATE_OFFSET(CPedTaskPair, m_pTask, 0x8);
VALIDATE_OFFSET(CPedTaskPair, m_iSlot, 0x10);
VALIDATE_OFFSET(CPedTaskPair, m_matchID, 0x14);
VALIDATE_OFFSET(CPedTaskPair, m_bUsedTask, 0x18);
