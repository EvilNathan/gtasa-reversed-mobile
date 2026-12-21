#include "P2Define.h"

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <type_traits>

// P2Define.cpp — see P2Define.h. Reversed from the arm64
// disassembly/DWARF of the locked target; status reversed,
// not verified. PipelineNodeDestroy / RxPipelineCreate /
// _rxPipelineDestroy are reversed in P2Core.cpp; the other
// externals below are not reversed yet (ledger: unmapped).

// Returns an _rwerror code: 0 on success, nonzero on
// failure (P2Dep.h; orig Unlock 0x278B8C cbnz w0 ->
// error path). Declaring it RwBool and testing !result
// inverted success/failure and made every rev pipeline
// unlock with numNodes > 0 return nullptr (batch47).
uint32 _rxChaseDependencies(RxPipeline* pipeline);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

// Keep the file statics out-of-line so their symbols match
// the original TU (same pattern as RwImage.cpp).
#if defined(__GNUC__) && !defined(__clang__)
#define P2DEFINE_NOINLINE __attribute__((noinline, noclone))
#else
#define P2DEFINE_NOINLINE __attribute__((noinline))
#endif

P2DEFINE_NOINLINE static RxNodeDefinition* _NodeClone(
    RxPipelineNode* node, RxClusterDefinition* cluster2add);
P2DEFINE_NOINLINE static RwBool ReallocAndFixupSuperBlock(
    RxPipeline* pipeline, uint32 size);
P2DEFINE_NOINLINE static RwBool _NodeCreate(
    RxPipeline* pipeline, RxPipelineNode* node,
    RxNodeDefinition* nodeDef);
P2DEFINE_NOINLINE static void PipelineTopSort(
    tagTopSortData* data, uint32 nodeIndex);

namespace {

// RwGlobals function-pointer slots (offsets TERAMATI):
// +0x210 strcmp, +0x248 malloc, +0x250 free, +0x258 realloc.
using StrcmpFn = int32 (*)(const char*, const char*);
using MallocFn = void* (*)(uint64);
using FreeFn = void (*)(void*);
using ReallocFn = void* (*)(void*, uint32);

template <typename T>
T& EngineAt(int32 offset) {
    return *reinterpret_cast<T*>(
        static_cast<char*>(RwEngineInstance) + offset);
}

__attribute__((always_inline)) inline rwPipeGlobals* PipeGlobals() {
    return reinterpret_cast<rwPipeGlobals*>(
        static_cast<char*>(RwEngineInstance) +
        _rxPipelineGlobalsOffset);
}

__attribute__((always_inline)) inline uint32 MaxNodes() {
    return PipeGlobals()->maxNodesPerPipe;
}

__attribute__((always_inline)) inline void SetError(int32 code) {
    RwError error{0, _rwerror(code)};
    RwErrorSet(&error);
}

template <typename T>
__attribute__((always_inline)) inline void SetErrorArg(int32 code, T arg) {
    RwError error{0, _rwerror(code, arg)};
    RwErrorSet(&error);
}

// SuperBlock slot addresses (TERAMATI layout, see header).
__attribute__((always_inline)) inline uint32* OutputsSlot(RxPipeline* pipeline, uint32 index) {
    return reinterpret_cast<uint32*>(
        reinterpret_cast<char*>(pipeline->nodes) +
        MaxNodes() * 0x50 + index * 0x80);
}

__attribute__((always_inline)) inline RxPipelineNodeTopSortData* TopSortSlot(RxPipeline* pipeline,
                                       uint32 index) {
    return reinterpret_cast<RxPipelineNodeTopSortData*>(
        reinterpret_cast<char*>(pipeline->nodes) +
        MaxNodes() * 0x50 + MaxNodes() * 0x80 + index * 0x10);
}

// Point every node's outputs/topSortData back at its
// superBlock slot (topSortData zeroed). Shared tail of
// RxPipelineLock and the RxLockedPipeUnlock failure path.
__attribute__((always_inline)) inline void RestoreSlots(RxPipeline* pipeline) {
    for (uint32 i = pipeline->numNodes; i-- > 0;)
        pipeline->nodes[i].outputs = OutputsSlot(pipeline, i);
    for (uint32 i = 0; i < pipeline->numNodes; i++) {
        RxPipelineNodeTopSortData* slot =
            TopSortSlot(pipeline, i);
        slot->numIns = 0;
        slot->numInsVisited = 0;
        slot->req = nullptr;
        pipeline->nodes[i].topSortData = slot;
    }
}

// Exact-slot membership test used by AddPath/SetEntryPoint/
// InsertDebugNode: node must be &nodes[index], index in
// range (unsigned compare, TERAMATI).
__attribute__((always_inline)) inline bool NodeIndex(RxPipeline* pipeline, RxPipelineNode* node,
               uint32* index) {
    std::intptr_t diff =
        reinterpret_cast<char*>(node) -
        reinterpret_cast<char*>(pipeline->nodes);
    if (diff % 0x50 != 0)
        return false;
    *index = static_cast<uint32>(diff / 0x50);
    return pipeline->numNodes > *index;
}

} // namespace

// File static (split .0/.1 in the binary): the two stalac
// pointers bounding the free middle of a superBlock while
// Unlock compacts it. Field names INFERENSI.
static struct {
    void* stalacTite; // grows down from the block end
    void* stalacMite; // grows up from the block start
} gMemoryLimits;

void* StalacTiteAlloc(uint32 size) {
    char* result = static_cast<char*>(gMemoryLimits.stalacTite) -
                   ((size + 7) & ~7u);
    void* old = gMemoryLimits.stalacTite;
    gMemoryLimits.stalacTite = result;
    if (result >= static_cast<char*>(gMemoryLimits.stalacMite))
        return result;
    gMemoryLimits.stalacTite = old;
    SetError(static_cast<int32>(0x80000013));
    return nullptr;
}

void* StalacMiteAlloc(uint32 size) {
    char* result = static_cast<char*>(gMemoryLimits.stalacMite);
    char* next = result + ((size + 7) & ~7u);
    gMemoryLimits.stalacMite = next;
    if (next <= static_cast<char*>(gMemoryLimits.stalacTite))
        return result;
    gMemoryLimits.stalacMite = result;
    SetError(static_cast<int32>(0x80000013));
    return nullptr;
}

uint32 PipelineCalcNumUniqueClusters(RxPipeline* pipeline) {
    // Repeatedly find the smallest clusterDef address above
    // the previous one (TERAMATI algorithm; null clusterDefs
    // are never counted).
    uint32 numUniqueClusters = 0;
    std::uintptr_t lastAddress = 0;
    for (;;) {
        std::uintptr_t newAddress = ~std::uintptr_t(0);
        for (uint32 i = 0; i < pipeline->numNodes; i++) {
            RxNodeDefinition* nodeDef =
                pipeline->nodes[i].nodeDef;
            for (uint32 j = 0;
                 j < nodeDef->io.numClustersOfInterest; j++) {
                std::uintptr_t address =
                    reinterpret_cast<std::uintptr_t>(
                        nodeDef->io.clustersOfInterest[j]
                            .clusterDef);
                if (address < newAddress &&
                    address > lastAddress)
                    newAddress = address;
            }
        }
        if (newAddress == ~std::uintptr_t(0))
            return numUniqueClusters;
        numUniqueClusters++;
        lastAddress = newAddress;
    }
}

RxNodeDefinition* RxPipelineNodeCloneDefinition(
    RxPipelineNode* node, RxClusterDefinition* cluster2add) {
    if (!node)
        return nullptr;
    if (cluster2add) {
        RxNodeDefinition* nodeDef = node->nodeDef;
        for (uint32 i = 0;
             i < nodeDef->io.numClustersOfInterest; i++) {
            if (nodeDef->io.clustersOfInterest[i].clusterDef ==
                cluster2add)
                return nullptr;
        }
    }
    return _NodeClone(node, cluster2add);
}

static RxNodeDefinition* _NodeClone(
    RxPipelineNode* node, RxClusterDefinition* cluster2add) {
    RxNodeDefinition* oldDef = node->nodeDef;
    uint32 numClusters = oldDef->io.numClustersOfInterest +
                         (cluster2add ? 1 : 0);
    uint32 inputReqSize = (numClusters * 4 + 7) & ~7u;
    auto alignName = [](const char* name) {
        return (static_cast<uint32>(std::strlen(name)) + 8) &
               ~7u;
    };
    uint32 size = 0x78 + alignName(oldDef->name) +
                  numClusters * 0x10 + inputReqSize +
                  oldDef->io.numOutputs * 0x18;
    for (uint32 i = 0; i < oldDef->io.numOutputs; i++)
        size += alignName(oldDef->io.outputs[i].name) +
                inputReqSize;

    char* block = static_cast<char*>(
        EngineAt<MallocFn>(0x248)(size));
    if (!block) {
        SetErrorArg(static_cast<int32>(0x80000013), size);
        return nullptr;
    }
    RxNodeDefinition* newDef =
        reinterpret_cast<RxNodeDefinition*>(block);
    char* cursor = block + 0x78;
    newDef->name = cursor;
    std::strcpy(cursor, oldDef->name);
    cursor += alignName(oldDef->name);
    newDef->nodeMethods = oldDef->nodeMethods;
    newDef->io.numClustersOfInterest = numClusters;
    newDef->io.clustersOfInterest =
        reinterpret_cast<RxClusterRef*>(cursor);
    cursor += numClusters * 0x10;
    for (uint32 i = 0; i < oldDef->io.numClustersOfInterest;
         i++)
        newDef->io.clustersOfInterest[i] =
            oldDef->io.clustersOfInterest[i];
    if (cluster2add) {
        RxClusterRef& added =
            newDef->io.clustersOfInterest[numClusters - 1];
        added.clusterDef = cluster2add;
        added.forcePresent = rxCLALLOWABSENT;
        added.reserved = 0;
    }
    newDef->io.inputRequirements =
        reinterpret_cast<RxClusterValidityReq*>(cursor);
    cursor += inputReqSize;
    std::memcpy(newDef->io.inputRequirements,
                oldDef->io.inputRequirements,
                oldDef->io.numClustersOfInterest * 4);
    if (cluster2add)
        newDef->io.inputRequirements[numClusters - 1] =
            rxCLREQ_DONTWANT;
    newDef->io.numOutputs = oldDef->io.numOutputs;
    newDef->io.outputs =
        reinterpret_cast<RxOutputSpec*>(cursor);
    cursor += oldDef->io.numOutputs * 0x18;
    for (uint32 i = 0; i < oldDef->io.numOutputs; i++) {
        RxOutputSpec& out = newDef->io.outputs[i];
        const RxOutputSpec& oldOut = oldDef->io.outputs[i];
        out.name = cursor;
        std::strcpy(cursor, oldOut.name);
        cursor += alignName(oldOut.name);
        out.outputClusters =
            reinterpret_cast<RxClusterValid*>(cursor);
        cursor += inputReqSize;
        std::memcpy(out.outputClusters, oldOut.outputClusters,
                    oldDef->io.numClustersOfInterest * 4);
        if (cluster2add)
            out.outputClusters[numClusters - 1] =
                oldOut.allOtherClusters;
        out.allOtherClusters = oldOut.allOtherClusters;
    }
    newDef->pipelineNodePrivateDataSize =
        oldDef->pipelineNodePrivateDataSize;
    newDef->editable = rxNODEDEFEDITABLE;
    newDef->InputPipesCnt = 0;
    if (oldDef->InputPipesCnt == 0 &&
        oldDef->editable != rxNODEDEFCONST)
        EngineAt<FreeFn>(0x250)(oldDef);
    node->nodeDef = newDef;
    return newDef;
}

uint32* RxPipelineNodeFindOutputByName(RxPipelineNode* node,
                                       const char* name) {
    if (!node || !name || !node->nodeDef)
        return nullptr;
    // Signed loop bound (TERAMATI).
    int32 numOutputs =
        static_cast<int32>(node->nodeDef->io.numOutputs);
    for (int32 i = 0; i < numOutputs; i++) {
        if (EngineAt<StrcmpFn>(0x210)(
                node->nodeDef->io.outputs[i].name, name) == 0)
            return &node->outputs[i];
    }
    return nullptr;
}

uint32* RxPipelineNodeFindOutputByIndex(RxPipelineNode* node,
                                        uint32 index) {
    if (!node)
        return nullptr;
    if (!node->nodeDef)
        return nullptr;
    if (node->numOutputs <= index)
        return nullptr;
    return &node->outputs[index];
}

RxPipelineNode* RxPipelineNodeFindInput(RxPipelineNode* node) {
    if (node && node->nodeDef)
        return node;
    return nullptr;
}

RxPipeline* RxPipelineNodeRequestCluster(
    RxPipeline* pipeline, RxPipelineNode* node,
    RxClusterDefinition* cluster) {
    if (!pipeline || !node || !pipeline->locked || !cluster ||
        !node->nodeDef)
        return nullptr;
    RxNodeDefinition* nodeDef = node->nodeDef;
    for (uint32 i = 0; i < nodeDef->io.numClustersOfInterest;
         i++) {
        if (nodeDef->io.clustersOfInterest[i].clusterDef ==
            cluster)
            return nullptr;
    }
    RxNodeDefinition* newDef = _NodeClone(node, cluster);
    if (!newDef)
        return nullptr;
    newDef->io.inputRequirements
        [newDef->io.numClustersOfInterest - 1] =
        rxCLREQ_OPTIONAL;
    return pipeline;
}

RxPipeline* RxPipelineNodeReplaceCluster(
    RxPipeline* pipeline, RxPipelineNode* node,
    RxClusterDefinition* oldCluster,
    RxClusterDefinition* newCluster) {
    if (!pipeline || !node || !pipeline->locked ||
        !newCluster || !oldCluster || !node->nodeDef)
        return nullptr;
    RxNodeDefinition* nodeDef = node->nodeDef;
    uint32 i = 0;
    for (; i < nodeDef->io.numClustersOfInterest; i++) {
        if (nodeDef->io.clustersOfInterest[i].clusterDef ==
            oldCluster)
            break;
    }
    if (i == nodeDef->io.numClustersOfInterest)
        return nullptr;
    RxNodeDefinition* newDef = _NodeClone(node, nullptr);
    if (!newDef)
        return nullptr;
    newDef->io.clustersOfInterest[i].clusterDef = newCluster;
    return pipeline;
}

void* RxPipelineNodeCreateInitData(RxPipelineNode* node,
                                   uint32 size) {
    // No null check on node (TERAMATI).
    if (node->initializationData) {
        EngineAt<FreeFn>(0x250)(node->initializationData);
        node->initializationData = nullptr;
        node->initializationDataSize = 0;
    }
    void* data = EngineAt<MallocFn>(0x248)(size);
    node->initializationData = data;
    if (!data) {
        SetErrorArg(static_cast<int32>(0x80000013), size);
        return nullptr;
    }
    node->initializationDataSize = size;
    return data;
}

void* RxPipelineNodeGetInitData(RxPipelineNode* node) {
    return node->initializationData;
}

RxPipeline* RxLockedPipeUnlock(RxPipeline* pipeline) {
    if (!pipeline) {
        SetError(static_cast<int32>(0x80000016));
        return nullptr;
    }
    if (!pipeline->locked) {
        SetError(0x34);
        return nullptr;
    }
    if (pipeline->numNodes == 0) {
        pipeline->locked = 0;
        return pipeline;
    }
    if (pipeline->entryPoint >= pipeline->numNodes ||
        !pipeline->nodes[pipeline->entryPoint].nodeDef) {
        SetError(0x24);
        return nullptr;
    }
    uint32 numNodes = pipeline->numNodes;
    uint32 numUnique = PipelineCalcNumUniqueClusters(pipeline);
    uint32 maxNodes = MaxNodes();
    // SuperBlock size estimate (TERAMATI arithmetic, uint32
    // wraparound preserved).
    uint32 size = numNodes * 0x50 +
                  numNodes * pipeline->nodes[0].numOutputs * 4 +
                  (numNodes << 5) + (maxNodes << 4);
    uint32 extra = (numNodes * numUnique << 3) +
                   (numUnique << 5) +
                   ((numNodes * (numUnique + 1)) << 2);
    for (uint32 i = 0; i < numNodes; i++) {
        RxNodeDefinition* nodeDef = pipeline->nodes[i].nodeDef;
        extra += nodeDef->pipelineNodePrivateDataSize +
                 nodeDef->io.numClustersOfInterest * 4;
    }
    if (numUnique)
        extra += numUnique * 0x30 + 0x28;
    size += extra + numNodes * numUnique * 0x58;
    if (size < maxNodes * 0xE0)
        size = maxNodes * 0xE0;
    if (size > pipeline->superBlockSize &&
        !ReallocAndFixupSuperBlock(pipeline, size))
        return nullptr;

    gMemoryLimits.stalacMite = nullptr;
    gMemoryLimits.stalacTite =
        static_cast<char*>(pipeline->superBlock) + size;
    tagTopSortData data{pipeline, 0, 0};
    for (uint32 i = 0; i < numNodes; i++) {
        if (pipeline->nodes[i].nodeDef) {
            pipeline->nodes[i].topSortData->numInsVisited = 0;
            pipeline->nodes[i].topSortData->numIns = 0;
        }
    }
    for (uint32 i = 0; i < numNodes; i++) {
        RxPipelineNode& node = pipeline->nodes[i];
        if (!node.nodeDef)
            continue;
        for (uint32 j = 0; j < node.numOutputs; j++) {
            if (node.outputs[j] != ~0u)
                pipeline->nodes[node.outputs[j]]
                    .topSortData->numIns++;
        }
    }
    if (pipeline->nodes[pipeline->entryPoint]
            .topSortData->numIns != 0) {
        SetError(0x24);
        return nullptr;
    }
    for (uint32 i = 0; i < numNodes; i++) {
        if (i != pipeline->entryPoint &&
            pipeline->nodes[i].topSortData->numIns == 0) {
            SetError(0x22);
            return nullptr;
        }
    }
    PipelineTopSort(&data, pipeline->entryPoint);
    for (uint32 i = 0; i < numNodes; i++) {
        RxPipelineNodeTopSortData* topSort =
            pipeline->nodes[i].topSortData;
        if (topSort->numIns != topSort->numInsVisited) {
            SetError(0x1C);
            return nullptr;
        }
    }
    pipeline->entryPoint = 0;

    // Compact topSortData contents to the end of the block
    // (read from the slots, not via the node pointers).
    char* topSortBase = reinterpret_cast<char*>(pipeline->nodes) +
                        maxNodes * 0x50 + maxNodes * 0x80;
    char* dest = static_cast<char*>(pipeline->superBlock) +
                 size - 0x10;
    for (uint32 i = numNodes; i-- > 0;) {
        std::memcpy(dest, topSortBase + i * 0x10, 0x10);
        pipeline->nodes[i].topSortData =
            reinterpret_cast<RxPipelineNodeTopSortData*>(dest);
        dest -= 0x10;
    }
    // Compact the used outputs after the node array.
    char* outputsBase = reinterpret_cast<char*>(pipeline->nodes) +
                        maxNodes * 0x50;
    uint32* outputsDest = reinterpret_cast<uint32*>(
        reinterpret_cast<char*>(pipeline->nodes) +
        numNodes * 0x50);
    uint32 totalOutputs = 0;
    for (uint32 i = 0; i < numNodes; i++) {
        RxPipelineNode& node = pipeline->nodes[i];
        if (node.numOutputs) {
            std::memcpy(outputsDest, outputsBase + i * 0x80,
                        node.numOutputs * 4);
            node.outputs = outputsDest;
            outputsDest += node.numOutputs;
        } else {
            node.outputs = nullptr;
        }
        totalOutputs += node.numOutputs;
    }
    gMemoryLimits.stalacMite =
        outputsBase + numNodes * 0x80 + totalOutputs * 4;
    gMemoryLimits.stalacTite = topSortBase - 0x10;

    if (_rxChaseDependencies(pipeline))
        return nullptr;
    uint32 usedSize = static_cast<uint32>(
        static_cast<char*>(gMemoryLimits.stalacMite) -
        static_cast<char*>(pipeline->superBlock));
    if (!ReallocAndFixupSuperBlock(pipeline, usedSize)) {
        RestoreSlots(pipeline);
        return nullptr;
    }
    for (uint32 i = 0; i < numNodes; i++)
        pipeline->nodes[i].topSortData = nullptr;

    // Init in reverse node order, then configure in reverse;
    // on failure unwind the already-initialised tail.
    uint32 unwindStart = numNodes;
    bool failed = false;
    for (uint32 i = numNodes; i-- > 0 && !failed;) {
        RxNodeDefinition* nodeDef = pipeline->nodes[i].nodeDef;
        int32 oldCount = nodeDef->InputPipesCnt;
        nodeDef->InputPipesCnt = oldCount + 1;
        if (oldCount == 0 && nodeDef->nodeMethods.nodeInit &&
            !nodeDef->nodeMethods.nodeInit(nodeDef)) {
            unwindStart = i + 1;
            failed = true;
        } else if (nodeDef->nodeMethods.pipelineNodeInit &&
                   !nodeDef->nodeMethods.pipelineNodeInit(
                       &pipeline->nodes[i])) {
            if (--nodeDef->InputPipesCnt == 0 &&
                nodeDef->nodeMethods.nodeTerm)
                nodeDef->nodeMethods.nodeTerm(nodeDef);
            unwindStart = i + 1;
            failed = true;
        }
    }
    if (!failed) {
        for (uint32 i = numNodes; i-- > 0;) {
            RxNodeDefinition* nodeDef =
                pipeline->nodes[i].nodeDef;
            if (nodeDef->nodeMethods.pipelineNodeConfig &&
                !nodeDef->nodeMethods.pipelineNodeConfig(
                    &pipeline->nodes[i], pipeline)) {
                unwindStart = 0;
                failed = true;
                break;
            }
        }
    }
    if (failed) {
        for (uint32 i = unwindStart; i < numNodes; i++) {
            RxNodeDefinition* nodeDef =
                pipeline->nodes[i].nodeDef;
            if (nodeDef->nodeMethods.pipelineNodeTerm)
                nodeDef->nodeMethods.pipelineNodeTerm(
                    &pipeline->nodes[i]);
            if (--nodeDef->InputPipesCnt == 0 &&
                nodeDef->nodeMethods.nodeTerm)
                nodeDef->nodeMethods.nodeTerm(nodeDef);
        }
        RestoreSlots(pipeline);
        return nullptr;
    }
    pipeline->locked = 0;
    return pipeline;
}

static RwBool ReallocAndFixupSuperBlock(RxPipeline* pipeline,
                                        uint32 size) {
    void* oldBlock = pipeline->superBlock;
    void* newBlock =
        EngineAt<ReallocFn>(0x258)(oldBlock, size);
    if (!newBlock) {
        SetErrorArg(static_cast<int32>(0x80000013), size);
        return 0;
    }
    // Pointer delta truncated to 32 bits (TERAMATI).
    std::intptr_t delta = static_cast<int32>(
        static_cast<char*>(newBlock) -
        static_cast<char*>(oldBlock));
    pipeline->superBlock = newBlock;
    pipeline->superBlockSize = size;
    pipeline->nodes =
        reinterpret_cast<RxPipelineNode*>(newBlock);
    if (pipeline->embeddedPacket)
        pipeline->embeddedPacket =
            reinterpret_cast<RxPacket*>(
                reinterpret_cast<char*>(
                    pipeline->embeddedPacket) +
                delta);
    if (pipeline->inputRequirements)
        pipeline->inputRequirements =
            reinterpret_cast<RxPipelineRequiresCluster*>(
                reinterpret_cast<char*>(
                    pipeline->inputRequirements) +
                delta);
    for (uint32 i = 0; i < pipeline->numNodes; i++) {
        RxPipelineNode& node = pipeline->nodes[i];
        auto fix = [delta](auto*& ptr) {
            if (ptr)
                ptr = reinterpret_cast<std::decay_t<
                    decltype(ptr)>>(
                    reinterpret_cast<char*>(ptr) + delta);
        };
        fix(node.outputs);
        fix(node.slotClusterRefs);
        fix(node.slotsContinue);
        fix(node.privateData);
        fix(node.inputToClusterSlot);
        fix(node.topSortData);
    }
    return 1;
}

RxPipeline* RxPipelineLock(RxPipeline* pipeline) {
    // No null check on pipeline (TERAMATI).
    if (pipeline->locked)
        return pipeline;
    uint32 size = MaxNodes() * 0xE0;
    if (pipeline->nodes) {
        if (size > pipeline->superBlockSize &&
            !ReallocAndFixupSuperBlock(pipeline, size))
            return nullptr;
        RestoreSlots(pipeline);
    } else {
        void* block = EngineAt<MallocFn>(0x248)(size);
        pipeline->superBlock = block;
        if (!block) {
            SetErrorArg(static_cast<int32>(0x80000013), size);
            return nullptr;
        }
        pipeline->superBlockSize = size;
        pipeline->nodes =
            reinterpret_cast<RxPipelineNode*>(block);
    }
    pipeline->locked = 1;
    if (pipeline->nodes) {
        for (uint32 i = 0; i < pipeline->numNodes; i++) {
            RxPipelineNode& node = pipeline->nodes[i];
            RxNodeDefinition* nodeDef = node.nodeDef;
            if (nodeDef->nodeMethods.pipelineNodeTerm)
                nodeDef->nodeMethods.pipelineNodeTerm(&node);
            if (--nodeDef->InputPipesCnt == 0 &&
                nodeDef->nodeMethods.nodeTerm)
                nodeDef->nodeMethods.nodeTerm(nodeDef);
            node.slotClusterRefs = nullptr;
        }
    }
    return pipeline;
}

RxPipeline* RxPipelineClone(RxPipeline* pipeline) {
    if (!pipeline || pipeline->locked)
        return nullptr;
    RxPipeline* clone = RxPipelineCreate();
    if (!clone)
        return nullptr;
    clone->pluginId = pipeline->pluginId;
    clone->pluginData = pipeline->pluginData;
    if (pipeline->numNodes == 0)
        return clone;
    if (!RxPipelineLock(clone)) {
        _rxPipelineDestroy(clone);
        return nullptr;
    }
    if (clone != pipeline) {
        for (uint32 i = pipeline->numNodes; i-- > 0;) {
            RxPipelineNode& dst = clone->nodes[i];
            const RxPipelineNode& src = pipeline->nodes[i];
            std::memcpy(&dst, &src, sizeof(RxPipelineNode));
            dst.slotClusterRefs = nullptr;
            dst.slotsContinue = nullptr;
            dst.privateData = nullptr;
            dst.inputToClusterSlot = nullptr;
            if (src.initializationDataSize) {
                void* data = EngineAt<MallocFn>(0x248)(
                    src.initializationDataSize);
                dst.initializationData = data;
                if (!data) {
                    SetErrorArg(
                        static_cast<int32>(0x80000013),
                        src.initializationDataSize);
                    _rxPipelineDestroy(clone);
                    return nullptr;
                }
                std::memcpy(data, src.initializationData,
                            src.initializationDataSize);
            }
            // Size 0: the source pointer is shared (quirk).
        }
        clone->numNodes = pipeline->numNodes;
    }
    for (uint32 i = pipeline->numNodes; i-- > 0;) {
        clone->nodes[i].outputs = OutputsSlot(clone, i);
        if (pipeline->nodes[i].outputs)
            std::memcpy(clone->nodes[i].outputs,
                        pipeline->nodes[i].outputs, 0x80);
    }
    for (uint32 i = 0; i < pipeline->numNodes; i++) {
        RxPipelineNodeTopSortData* slot = TopSortSlot(clone, i);
        slot->numIns = 0;
        slot->numInsVisited = 0;
        slot->req = nullptr;
        clone->nodes[i].topSortData = slot;
    }
    if (!RxLockedPipeUnlock(clone)) {
        _rxPipelineDestroy(clone);
        return nullptr;
    }
    return clone;
}

RxPipelineNode* RxPipelineFindNodeByName(
    RxPipeline* pipeline, const char* name,
    RxPipelineNode* startNode, int32* index) {
    RxPipelineNode* result = nullptr;
    if (pipeline && name && pipeline->numNodes) {
        RxPipelineNode* node = pipeline->nodes;
        int32 remaining;
        bool found = true;
        if (startNode) {
            remaining =
                static_cast<int32>(pipeline->numNodes) - 1;
            while (node != startNode) {
                node++;
                if (remaining == 0) {
                    found = false;
                    break;
                }
                remaining--;
            }
            node++; // search starts after startNode
        } else {
            remaining = static_cast<int32>(pipeline->numNodes);
        }
        if (found && remaining >= 1) {
            // *index receives the countdown, not the node
            // index (quirk, TERAMATI).
            for (int32 count = remaining; count > 0;
                 count--, node++) {
                if (node->nodeDef &&
                    EngineAt<StrcmpFn>(0x210)(
                        node->nodeDef->name, name) == 0) {
                    if (index)
                        *index = count;
                    return node;
                }
            }
        }
    }
    if (index)
        *index = -1;
    return result;
}

RxPipelineNode* RxPipelineFindNodeByIndex(RxPipeline* pipeline,
                                          uint32 index) {
    if (!pipeline)
        return nullptr;
    if (pipeline->numNodes <= index)
        return nullptr;
    return &pipeline->nodes[index];
}

RxPipeline* RxLockedPipeAddFragment(RxPipeline* pipeline,
                                    uint32* nodeIndex,
                                    RxNodeDefinition* first,
                                    ...) {
    if (!pipeline) {
        SetError(static_cast<int32>(0x80000016));
        return nullptr;
    }
    if (!pipeline->locked) {
        SetError(0x34);
        return nullptr;
    }
    if (!first)
        return nullptr;
    int32 count = 0;
    {
        va_list ap;
        va_start(ap, first);
        RxNodeDefinition* def = first;
        while (def) {
            count++;
            def = va_arg(ap, RxNodeDefinition*);
        }
        va_end(ap);
    }
    uint32 oldNumNodes = pipeline->numNodes;
    if (oldNumNodes + static_cast<uint32>(count) > MaxNodes()) {
        SetError(0x2A);
        return nullptr;
    }
    RxPipelineNode* prevNode = nullptr;
    int32 created = 0;
    {
        va_list ap;
        va_start(ap, first);
        RxNodeDefinition* def = first;
        while (def) {
            RxPipelineNode* node =
                &pipeline->nodes[oldNumNodes + created];
            if (!_NodeCreate(pipeline, node, def))
                break;
            if (prevNode) {
                uint32* output =
                    (prevNode->nodeDef && prevNode->numOutputs)
                        ? prevNode->outputs
                        : nullptr;
                if (!RxLockedPipeAddPath(
                        pipeline, output,
                        RxPipelineNodeFindInput(node))) {
                    PipelineNodeDestroy(node, pipeline);
                    va_end(ap);
                    goto fail;
                }
            }
            prevNode = node;
            created++;
            def = va_arg(ap, RxNodeDefinition*);
        }
        va_end(ap);
    }
    if (created == count) {
        if (nodeIndex)
            *nodeIndex = oldNumNodes;
        return pipeline;
    }
fail:
    while (created > 0) {
        created--;
        PipelineNodeDestroy(
            &pipeline->nodes[oldNumNodes + created], pipeline);
    }
    return nullptr;
}

static RwBool _NodeCreate(RxPipeline* pipeline,
                          RxPipelineNode* node,
                          RxNodeDefinition* nodeDef) {
    // nodeDef dereferenced before any check (TERAMATI).
    uint32 numOutputs = nodeDef->io.numOutputs;
    std::memset(node, 0, sizeof(RxPipelineNode));
    RwBool result = 1;
    if (numOutputs >= 0x21) {
        SetError(0x29);
        result = 0;
    }
    if (nodeDef->io.numClustersOfInterest >= 0x21) {
        SetError(0x28);
        result = 0;
    }
    // Compares numOutputs (not numNodes) to the cap (quirk).
    if (numOutputs >= MaxNodes()) {
        SetError(0x2A);
        return 0;
    }
    if (!result)
        return 0;
    node->numOutputs = numOutputs;
    node->outputs = OutputsSlot(pipeline, pipeline->numNodes);
    for (uint32 i = 0; i < numOutputs; i++)
        node->outputs[i] = ~0u;
    RxPipelineNodeTopSortData* slot =
        TopSortSlot(pipeline, pipeline->numNodes);
    slot->numIns = 0;
    slot->numInsVisited = 0;
    slot->req = nullptr;
    node->topSortData = slot;
    node->initializationData = nullptr;
    node->initializationDataSize = 0;
    node->nodeDef = nodeDef;
    pipeline->numNodes++;
    return 1;
}

RxPipeline* RxLockedPipeAddPath(RxPipeline* pipeline,
                                uint32* output,
                                RxPipelineNode* node) {
    if (!pipeline || !output || !pipeline->locked || !node ||
        *output != ~0u || !node->nodeDef)
        return nullptr;
    uint32 index;
    if (!NodeIndex(pipeline, node, &index))
        return nullptr;
    *output = index;
    return pipeline;
}

RxPipeline* RxLockedPipeReplaceNode(RxPipeline* pipeline,
                                    RxPipelineNode* node,
                                    RxNodeDefinition* nodeDef) {
    if (!pipeline || !node || !pipeline->locked || !nodeDef ||
        !node->nodeDef)
        return nullptr;
    RxPipelineNode* newNode =
        &pipeline->nodes[pipeline->numNodes];
    if (!_NodeCreate(pipeline, newNode, nodeDef))
        return nullptr;
    uint32 minOutputs = newNode->numOutputs < node->numOutputs
                            ? newNode->numOutputs
                            : node->numOutputs;
    if (minOutputs)
        std::memcpy(newNode->outputs, node->outputs,
                    minOutputs * 4);
    if (newNode->numOutputs > minOutputs)
        // Writes past the OLD node's count (quirk).
        std::memset(node->outputs + minOutputs, 0xFF,
                    (newNode->numOutputs - minOutputs) * 4);
    uint32 oldIndex = static_cast<uint32>(
        (reinterpret_cast<char*>(node) -
         reinterpret_cast<char*>(pipeline->nodes)) /
        0x50);
    uint32 newIndex = static_cast<uint32>(
        (reinterpret_cast<char*>(newNode) -
         reinterpret_cast<char*>(pipeline->nodes)) /
        0x50);
    for (uint32 i = 0; i < pipeline->numNodes; i++) {
        RxPipelineNode& each = pipeline->nodes[i];
        for (uint32 j = 0; j < each.numOutputs; j++) {
            if (each.outputs[j] == oldIndex)
                each.outputs[j] = newIndex;
        }
    }
    PipelineNodeDestroy(node, pipeline);
    return pipeline;
}

RxPipeline* RxLockedPipeDeleteNode(RxPipeline* pipeline,
                                   RxPipelineNode* node) {
    if (!pipeline || !node || !pipeline->locked ||
        !node->nodeDef)
        return nullptr;
    PipelineNodeDestroy(node, pipeline);
    return pipeline;
}

RxPipeline* RxLockedPipeSetEntryPoint(RxPipeline* pipeline,
                                      RxPipelineNode* node) {
    if (!pipeline || !node || !pipeline->locked ||
        !node->nodeDef)
        return nullptr;
    uint32 index;
    if (!NodeIndex(pipeline, node, &index))
        return nullptr;
    pipeline->entryPoint = index;
    return pipeline;
}

RxPipelineNode* RxLockedPipeGetEntryPoint(
    RxPipeline* pipeline) {
    if (!pipeline)
        return nullptr;
    if (!pipeline->locked)
        return nullptr;
    if (pipeline->entryPoint == ~0u)
        return nullptr;
    if (pipeline->numNodes <= pipeline->entryPoint)
        return nullptr;
    return &pipeline->nodes[pipeline->entryPoint];
}

RxPipeline* RxLockedPipeDeletePath(RxPipeline* pipeline,
                                   uint32* output,
                                   RxPipelineNode* node) {
    if (!pipeline || !node || !output || !pipeline->locked)
        return nullptr;
    // No bounds check on *output (TERAMATI).
    if (&pipeline->nodes[*output] != node)
        return nullptr;
    *output = ~0u;
    return pipeline;
}

RxPipeline* RxPipelineInsertDebugNode(
    RxPipeline* pipeline, RxPipelineNode* before,
    RxPipelineNode* after, RxNodeDefinition* debugNodeDef) {
    if (!pipeline)
        return nullptr;
    if ((!before && !after) || !debugNodeDef)
        return nullptr;
    uint32 nodeIndex = ~0u;
    uint32 afterIndex;
    if (before) {
        uint32 beforeIndex;
        if (!NodeIndex(pipeline, before, &beforeIndex))
            return nullptr;
        if (after) {
            if (!NodeIndex(pipeline, after, &afterIndex))
                return nullptr;
        } else {
            if (before->numOutputs != 0)
                return nullptr;
            afterIndex = ~0u;
        }
    } else {
        if (pipeline->nodes != after)
            return nullptr;
        if (!NodeIndex(pipeline, after, &afterIndex))
            return nullptr;
    }
    uint32 outputNum = ~0u;
    if (before && after) {
        if (before->numOutputs == 0)
            return nullptr;
        for (uint32 i = 0; i < before->numOutputs; i++) {
            if (before->outputs[i] == afterIndex) {
                outputNum = i;
                break;
            }
        }
        if (outputNum == ~0u)
            return nullptr;
    }
    // Collect the unique clusterDefs of before/after.
    uint64 allocSize =
        static_cast<uint64>(pipeline->packetNumClusterSlots) *
        2 * sizeof(RxClusterDefinition*);
    RxClusterDefinition** clusterDefs =
        static_cast<RxClusterDefinition**>(
            EngineAt<MallocFn>(0x248)(allocSize));
    if (!clusterDefs) {
        SetErrorArg(static_cast<int32>(0x80000013), allocSize);
        return nullptr;
    }
    uint32 numClusterDefs = 0;
    RxPipelineNode* ends[2] = {before, after};
    for (RxPipelineNode* end : ends) {
        if (!end)
            continue;
        for (uint32 i = 0; i < pipeline->packetNumClusterSlots;
             i++) {
            RxPipelineCluster* entry = end->slotClusterRefs[i];
            if (!entry)
                continue;
            RxClusterDefinition* clusterDef = entry->clusterRef;
            uint32 j = 0;
            while (j < numClusterDefs &&
                   clusterDefs[j] != clusterDef)
                j++;
            if (j == numClusterDefs)
                clusterDefs[numClusterDefs++] = clusterDef;
        }
    }
    if (!RxPipelineLock(pipeline))
        return nullptr; // clusterDefs leaked (quirk)
    RxPipeline* result = RxLockedPipeAddFragment(
        pipeline, &nodeIndex, debugNodeDef, nullptr);
    // Result dereferenced unchecked (quirk).
    RxPipelineNode* debugNode = &result->nodes[nodeIndex];
    for (uint32 i = 0; i < numClusterDefs; i++)
        RxPipelineNodeRequestCluster(result, debugNode,
                                     clusterDefs[i]);
    if (before) {
        RxLockedPipeDeletePath(
            result,
            RxPipelineNodeFindOutputByIndex(before, outputNum),
            after);
        RxLockedPipeAddPath(
            result,
            RxPipelineNodeFindOutputByIndex(before, outputNum),
            debugNode);
    }
    if (after) {
        RxLockedPipeAddPath(
            result,
            RxPipelineNodeFindOutputByIndex(debugNode, 0),
            after);
    }
    RxPipeline* unlocked = RxLockedPipeUnlock(result);
    if (!unlocked)
        _rxPipelineDestroy(result);
    EngineAt<FreeFn>(0x250)(clusterDefs);
    return unlocked;
}

static void PipelineTopSort(tagTopSortData* data,
                            uint32 nodeIndex) {
    RxPipeline* pipeline = data->pipeline;
    uint32 slot = data->nodesArraySlot;
    if (slot != nodeIndex) {
        RxPipelineNode& slotNode = pipeline->nodes[slot];
        RxPipelineNode& node = pipeline->nodes[nodeIndex];
        // Swap contents, then pointers, then the node
        // structs: outputs/topSortData storage stays with
        // the slot, node contents move (TERAMATI).
        uint32 outputsTmp[0x20];
        std::memcpy(outputsTmp, slotNode.outputs, 0x80);
        std::memcpy(slotNode.outputs, node.outputs, 0x80);
        std::memcpy(node.outputs, outputsTmp, 0x80);
        uint32* outputsPtr = slotNode.outputs;
        slotNode.outputs = node.outputs;
        node.outputs = outputsPtr;
        RxPipelineNodeTopSortData topSortTmp;
        std::memcpy(&topSortTmp, slotNode.topSortData, 0x10);
        std::memcpy(slotNode.topSortData, node.topSortData,
                    0x10);
        std::memcpy(node.topSortData, &topSortTmp, 0x10);
        RxPipelineNodeTopSortData* topSortPtr =
            slotNode.topSortData;
        slotNode.topSortData = node.topSortData;
        node.topSortData = topSortPtr;
        RxPipelineNode nodeTmp;
        std::memcpy(&nodeTmp, &slotNode, sizeof(RxPipelineNode));
        std::memcpy(&slotNode, &node, sizeof(RxPipelineNode));
        std::memcpy(&node, &nodeTmp, sizeof(RxPipelineNode));
        for (uint32 i = 0; i < pipeline->numNodes; i++) {
            RxPipelineNode& each = pipeline->nodes[i];
            for (uint32 j = 0; j < each.numOutputs; j++) {
                if (each.outputs[j] == slot)
                    each.outputs[j] = nodeIndex;
                else if (each.outputs[j] == nodeIndex)
                    each.outputs[j] = slot;
            }
        }
    }
    data->nodesArraySlot = slot + 1;
    RxPipelineNode& node = pipeline->nodes[slot];
    for (uint32 i = 0; i < node.numOutputs; i++) {
        uint32 target = node.outputs[i];
        if (target == ~0u)
            continue;
        RxPipelineNodeTopSortData* topSort =
            pipeline->nodes[target].topSortData;
        topSort->numInsVisited++;
        if (topSort->numIns == topSort->numInsVisited)
            PipelineTopSort(data, target);
    }
}
