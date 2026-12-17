// Host tests for P2AltModel (p2altmdl.cpp). No device, no
// game process. RxHeapFree (p2heap.cpp) is not linked
// here, so it gets a strong recording fake with the
// original mangled name; _rxHeapGlobal is defined here.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
// The numClusters == 0 runaway quirks are deliberately
// not exercised (they crash in the original too).
#undef NDEBUG
#include "../source/game/Renderer/P2AltModel.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static RxHeap g_heap;
RxHeap* _rxHeapGlobal = &g_heap;

static void* g_freed[16];
static int g_numFreed;
void RxHeapFree(RxHeap* heap, void* mem) {
    CHECK(heap == &g_heap);
    if (g_numFreed < 16)
        g_freed[g_numFreed++] = mem;
    std::free(mem);
}

// RxPacket with room for 4 clusters (clusters[1] tail).
struct Packet4 {
    RxPacket packet;
    RxCluster extra[3];
};

static RxCluster& Cl(Packet4& p, int i) {
    return i == 0 ? p.packet.clusters[0] : p.extra[i - 1];
}

static void InitCluster(RxCluster* cl,
                        RxPipelineCluster* ref, void* data,
                        uint16 flags) {
    std::memset(cl, 0, sizeof(*cl));
    cl->flags = flags;
    cl->stride = 12;
    cl->data = data;
    cl->currentData = data;
    cl->numAlloced = 7;
    cl->numUsed = 5;
    cl->clusterRef = ref;
    cl->attributes = 0xABCD;
}

int main() {
    RxClusterDefinition defA{}, defB{}, defC{}, defD{},
        defMissing{};
    RxPipelineCluster refA{&defA, 0, 0}, refB{&defB, 0, 0},
        refC{&defC, 0, 0}, refD{&defD, 0, 0};

    // ---- _rxPacketDestroy ----
    {
        RxPipeline pipeline{};
        pipeline.embeddedPacketState = rxPKST_PENDING;
        Packet4 p{};
        p.packet.pipeline = &pipeline;
        p.packet.flags = 9;
        p.packet.numClusters = 4;
        void* heapData = std::malloc(16);
        void* orphanData = std::malloc(16);
        int extData = 0;
        InitCluster(&Cl(p, 0), &refA, heapData, 1);
        InitCluster(&Cl(p, 1), nullptr,
                    orphanData, 1); // no clusterRef: untouched
        InitCluster(&Cl(p, 2), &refB, &extData,
                    3); // external: not freed, still cleared
        InitCluster(&Cl(p, 3), &refC, nullptr, 1);
        g_numFreed = 0;
        _rxPacketDestroy(&p.packet);
        CHECK(pipeline.embeddedPacketState == rxPKST_UNUSED);
        CHECK(p.packet.flags == 0);
        CHECK(p.packet.numClusters == 4); // untouched
        CHECK(g_numFreed == 1 && g_freed[0] == heapData);
        const RxCluster& c0 = Cl(p, 0);
        CHECK(c0.flags == 0 && c0.stride == 0);
        CHECK(c0.data == nullptr && c0.numAlloced == 0);
        CHECK(c0.numUsed == 0 && c0.clusterRef == nullptr);
        CHECK(c0.currentData == heapData); // stale, quirk
        CHECK(c0.attributes == 0xABCD);    // stale, quirk
        const RxCluster& c1 = Cl(p, 1);
        CHECK(c1.data == orphanData && c1.flags == 1);
        CHECK(c1.stride == 12 && c1.numUsed == 5);
        const RxCluster& c2 = Cl(p, 2);
        CHECK(c2.data == nullptr && c2.flags == 0);
        CHECK(c2.clusterRef == nullptr);
        CHECK(Cl(p, 3).clusterRef == nullptr);
        std::free(orphanData);
    }

    // ---- _rxEmbeddedPacketBetweenNodes ----
    {
        RxPipelineNode nodes[3]{};
        uint32 outs[2] = {2, 0xFFFFFFFFu};
        nodes[0].outputs = outs;
        uint32 toSlots[1] = {0};
        uint32 toContinue[1] = {0};
        RxPipelineCluster* toRefs[1] = {&refA};
        nodes[2].inputToClusterSlot = toSlots;
        nodes[2].slotsContinue = toContinue;
        nodes[2].slotClusterRefs = toRefs;
        RxPipeline pipeline{};
        pipeline.nodes = nodes;
        pipeline.numNodes = 3;
        Packet4 p{};
        pipeline.embeddedPacket = &p.packet;
        p.packet.numClusters = 3;
        uint32 cont[4] = {0, 2, 0, 0}; // mask 2: keep cl0
        p.packet.slotsContinue = cont;
        void* d0 = std::malloc(8);
        void* d1 = std::malloc(8);
        void* d2 = std::malloc(8);
        InitCluster(&Cl(p, 0), &refA, d0, 1);
        InitCluster(&Cl(p, 1), &refB, d1, 1);
        InitCluster(&Cl(p, 2), &refC, d2, 1);

        // output -1: nullptr, nothing touched
        pipeline.embeddedPacketState = rxPKST_INUSE;
        CHECK(_rxEmbeddedPacketBetweenNodes(&pipeline,
                                            &nodes[0], 1) ==
              nullptr);
        CHECK(pipeline.embeddedPacketState == rxPKST_INUSE);

        // state < INUSE: nodeTo returned, packet untouched
        pipeline.embeddedPacketState = rxPKST_UNUSED;
        CHECK(_rxEmbeddedPacketBetweenNodes(&pipeline,
                                            &nodes[0], 0) ==
              &nodes[2]);
        CHECK(p.packet.slotsContinue == cont);
        CHECK(Cl(p, 1).data == d1);

        // sweep: cl2 then cl1 destroyed (descending),
        // cl0 kept via slotsContinue[1] bit
        pipeline.embeddedPacketState = rxPKST_INUSE;
        g_numFreed = 0;
        // whichOutput 1 has output -1; use a second node
        // whose output 1 points at nodes[2]
        uint32 outs1[2] = {0, 2};
        nodes[1].outputs = outs1;
        CHECK(_rxEmbeddedPacketBetweenNodes(&pipeline,
                                            &nodes[1], 1) ==
              &nodes[2]);
        CHECK(g_numFreed == 2);
        CHECK(g_freed[0] == d2 && g_freed[1] == d1);
        CHECK(Cl(p, 0).data == d0);
        CHECK(Cl(p, 0).clusterRef == &refA);
        CHECK(Cl(p, 1).data == nullptr);
        CHECK(Cl(p, 2).clusterRef == nullptr);
        CHECK(p.packet.inputToClusterSlot == toSlots);
        CHECK(p.packet.slotsContinue == toContinue);
        CHECK(p.packet.slotClusterRefs == toRefs);
        CHECK(pipeline.embeddedPacketState == rxPKST_PENDING);
        std::free(d0);

        // slotsContinue[0] bit set: sweep skipped entirely
        pipeline.embeddedPacketState = rxPKST_INUSE;
        uint32 cont0[4] = {2, 0, 0, 0};
        p.packet.slotsContinue = cont0;
        void* d3 = std::malloc(8);
        InitCluster(&Cl(p, 1), &refB, d3, 1);
        g_numFreed = 0;
        CHECK(_rxEmbeddedPacketBetweenNodes(&pipeline,
                                            &nodes[1], 1) ==
              &nodes[2]);
        CHECK(g_numFreed == 0);
        CHECK(Cl(p, 1).data == d3);
        CHECK(p.packet.slotsContinue == toContinue);
        CHECK(pipeline.embeddedPacketState == rxPKST_PENDING);
        std::free(d3);
    }

    // ---- _rxEmbeddedPacketBetweenPipelines ----
    {
        RxPipeline from{}, to{};
        Packet4 oldP{}, newP{};
        from.embeddedPacket = &oldP.packet;
        to.embeddedPacket = &newP.packet;
        oldP.packet.pipeline = &from;
        oldP.packet.flags = 5;
        oldP.packet.numClusters = 4;
        void* dA = std::malloc(8);
        void* dB = std::malloc(8);
        void* dD = std::malloc(8);
        InitCluster(&Cl(oldP, 0), &refA, dA, 1);
        InitCluster(&Cl(oldP, 1), &refB, dB, 1);
        InitCluster(&Cl(oldP, 2), &refC, nullptr,
                    1);
        InitCluster(&Cl(oldP, 3), &refD, dD, 1);
        // new packet sentinels that must survive
        newP.packet.pipeline = &to;
        newP.packet.flags = 7;
        newP.packet.numClusters = 3;
        InitCluster(&Cl(newP, 1), &refD, nullptr,
                    0x77);
        RxPipelineNode toNodes[1]{};
        uint32 toSlots[3] = {0, 1, 2};
        uint32 toContinue[3] = {0, 0, 0};
        RxPipelineCluster slotRef0{&defA, 0, 0},
            slotRef1{&defC, 0, 0}, slotRef2{&defB, 0, 0};
        RxPipelineCluster* toRefs[3] = {&slotRef0, &slotRef1,
                                        &slotRef2};
        toNodes[0].inputToClusterSlot = toSlots;
        toNodes[0].slotsContinue = toContinue;
        toNodes[0].slotClusterRefs = toRefs;
        to.nodes = toNodes;
        RxPipelineRequiresCluster reqs[5] = {
            {&defB, rxCLREQ_REQUIRED, 2},
            {&defA, rxCLREQ_REQUIRED, 0},
            {&defC, rxCLREQ_OPTIONAL, 1}, // data null: skip
            {&defMissing, rxCLREQ_OPTIONAL, 1}, // no match
            {&defB, rxCLREQ_OPTIONAL, 1}, // already moved
        };
        to.inputRequirements = reqs;
        to.numInputRequirements = 5;

        // state < INUSE: complete no-op
        from.embeddedPacketState = rxPKST_UNUSED;
        to.embeddedPacketState = rxPKST_UNUSED;
        _rxEmbeddedPacketBetweenPipelines(&from, &to);
        CHECK(to.embeddedPacketState == rxPKST_UNUSED);
        CHECK(Cl(oldP, 0).data == dA);
        CHECK(Cl(newP, 0).data == nullptr);

        from.embeddedPacketState = rxPKST_PENDING;
        g_numFreed = 0;
        _rxEmbeddedPacketBetweenPipelines(&from, &to);
        // transferred, not freed; only unrequired defD freed
        CHECK(g_numFreed == 1 && g_freed[0] == dD);
        CHECK(Cl(newP, 2).data == dB);
        CHECK(Cl(newP, 2).clusterRef ==
              &slotRef2); // overwritten from nodes[0]
        CHECK(Cl(newP, 2).stride == 12);
        CHECK(Cl(newP, 2).numUsed == 5);
        CHECK(Cl(newP, 0).data == dA);
        CHECK(Cl(newP, 0).clusterRef ==
              &slotRef0);
        // skipped requirements left slot 1 sentinel intact
        CHECK(Cl(newP, 1).flags == 0x77);
        CHECK(Cl(newP, 1).clusterRef == &refD);
        // old packet destroyed
        CHECK(from.embeddedPacketState == rxPKST_UNUSED);
        CHECK(oldP.packet.flags == 0);
        CHECK(Cl(oldP, 0).data == nullptr);
        CHECK(Cl(oldP, 0).clusterRef == nullptr);
        CHECK(Cl(oldP, 3).clusterRef == nullptr);
        // new packet repointed at to.nodes[0], sentinels kept
        CHECK(newP.packet.inputToClusterSlot == toSlots);
        CHECK(newP.packet.slotsContinue == toContinue);
        CHECK(newP.packet.slotClusterRefs == toRefs);
        CHECK(newP.packet.pipeline == &to);
        CHECK(newP.packet.flags == 7);
        CHECK(newP.packet.numClusters == 3);
        CHECK(to.embeddedPacketState == rxPKST_PENDING);
        std::free(dA);
        std::free(dB);
    }

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
