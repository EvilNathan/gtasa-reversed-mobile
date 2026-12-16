#pragma once

#include "P2Core.h" // canonical RxPipeline / RxPipelineNode /
                    // RxNodeDefinition / RxNodeMethods / RxIoSpec /
                    // RxPipelineCluster / RxPipelineNodeTopSortData /
                    // rwPipeGlobals / RwError layouts, reused as-is

// P2Define — original RWMBR/SDK/src/pipe/p2/p2define.cpp
// (p2core.h). All 28 ledger symbols of that TU
// (0x277F44..0x27A540) reimplemented in P2Define.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// SuperBlock layout (TERAMATI from Lock/Unlock/Clone/
// _NodeCreate): nodes[maxNodesPerPipe] (0x50 each), then
// per-node output slots of 0x80 bytes (32 uint32), then
// per-node RxPipelineNodeTopSortData slots of 0x10 bytes;
// total maxNodesPerPipe * 0xE0. Unlock compacts the used
// outputs/topSortData to the two ends of the block via the
// gMemoryLimits stalac pointers (file statics, split
// .0/.1 in the binary; field names INFERENSI).
//
// Quirks preserved (TERAMATI, see P2Define.cpp): several
// functions return their null argument instead of a plain
// nullptr, FindNodeByName stores a countdown (not the node
// index) through its int* out-param, _NodeCreate compares
// numOutputs against maxNodesPerPipe, ReplaceNode memsets
// the OLD node's output array past its count, InsertDebug
// leaks its cluster array when Lock fails and dereferences
// the AddFragment result unchecked, and Clone shares the
// initializationData pointer when its size is 0.
//
// BELUM TERBUKTI: exact source spellings of the inlined
// helpers (AddPath/FindInput/RequestCluster bodies inside
// AddFragment/InsertDebugNode), the gMemoryLimits field
// names, and the RwGlobals slot names at +0x210 (strcmp),
// +0x248 (malloc), +0x250 (free), +0x258 (realloc).

// p2core.h enums (DWARF values TERAMATI).
enum RxClusterForcePresent : int32 {
    rxCLALLOWABSENT = 0,
    rxCLFORCEPRESENT = 1,
    rxCLUSTERFORCEPRESENTFORCEENUMSIZEINT = 2147483647,
};
enum RxClusterValid : int32 {
    rxCLVALID_NOCHANGE = 0,
    rxCLVALID_VALID = 1,
    rxCLVALID_INVALID = 2,
    rxCLUSTERVALIDFORCEENUMSIZEINT = 2147483647,
};

// p2core.h RxClusterDefinition (DWARF size 0x18).
struct RxClusterDefinition {
    char* name;              // 0x00
    uint32 defaultStride;    // 0x08
    uint32 defaultAttributes; // 0x0C
    const char* attributeSet; // 0x10
};
VALIDATE_SIZE(RxClusterDefinition, 0x18);
VALIDATE_OFFSET(RxClusterDefinition, defaultStride, 0x8);
VALIDATE_OFFSET(RxClusterDefinition, attributeSet, 0x10);

// p2core.h RxClusterRef (DWARF size 0x10).
struct RxClusterRef {
    RxClusterDefinition* clusterDef;   // 0x00
    RxClusterForcePresent forcePresent; // 0x08
    uint32 reserved;                   // 0x0C
};
VALIDATE_SIZE(RxClusterRef, 0x10);
VALIDATE_OFFSET(RxClusterRef, forcePresent, 0x8);
VALIDATE_OFFSET(RxClusterRef, reserved, 0xC);

// p2core.h RxOutputSpec (DWARF size 0x18).
struct RxOutputSpec {
    char* name;                    // 0x00
    RxClusterValid* outputClusters; // 0x08
    RxClusterValid allOtherClusters; // 0x10
    uint32 pad14;                  // 0x14
};
VALIDATE_SIZE(RxOutputSpec, 0x18);
VALIDATE_OFFSET(RxOutputSpec, outputClusters, 0x8);
VALIDATE_OFFSET(RxOutputSpec, allOtherClusters, 0x10);

// p2core.h RxPipelineRequiresCluster (DWARF size 0x10).
struct RxPipelineRequiresCluster {
    RxClusterDefinition* clusterDef; // 0x00
    RxClusterValidityReq rqdOrOpt;   // 0x08
    uint32 slotIndex;                // 0x0C
};
VALIDATE_SIZE(RxPipelineRequiresCluster, 0x10);
VALIDATE_OFFSET(RxPipelineRequiresCluster, rqdOrOpt, 0x8);
VALIDATE_OFFSET(RxPipelineRequiresCluster, slotIndex, 0xC);

// p2define.cpp tagTopSortData (DWARF size 0x10, decl line 58).
struct tagTopSortData {
    RxPipeline* pipeline;   // 0x00
    uint32 nodesArraySlot;  // 0x08
    uint32 pad0C;           // 0x0C
};
VALIDATE_SIZE(tagTopSortData, 0x10);
VALIDATE_OFFSET(tagTopSortData, nodesArraySlot, 0x8);

// The 24 non-static p2define.cpp functions (mangling/addresses
// TERAMATI; _NodeClone, ReallocAndFixupSuperBlock, _NodeCreate
// and PipelineTopSort are file statics in P2Define.cpp).
void* StalacTiteAlloc(uint32 size); // 0x277F44
void* StalacMiteAlloc(uint32 size); // 0x277FA8
uint32 PipelineCalcNumUniqueClusters(RxPipeline* pipeline); // 0x278010
RxNodeDefinition* RxPipelineNodeCloneDefinition(
    RxPipelineNode* node,
    RxClusterDefinition* cluster2add); // 0x278090
uint32* RxPipelineNodeFindOutputByName(RxPipelineNode* node,
                                       const char* name); // 0x278430
uint32* RxPipelineNodeFindOutputByIndex(RxPipelineNode* node,
                                        uint32 index); // 0x2784D8
RxPipelineNode* RxPipelineNodeFindInput(
    RxPipelineNode* node); // 0x27850C
RxPipeline* RxPipelineNodeRequestCluster(
    RxPipeline* pipeline, RxPipelineNode* node,
    RxClusterDefinition* cluster); // 0x278524
RxPipeline* RxPipelineNodeReplaceCluster(
    RxPipeline* pipeline, RxPipelineNode* node,
    RxClusterDefinition* oldCluster,
    RxClusterDefinition* newCluster); // 0x2785C0
void* RxPipelineNodeCreateInitData(RxPipelineNode* node,
                                   uint32 size); // 0x27867C
void* RxPipelineNodeGetInitData(RxPipelineNode* node); // 0x278714
RxPipeline* RxLockedPipeUnlock(RxPipeline* pipeline); // 0x27871C
RxPipeline* RxPipelineLock(RxPipeline* pipeline); // 0x278F50
RxPipeline* RxPipelineClone(RxPipeline* pipeline); // 0x27918C
RxPipelineNode* RxPipelineFindNodeByName(
    RxPipeline* pipeline, const char* name,
    RxPipelineNode* startNode, int32* index); // 0x279410
RxPipelineNode* RxPipelineFindNodeByIndex(RxPipeline* pipeline,
                                          uint32 index); // 0x2794E8
RxPipeline* RxLockedPipeAddFragment(RxPipeline* pipeline,
                                    uint32* nodeIndex,
                                    RxNodeDefinition* first, ...); // 0x279510
RxPipeline* RxLockedPipeAddPath(RxPipeline* pipeline,
                                uint32* output,
                                RxPipelineNode* node); // 0x279994
RxPipeline* RxLockedPipeReplaceNode(RxPipeline* pipeline,
                                    RxPipelineNode* node,
                                    RxNodeDefinition* nodeDef); // 0x279A30
RxPipeline* RxLockedPipeDeleteNode(RxPipeline* pipeline,
                                   RxPipelineNode* node); // 0x279BB0
RxPipeline* RxLockedPipeSetEntryPoint(RxPipeline* pipeline,
                                      RxPipelineNode* node); // 0x279C00
RxPipelineNode* RxLockedPipeGetEntryPoint(
    RxPipeline* pipeline); // 0x279C88
RxPipeline* RxLockedPipeDeletePath(RxPipeline* pipeline,
                                   uint32* output,
                                   RxPipelineNode* node); // 0x279CD4
RxPipeline* RxPipelineInsertDebugNode(
    RxPipeline* pipeline, RxPipelineNode* before,
    RxPipelineNode* after,
    RxNodeDefinition* debugNodeDef); // 0x279D24
