#include "P2AltModel.h"

// P2AltModel.cpp — see P2AltModel.h. Reversed from the
// arm64 disassembly/DWARF of the locked target; status
// reversed, not verified. RxHeapFree (p2heap.cpp,
// 0x27B4E0) is declared here as in P2Core.cpp rather than
// including P2Heap.h, whose RxHeap copy would collide
// with P2Core.h's; _rxHeapGlobal comes from P2Core.h.

void RxHeapFree(RxHeap* heap, void* mem);

namespace {

// Partial cluster clear shared by _rxPacketDestroy and
// _rxEmbeddedPacketBetweenNodes (inlined in both,
// TERAMATI): only clusters with a clusterRef are touched,
// data is heap-freed only when non-null and not external
// (flag bit 1), and currentData/attributes are left stale.
void DestroyCluster(RxCluster* cl) {
    if (!cl->clusterRef)
        return;
    if (cl->data && !(cl->flags & 2))
        RxHeapFree(_rxHeapGlobal, cl->data);
    cl->flags = 0;
    cl->stride = 0;
    cl->data = nullptr;
    cl->numAlloced = 0;
    cl->numUsed = 0;
    cl->clusterRef = nullptr;
}

// p2altmdl.cpp:100 static, inlined into
// _rxEmbeddedPacketBetweenPipelines (DWARF name/params
// TERAMATI). Moves each required cluster from oldPacket
// into packet's slotIndex slot; see P2AltModel.h.
void rxPacketCrossPipelineAlignClusters(
    RxPacket* packet, RxPipeline* toPipeline,
    RxPacket* oldPacket) {
    for (uint32 i = 0; i < toPipeline->numInputRequirements;
         i++) {
        RxPipelineRequiresCluster* reqdCluster =
            &toPipeline->inputRequirements[i];
        uint32 j = 0;
        for (; j < oldPacket->numClusters; j++) {
            RxPipelineCluster* clusterRef =
                oldPacket->clusters[j].clusterRef;
            if (clusterRef &&
                clusterRef->clusterRef ==
                    reqdCluster->clusterDef)
                break;
        }
        if (j == oldPacket->numClusters)
            continue;
        RxCluster* oldCluster = &oldPacket->clusters[j];
        if (!oldCluster->data)
            continue;
        uint32 slotIndex = reqdCluster->slotIndex;
        packet->clusters[slotIndex] = *oldCluster;
        packet->clusters[slotIndex].clusterRef =
            toPipeline->nodes[0]
                .slotClusterRefs[slotIndex];
        oldCluster->data = nullptr;
    }
}

} // namespace

void _rxEmbeddedPacketBetweenPipelines(
    RxPipeline* fromPipeline, RxPipeline* toPipeline) {
    if (fromPipeline->embeddedPacketState < rxPKST_INUSE)
        return;
    RxPacket* oldPacket = fromPipeline->embeddedPacket;
    RxPacket* newPacket = toPipeline->embeddedPacket;
    rxPacketCrossPipelineAlignClusters(newPacket, toPipeline,
                                       oldPacket);
    _rxPacketDestroy(oldPacket);
    newPacket->slotClusterRefs =
        toPipeline->nodes[0].slotClusterRefs;
    newPacket->inputToClusterSlot =
        toPipeline->nodes[0].inputToClusterSlot;
    newPacket->slotsContinue =
        toPipeline->nodes[0].slotsContinue;
    toPipeline->embeddedPacketState = rxPKST_PENDING;
}

void _rxPacketDestroy(RxPacket* packet) {
    RxPipeline* pipeline = packet->pipeline;
    pipeline->embeddedPacketState = rxPKST_UNUSED;
    // Do-while exactly as the original: numClusters == 0
    // is not guarded and runs away (TERAMATI quirk).
    uint32 n = packet->numClusters;
    RxCluster* cl = packet->clusters;
    do {
        DestroyCluster(cl);
        cl++;
    } while (--n);
    packet->flags = 0;
}

RxPipelineNode* _rxEmbeddedPacketBetweenNodes(
    RxPipeline* pipeline, RxPipelineNode* nodeFrom,
    uint32 whichOutput) {
    uint32 outputIndex = nodeFrom->outputs[whichOutput];
    if (outputIndex == 0xFFFFFFFFu)
        return nullptr;
    RxPipelineNode* nodeTo = &pipeline->nodes[outputIndex];
    if (pipeline->embeddedPacketState < rxPKST_INUSE)
        return nodeTo;
    RxPacket* packet = pipeline->embeddedPacket;
    uint32 outputMask = 1u << whichOutput;
    if (!(packet->slotsContinue[0] & outputMask)) {
        // Descending sweep, do-while as the original:
        // numClusters == 0 underflows (TERAMATI quirk).
        uint32 n = packet->numClusters;
        do {
            if (!(packet->slotsContinue[n] & outputMask))
                DestroyCluster(&packet->clusters[n - 1]);
        } while (--n);
    }
    packet->inputToClusterSlot = nodeTo->inputToClusterSlot;
    packet->slotsContinue = nodeTo->slotsContinue;
    packet->slotClusterRefs = nodeTo->slotClusterRefs;
    pipeline->embeddedPacketState = rxPKST_PENDING;
    return nodeTo;
}
