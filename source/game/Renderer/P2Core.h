#pragma once

#include "../../core/Types.h"

// P2Core — original RWMBR/SDK/src/pipe/p2/p2core.cpp
// (p2core.h). All 25 ledger symbols of that TU
// (0x2773C4..0x277F44) reimplemented in P2Core.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts below are TERAMATI from the p2core.cpp DWARF CU.
// There is no canonical RenderWare header in the repo yet:
// RwFreeList/RwError are also defined in Renderer/RpMatFx.h
// and Renderer/RwWorldObj.h, RxPipeline is forward-declared
// in Renderer/RwClump.h / RpSkin.h / RwWorldObj.h and the
// Custom*Pipeline headers, RxPipelineNode in the Custom*
// .cpp files — dedupe at integration, do not include those
// next to this header.
//
// Quirks preserved (TERAMATI):
// - PipelineNodeDestroy on an UNLOCKED pipeline only zeroes
//   the node in place and decrements numNodes; the nodes
//   array is not shifted. On a LOCKED pipeline it shifts
//   the node array plus two parallel regions after it
//   (0x80-byte and 0x10-byte entries, INFERENSI: per-node
//   output/cluster-ref storage in the superBlock), adjusts
//   the shifted nodes' outputs (-0x80) and topSortData
//   (-0x10) pointers, and rewrites every remaining node's
//   output indices (>= removed index: -1, == removed: -1
//   sentinel 0xFFFFFFFF) — except when numNodes == 1.
// - RxClusterSetData/InitializeData/ResizeData OR flag bit
//   0 into flags but never clear the external bit (bit 1);
//   RxClusterDestroyData frees only when bit 1 is clear
//   (even for null data), returns nullptr, and leaves
//   stride/currentData/clusterRef/attributes untouched.
// - RxClusterLockWrite ignores its node argument, sets
//   flag bit 3, and when (flags & 6) == 2 copies the data
//   into a fresh heap block (alloc numAlloced*stride,
//   memcpy numUsed*stride) clearing bit 1 and setting
//   bit 0. currentData is reset to data on every path.
// - RxPipelineExecute always runs nodes[0] (entryPoint is
//   ignored), destroys the embedded packet when
//   embeddedPacketState >= 2 after first storing 2, and
//   returns nullptr iff the node body returned false.
// - _rxPipelineOpen zeroes allPipelines' link pointers
//   (not a self-linked empty list) and returns false when
//   already instanced; _rxPipelineClose always returns
//   true. RxClusterUnlock and
//   _rwPipelineCheckForTramplingOfNodePrivateSpace are
//   empty. Attribute setters return the cluster (nullptr
//   in, nullptr out); getters return 0xFFFFFFFF on null.
//
// BELUM TERBUKTI: rxExecCtx field names/size (only the
// offsets this TU touches are TERAMATI), the exact meaning
// of the two parallel regions shifted by the locked
// PipelineNodeDestroy, and source spellings of inlined
// helpers.

using RwBool = int32; // RenderWare boolean

struct RwRaster;            // incomplete here
struct RxClusterDefinition; // incomplete here
struct RxClusterRef;        // incomplete here
struct RxOutputSpec;        // incomplete here
struct rxReq;               // incomplete here
struct RxPipelineRequiresCluster; // incomplete here
struct rxHeapSuperBlockDescriptor; // incomplete here
struct rxHeapBlockHeader;   // incomplete here
struct rxHeapFreeBlock;     // incomplete here

// batypes.h (DWARF sizes 0x10 / 0x10).
struct RwLLLink {
    RwLLLink* next; // 0x00
    RwLLLink* prev; // 0x08
};
VALIDATE_SIZE(RwLLLink, 0x10);
VALIDATE_OFFSET(RwLLLink, prev, 0x8);

struct RwLinkList {
    RwLLLink link; // 0x00
};
VALIDATE_SIZE(RwLinkList, 0x10);

// bamemory.h RwFreeList (DWARF size 0x38).
struct RwFreeList {
    uint32 entrySize;       // 0x00
    uint32 entriesPerBlock; // 0x04
    uint32 heapSize;        // 0x08
    uint32 alignment;       // 0x0C
    RwLinkList blockList;   // 0x10
    uint32 flags;           // 0x20
    uint32 pad24;           // 0x24
    RwLLLink link;          // 0x28
};
VALIDATE_SIZE(RwFreeList, 0x38);
VALIDATE_OFFSET(RwFreeList, blockList, 0x10);
VALIDATE_OFFSET(RwFreeList, flags, 0x20);
VALIDATE_OFFSET(RwFreeList, link, 0x28);

// baerr.h RwError (DWARF size 0x08).
struct RwError {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);
VALIDATE_OFFSET(RwError, errorCode, 0x4);

// p2heap.h RxHeap (DWARF size 0x30; only dirty is read
// here, by RxPipelineExecute).
struct RxHeap {
    uint32 superBlockSize;              // 0x00
    uint32 pad04;                       // 0x04
    rxHeapSuperBlockDescriptor* head;   // 0x08
    rxHeapBlockHeader* headBlock;       // 0x10
    rxHeapFreeBlock* freeBlocks;        // 0x18
    uint32 entriesAlloced;              // 0x20
    uint32 entriesUsed;                 // 0x24
    RwBool dirty;                       // 0x28
    uint32 pad2C;                       // 0x2C
};
VALIDATE_SIZE(RxHeap, 0x30);
VALIDATE_OFFSET(RxHeap, dirty, 0x28);

// p2core.h enums (DWARF values TERAMATI).
enum rxEmbeddedPacketState : int32 {
    rxPKST_PACKETLESS = 0,
    rxPKST_UNUSED = 1,
    rxPKST_INUSE = 2,
    rxPKST_PENDING = 3,
    rxEMBEDDEDPACKETSTATEFORCEENUMSIZEINT = 2147483647,
};
enum RxClusterValidityReq : int32 {
    rxCLREQ_DONTWANT = 0,
    rxCLREQ_REQUIRED = 1,
    rxCLREQ_OPTIONAL = 2,
    rxCLUSTERVALIDITYREQFORCEENUMSIZEINT = 2147483647,
};
enum RxNodeDefEditable : int32 {
    rxNODEDEFCONST = 0,
    rxNODEDEFEDITABLE = 1,
    rxNODEDEFEDITABLEFORCEENUMSIZEINT = 2147483647,
};

// p2renderstate.h RxRenderStateVector (DWARF size 0x30;
// enum/RwRGBA fields kept as uint32, only its address is
// passed here).
struct RxRenderStateVector {
    uint32 Flags;         // 0x00
    uint32 ShadeMode;     // 0x04
    uint32 SrcBlend;      // 0x08
    uint32 DestBlend;     // 0x0C
    RwRaster* TextureRaster; // 0x10
    uint32 AddressModeU;  // 0x18
    uint32 AddressModeV;  // 0x1C
    uint32 FilterMode;    // 0x20
    uint32 BorderColor;   // 0x24
    uint32 FogType;       // 0x28
    uint32 FogColor;      // 0x2C
};
VALIDATE_SIZE(RxRenderStateVector, 0x30);
VALIDATE_OFFSET(RxRenderStateVector, TextureRaster, 0x10);
VALIDATE_OFFSET(RxRenderStateVector, FogColor, 0x2C);

struct RxPipeline;
struct RxPipelineNode;
struct RxNodeDefinition;
struct RxPipelineCluster;
struct RxCluster;
struct RxPacket;

// p2core.h RxPipelineNodeParam (DWARF size 0x10).
struct RxPipelineNodeParam {
    void* dataParam; // 0x00
    RxHeap* heap;    // 0x08
};
VALIDATE_SIZE(RxPipelineNodeParam, 0x10);
VALIDATE_OFFSET(RxPipelineNodeParam, heap, 0x8);

// p2core.h callback typedefs (DWARF signatures TERAMATI).
using RxNodeBodyFn = RwBool (*)(RxPipelineNode*,
                                const RxPipelineNodeParam*);
using RxNodeInitFn = RwBool (*)(RxNodeDefinition*);
using RxNodeTermFn = void (*)(RxNodeDefinition*);
using RxPipelineNodeInitFn = RwBool (*)(RxPipelineNode*);
using RxPipelineNodeTermFn = void (*)(RxPipelineNode*);
using RxPipelineNodeConfigFn = RwBool (*)(RxPipelineNode*,
                                          RxPipeline*);
using RxConfigMsgHandlerFn = uint32 (*)(RxPipelineNode*,
                                        uint32, uint32, void*);
using RxPipelineNodeOutputCallBack =
    RxPipelineNode* (*)(RxPipelineNode*, RxPipelineNode*,
                        void*);

// p2core.h RxNodeMethods (DWARF size 0x38).
struct RxNodeMethods {
    RxNodeBodyFn nodeBody;                   // 0x00
    RxNodeInitFn nodeInit;                   // 0x08
    RxNodeTermFn nodeTerm;                   // 0x10
    RxPipelineNodeInitFn pipelineNodeInit;   // 0x18
    RxPipelineNodeTermFn pipelineNodeTerm;   // 0x20
    RxPipelineNodeConfigFn pipelineNodeConfig; // 0x28
    RxConfigMsgHandlerFn configMsgHandler;   // 0x30
};
VALIDATE_SIZE(RxNodeMethods, 0x38);
VALIDATE_OFFSET(RxNodeMethods, configMsgHandler, 0x30);

// p2core.h RxIoSpec (DWARF size 0x28).
struct RxIoSpec {
    uint32 numClustersOfInterest;            // 0x00
    uint32 pad04;                            // 0x04
    RxClusterRef* clustersOfInterest;        // 0x08
    RxClusterValidityReq* inputRequirements; // 0x10
    uint32 numOutputs;                       // 0x18
    uint32 pad1C;                            // 0x1C
    RxOutputSpec* outputs;                   // 0x20
};
VALIDATE_SIZE(RxIoSpec, 0x28);
VALIDATE_OFFSET(RxIoSpec, outputs, 0x20);

// p2core.h RxNodeDefinition (DWARF size 0x78).
struct RxNodeDefinition {
    char* name;                        // 0x00
    RxNodeMethods nodeMethods;         // 0x08
    RxIoSpec io;                       // 0x40
    uint32 pipelineNodePrivateDataSize; // 0x68
    RxNodeDefEditable editable;        // 0x6C
    int32 InputPipesCnt;               // 0x70
    uint32 pad74;                      // 0x74
};
VALIDATE_SIZE(RxNodeDefinition, 0x78);
VALIDATE_OFFSET(RxNodeDefinition, io, 0x40);
VALIDATE_OFFSET(RxNodeDefinition, editable, 0x6C);
VALIDATE_OFFSET(RxNodeDefinition, InputPipesCnt, 0x70);

// p2core.h RxPipelineCluster (DWARF size 0x10).
struct RxPipelineCluster {
    RxClusterDefinition* clusterRef; // 0x00
    uint32 creationAttributes;       // 0x08
    uint32 pad0C;                   // 0x0C
};
VALIDATE_SIZE(RxPipelineCluster, 0x10);
VALIDATE_OFFSET(RxPipelineCluster, creationAttributes, 0x8);

// p2core.h RxPipelineNodeTopSortData (DWARF size 0x10).
struct RxPipelineNodeTopSortData {
    uint32 numIns;        // 0x00
    uint32 numInsVisited; // 0x04
    rxReq* req;           // 0x08
};
VALIDATE_SIZE(RxPipelineNodeTopSortData, 0x10);
VALIDATE_OFFSET(RxPipelineNodeTopSortData, req, 0x8);

// p2core.h RxPipelineNode (DWARF size 0x50).
struct RxPipelineNode {
    RxNodeDefinition* nodeDef;          // 0x00
    uint32 numOutputs;                  // 0x08
    uint32 pad0C;                       // 0x0C
    uint32* outputs;                    // 0x10
    RxPipelineCluster** slotClusterRefs; // 0x18
    uint32* slotsContinue;              // 0x20
    void* privateData;                  // 0x28
    uint32* inputToClusterSlot;         // 0x30
    RxPipelineNodeTopSortData* topSortData; // 0x38
    void* initializationData;           // 0x40
    uint32 initializationDataSize;       // 0x48
    uint32 pad4C;                       // 0x4C
};
VALIDATE_SIZE(RxPipelineNode, 0x50);
VALIDATE_OFFSET(RxPipelineNode, outputs, 0x10);
VALIDATE_OFFSET(RxPipelineNode, slotClusterRefs, 0x18);
VALIDATE_OFFSET(RxPipelineNode, inputToClusterSlot, 0x30);
VALIDATE_OFFSET(RxPipelineNode, initializationData, 0x40);

// p2core.h RxCluster (DWARF size 0x30).
struct RxCluster {
    uint16 flags;                 // 0x00
    uint16 stride;                // 0x02
    uint32 pad04;                 // 0x04
    void* data;                   // 0x08
    void* currentData;            // 0x10
    uint32 numAlloced;            // 0x18
    uint32 numUsed;               // 0x1C
    RxPipelineCluster* clusterRef; // 0x20
    uint32 attributes;            // 0x28
    uint32 pad2C;                 // 0x2C
};
VALIDATE_SIZE(RxCluster, 0x30);
VALIDATE_OFFSET(RxCluster, data, 0x8);
VALIDATE_OFFSET(RxCluster, numAlloced, 0x18);
VALIDATE_OFFSET(RxCluster, clusterRef, 0x20);
VALIDATE_OFFSET(RxCluster, attributes, 0x28);

// p2core.h RxPacket (DWARF size 0x58, clusters[1] tail).
struct RxPacket {
    uint16 flags;                        // 0x00
    uint16 numClusters;                  // 0x02
    uint32 pad04;                        // 0x04
    RxPipeline* pipeline;                // 0x08
    uint32* inputToClusterSlot;          // 0x10
    uint32* slotsContinue;               // 0x18
    RxPipelineCluster** slotClusterRefs; // 0x20
    RxCluster clusters[1];               // 0x28
};
VALIDATE_SIZE(RxPacket, 0x58);
VALIDATE_OFFSET(RxPacket, pipeline, 0x8);
VALIDATE_OFFSET(RxPacket, clusters, 0x28);

// p2core.h RxPipeline (DWARF size 0x48).
struct RxPipeline {
    RwBool locked;                        // 0x00
    uint32 numNodes;                      // 0x04
    RxPipelineNode* nodes;                // 0x08
    uint32 packetNumClusterSlots;         // 0x10
    rxEmbeddedPacketState embeddedPacketState; // 0x14
    RxPacket* embeddedPacket;             // 0x18
    uint32 numInputRequirements;          // 0x20
    uint32 pad24;                         // 0x24
    RxPipelineRequiresCluster* inputRequirements; // 0x28
    void* superBlock;                     // 0x30
    uint32 superBlockSize;                // 0x38
    uint32 entryPoint;                    // 0x3C
    uint32 pluginId;                      // 0x40
    uint32 pluginData;                    // 0x44
};
VALIDATE_SIZE(RxPipeline, 0x48);
VALIDATE_OFFSET(RxPipeline, nodes, 0x8);
VALIDATE_OFFSET(RxPipeline, embeddedPacket, 0x18);
VALIDATE_OFFSET(RxPipeline, superBlock, 0x30);
VALIDATE_OFFSET(RxPipeline, pluginId, 0x40);

// p2core.cpp rwPipeGlobals (DWARF size 0x98), at
// RwEngineInstance + _rxPipelineGlobalsOffset.
struct rwPipeGlobals {
    RwFreeList* pipesFreeList;               // 0x00
    RxRenderStateVector defaultRenderState;  // 0x08
    RwLinkList allPipelines;                 // 0x38
    uint32 maxNodesPerPipe;                  // 0x48
    uint32 pad4C;                            // 0x4C
    RxPipeline* currentAtomicPipeline;       // 0x50
    RxPipeline* currentWorldSectorPipeline;  // 0x58
    RxPipeline* currentMaterialPipeline;     // 0x60
    RxPipeline* genericAtomicPipeline;       // 0x68
    RxPipeline* genericWorldSectorPipeline;  // 0x70
    RxPipeline* genericMaterialPipeline;     // 0x78
    RxPipeline* platformAtomicPipeline;      // 0x80
    RxPipeline* platformWorldSectorPipeline; // 0x88
    RxPipeline* platformMaterialPipeline;   // 0x90
};
VALIDATE_SIZE(rwPipeGlobals, 0x98);
VALIDATE_OFFSET(rwPipeGlobals, defaultRenderState, 0x8);
VALIDATE_OFFSET(rwPipeGlobals, allPipelines, 0x38);
VALIDATE_OFFSET(rwPipeGlobals, maxNodesPerPipe, 0x48);
VALIDATE_OFFSET(rwPipeGlobals, currentAtomicPipeline, 0x50);

// Execution context global (offsets TERAMATI, field names
// INFERENSI; defined in another TU, size BELUM TERBUKTI).
struct rxExecCtx {
    RxPipeline* pipeline;      // 0x00
    void* pad08;               // 0x08
    RwBool valid;              // 0x10
    uint32 pad14;              // 0x14
    RxPipelineNodeParam param; // 0x18
};
VALIDATE_OFFSET(rxExecCtx, valid, 0x10);
VALIDATE_OFFSET(rxExecCtx, param, 0x18);

// Globals (unmangled in the binary, TERAMATI). The first
// four are defined in P2Core.cpp with the original .data
// initial values; the rest are external.
extern "C" {
extern RwBool RxPipelineInstanced;   // 0x89A7D0
extern RxHeap* _rxHeapGlobal;        // 0x89A7D8
extern int32 _rxHeapInitialSize;     // 0x85A818, init 4096
extern int32 _rxPipelineMaxNodes;    // 0x85A81C, init 64
extern rxExecCtx _rxExecCtxGlobal;   // 0x89A7A8
extern int32 _rxPipelineGlobalsOffset; // 0x89A778
extern void* RwEngineInstance;       // 0x89A358
}

// The 25 p2core.cpp functions (mangling TERAMATI).
RwBool _rxPipelineClose();
void RxPipelineSetFreeListCreateParams(int32 blockSize,
                                       int32 numBlocksToPrealloc);
RwBool _rxPipelineOpen();
RxPipelineNode* PipelineNodeDestroy(RxPipelineNode* node,
                                    RxPipeline* pipeline);
RxHeap* RxHeapGetGlobalHeap();
RxPacket* RxPacketCreate(RxPipelineNode* self);
RxCluster* RxClusterSetStride(RxCluster* cluster, int32 stride);
RxCluster* RxClusterSetExternalData(RxCluster* cluster,
                                    void* data, int32 stride,
                                    int32 numElements);
RxCluster* RxClusterSetData(RxCluster* cluster, void* data,
                            int32 stride, int32 numElements);
RxCluster* RxClusterInitializeData(RxCluster* cluster,
                                   uint32 numElements,
                                   uint16 stride);
RxCluster* RxClusterResizeData(RxCluster* cluster,
                               uint32 numElements);
RxCluster* RxClusterDestroyData(RxCluster* cluster);
RxCluster* RxClusterLockWrite(RxPacket* packet,
                              uint32 clusterIndex,
                              RxPipelineNode* node);
void RxClusterUnlock(RxCluster* cluster);
uint32 RxPipelineNodeSendConfigMsg(RxPipelineNode* dest,
                                   uint32 msg, uint32 intparam,
                                   void* ptrparam);
RxPipelineNode* RxPipelineNodeForAllConnectedOutputs(
    RxPipelineNode* node, RxPipeline* pipeline,
    RxPipelineNodeOutputCallBack callbackfn,
    void* callbackdata);
void _rwPipelineCheckForTramplingOfNodePrivateSpace(
    RxPipeline* pipeline);
RxPipelineCluster* RxPipelineNodeGetPipelineCluster(
    RxPipelineNode* node, uint32 clustersOfInterestIndex);
uint32 RxPipelineClusterGetCreationAttributes(
    RxPipelineCluster* cluster);
RxPipelineCluster* RxPipelineClusterSetCreationAttributes(
    RxPipelineCluster* cluster, uint32 creationAttributes);
uint32 RxClusterGetAttributes(RxCluster* cluster);
RxCluster* RxClusterSetAttributes(RxCluster* cluster,
                                  uint32 attributes);
RxPipeline* RxPipelineExecute(RxPipeline* pipeline, void* data,
                              RwBool heapReset);
RxPipeline* RxPipelineCreate();
void _rxPipelineDestroy(RxPipeline* Pipeline);
