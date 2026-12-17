#pragma once

#include "P2Define.h" // canonical RxPipeline / RxPipelineNode /
                      // RxPacket / RxCluster /
                      // RxPipelineRequiresCluster layouts
                      // (via P2Core.h), reused as-is; their
                      // VALIDATE_SIZE/VALIDATE_OFFSET checks
                      // live there, no new layout here

// P2AltModel — original RWMBR/SDK/src/pipe/p2/p2altmdl.cpp.
// All 3 ledger symbols of that TU (0x277068..0x2773C4)
// reimplemented in P2AltModel.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// _rxPacketDestroy is also declared in P2Core.h (it was an
// external there); the declaration below is identical, so
// including both headers is harmless — dedupe at
// integration if desired.
//
// Quirks preserved (TERAMATI):
// - Both embedded-packet functions do nothing at all when
//   the source pipeline's embeddedPacketState <
//   rxPKST_INUSE (signed compare); BetweenNodes still
//   returns the destination node then, and nullptr only
//   when nodeFrom->outputs[whichOutput] == 0xFFFFFFFF
//   (checked before the state).
// - _rxPacketDestroy sets packet->pipeline's state to
//   rxPKST_UNUSED and packet->flags to 0, but leaves
//   numClusters, and per cluster only touches clusters
//   with a non-null clusterRef: heap-frees data only when
//   non-null and flag bit 1 (external) is clear, then
//   zeroes flags/stride/data/numAlloced/numUsed/
//   clusterRef, leaving currentData and attributes stale.
//   The cluster loop is a do-while on numClusters: a
//   packet with numClusters == 0 runs away in the
//   original (and here), it is not guarded.
// - BetweenPipelines moves clusters by matching the
//   cluster definition (RxPipelineCluster::clusterRef)
//   against toPipeline's inputRequirements:
//   the whole RxCluster is copied into the new packet's
//   slotIndex slot, its clusterRef is overwritten from
//   toPipeline->nodes[0].slotClusterRefs[slotIndex], and
//   only the old cluster's data pointer is nulled
//   (ownership transfer; a second requirement matching
//   the same old cluster then sees null data and is
//   skipped, as is a match whose data was already null).
//   The old packet is then destroyed (state back to
//   rxPKST_UNUSED) and the new packet's
//   inputToClusterSlot/slotsContinue/slotClusterRefs are
//   taken from toPipeline->nodes[0] with state
//   rxPKST_PENDING; newPacket->pipeline/flags/
//   numClusters are not touched.
// - BetweenNodes destroys (same partial clear as above)
//   every cluster n-1 whose slotsContinue[n] lacks the
//   (1u << whichOutput) bit, descending n =
//   numClusters..1 — but skips the whole sweep when
//   slotsContinue[0] already has the bit. With
//   numClusters == 0 and the bit clear in
//   slotsContinue[0] the original underflows into
//   clusters[-1]; reproduced, not guarded. Afterwards
//   the packet's three slot arrays are repointed at
//   nodeTo's and the state becomes rxPKST_PENDING.
//
// BELUM TERBUKTI: nothing structural; only the exact
// source spelling of the inlined static
// rxPacketCrossPipelineAlignClusters (DWARF name/params
// TERAMATI, body reproduced from disassembly).

// The 3 p2altmdl.cpp functions (mangling/addresses
// TERAMATI; void returns have no DW_AT_type in DWARF).
void _rxEmbeddedPacketBetweenPipelines(
    RxPipeline* fromPipeline, RxPipeline* toPipeline); // 0x277068
void _rxPacketDestroy(RxPacket* packet);               // 0x27720C
RxPipelineNode* _rxEmbeddedPacketBetweenNodes(
    RxPipeline* pipeline, RxPipelineNode* nodeFrom,
    uint32 whichOutput); // 0x27728C
