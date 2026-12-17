// Host tests for P2Dep (p2dep.cpp). No device, no game
// process. The stalac allocators get bump-allocator
// fakes over one buffer (mite up / tite down, 8-aligned,
// like P2Define.cpp); PipelineCalcNumUniqueClusters,
// _rwerror/RwErrorSet and the radix sort get recording
// fakes. No libc/libm/std:: stubs.
#undef NDEBUG
#include "../source/game/Renderer/P2Dep.h"

#include <cstdarg>
#include <cstdio>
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

// ---- stalac fakes ----
alignas(16) static unsigned char g_block[0x10000];
static unsigned char* g_mite;
static unsigned char* g_tite;
static uint32 g_titeSizes[64];
static int g_numTite;
static int g_failTiteAt; // 1-based call index, 0 = never
static uint32 g_miteSizes[64];
static int g_numMite;
static uint32 g_numUnique; // PipelineCalcNumUniqueClusters
static int g_numUniqueCalls;

void* StalacTiteAlloc(uint32 size) {
    g_titeSizes[g_numTite++] = size;
    if (g_failTiteAt == g_numTite)
        return nullptr;
    unsigned char* result = g_tite - ((size + 7) & ~7u);
    if (result < g_mite)
        return nullptr;
    g_tite = result;
    return result;
}
void* StalacMiteAlloc(uint32 size) {
    g_miteSizes[g_numMite++] = size;
    unsigned char* result = g_mite;
    unsigned char* next = result + ((size + 7) & ~7u);
    if (next > g_tite)
        return nullptr;
    g_mite = next;
    return result;
}
uint32 PipelineCalcNumUniqueClusters(RxPipeline*) {
    g_numUniqueCalls++;
    return g_numUnique;
}

// ---- error + sort fakes ----
static int32 g_errorCode;
static const char* g_errorArgs[4];
static uint32 g_errorUint;
static int g_numRwError;
static RwError g_lastError;
static int g_numErrorSet;
static void* g_sortElements;
static uint32 g_sortArgs[5];
static int g_numSort;

int32 _rwerror(int32 code, ...) {
    va_list ap;
    va_start(ap, code);
    g_errorCode = code;
    if (code == 29) {
        g_errorArgs[0] = va_arg(ap, const char*);
        g_errorArgs[1] = va_arg(ap, const char*);
        g_errorArgs[2] = va_arg(ap, const char*);
        g_errorUint = va_arg(ap, uint32);
        g_errorArgs[3] = va_arg(ap, const char*);
    } else if (code == 30) {
        g_errorArgs[0] = va_arg(ap, const char*);
        g_errorArgs[1] = va_arg(ap, const char*);
    } else if (code == 31) {
        g_errorArgs[0] = va_arg(ap, const char*);
    }
    va_end(ap);
    g_numRwError++;
    return 0x1234;
}
void RwErrorSet(RwError* error) {
    g_lastError = *error;
    g_numErrorSet++;
}
void _rx_rxRadixExchangeSort(void* elements,
                             uint32 numElements,
                             uint32 elementSize,
                             uint32 elementKeyOffset,
                             uint32 keyLo, uint32 keyHi) {
    g_sortElements = elements;
    g_sortArgs[0] = numElements;
    g_sortArgs[1] = elementSize;
    g_sortArgs[2] = elementKeyOffset;
    g_sortArgs[3] = keyLo;
    g_sortArgs[4] = keyHi;
    g_numSort++;
}

static void ResetFakes() {
    std::memset(g_block, 0xAB, sizeof(g_block));
    g_mite = g_block;
    g_tite = g_block + sizeof(g_block);
    g_numTite = 0;
    g_failTiteAt = 0;
    g_numMite = 0;
    g_numUnique = 8;
    g_numUniqueCalls = 0;
    g_errorCode = 0;
    g_errorArgs[0] = g_errorArgs[1] = g_errorArgs[2] =
        g_errorArgs[3] = nullptr;
    g_errorUint = 0;
    g_numRwError = 0;
    g_numErrorSet = 0;
    g_sortElements = nullptr;
    g_numSort = 0;
}

// ---- fixture helpers ----
static RxClusterDefinition Def(const char* name,
                               uint32 attrs) {
    RxClusterDefinition def{};
    def.name = const_cast<char*>(name);
    def.defaultStride = 16;
    def.defaultAttributes = attrs;
    def.attributeSet = nullptr;
    return def;
}

struct Fixture {
    RxPipeline pipeline{};
    RxPipelineNode nodes[4]{};
    RxNodeDefinition defs[4]{};
    RxPipelineNodeTopSortData topSort[4]{};
    RxClusterRef coi[4][4]{};
    RxClusterValidityReq inputReq[4][4]{};
    uint32 outputs[4][4]{};
    RxOutputSpec outspecs[4][4]{};
    RxClusterValid outClusters[4][4][4]{};

    void Init(uint32 numNodes) {
        pipeline.numNodes = numNodes;
        pipeline.nodes = nodes;
        pipeline.embeddedPacketState = rxPKST_INUSE;
        for (uint32 i = 0; i < numNodes; i++) {
            nodes[i].nodeDef = &defs[i];
            nodes[i].topSortData = &topSort[i];
            nodes[i].outputs = outputs[i];
            defs[i].io.clustersOfInterest = coi[i];
            defs[i].io.inputRequirements = inputReq[i];
            defs[i].io.outputs = outspecs[i];
            for (uint32 j = 0; j < 4; j++)
                outspecs[i][j].outputClusters =
                    outClusters[i][j];
        }
    }
    void Node(uint32 i, const char* name, uint32 numCoi,
              uint32 numOutputs, uint32 numIns) {
        defs[i].name = const_cast<char*>(name);
        defs[i].io.numClustersOfInterest = numCoi;
        defs[i].io.numOutputs = numOutputs;
        nodes[i].numOutputs = numOutputs;
        topSort[i].numIns = numIns;
    }
    void Coi(uint32 i, uint32 j, RxClusterDefinition* def,
             RxClusterValidityReq required,
             RxClusterForcePresent force) {
        coi[i][j].clusterDef = def;
        coi[i][j].forcePresent = force;
        inputReq[i][j] = required;
    }
};

static RwReqEntry* Find(rxReq* req,
                        RxClusterDefinition* def) {
    for (uint32 i = 0; i < req->numused; i++)
        if (req->reqentries[i].clusterDef == def)
            return &req->reqentries[i];
    return nullptr;
}

int main() {
    RxClusterDefinition clusterA = Def("A", 0xA0);
    RxClusterDefinition clusterB = Def("B", 0xB0);
    RxClusterDefinition clusterC = Def("C", 0xC0);
    RxClusterDefinition clusterX = Def("X", 0xD0);

    // ---- Main 2-node pipeline (see header stages) ----
    ResetFakes();
    {
        Fixture f;
        f.Init(2);
        f.Node(0, "head", 2, 1, 0);
        f.Coi(0, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLFORCEPRESENT);
        f.Coi(0, 1, &clusterB, rxCLREQ_OPTIONAL,
              rxCLALLOWABSENT);
        f.outputs[0][0] = 1;
        f.outspecs[0][0].name =
            const_cast<char*>("out0");
        f.outClusters[0][0][0] = rxCLVALID_VALID;
        f.outClusters[0][0][1] = rxCLVALID_NOCHANGE;
        f.outspecs[0][0].allOtherClusters =
            rxCLVALID_NOCHANGE;
        f.Node(1, "tail", 2, 1, 1);
        f.Coi(1, 0, &clusterB, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        f.Coi(1, 1, &clusterC, rxCLREQ_OPTIONAL,
              rxCLFORCEPRESENT);
        f.outputs[1][0] = 0xFFFFFFFF;
        f.outspecs[1][0].allOtherClusters =
            rxCLVALID_INVALID;

        CHECK(_rxChaseDependencies(&f.pipeline) == 0);
        CHECK(g_numRwError == 0);
        CHECK(g_numUniqueCalls == 2); // once per node
        rxReq* req0 = f.topSort[0].req;
        rxReq* req1 = f.topSort[1].req;
        CHECK(req0 && req1 && req0 != req1);
        CHECK(req0->numalloced == 8 && req0->node == &f.nodes[0]);
        CHECK(req0->numused == 3); // B, C adopted; A own
        CHECK(req1->numused == 2); // B, C own
        RwReqEntry* a0 = Find(req0, &clusterA);
        RwReqEntry* b0 = Find(req0, &clusterB);
        RwReqEntry* c0 = Find(req0, &clusterC);
        RwReqEntry* b1 = Find(req1, &clusterB);
        RwReqEntry* c1 = Find(req1, &clusterC);
        CHECK(a0 && b0 && c0 && b1 && c1);
        // B adopted as REQUIRED, then own OPTIONAL add
        // does not downgrade; originatingNode stays tail
        // until the REQUIRED... (own add is OPTIONAL, so
        // no upgrade either).
        CHECK(b0->required == rxCLREQ_REQUIRED);
        CHECK(b0->originatingNode == &f.nodes[1]);
        CHECK(b0->inputs == 0); // head numIns
        CHECK(c0->required == rxCLREQ_OPTIONAL);
        CHECK(a0->required == rxCLREQ_REQUIRED);
        CHECK(a0->originatingNode == &f.nodes[0]);
        // Continuity: B/C pass through output 0.
        CHECK(b0->outbf == 1 && c0->outbf == 1);
        CHECK(a0->outbf == 0);
        // Scopes: B and C entries share scopes across
        // nodes, A is alone.
        CHECK(b0->st && b0->st == b1->st);
        CHECK(c0->st && c0->st == c1->st);
        CHECK(a0->st && a0->st != b0->st &&
              a0->st != c0->st);
        // Slots: scope order A, C, B -> 0, 1, 2.
        CHECK(a0->assignedslot == 0);
        CHECK(c0->assignedslot == 1 &&
              c1->assignedslot == 1);
        CHECK(b0->assignedslot == 2 &&
              b1->assignedslot == 2);
        CHECK(f.pipeline.packetNumClusterSlots == 3);
        // Embedded packet: mite, zeroed gap, state reset.
        RxPacket* packet = f.pipeline.embeddedPacket;
        CHECK(packet != nullptr);
        CHECK(packet->numClusters == 3);
        CHECK(packet->pipeline == &f.pipeline);
        CHECK(packet->flags == 0);
        CHECK(f.pipeline.embeddedPacketState ==
              rxPKST_PACKETLESS);
        // Mite order: 0-size probe, packet 3*0x30+0x28,
        // 3 pipeline clusters, per-node arrays,
        // inputRequirements.
        CHECK(g_miteSizes[0] == 0);
        CHECK(g_miteSizes[1] == 3 * 0x30 + 0x28);
        CHECK(g_miteSizes[2] == 0x10 &&
              g_miteSizes[3] == 0x10 &&
              g_miteSizes[4] == 0x10);
        // Pipeline clusters in scope order A, C, B with
        // defaultAttributes, contiguous after packet.
        RxPipelineCluster* clusters =
            f.nodes[0].slotClusterRefs[0];
        CHECK(clusters->clusterRef == &clusterA);
        CHECK(clusters->creationAttributes == 0xA0);
        CHECK(clusters[1].clusterRef == &clusterC);
        CHECK(clusters[1].creationAttributes == 0xC0);
        CHECK(clusters[2].clusterRef == &clusterB);
        CHECK(f.nodes[0].slotClusterRefs[1] ==
              &clusters[1]);
        CHECK(f.nodes[0].slotClusterRefs[2] ==
              &clusters[2]);
        CHECK(f.nodes[1].slotClusterRefs[0] == nullptr);
        CHECK(f.nodes[1].slotClusterRefs[1] ==
              &clusters[1]);
        CHECK(f.nodes[1].slotClusterRefs[2] ==
              &clusters[2]);
        // slotsContinue: [AND, per-slot outbf...]
        CHECK(f.nodes[0].slotsContinue[0] == 0);
        CHECK(f.nodes[0].slotsContinue[1] == 0);
        CHECK(f.nodes[0].slotsContinue[2] == 1);
        CHECK(f.nodes[0].slotsContinue[3] == 1);
        CHECK(f.nodes[1].slotsContinue[0] == 0);
        // inputToClusterSlot: A->0, B->2 / B->2, C->1.
        CHECK(f.nodes[0].inputToClusterSlot[0] == 0);
        CHECK(f.nodes[0].inputToClusterSlot[1] == 2);
        CHECK(f.nodes[1].inputToClusterSlot[0] == 2);
        CHECK(f.nodes[1].inputToClusterSlot[1] == 1);
        // Head requirements in req order B, C, A.
        CHECK(f.pipeline.numInputRequirements == 3);
        RxPipelineRequiresCluster* reqs =
            f.pipeline.inputRequirements;
        CHECK(reqs[0].clusterDef == &clusterB &&
              reqs[0].rqdOrOpt == rxCLREQ_REQUIRED &&
              reqs[0].slotIndex == 2);
        CHECK(reqs[1].clusterDef == &clusterC &&
              reqs[1].rqdOrOpt == rxCLREQ_OPTIONAL &&
              reqs[1].slotIndex == 1);
        CHECK(reqs[2].clusterDef == &clusterA &&
              reqs[2].slotIndex == 0);
        CHECK(g_numSort == 1);
        CHECK(g_sortElements == reqs);
        CHECK(g_sortArgs[0] == 3 && g_sortArgs[1] == 0x10 &&
              g_sortArgs[2] == 0 && g_sortArgs[3] == 0 &&
              g_sortArgs[4] == 0xFFFFFFFF);
        // Tite order: tail req+entries, head req+entries,
        // then 3 scopes.
        CHECK(g_titeSizes[0] == 0x20 &&
              g_titeSizes[1] == 8 * 0x38);
        CHECK(g_numTite == 4 + 3 + 1); // +1 tite probe
    }

    // ---- Dead path: INVALID + optional kills entries ----
    ResetFakes();
    {
        Fixture f;
        f.Init(3);
        f.Node(0, "head", 1, 1, 0);
        f.Coi(0, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        f.outputs[0][0] = 1;
        f.outspecs[0][0].allOtherClusters =
            rxCLVALID_INVALID;
        f.outClusters[0][0][0] = rxCLVALID_NOCHANGE;
        f.Node(1, "mid", 1, 1, 1);
        f.Coi(1, 0, &clusterX, rxCLREQ_OPTIONAL,
              rxCLALLOWABSENT);
        f.outputs[1][0] = 2;
        f.outspecs[1][0].allOtherClusters =
            rxCLVALID_NOCHANGE;
        f.outClusters[1][0][0] = rxCLVALID_NOCHANGE;
        f.Node(2, "tail", 1, 0, 1);
        f.Coi(2, 0, &clusterX, rxCLREQ_OPTIONAL,
              rxCLALLOWABSENT);

        CHECK(_rxChaseDependencies(&f.pipeline) == 0);
        // X deleted from mid and (recursively) tail.
        CHECK(f.topSort[1].req->numused == 0);
        CHECK(f.topSort[2].req->numused == 0);
        CHECK(f.topSort[0].req->numused == 1);
        CHECK(Find(f.topSort[0].req, &clusterA) != nullptr);
        CHECK(f.pipeline.packetNumClusterSlots == 1);
        CHECK(f.pipeline.numInputRequirements == 1);
        CHECK(f.nodes[0].inputToClusterSlot[0] == 0);
        // No clusters of interest match on mid/tail slots
        // beyond their (empty) reqs: slotsContinue AND
        // stays all-ones for empty reqs.
        CHECK(f.nodes[1].slotsContinue[0] == 0xFFFFFFFF);
        CHECK(f.nodes[1].inputToClusterSlot[0] ==
              0xFFFFFFFF);
    }

    // ---- Assign quirk + enum dedupe: two unconnected
    // nodes both requiring A reuse slot 0, yet
    // packetNumClusterSlots still grows to 2, and only
    // one pipeline cluster is written. ----
    ResetFakes();
    {
        Fixture f;
        f.Init(2);
        f.Node(0, "head", 1, 0, 0);
        f.Coi(0, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        f.Node(1, "tail", 1, 0, 0);
        f.Coi(1, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        f.defs[1].pipelineNodePrivateDataSize = 13;

        CHECK(_rxChaseDependencies(&f.pipeline) == 0);
        RwReqEntry* a0 =
            Find(f.topSort[0].req, &clusterA);
        RwReqEntry* a1 =
            Find(f.topSort[1].req, &clusterA);
        CHECK(a0->assignedslot == 0 &&
              a1->assignedslot == 0);
        CHECK(f.pipeline.packetNumClusterSlots == 2);
        CHECK(f.pipeline.embeddedPacket->numClusters == 2);
        CHECK(f.nodes[0].slotClusterRefs[0] ==
              f.nodes[1].slotClusterRefs[0]);
        CHECK(f.nodes[0].slotClusterRefs[0]->clusterRef ==
              &clusterA);
        CHECK(f.nodes[0].slotClusterRefs[1] == nullptr);
        CHECK(f.nodes[0].inputToClusterSlot[0] == 0);
        // privateData mite-allocated, size rounded to 16,
        // zeroed by the gap memset.
        CHECK(f.nodes[1].privateData != nullptr);
        CHECK(static_cast<unsigned char*>(
                  f.nodes[1].privateData)[0] == 0);
        bool sawPrivateSize = false;
        for (int i = 0; i < g_numMite; i++)
            if (g_miteSizes[i] == 16)
                sawPrivateSize = true;
        CHECK(sawPrivateSize);
    }

    // ---- Errors ----
    // Duplicate clusterDef in io spec -> 30.
    ResetFakes();
    {
        Fixture f;
        f.Init(1);
        f.Node(0, "only", 2, 0, 0);
        f.Coi(0, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        f.Coi(0, 1, &clusterA, rxCLREQ_OPTIONAL,
              rxCLALLOWABSENT);
        CHECK(_rxChaseDependencies(&f.pipeline) == 30);
        CHECK(g_errorCode == 30);
        CHECK(std::strcmp(g_errorArgs[0], "only") == 0);
        CHECK(std::strcmp(g_errorArgs[1], "A") == 0);
        CHECK(g_numErrorSet == 1);
        CHECK(g_lastError.pluginID == 0 &&
              g_lastError.errorCode == 0x1234);
    }
    // Null clusterDef -> 31.
    ResetFakes();
    {
        Fixture f;
        f.Init(1);
        f.Node(0, "only", 1, 0, 0);
        f.Coi(0, 0, nullptr, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        CHECK(_rxChaseDependencies(&f.pipeline) == 31);
        CHECK(std::strcmp(g_errorArgs[0], "only") == 0);
    }
    // Required cluster invalidated by output -> 29.
    ResetFakes();
    {
        Fixture f;
        f.Init(2);
        f.Node(0, "head", 1, 1, 0);
        f.Coi(0, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        f.outputs[0][0] = 1;
        f.outspecs[0][0].name =
            const_cast<char*>("out0");
        f.outspecs[0][0].allOtherClusters =
            rxCLVALID_INVALID;
        f.Node(1, "tail", 1, 0, 1);
        f.Coi(1, 0, &clusterB, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        CHECK(_rxChaseDependencies(&f.pipeline) == 29);
        CHECK(std::strcmp(g_errorArgs[0], "B") == 0);
        CHECK(std::strcmp(g_errorArgs[1], "tail") == 0);
        CHECK(std::strcmp(g_errorArgs[2], "head") == 0);
        CHECK(g_errorUint == 0);
        CHECK(std::strcmp(g_errorArgs[3], "out0") == 0);
    }
    // Tite failure in _ReqCreate -> 32, req nulled.
    ResetFakes();
    {
        Fixture f;
        f.Init(1);
        f.Node(0, "only", 1, 0, 0);
        f.Coi(0, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        g_failTiteAt = 1;
        CHECK(_rxChaseDependencies(&f.pipeline) == 32);
        CHECK(g_errorCode == 32);
        CHECK(f.topSort[0].req == nullptr);
    }
    // Tite failure creating a scope -> 32, st nulled.
    // Tite calls: req, reqentries, scope.
    ResetFakes();
    {
        Fixture f;
        f.Init(1);
        f.Node(0, "only", 1, 0, 0);
        f.Coi(0, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        g_failTiteAt = 3;
        CHECK(_rxChaseDependencies(&f.pipeline) == 32);
        RwReqEntry* a0 =
            Find(f.topSort[0].req, &clusterA);
        CHECK(a0 && a0->st == nullptr);
    }
    // VALID output creates the driving entry in stage 2
    // even when stage 1 never adopted it.
    ResetFakes();
    {
        Fixture f;
        f.Init(2);
        f.Node(0, "head", 1, 1, 0);
        f.Coi(0, 0, &clusterA, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        f.outputs[0][0] = 1;
        f.outspecs[0][0].allOtherClusters =
            rxCLVALID_VALID;
        f.outClusters[0][0][0] = rxCLVALID_NOCHANGE;
        f.Node(1, "tail", 1, 0, 1);
        f.Coi(1, 0, &clusterB, rxCLREQ_REQUIRED,
              rxCLALLOWABSENT);
        CHECK(_rxChaseDependencies(&f.pipeline) == 0);
        RwReqEntry* b0 =
            Find(f.topSort[0].req, &clusterB);
        CHECK(b0 != nullptr);
        CHECK(b0->required == rxCLREQ_DONTWANT);
        CHECK(b0->inputs == 1);
        CHECK(b0->originatingNode == &f.nodes[0]);
        CHECK(b0->outbf == 1);
        // DONTWANT entries are not head requirements.
        CHECK(f.pipeline.numInputRequirements == 1);
        CHECK(f.pipeline.inputRequirements[0].clusterDef ==
              &clusterA);
    }

    if (failures == 0)
        std::printf("test_p2_dep: all checks passed\n");
    return failures ? 1 : 0;
}
