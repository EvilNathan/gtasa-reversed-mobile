// Host tests for P2Core (p2core.cpp). No device, no game
// process. None of the RenderWare externals this TU calls
// are reversed yet (ledger: unmapped), so they get strong
// recording fakes with the original mangled names.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/P2Core.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static std::map<std::string, int> g_calls;
static void Call(const char* name) { g_calls[name]++; }
static int Calls(const char* name) { return g_calls[name]; }

// ---- engine block + globals ----
alignas(16) static unsigned char g_engine[0x400];
void* RwEngineInstance = g_engine;
int32 _rxPipelineGlobalsOffset = 0x100;
rxExecCtx _rxExecCtxGlobal;

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(
        static_cast<char*>(base) + offset);
}
static rwPipeGlobals* Globals() {
    return reinterpret_cast<rwPipeGlobals*>(g_engine + 0x100);
}

static void* g_freed[16];
static int g_numFreed;
static void FakeRwFree(void* mem) {
    Call("rwfree");
    if (g_numFreed < 16)
        g_freed[g_numFreed++] = mem;
    std::free(mem);
}
static bool g_failAlloc;
static void* FakeMemoryAlloc(RwFreeList*) {
    Call("memoryAlloc");
    if (g_failAlloc)
        return nullptr;
    void* mem = std::malloc(sizeof(RxPipeline));
    std::memset(mem, 0xAB, sizeof(RxPipeline));
    return mem;
}
static RwFreeList* FakeMemoryFree(RwFreeList* freeList,
                                  void* mem) {
    Call("memoryFree");
    std::free(mem);
    return freeList;
}
static void ResetEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    At<void*>(g_engine, 0x250) =
        reinterpret_cast<void*>(&FakeRwFree);
    At<void*>(g_engine, 0x268) =
        reinterpret_cast<void*>(&FakeMemoryAlloc);
    At<void*>(g_engine, 0x270) =
        reinterpret_cast<void*>(&FakeMemoryFree);
    g_numFreed = 0;
}

// ---- strong fakes for unreversed externals ----
static RxHeap g_heap;
static bool g_failHeapCreate;
static bool g_failFreeListCreate;
static RwFreeList g_fakeFreeList;
static int32 g_lastFreeListArgs[4];
static void* g_lastFreeListSpace;
static uint32 g_lastHeapCreateSize;
static int32 g_lastErrorCode;
static RwError g_lastError;

RxHeap* RxHeapCreate(uint32 size) {
    Call("RxHeapCreate");
    g_lastHeapCreateSize = size;
    return g_failHeapCreate ? nullptr : &g_heap;
}
void RxHeapDestroy(RxHeap*) { Call("RxHeapDestroy"); }
void RxHeapFree(RxHeap*, void* mem) {
    Call("RxHeapFree");
    std::free(mem);
}
void* RxHeapAlloc(RxHeap*, uint32 size) {
    Call("RxHeapAlloc");
    return std::malloc(size ? size : 1);
}
void* RxHeapRealloc(RxHeap*, void* mem, uint32 newSize,
                    RwBool) {
    Call("RxHeapRealloc");
    return std::realloc(mem, newSize ? newSize : 1);
}
void _rxHeapReset(RxHeap*) { Call("_rxHeapReset"); }
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 heapSize,
    int32 numBlocksToPrealloc, RwFreeList* freeList) {
    Call("RwFreeListCreateAndPreallocateSpace");
    g_lastFreeListArgs[0] = entrySize;
    g_lastFreeListArgs[1] = entriesPerBlock;
    g_lastFreeListArgs[2] = heapSize;
    g_lastFreeListArgs[3] = numBlocksToPrealloc;
    g_lastFreeListSpace = freeList;
    return g_failFreeListCreate ? nullptr : &g_fakeFreeList;
}
void RwFreeListDestroy(RwFreeList*) {
    Call("RwFreeListDestroy");
}
void RxRenderStateVectorSetDefaultRenderStateVector(
    RxRenderStateVector*) {
    Call("RxRenderStateVectorSetDefaultRenderStateVector");
}
void _rxPacketDestroy(RxPacket*) {
    Call("_rxPacketDestroy");
}
int32 _rwerror(int32 code, ...) {
    Call("_rwerror");
    g_lastErrorCode = code;
    return code + 1;
}
void RwErrorSet(RwError* error) {
    Call("RwErrorSet");
    g_lastError = *error;
}

static RxNodeDefinition* MakeDef(RxNodeDefEditable editable,
                                 int32 inputPipes) {
    RxNodeDefinition* def = static_cast<RxNodeDefinition*>(
        std::calloc(1, sizeof(RxNodeDefinition)));
    def->editable = editable;
    def->InputPipesCnt = inputPipes;
    return def;
}

static int g_termCalls;
static void FakePipelineNodeTerm(RxPipelineNode*) {
    g_termCalls++;
}
static int g_nodeTermCalls;
static void FakeNodeTerm(RxNodeDefinition*) {
    g_nodeTermCalls++;
}

int main() {
    ResetEngine();

    // ---- open / close ----
    CHECK(_rxHeapInitialSize == 4096);
    CHECK(_rxPipelineMaxNodes == 64);
    RxPipelineSetFreeListCreateParams(32, 3);
    CHECK(_rxPipelineOpen() == 1);
    CHECK(RxPipelineInstanced == 1);
    CHECK(_rxHeapGlobal == &g_heap);
    CHECK(g_lastHeapCreateSize == 4096);
    CHECK(g_lastFreeListArgs[0] == 0x48);
    CHECK(g_lastFreeListArgs[1] == 32);
    CHECK(g_lastFreeListArgs[2] == 4);
    CHECK(g_lastFreeListArgs[3] == 3);
    CHECK(g_lastFreeListSpace != nullptr);
    CHECK(Globals()->pipesFreeList == &g_fakeFreeList);
    CHECK(Globals()->maxNodesPerPipe == 64);
    CHECK(Globals()->allPipelines.link.next == nullptr);
    CHECK(Globals()->allPipelines.link.prev == nullptr);
    CHECK(Calls("RxRenderStateVectorSetDefaultRenderStateVector") == 1);
    CHECK(_rxPipelineOpen() == 0); // already instanced
    CHECK(_rxPipelineClose() == 1);
    CHECK(RxPipelineInstanced == 0);
    CHECK(_rxHeapGlobal == nullptr);
    CHECK(Globals()->pipesFreeList == nullptr);
    CHECK(Calls("RwFreeListDestroy") == 1);
    CHECK(Calls("RxHeapDestroy") == 1);
    CHECK(_rxPipelineClose() == 1); // always true
    CHECK(Calls("RxHeapDestroy") == 1);

    // open failure: heap, then free list
    g_failHeapCreate = true;
    CHECK(_rxPipelineOpen() == 0);
    g_failHeapCreate = false;
    g_failFreeListCreate = true;
    CHECK(_rxPipelineOpen() == 0);
    CHECK(_rxHeapGlobal == nullptr);
    CHECK(Calls("RxHeapDestroy") == 2);
    g_failFreeListCreate = false;
    CHECK(_rxPipelineOpen() == 1);
    CHECK(RxHeapGetGlobalHeap() == &g_heap);

    // ---- cluster data ops ----
    RxCluster cluster{};
    CHECK(RxClusterSetStride(&cluster, 12) == &cluster);
    CHECK(cluster.stride == 12);
    int dataA[4] = {1, 2, 3, 4};
    CHECK(RxClusterSetExternalData(&cluster, dataA, 4, 4) ==
          &cluster);
    CHECK(cluster.flags == 3);
    CHECK(cluster.data == dataA && cluster.currentData == dataA);
    CHECK(cluster.numAlloced == 4 && cluster.numUsed == 4);
    // external bit set: old data not heap-freed on replace
    int before = Calls("RxHeapFree");
    int dataB[2] = {5, 6};
    RxClusterSetData(&cluster, dataB, 4, 2);
    CHECK(Calls("RxHeapFree") == before);
    CHECK(cluster.flags == 3); // external bit preserved
    CHECK(cluster.data == dataB);
    // destroy: external -> no free, returns nullptr, stride kept
    CHECK(RxClusterDestroyData(&cluster) == nullptr);
    CHECK(Calls("RxHeapFree") == before);
    CHECK(cluster.data == nullptr && cluster.flags == 0);
    CHECK(cluster.stride == 4 && cluster.currentData == dataB);

    RxClusterInitializeData(&cluster, 8, 4);
    CHECK(cluster.flags == 1);
    CHECK(cluster.numAlloced == 8 && cluster.numUsed == 0);
    CHECK(cluster.data != nullptr);
    static_cast<int*>(cluster.data)[0] = 42;
    RxClusterResizeData(&cluster, 16);
    CHECK(cluster.numAlloced == 16);
    CHECK(static_cast<int*>(cluster.data)[0] == 42);
    cluster.numUsed = 10;
    RxClusterResizeData(&cluster, 4);
    CHECK(cluster.numUsed == 4 && cluster.numAlloced == 4);
    before = Calls("RxHeapFree");
    RxClusterDestroyData(&cluster);
    CHECK(Calls("RxHeapFree") == before + 1);

    // attributes
    CHECK(RxClusterGetAttributes(nullptr) == 0xFFFFFFFFu);
    CHECK(RxClusterSetAttributes(nullptr, 7) == nullptr);
    CHECK(RxClusterSetAttributes(&cluster, 7) == &cluster);
    CHECK(RxClusterGetAttributes(&cluster) == 7);
    RxPipelineCluster pipeCluster{};
    CHECK(RxPipelineClusterGetCreationAttributes(nullptr) ==
          0xFFFFFFFFu);
    CHECK(RxPipelineClusterSetCreationAttributes(nullptr, 9) ==
          nullptr);
    RxPipelineClusterSetCreationAttributes(&pipeCluster, 9);
    CHECK(RxPipelineClusterGetCreationAttributes(
              &pipeCluster) == 9);
    RxClusterUnlock(&cluster); // no-op
    _rwPipelineCheckForTramplingOfNodePrivateSpace(nullptr);

    // ---- packet create + cluster lock write ----
    RxPipeline pipeline{};
    RxPacket packet{};
    pipeline.embeddedPacket = &packet;
    pipeline.embeddedPacketState = rxPKST_UNUSED;
    _rxExecCtxGlobal.pipeline = &pipeline;
    RxPipelineNode node{};
    uint32 inputSlots[2] = {0, 0xFFFFFFFFu};
    uint32 slotsContinue[1] = {1};
    RxPipelineCluster* slotRefs[1] = {&pipeCluster};
    node.inputToClusterSlot = inputSlots;
    node.slotsContinue = slotsContinue;
    node.slotClusterRefs = slotRefs;
    CHECK(RxPacketCreate(&node) == &packet);
    CHECK(pipeline.embeddedPacketState == rxPKST_INUSE);
    CHECK(packet.inputToClusterSlot == inputSlots);
    CHECK(packet.slotsContinue == slotsContinue);
    CHECK(packet.slotClusterRefs == slotRefs);

    // external cluster: lock-write copies to heap
    RxCluster& pc = packet.clusters[0];
    int ext[3] = {10, 20, 30};
    RxClusterSetExternalData(&pc, ext, 4, 3);
    pc.clusterRef = nullptr;
    RxCluster* locked = RxClusterLockWrite(&packet, 0, &node);
    CHECK(locked == &pc);
    CHECK(pc.clusterRef == &pipeCluster);
    CHECK(pc.attributes == 9);
    CHECK(pc.data != ext);
    CHECK(std::memcmp(pc.data, ext, sizeof(ext)) == 0);
    CHECK(pc.currentData == pc.data);
    CHECK(pc.flags == (1 | 8)); // external cleared, lock bit
    CHECK(RxClusterLockWrite(&packet, 1, &node) == nullptr);
    std::free(pc.data);

    // ---- node helpers ----
    RxNodeDefinition* def = MakeDef(rxNODEDEFEDITABLE, 1);
    def->io.numClustersOfInterest = 2;
    node.nodeDef = def;
    CHECK(RxPipelineNodeGetPipelineCluster(nullptr, 0) ==
          nullptr);
    CHECK(RxPipelineNodeGetPipelineCluster(&node, 2) ==
          nullptr);
    CHECK(RxPipelineNodeGetPipelineCluster(&node, 1) ==
          nullptr); // slot -1
    CHECK(RxPipelineNodeGetPipelineCluster(&node, 0) ==
          &pipeCluster);
    CHECK(RxPipelineNodeSendConfigMsg(nullptr, 1, 2, nullptr) ==
          0xFFFFFFFFu);
    CHECK(RxPipelineNodeSendConfigMsg(&node, 1, 2, nullptr) ==
          0); // no handler
    def->nodeMethods.configMsgHandler =
        [](RxPipelineNode*, uint32 msg, uint32 intparam,
           void*) { return msg + intparam; };
    CHECK(RxPipelineNodeSendConfigMsg(&node, 1, 2, nullptr) ==
          3);
    std::free(def);

    // for-all-connected-outputs
    RxPipelineNode nodes[3]{};
    uint32 outs[3] = {1, 99, 2};
    nodes[0].numOutputs = 3;
    nodes[0].outputs = outs;
    RxPipeline pipe2{};
    pipe2.nodes = nodes;
    pipe2.numNodes = 3;
    static RxPipelineNode* base;
    static int seen[4];
    static int seenCount;
    base = nodes;
    seenCount = 0;
    RxPipelineNodeOutputCallBack cb =
        [](RxPipelineNode*, RxPipelineNode* out,
           void*) -> RxPipelineNode* {
        seen[seenCount++] = static_cast<int>(out - base);
        return out;
    };
    CHECK(RxPipelineNodeForAllConnectedOutputs(
              &nodes[0], &pipe2, cb, nullptr) == &nodes[0]);
    CHECK(seenCount == 2 && seen[0] == 1 && seen[1] == 2);
    seenCount = 0;
    RxPipelineNodeOutputCallBack stopCb =
        [](RxPipelineNode*, RxPipelineNode*,
           void*) -> RxPipelineNode* { return nullptr; };
    CHECK(RxPipelineNodeForAllConnectedOutputs(
              &nodes[0], &pipe2, stopCb, nullptr) ==
          &nodes[0]);
    CHECK(RxPipelineNodeForAllConnectedOutputs(
              &nodes[2] + 1, &pipe2, cb, nullptr) ==
          nullptr);
    CHECK(RxPipelineNodeForAllConnectedOutputs(
              nullptr, &pipe2, nullptr, nullptr) == nullptr);
    CHECK(RxPipelineNodeForAllConnectedOutputs(
              &nodes[0], nullptr, nullptr, nullptr) ==
          nullptr);
    CHECK(RxPipelineNodeForAllConnectedOutputs(
              &nodes[0], &pipe2, nullptr, nullptr) ==
          nullptr);

    // ---- pipeline create / destroy (unlocked) ----
    RxPipeline* created = RxPipelineCreate();
    CHECK(created != nullptr);
    CHECK(created->numNodes == 0 && created->nodes == nullptr);
    _rxPipelineDestroy(created);
    CHECK(Calls("memoryFree") == 1);
    _rxPipelineDestroy(nullptr);
    g_failAlloc = true;
    CHECK(RxPipelineCreate() == nullptr);
    CHECK(g_lastErrorCode ==
          static_cast<int32>(0x80000013u));
    CHECK(g_lastError.pluginID == 0);
    CHECK(g_lastError.errorCode ==
          static_cast<int32>(0x80000013u) + 1);
    g_failAlloc = false;

    // unlocked destroy: term callbacks, def freed at zero,
    // node zeroed in place, count decremented
    {
        RxPipelineNode n[2]{};
        RxPipeline p{};
        p.nodes = n;
        p.numNodes = 2;
        p.locked = 0;
        RxNodeDefinition* d0 =
            MakeDef(rxNODEDEFEDITABLE, 1);
        d0->nodeMethods.pipelineNodeTerm =
            &FakePipelineNodeTerm;
        d0->nodeMethods.nodeTerm = &FakeNodeTerm;
        n[0].nodeDef = d0;
        n[0].initializationData = std::malloc(8);
        n[0].initializationDataSize = 8;
        g_termCalls = 0;
        g_nodeTermCalls = 0;
        int freedBefore = g_numFreed;
        CHECK(PipelineNodeDestroy(&n[0], &p) == &n[0]);
        CHECK(g_termCalls == 1 && g_nodeTermCalls == 1);
        CHECK(p.numNodes == 1);
        CHECK(n[0].nodeDef == nullptr);
        CHECK(n[0].initializationData == nullptr);
        CHECK(g_numFreed == freedBefore + 2); // def + init
    }

    // locked destroy: shift nodes + parallel regions,
    // rewrite output indices
    {
        Globals()->maxNodesPerPipe = 4;
        // superBlock layout: nodes[4], region80[4],
        // region10[4]
        char* block = static_cast<char*>(
            std::calloc(1, 4 * 0x50 + 4 * 0x80 + 4 * 0x10));
        RxPipelineNode* n =
            reinterpret_cast<RxPipelineNode*>(block);
        char* region80 = block + 4 * 0x50;
        char* region10 = region80 + 4 * 0x80;
        RxPipeline p{};
        p.nodes = n;
        p.numNodes = 3;
        p.locked = 1;
        uint32 out0[2] = {1, 2};
        uint32 out2[1] = {0};
        for (int i = 0; i < 3; i++) {
            n[i].nodeDef = MakeDef(rxNODEDEFCONST, 5);
            std::memset(region80 + i * 0x80, 0xA0 + i, 0x80);
            std::memset(region10 + i * 0x10, 0xB0 + i, 0x10);
        }
        n[0].numOutputs = 2;
        n[0].outputs = out0;
        n[2].numOutputs = 1;
        n[2].outputs = out2;
        n[1].outputs = reinterpret_cast<uint32*>(
            region80 + 1 * 0x80);
        n[2].outputs = out2;
        auto* topSort = reinterpret_cast<
            RxPipelineNodeTopSortData*>(region10 + 2 * 0x10);
        n[2].topSortData = topSort;
        RxNodeDefinition* removedDef = n[1].nodeDef;
        CHECK(PipelineNodeDestroy(&n[1], &p) == &n[1]);
        CHECK(p.numNodes == 2);
        // node 2 shifted into slot 1, pointers adjusted
        CHECK(n[1].topSortData ==
              reinterpret_cast<RxPipelineNodeTopSortData*>(
                  region10 + 1 * 0x10));
        CHECK(region80[1 * 0x80] ==
              static_cast<char>(0xA2));
        CHECK(region10[1 * 0x10] ==
              static_cast<char>(0xB2));
        // outputs: 1 -> -1 sentinel, 2 -> 1; shifted node's
        // output 0 stays 0
        CHECK(out0[0] == 0xFFFFFFFFu);
        CHECK(out0[1] == 1);
        CHECK(out2[0] == 0);
        // const def with refs is not freed
        CHECK(removedDef->InputPipesCnt == 5);
        for (int i = 0; i < 3; i++)
            std::free(i == 1 ? removedDef
                             : n[i == 2 ? 1 : i].nodeDef);
        std::free(block);
        Globals()->maxNodesPerPipe = 64;
    }

    // ---- execute ----
    {
        RxPipelineNode n[1]{};
        RxPipeline p{};
        p.nodes = n;
        p.numNodes = 1;
        p.entryPoint = 7; // ignored quirk
        RxNodeDefinition* d = MakeDef(rxNODEDEFCONST, 1);
        static void* seenData;
        static RxHeap* seenHeap;
        d->nodeMethods.nodeBody =
            [](RxPipelineNode*,
               const RxPipelineNodeParam* param) -> RwBool {
            seenData = param->dataParam;
            seenHeap = param->heap;
            _rxExecCtxGlobal.pipeline->embeddedPacketState =
                rxPKST_PENDING;
            return 1;
        };
        n[0].nodeDef = d;
        RxPacket pkt{};
        p.embeddedPacket = &pkt;
        g_heap.dirty = 1;
        int data = 0;
        int resets = Calls("_rxHeapReset");
        int destroys = Calls("_rxPacketDestroy");
        CHECK(RxPipelineExecute(&p, &data, 1) == &p);
        CHECK(seenData == &data && seenHeap == &g_heap);
        CHECK(Calls("_rxHeapReset") == resets + 1);
        CHECK(Calls("_rxPacketDestroy") == destroys + 1);
        CHECK(p.embeddedPacketState == rxPKST_INUSE);
        CHECK(_rxExecCtxGlobal.pipeline == nullptr);
        CHECK(_rxExecCtxGlobal.param.dataParam == nullptr);
        CHECK(_rxExecCtxGlobal.param.heap == nullptr);
        d->nodeMethods.nodeBody =
            [](RxPipelineNode*,
               const RxPipelineNodeParam*) -> RwBool {
            return 0;
        };
        CHECK(RxPipelineExecute(&p, &data, 0) == nullptr);
        CHECK(Calls("_rxHeapReset") == resets + 1);
        std::free(d);
    }

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
