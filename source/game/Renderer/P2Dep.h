#pragma once

#include "P2Define.h" // canonical RxPipeline / RxPipelineNode /
                      // RxNodeDefinition / RxIoSpec / RxOutputSpec /
                      // RxClusterDefinition / RxClusterRef /
                      // RxPipelineCluster /
                      // RxPipelineRequiresCluster / RxPacket /
                      // RwError layouts (via P2Core.h), reused
                      // as-is; this header completes the rxReq
                      // forward declaration from P2Core.h

// P2Dep — original RWMBR/SDK/src/pipe/p2/p2dep.cpp
// (p2core.h). Both ledger symbols of that TU
// (0x27A540..0x27B4E0) reimplemented in P2Dep.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting;
// the samptest working-tree copy differs, the git blob
// matches). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// _rxChaseDependencies returns RwUInt32 (DWARF), not
// RwBool: 0 on success, otherwise the _rwerror code
// (29..32) that was also handed to RwErrorSet. The local
// RwBool declaration in P2Define.cpp mangles identically;
// dedupe at integration. _PropDownElimPath is the TU's
// only static symbol; every other helper below the line
// (_ReqCreate/_ReqAddEntry/_ReqSearch4Cluster/
// _ReqDeleteEntry/_IoSpecSearch4Cluster/_ScopeTraceCreate/
// _ScopeTraceAddEntry/_ScopeTraceMerge/
// _PropagateDependenciesAndKillDeadPaths/
// _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields/
// _TraceClusterScopes/_AssignClusterSlots/
// _EnumPipelineClusters/_MyEnumPipelineClustersCallBack/
// _CountHeadNodeRqdsAndOpts/
// _WriteHeadNodeRqdsAndOpts2PipelineRequirements/
// _ForAllNodesWriteClusterAllocations) is inlined into
// the two symbols in the original and kept always_inline
// here so the symbol table matches (nm n/n).
//
// Pipeline of _rxChaseDependencies (TERAMATI): propagate
// cluster requirements backwards from outputs to inputs
// (killing dead paths via _PropDownElimPath), add
// force-present/output clusters and continuity bitfields
// (outbf), trace cluster scopes, assign packet slots,
// then write slotClusterRefs/slotsContinue/
// inputToClusterSlot, the embedded packet and the sorted
// inputRequirements into the stalac superBlock space
// (tite = requirements/scopes, mite = packet/arrays).
//
// Quirks preserved (TERAMATI, details in P2Dep.cpp):
// - No numNodes == 0 guard anywhere: propagation starts
//   at nodes[numNodes - 1] and the head-node helpers read
//   nodes[0] unconditionally.
// - PipelineCalcNumUniqueClusters is re-run for every
//   node; _ReqAddEntry never checks numalloced, so more
//   distinct clusters than that count overrun reqentries.
//   Its null return (checked by every caller, error 32)
//   can only happen after the entry fields were already
//   written through the null pointer.
// - A requirement's inputs count is the node's
//   topSortData->numIns (not 1) when propagated/added in
//   stage 1, but 1 for force-present/output entries in
//   stage 2; re-adding an existing cluster only upgrades
//   required/originatingNode when the new required is
//   rxCLREQ_REQUIRED.
// - _PropDownElimPath deletes the entry (swap-with-last)
//   when inputs reaches 0 and recurses only through
//   outputs whose presinout is rxCLVALID_NOCHANGE; the
//   caller's index loop then skips the swapped-in entry.
// - _AssignClusterSlots sets numslotsused =
//   max(numslotsused, assignedslot) + 1 per scope, so
//   packetNumClusterSlots grows even when a scope reuses
//   a low slot; assignedslot 32 (all bits unavailable)
//   ORs bit 0 into unavailslots (shift masked to 5 bits,
//   same for outbf output bits).
// - _ForAllNodesWriteClusterAllocations memsets the whole
//   mite..tite gap (size truncated to 32 bits) before
//   mite-allocating the embedded packet (0x58 bytes when
//   packetNumClusterSlots == 0, else slots*0x30 + 0x28),
//   pipelineClusters (one 0x10 mite block per distinct
//   scope-head cluster, array = first block, contiguity
//   assumed) and per-node arrays (slotsContinue and
//   inputToClusterSlot get 8 bytes per uint32 slot;
//   slotClusterRefs is only allocated when slots != 0
//   but written regardless). inputRequirements is only
//   allocated when the head count is non-zero (stale
//   pointer kept otherwise) yet always radix-sorted.
// - Errors: 31 null clusterDef in a node's io spec, 30
//   duplicate clusterDef, 29 required cluster invalidated
//   by an output, 32 stalac allocation failure (also
//   nulls node->topSortData->req / reqentry->st on the
//   paths that stored through them).
//
// BELUM TERBUKTI: the exact return convention of the
// inlined _IoSpecSearch4Cluster (index vs sentinel
// spelling — only the presinout selection it drives is
// reproduced) and source spellings of the other inlined
// helpers (DWARF names/params/locals TERAMATI).

// p2core.h:263 rxReq (DWARF size 0x20), per-node cluster
// requirements, hung off RxPipelineNodeTopSortData::req.
struct RwReqEntry;
struct RwScopeTrace;

struct rxReq {
    uint32 numused;      // 0x00
    uint32 numalloced;   // 0x04
    uint32 unavailslots; // 0x08
    uint32 pad0C;        // 0x0C
    RwReqEntry* reqentries; // 0x10
    RxPipelineNode* node;   // 0x18
};
VALIDATE_SIZE(rxReq, 0x20);
VALIDATE_OFFSET(rxReq, numalloced, 0x4);
VALIDATE_OFFSET(rxReq, unavailslots, 0x8);
VALIDATE_OFFSET(rxReq, reqentries, 0x10);
VALIDATE_OFFSET(rxReq, node, 0x18);

// p2core.h:278 RwReqEntry (DWARF size 0x38).
struct RwReqEntry {
    RxClusterDefinition* clusterDef; // 0x00
    RxClusterValidityReq required;   // 0x08
    uint32 inputs;                   // 0x0C
    RwScopeTrace* st;                // 0x10
    RwReqEntry* next;                // 0x18 scope list link
    rxReq* req;                      // 0x20 owning req
    uint32 outbf;                    // 0x28 continuity bits
    uint32 assignedslot;             // 0x2C, init 0xFFFFFFFF
    RxPipelineNode* originatingNode; // 0x30
};
VALIDATE_SIZE(RwReqEntry, 0x38);
VALIDATE_OFFSET(RwReqEntry, required, 0x8);
VALIDATE_OFFSET(RwReqEntry, inputs, 0xC);
VALIDATE_OFFSET(RwReqEntry, st, 0x10);
VALIDATE_OFFSET(RwReqEntry, next, 0x18);
VALIDATE_OFFSET(RwReqEntry, req, 0x20);
VALIDATE_OFFSET(RwReqEntry, outbf, 0x28);
VALIDATE_OFFSET(RwReqEntry, assignedslot, 0x2C);
VALIDATE_OFFSET(RwReqEntry, originatingNode, 0x30);

// p2core.h:348 RwScopeTrace (DWARF size 0x20). Scopes form
// a next-list from the chase-local head; merged scopes
// hang off the winner's continuation chain and point
// parent at the root scope.
struct RwScopeTrace {
    RwReqEntry* head;          // 0x00
    RwScopeTrace* continuation; // 0x08
    RwScopeTrace* next;        // 0x10
    RwScopeTrace* parent;      // 0x18
};
VALIDATE_SIZE(RwScopeTrace, 0x20);
VALIDATE_OFFSET(RwScopeTrace, continuation, 0x8);
VALIDATE_OFFSET(RwScopeTrace, next, 0x10);
VALIDATE_OFFSET(RwScopeTrace, parent, 0x18);

// p2dep.cpp _EnumPipelineClusters callback (DWARF
// signature TERAMATI).
using EnumPipelineClustersCallBack =
    void (*)(RxClusterDefinition* clusterdef,
             uint32 pipelineclusterindex, void* data);

// The one external p2dep.cpp function (mangling/address
// TERAMATI; _PropDownElimPath is a file static in
// P2Dep.cpp). Returns 0 or the _rwerror code 29..32.
uint32 _rxChaseDependencies(RxPipeline* pipeline); // 0x27A540
