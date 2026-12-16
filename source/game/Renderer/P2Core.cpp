#include "P2Core.h"

#include <cstring>

// P2Core.cpp — see P2Core.h. Reversed from the arm64
// disassembly/DWARF of the locked target; status reversed,
// not verified. External RenderWare calls below are not
// reversed yet (ledger: unmapped); signatures are
// TERAMATI from mangling/DWARF, return types INFERENSI
// where unused.

RxHeap* RxHeapCreate(uint32 size);
void RxHeapDestroy(RxHeap* heap);
void RxHeapFree(RxHeap* heap, void* mem);
void* RxHeapAlloc(RxHeap* heap, uint32 size);
void* RxHeapRealloc(RxHeap* heap, void* mem, uint32 newSize,
                    RwBool allowCopy);
void _rxHeapReset(RxHeap* heap);
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 heapSize,
    int32 numBlocksToPrealloc, RwFreeList* freeList);
void RwFreeListDestroy(RwFreeList* freeList);
void RxRenderStateVectorSetDefaultRenderStateVector(
    RxRenderStateVector* renderState);
void _rxPacketDestroy(RxPacket* packet);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

extern "C" {
RwBool RxPipelineInstanced;
RxHeap* _rxHeapGlobal;
int32 _rxHeapInitialSize = 4096;
int32 _rxPipelineMaxNodes = 64;
}

// TU statics (TERAMATI .data initial values).
static int32 _rxPipesFreeListBlockSize = 64;
static int32 _rxPipesFreeListPreallocBlocks = 1;
static RwFreeList _rxPipesFreeList;

namespace {

// RwGlobals function-pointer slots (DWARF offsets
// TERAMATI): memoryFuncs.rwfree +0x250, memoryAlloc
// +0x268, memoryFree +0x270.
using RwFreeFn = void (*)(void*);
using RwMemoryAllocFn = void* (*)(RwFreeList*);
using RwMemoryFreeFn = RwFreeList* (*)(RwFreeList*, void*);

template <typename T>
T& EngineAt(int32 offset) {
    return *reinterpret_cast<T*>(
        static_cast<char*>(RwEngineInstance) + offset);
}

rwPipeGlobals* PipeGlobals() {
    return reinterpret_cast<rwPipeGlobals*>(
        static_cast<char*>(RwEngineInstance) +
        _rxPipelineGlobalsOffset);
}

void RwFree(void* mem) {
    EngineAt<RwFreeFn>(0x250)(mem);
}

// Shared body of RxClusterSetData/SetExternalData; the
// only difference is the flag bits ORed in (1 vs 3).
RxCluster* ClusterSetData(RxCluster* cluster, void* data,
                          int32 stride, int32 numElements,
                          uint16 flagBits) {
    if (cluster->data && cluster->data != data &&
        !(cluster->flags & 2)) {
        RxHeapFree(_rxHeapGlobal, cluster->data);
        cluster->data = nullptr;
    }
    cluster->data = data;
    cluster->currentData = data;
    cluster->stride = static_cast<uint16>(stride);
    cluster->numAlloced = static_cast<uint32>(numElements);
    cluster->numUsed = static_cast<uint32>(numElements);
    cluster->flags = static_cast<uint16>(cluster->flags |
                                         flagBits);
    return cluster;
}

} // namespace

RwBool _rxPipelineClose() {
    if (RxPipelineInstanced) {
        RwFreeListDestroy(PipeGlobals()->pipesFreeList);
        PipeGlobals()->pipesFreeList = nullptr;
        RxHeapDestroy(_rxHeapGlobal);
        _rxHeapGlobal = nullptr;
        RxPipelineInstanced = 0;
    }
    return 1;
}

void RxPipelineSetFreeListCreateParams(
    int32 blockSize, int32 numBlocksToPrealloc) {
    _rxPipesFreeListBlockSize = blockSize;
    _rxPipesFreeListPreallocBlocks = numBlocksToPrealloc;
}

RwBool _rxPipelineOpen() {
    if (RxPipelineInstanced)
        return 0;
    _rxHeapGlobal = RxHeapCreate(
        static_cast<uint32>(_rxHeapInitialSize));
    if (!_rxHeapGlobal)
        return 0;
    PipeGlobals()->pipesFreeList =
        RwFreeListCreateAndPreallocateSpace(
            0x48, _rxPipesFreeListBlockSize, 4,
            _rxPipesFreeListPreallocBlocks,
            &_rxPipesFreeList);
    if (!PipeGlobals()->pipesFreeList) {
        RxHeapDestroy(_rxHeapGlobal);
        _rxHeapGlobal = nullptr;
        return 0;
    }
    PipeGlobals()->maxNodesPerPipe =
        static_cast<uint32>(_rxPipelineMaxNodes);
    RxRenderStateVectorSetDefaultRenderStateVector(
        &PipeGlobals()->defaultRenderState);
    PipeGlobals()->allPipelines.link.next = nullptr;
    PipeGlobals()->allPipelines.link.prev = nullptr;
    RxPipelineInstanced = 1;
    return 1;
}

RxPipelineNode* PipelineNodeDestroy(RxPipelineNode* node,
                                    RxPipeline* pipeline) {
    if (pipeline->locked) {
        if (node->initializationData) {
            RwFree(node->initializationData);
            node->initializationData = nullptr;
            node->initializationDataSize = 0;
        }
        RxNodeDefinition* nodeDef = node->nodeDef;
        if (nodeDef->InputPipesCnt == 0 &&
            nodeDef->editable != rxNODEDEFCONST) {
            RwFree(nodeDef);
            node->nodeDef = nullptr;
        }
        // Remove the node from the pipeline: shift the
        // nodes array and the two parallel regions after
        // it (0x80- and 0x10-byte entries per node slot,
        // INFERENSI superBlock storage), then fix output
        // indices. All bounds are unsigned (TERAMATI).
        uint32 index = static_cast<uint32>(
            node - pipeline->nodes);
        if (index < pipeline->numNodes - 1) {
            char* region80 =
                reinterpret_cast<char*>(pipeline->nodes) +
                PipeGlobals()->maxNodesPerPipe * 0x50;
            for (uint32 i = index;
                 i < pipeline->numNodes - 1; i++)
                std::memcpy(region80 + i * 0x80,
                            region80 + (i + 1) * 0x80,
                            0x80);
            char* region10 = region80 +
                PipeGlobals()->maxNodesPerPipe * 0x80;
            for (uint32 i = index;
                 i < pipeline->numNodes - 1; i++)
                std::memcpy(region10 + i * 0x10,
                            region10 + (i + 1) * 0x10,
                            0x10);
            for (uint32 i = index;
                 i < pipeline->numNodes - 1; i++) {
                RxPipelineNode* dst = &pipeline->nodes[i];
                std::memcpy(dst, &pipeline->nodes[i + 1],
                            sizeof(RxPipelineNode));
                dst->outputs = reinterpret_cast<uint32*>(
                    reinterpret_cast<char*>(dst->outputs) -
                    0x80);
                dst->topSortData =
                    reinterpret_cast<RxPipelineNodeTopSortData*>(
                        reinterpret_cast<char*>(
                            dst->topSortData) -
                        0x10);
            }
        }
        if (pipeline->numNodes != 1) {
            for (uint32 i = 0;
                 i < pipeline->numNodes - 1; i++) {
                RxPipelineNode* cur = &pipeline->nodes[i];
                for (uint32 j = 0; j < cur->numOutputs;
                     j++) {
                    uint32 out = cur->outputs[j];
                    if (out >= index)
                        cur->outputs[j] =
                            (out == index)
                                ? 0xFFFFFFFFu
                                : out - 1;
                }
            }
        }
    } else {
        RxNodeDefinition* nodeDef = node->nodeDef;
        if (nodeDef->nodeMethods.pipelineNodeTerm)
            nodeDef->nodeMethods.pipelineNodeTerm(node);
        nodeDef->InputPipesCnt--;
        if (nodeDef->InputPipesCnt == 0) {
            if (nodeDef->nodeMethods.nodeTerm)
                nodeDef->nodeMethods.nodeTerm(nodeDef);
            if (nodeDef->editable != rxNODEDEFCONST) {
                RwFree(nodeDef);
                node->nodeDef = nullptr;
            }
        }
        if (node->initializationData) {
            RwFree(node->initializationData);
            node->initializationData = nullptr;
            node->initializationDataSize = 0;
        }
        std::memset(node, 0, sizeof(RxPipelineNode));
    }
    pipeline->numNodes--;
    return node;
}

RxHeap* RxHeapGetGlobalHeap() {
    return _rxHeapGlobal;
}

RxPacket* RxPacketCreate(RxPipelineNode* self) {
    RxPipeline* pipeline = _rxExecCtxGlobal.pipeline;
    pipeline->embeddedPacketState = rxPKST_INUSE;
    RxPacket* createdPacket = pipeline->embeddedPacket;
    createdPacket->inputToClusterSlot =
        self->inputToClusterSlot;
    createdPacket->slotsContinue = self->slotsContinue;
    createdPacket->slotClusterRefs = self->slotClusterRefs;
    return createdPacket;
}

RxCluster* RxClusterSetStride(RxCluster* cluster,
                              int32 stride) {
    cluster->stride = static_cast<uint16>(stride);
    return cluster;
}

RxCluster* RxClusterSetExternalData(RxCluster* cluster,
                                    void* data, int32 stride,
                                    int32 numElements) {
    return ClusterSetData(cluster, data, stride,
                          numElements, 3);
}

RxCluster* RxClusterSetData(RxCluster* cluster, void* data,
                            int32 stride,
                            int32 numElements) {
    return ClusterSetData(cluster, data, stride,
                          numElements, 1);
}

RxCluster* RxClusterInitializeData(RxCluster* cluster,
                                   uint32 numElements,
                                   uint16 stride) {
    uint32 size = static_cast<uint32>(stride) * numElements;
    if (cluster->data && !(cluster->flags & 2))
        RxHeapFree(_rxHeapGlobal, cluster->data);
    void* allocResult = RxHeapAlloc(_rxHeapGlobal, size);
    cluster->data = allocResult;
    cluster->currentData = allocResult;
    cluster->numAlloced = numElements;
    cluster->numUsed = 0;
    cluster->stride = stride;
    cluster->flags = static_cast<uint16>(cluster->flags | 1);
    return cluster;
}

RxCluster* RxClusterResizeData(RxCluster* cluster,
                               uint32 numElements) {
    uint32 newSize =
        static_cast<uint32>(cluster->stride) * numElements;
    void* allocresult = RxHeapRealloc(
        _rxHeapGlobal, cluster->data, newSize, 1);
    cluster->data = allocresult;
    cluster->currentData = allocresult;
    cluster->flags = static_cast<uint16>(cluster->flags | 1);
    if (cluster->numUsed > numElements)
        cluster->numUsed = numElements;
    cluster->numAlloced = numElements;
    return cluster;
}

RxCluster* RxClusterDestroyData(RxCluster* cluster) {
    if (!(cluster->flags & 2))
        RxHeapFree(_rxHeapGlobal, cluster->data);
    cluster->data = nullptr;
    cluster->numAlloced = 0;
    cluster->numUsed = 0;
    cluster->flags = 0;
    return nullptr;
}

RxCluster* RxClusterLockWrite(RxPacket* packet,
                              uint32 clusterIndex,
                              RxPipelineNode* /*node*/) {
    uint32 slot = packet->inputToClusterSlot[clusterIndex];
    if (slot == 0xFFFFFFFFu)
        return nullptr;
    RxCluster* cluster = &packet->clusters[slot];
    if (!cluster->clusterRef) {
        cluster->clusterRef =
            packet->slotClusterRefs[slot];
        cluster->attributes =
            cluster->clusterRef->creationAttributes;
    }
    cluster->flags = static_cast<uint16>(cluster->flags | 8);
    if ((cluster->flags & 6) == 2) {
        // External data: copy into a fresh heap block.
        cluster->flags =
            static_cast<uint16>(cluster->flags & ~2u);
        void* oldData = cluster->data;
        uint32 numAlloced = cluster->numAlloced;
        uint32 numUsed = cluster->numUsed;
        uint16 stride = cluster->stride;
        cluster->data = nullptr;
        void* newData = RxHeapAlloc(
            _rxHeapGlobal, numAlloced * stride);
        cluster->data = newData;
        cluster->currentData = newData;
        cluster->numAlloced = numAlloced;
        cluster->numUsed = numUsed;
        cluster->flags =
            static_cast<uint16>(cluster->flags | 1);
        cluster->stride = stride;
        std::memcpy(newData, oldData, numUsed * stride);
    }
    cluster->currentData = cluster->data;
    return cluster;
}

void RxClusterUnlock(RxCluster* /*cluster*/) {
}

uint32 RxPipelineNodeSendConfigMsg(RxPipelineNode* dest,
                                   uint32 msg,
                                   uint32 intparam,
                                   void* ptrparam) {
    if (!dest)
        return 0xFFFFFFFFu;
    RxConfigMsgHandlerFn handler =
        dest->nodeDef->nodeMethods.configMsgHandler;
    if (!handler)
        return 0;
    return handler(dest, msg, intparam, ptrparam);
}

RxPipelineNode* RxPipelineNodeForAllConnectedOutputs(
    RxPipelineNode* node, RxPipeline* pipeline,
    RxPipelineNodeOutputCallBack callbackfn,
    void* callbackdata) {
    if (!node || !pipeline)
        return nullptr;
    if (pipeline->nodes > node)
        return nullptr;
    if (!callbackfn)
        return nullptr;
    if (pipeline->nodes + pipeline->numNodes <= node)
        return nullptr;
    for (uint32 i = 0; i < node->numOutputs; i++) {
        uint32 out = node->outputs[i];
        if (out < pipeline->numNodes &&
            !callbackfn(node, &pipeline->nodes[out],
                        callbackdata))
            break;
    }
    return node;
}

void _rwPipelineCheckForTramplingOfNodePrivateSpace(
    RxPipeline* /*pipeline*/) {
}

RxPipelineCluster* RxPipelineNodeGetPipelineCluster(
    RxPipelineNode* node, uint32 clustersOfInterestIndex) {
    if (!node)
        return nullptr;
    if (node->nodeDef->io.numClustersOfInterest <=
        clustersOfInterestIndex)
        return nullptr;
    uint32 slot =
        node->inputToClusterSlot[clustersOfInterestIndex];
    if (slot == 0xFFFFFFFFu)
        return nullptr;
    return node->slotClusterRefs[slot];
}

uint32 RxPipelineClusterGetCreationAttributes(
    RxPipelineCluster* cluster) {
    if (!cluster)
        return 0xFFFFFFFFu;
    return cluster->creationAttributes;
}

RxPipelineCluster* RxPipelineClusterSetCreationAttributes(
    RxPipelineCluster* cluster, uint32 creationAttributes) {
    if (cluster)
        cluster->creationAttributes = creationAttributes;
    return cluster;
}

uint32 RxClusterGetAttributes(RxCluster* cluster) {
    if (!cluster)
        return 0xFFFFFFFFu;
    return cluster->attributes;
}

RxCluster* RxClusterSetAttributes(RxCluster* cluster,
                                  uint32 attributes) {
    if (cluster)
        cluster->attributes = attributes;
    return cluster;
}

RxPipeline* RxPipelineExecute(RxPipeline* pipeline,
                              void* data, RwBool heapReset) {
    if (heapReset && _rxHeapGlobal->dirty)
        _rxHeapReset(_rxHeapGlobal);
    _rxExecCtxGlobal.valid = 1;
    _rxExecCtxGlobal.pipeline = pipeline;
    _rxExecCtxGlobal.param.dataParam = data;
    _rxExecCtxGlobal.param.heap = _rxHeapGlobal;
    RxPipelineNode* node = pipeline->nodes;
    pipeline->embeddedPacketState = rxPKST_PACKETLESS;
    if (!node->nodeDef->nodeMethods.nodeBody(
            node, &_rxExecCtxGlobal.param))
        _rxExecCtxGlobal.valid = 0;
    if (pipeline->embeddedPacketState >= rxPKST_INUSE) {
        pipeline->embeddedPacketState = rxPKST_INUSE;
        _rxPacketDestroy(pipeline->embeddedPacket);
    }
    RwBool valid = _rxExecCtxGlobal.valid;
    _rxExecCtxGlobal.pipeline = nullptr;
    _rxExecCtxGlobal.param.dataParam = nullptr;
    _rxExecCtxGlobal.param.heap = nullptr;
    return valid ? pipeline : nullptr;
}

RxPipeline* RxPipelineCreate() {
    RxPipeline* pipeline = static_cast<RxPipeline*>(
        EngineAt<RwMemoryAllocFn>(0x268)(
            PipeGlobals()->pipesFreeList));
    if (pipeline) {
        std::memset(pipeline, 0, sizeof(RxPipeline));
    } else {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(
            static_cast<int32>(0x80000013u),
            static_cast<int32>(sizeof(RxPipeline)));
        RwErrorSet(&error);
    }
    return pipeline;
}

void _rxPipelineDestroy(RxPipeline* Pipeline) {
    if (!Pipeline)
        return;
    uint32 numNodes = Pipeline->numNodes;
    if (numNodes) {
        RxPipelineNode* node = Pipeline->nodes;
        do {
            node = PipelineNodeDestroy(node, Pipeline) + 1;
        } while (--numNodes);
    }
    void* superBlock = Pipeline->superBlock;
    Pipeline->nodes = nullptr;
    if (superBlock) {
        RwFree(superBlock);
        Pipeline->superBlock = nullptr;
        Pipeline->superBlockSize = 0;
    }
    EngineAt<RwMemoryFreeFn>(0x270)(
        PipeGlobals()->pipesFreeList, Pipeline);
}
