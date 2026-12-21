// Host tests for P2Define (p2define.cpp). No device, no game
// process. Build:
//   g++ -std=c++17 -O2 tests/test_p2_define.cpp
//       source/game/Renderer/P2Define.cpp
// RwEngineInstance / _rxPipelineGlobalsOffset (reversed in
// RwTexture.cpp / P2Core.cpp) and PipelineNodeDestroy /
// RxPipelineCreate / _rxPipelineDestroy (reversed in
// P2Core.cpp) are weak recording fakes at the front so this
// TU links standalone; the not-yet-reversed externals
// (_rxChaseDependencies, _rwerror, RwErrorSet) get strong
// recording fakes. The engine function table inside the fake
// RwGlobals block is filled at the TERAMATI offsets.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/P2Define.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static int LogCount(const std::string& s) {
    int n = 0;
    for (auto& e : g_log)
        if (e == s)
            n++;
    return n;
}
static bool Logged(const std::string& s) {
    return LogCount(s) > 0;
}

// ---- weak fakes: already reversed --------------------------------
extern "C" {
__attribute__((weak)) void* RwEngineInstance = nullptr;
__attribute__((weak)) int32 _rxPipelineGlobalsOffset = 0x180;
}

__attribute__((weak)) RxPipelineNode* PipelineNodeDestroy(
    RxPipelineNode* node, RxPipeline* pipeline) {
    Log("nodeDestroy:" +
        std::to_string(static_cast<int>(node - pipeline->nodes)));
    node->nodeDef = nullptr;
    pipeline->numNodes--;
    return node;
}

__attribute__((weak)) RxPipeline* RxPipelineCreate() {
    Log("pipelineCreate");
    RxPipeline* pipeline = static_cast<RxPipeline*>(
        std::calloc(1, sizeof(RxPipeline)));
    return pipeline;
}

__attribute__((weak)) void _rxPipelineDestroy(
    RxPipeline* pipeline) {
    Log("pipelineDestroy");
    std::free(pipeline->superBlock);
    std::free(pipeline);
}

// ---- strong fakes: not yet reversed ------------------------------
static int32 g_lastErrorCode;
static int64 g_lastErrorArg;
static bool g_chaseResult = true;

int32 _rwerror(int32 code, ...) {
    g_lastErrorCode = code;
    va_list ap;
    va_start(ap, code);
    g_lastErrorArg = va_arg(ap, int64);
    va_end(ap);
    Log("rwerror");
    return code;
}

void RwErrorSet(RwError* error) {
    Log("errorSet");
    CHECK(error->pluginID == 0);
    CHECK(error->errorCode == g_lastErrorCode);
}

// Returns an _rwerror code: 0 on success (orig Unlock
// 0x278B8C cbnz -> error path; see P2Define.cpp).
uint32 _rxChaseDependencies(RxPipeline* pipeline) {
    Log("chase");
    (void)pipeline;
    return g_chaseResult ? 0 : 1;
}

// ---- fake engine block -------------------------------------------
alignas(16) static unsigned char g_engine[0x400];
static bool g_failMalloc;
static bool g_failRealloc;
static std::vector<void*> g_freed;

static void* FakeMalloc(uint64 size) {
    Log("malloc:" + std::to_string(size));
    if (g_failMalloc)
        return nullptr;
    // Over-allocate: FakeRealloc never moves the block.
    return std::malloc(size + 0x10000);
}
static void FakeFree(void* mem) {
    Log("free");
    g_freed.push_back(mem);
    std::free(mem);
}
static void* FakeRealloc(void* mem, uint32 size) {
    Log("realloc:" + std::to_string(size));
    if (g_failRealloc)
        return nullptr;
    if (!mem)
        return FakeMalloc(size);
    return mem;
}
static int32 FakeStrcmp(const char* a, const char* b) {
    return std::strcmp(a, b);
}

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

static void ResetEngine(uint32 maxNodes = 8) {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    _rxPipelineGlobalsOffset = 0x180;
    At<void*>(g_engine, 0x210) =
        reinterpret_cast<void*>(&FakeStrcmp);
    At<void*>(g_engine, 0x248) =
        reinterpret_cast<void*>(&FakeMalloc);
    At<void*>(g_engine, 0x250) =
        reinterpret_cast<void*>(&FakeFree);
    At<void*>(g_engine, 0x258) =
        reinterpret_cast<void*>(&FakeRealloc);
    At<uint32>(g_engine, 0x180 + 0x48) = maxNodes;
    g_log.clear();
    g_freed.clear();
    g_failMalloc = false;
    g_failRealloc = false;
    g_chaseResult = true;
    g_lastErrorCode = 0;
    g_lastErrorArg = 0;
}

// ---- node definition builders ------------------------------------
static RxClusterDefinition* MakeCluster(const char* name) {
    RxClusterDefinition* cluster = static_cast<
        RxClusterDefinition*>(
        std::calloc(1, sizeof(RxClusterDefinition)));
    cluster->name = const_cast<char*>(name);
    return cluster;
}

static RxNodeDefinition* MakeDef(
    const char* name, uint32 numOutputs,
    std::vector<RxClusterDefinition*> clusters = {}) {
    RxNodeDefinition* def = static_cast<RxNodeDefinition*>(
        std::calloc(1, sizeof(RxNodeDefinition)));
    def->name = const_cast<char*>(name);
    def->editable = rxNODEDEFCONST;
    def->io.numOutputs = numOutputs;
    def->io.outputs = static_cast<RxOutputSpec*>(
        std::calloc(numOutputs ? numOutputs : 1,
                    sizeof(RxOutputSpec)));
    for (uint32 i = 0; i < numOutputs; i++) {
        def->io.outputs[i].name =
            const_cast<char*>(i == 0 ? "out0" : "out1");
        def->io.outputs[i].outputClusters =
            static_cast<RxClusterValid*>(std::calloc(
                clusters.size() ? clusters.size() : 1, 4));
        def->io.outputs[i].allOtherClusters = rxCLVALID_VALID;
    }
    def->io.numClustersOfInterest =
        static_cast<uint32>(clusters.size());
    def->io.clustersOfInterest = static_cast<RxClusterRef*>(
        std::calloc(clusters.size() ? clusters.size() : 1,
                    sizeof(RxClusterRef)));
    def->io.inputRequirements =
        static_cast<RxClusterValidityReq*>(std::calloc(
            clusters.size() ? clusters.size() : 1, 4));
    for (size_t i = 0; i < clusters.size(); i++)
        def->io.clustersOfInterest[i].clusterDef = clusters[i];
    return def;
}

static RwBool NodeInit(RxNodeDefinition* def) {
    Log(std::string("nodeInit:") + def->name);
    return 1;
}
static void NodeTerm(RxNodeDefinition* def) {
    Log(std::string("nodeTerm:") + def->name);
}
static RwBool PipeNodeInit(RxPipelineNode* node) {
    Log(std::string("pipeNodeInit:") + node->nodeDef->name);
    return 1;
}
static void PipeNodeTerm(RxPipelineNode* node) {
    Log(std::string("pipeNodeTerm:") + node->nodeDef->name);
}
static RwBool PipeNodeConfig(RxPipelineNode* node,
                             RxPipeline* pipeline) {
    Log(std::string("config:") + node->nodeDef->name);
    (void)pipeline;
    return 1;
}
static RwBool PipeNodeInitFail(RxPipelineNode* node) {
    Log(std::string("pipeNodeInitFail:") + node->nodeDef->name);
    return 0;
}

static void AddCallbacks(RxNodeDefinition* def) {
    def->nodeMethods.nodeInit = &NodeInit;
    def->nodeMethods.nodeTerm = &NodeTerm;
    def->nodeMethods.pipelineNodeInit = &PipeNodeInit;
    def->nodeMethods.pipelineNodeTerm = &PipeNodeTerm;
    def->nodeMethods.pipelineNodeConfig = &PipeNodeConfig;
}

static RxPipeline* MakePipeline() {
    return static_cast<RxPipeline*>(
        std::calloc(1, sizeof(RxPipeline)));
}

int main() {
    // ---- CalcNumUniqueClusters / find helpers ----
    {
        ResetEngine();
        RxClusterDefinition *a = MakeCluster("A"),
                            *b = MakeCluster("B"),
                            *c = MakeCluster("C");
        RxPipeline* pipe = MakePipeline();
        pipe->numNodes = 2;
        pipe->nodes = static_cast<RxPipelineNode*>(
            std::calloc(2, sizeof(RxPipelineNode)));
        pipe->nodes[0].nodeDef = MakeDef("n0", 1, {a, b, a});
        pipe->nodes[1].nodeDef =
            MakeDef("n1", 1, {nullptr, c, b});
        CHECK(PipelineCalcNumUniqueClusters(pipe) == 3);
        uint32 outs[1] = {7};
        pipe->nodes[0].outputs = outs;
        pipe->nodes[0].numOutputs = 1;
        CHECK(RxPipelineNodeFindOutputByName(&pipe->nodes[0],
                                             "out0") == outs);
        CHECK(RxPipelineNodeFindOutputByName(&pipe->nodes[0],
                                             "nope") == nullptr);
        CHECK(RxPipelineNodeFindOutputByName(nullptr, "out0") ==
              nullptr);
        CHECK(RxPipelineNodeFindOutputByIndex(&pipe->nodes[0],
                                              0) == outs);
        CHECK(RxPipelineNodeFindOutputByIndex(&pipe->nodes[0],
                                              1) == nullptr);
        CHECK(RxPipelineNodeFindInput(&pipe->nodes[0]) ==
              &pipe->nodes[0]);
        pipe->nodes[1].nodeDef = nullptr;
        CHECK(RxPipelineNodeFindInput(&pipe->nodes[1]) ==
              nullptr);
        // FindNodeByName stores a countdown (quirk).
        int32 index = 99;
        CHECK(RxPipelineFindNodeByName(pipe, "n0", nullptr,
                                       &index) ==
              &pipe->nodes[0]);
        CHECK(index == 2);
        pipe->nodes[1].nodeDef = MakeDef("n1", 0);
        CHECK(RxPipelineFindNodeByName(pipe, "n1",
                                       &pipe->nodes[0],
                                       &index) ==
              &pipe->nodes[1]);
        CHECK(index == 1);
        CHECK(RxPipelineFindNodeByName(pipe, "zz", nullptr,
                                       &index) == nullptr);
        CHECK(index == -1);
        CHECK(RxPipelineFindNodeByIndex(pipe, 1) ==
              &pipe->nodes[1]);
        CHECK(RxPipelineFindNodeByIndex(pipe, 2) == nullptr);
        CHECK(RxPipelineFindNodeByIndex(nullptr, 0) == nullptr);
    }

    // ---- CloneDefinition / Request / Replace cluster ----
    {
        ResetEngine();
        RxClusterDefinition *a = MakeCluster("A"),
                            *b = MakeCluster("B");
        RxPipelineNode node{};
        RxNodeDefinition* def = MakeDef("def", 1, {a});
        def->editable = rxNODEDEFEDITABLE;
        node.nodeDef = def;
        // Already present: no clone.
        CHECK(RxPipelineNodeCloneDefinition(&node, a) == nullptr);
        CHECK(node.nodeDef == def);
        RxNodeDefinition* cloned =
            RxPipelineNodeCloneDefinition(&node, b);
        CHECK(cloned != nullptr && cloned != def);
        CHECK(node.nodeDef == cloned);
        CHECK(cloned->io.numClustersOfInterest == 2);
        CHECK(cloned->io.clustersOfInterest[1].clusterDef == b);
        CHECK(cloned->io.clustersOfInterest[1].forcePresent ==
              rxCLALLOWABSENT);
        CHECK(cloned->io.inputRequirements[1] ==
              rxCLREQ_DONTWANT);
        CHECK(cloned->io.outputs[0].outputClusters[1] ==
              rxCLVALID_VALID);
        CHECK(std::strcmp(cloned->name, "def") == 0);
        CHECK(cloned->editable == rxNODEDEFEDITABLE);
        CHECK(cloned->InputPipesCnt == 0);
        // Editable old def with count 0 was freed.
        CHECK(g_freed.size() == 1 && g_freed[0] == def);

        RxPipeline* pipe = MakePipeline();
        pipe->locked = 1;
        RxClusterDefinition* c = MakeCluster("C");
        CHECK(RxPipelineNodeRequestCluster(pipe, &node, b) ==
              nullptr); // already present
        CHECK(RxPipelineNodeRequestCluster(pipe, &node, c) ==
              pipe);
        CHECK(node.nodeDef->io.numClustersOfInterest == 3);
        CHECK(node.nodeDef->io.inputRequirements[2] ==
              rxCLREQ_OPTIONAL);
        pipe->locked = 0;
        CHECK(RxPipelineNodeRequestCluster(
                  pipe, &node, MakeCluster("D")) == nullptr);
        pipe->locked = 1;
        RxClusterDefinition* e = MakeCluster("E");
        CHECK(RxPipelineNodeReplaceCluster(pipe, &node, a, e) ==
              pipe);
        CHECK(node.nodeDef->io.clustersOfInterest[0]
                  .clusterDef == e);
        CHECK(RxPipelineNodeReplaceCluster(pipe, &node, a, e) ==
              nullptr); // old no longer present
    }

    // ---- CreateInitData / GetInitData ----
    {
        ResetEngine();
        RxPipelineNode node{};
        void* data = RxPipelineNodeCreateInitData(&node, 16);
        CHECK(data != nullptr);
        CHECK(node.initializationDataSize == 16);
        CHECK(RxPipelineNodeGetInitData(&node) == data);
        void* data2 = RxPipelineNodeCreateInitData(&node, 8);
        CHECK(data2 != nullptr);
        CHECK(Logged("free")); // old block freed
        g_failMalloc = true;
        CHECK(RxPipelineNodeCreateInitData(&node, 4) == nullptr);
        CHECK(node.initializationData == nullptr);
        CHECK(node.initializationDataSize == 0);
        CHECK(g_lastErrorCode ==
              static_cast<int32>(0x80000013));
        CHECK(g_lastErrorArg == 4);
    }

    // ---- Lock / AddFragment / Unlock / Lock cycle ----
    {
        ResetEngine();
        RxPipeline* pipe = MakePipeline();
        RxNodeDefinition* defA = MakeDef("A", 1);
        RxNodeDefinition* defB = MakeDef("B", 0);
        AddCallbacks(defA);
        AddCallbacks(defB);
        CHECK(RxLockedPipeUnlock(pipe) == nullptr);
        CHECK(g_lastErrorCode == 0x34);
        CHECK(RxPipelineLock(pipe) == pipe);
        CHECK(pipe->locked == 1);
        CHECK(pipe->superBlock != nullptr);
        CHECK(pipe->superBlockSize == 8 * 0xE0);
        CHECK(RxPipelineLock(pipe) == pipe); // already locked
        uint32 nodeIndex = 99;
        CHECK(RxLockedPipeAddFragment(pipe, &nodeIndex, defA,
                                      defB, nullptr) == pipe);
        CHECK(nodeIndex == 0);
        CHECK(pipe->numNodes == 2);
        CHECK(pipe->nodes[0].outputs[0] == 1); // A -> B linked
        CHECK(pipe->nodes[1].numOutputs == 0);
        CHECK(RxLockedPipeGetEntryPoint(pipe) ==
              &pipe->nodes[0]);
        CHECK(RxLockedPipeSetEntryPoint(pipe, &pipe->nodes[1]) ==
              pipe);
        CHECK(pipe->entryPoint == 1);
        CHECK(RxLockedPipeSetEntryPoint(pipe, &pipe->nodes[0]) ==
              pipe);
        // AddPath/DeletePath round trip on a fresh output.
        uint32 output = ~0u;
        CHECK(RxLockedPipeAddPath(pipe, &output,
                                  &pipe->nodes[1]) == pipe);
        CHECK(output == 1);
        CHECK(RxLockedPipeAddPath(pipe, &output,
                                  &pipe->nodes[1]) == nullptr);
        CHECK(RxLockedPipeDeletePath(pipe, &output,
                                     &pipe->nodes[0]) ==
              nullptr);
        CHECK(RxLockedPipeDeletePath(pipe, &output,
                                     &pipe->nodes[1]) == pipe);
        CHECK(output == ~0u);

        g_log.clear();
        CHECK(RxLockedPipeUnlock(pipe) == pipe);
        CHECK(pipe->locked == 0);
        CHECK(pipe->entryPoint == 0);
        CHECK(Logged("chase"));
        // Reverse-order init, then reverse-order config.
        CHECK(g_log.size() >= 6);
        CHECK(Logged("nodeInit:B") && Logged("nodeInit:A"));
        CHECK(Logged("pipeNodeInit:B") &&
              Logged("pipeNodeInit:A"));
        CHECK(Logged("config:B") && Logged("config:A"));
        CHECK(defA->InputPipesCnt == 1);
        CHECK(defB->InputPipesCnt == 1);
        CHECK(pipe->nodes[0].outputs[0] == 1);
        CHECK(pipe->nodes[1].outputs == nullptr);
        CHECK(pipe->nodes[0].topSortData == nullptr);

        // Stalac pointers were left bounding the free middle.
        void* mite = StalacMiteAlloc(8);
        CHECK(mite != nullptr);
        void* tite = StalacTiteAlloc(8);
        CHECK(tite != nullptr);
        CHECK(StalacMiteAlloc(0x100000) == nullptr);
        CHECK(g_lastErrorCode ==
              static_cast<int32>(0x80000013));

        g_log.clear();
        CHECK(RxPipelineLock(pipe) == pipe);
        CHECK(Logged("pipeNodeTerm:A") &&
              Logged("pipeNodeTerm:B"));
        CHECK(Logged("nodeTerm:A") && Logged("nodeTerm:B"));
        CHECK(defA->InputPipesCnt == 0);
        CHECK(pipe->nodes[0].slotClusterRefs == nullptr);
        CHECK(pipe->nodes[0].topSortData != nullptr);
    }

    // ---- Unlock errors / top-sort swap ----
    {
        ResetEngine();
        CHECK(RxLockedPipeUnlock(nullptr) == nullptr);
        CHECK(g_lastErrorCode ==
              static_cast<int32>(0x80000016));
        RxPipeline* pipe = MakePipeline();
        RxNodeDefinition* defA = MakeDef("A", 1);
        RxNodeDefinition* defB = MakeDef("B", 1);
        RxPipelineLock(pipe);
        RxLockedPipeAddFragment(pipe, nullptr, defA, defB,
                                nullptr);
        // B is the entry and points back to A: unlock swaps
        // the node order.
        pipe->nodes[1].outputs[0] = 0;
        pipe->nodes[0].outputs[0] = ~0u;
        pipe->entryPoint = 1;
        CHECK(RxLockedPipeUnlock(pipe) == pipe);
        CHECK(pipe->nodes[0].nodeDef == defB);
        CHECK(pipe->nodes[1].nodeDef == defA);
        CHECK(pipe->nodes[0].outputs[0] == 1);
    }
    {
        // Disconnected second node: error 0x22.
        ResetEngine();
        RxPipeline* pipe = MakePipeline();
        RxPipelineLock(pipe);
        RxLockedPipeAddFragment(pipe, nullptr, MakeDef("A", 1),
                                MakeDef("B", 0), nullptr);
        pipe->nodes[0].outputs[0] = ~0u; // disconnect B
        CHECK(RxLockedPipeUnlock(pipe) == nullptr);
        CHECK(g_lastErrorCode == 0x22);
        CHECK(pipe->locked == 1);
    }
    {
        // pipelineNodeInit failure unwinds the initialised
        // tail and restores slots.
        ResetEngine();
        RxPipeline* pipe = MakePipeline();
        RxNodeDefinition* defA = MakeDef("A", 1);
        RxNodeDefinition* defB = MakeDef("B", 0);
        AddCallbacks(defA);
        AddCallbacks(defB);
        defA->nodeMethods.pipelineNodeInit = &PipeNodeInitFail;
        RxPipelineLock(pipe);
        RxLockedPipeAddFragment(pipe, nullptr, defA, defB,
                                nullptr);
        g_log.clear();
        CHECK(RxLockedPipeUnlock(pipe) == nullptr);
        CHECK(Logged("pipeNodeInit:B"));
        CHECK(Logged("pipeNodeInitFail:A"));
        CHECK(Logged("pipeNodeTerm:B")); // unwound
        CHECK(defB->InputPipesCnt == 0);
        CHECK(defA->InputPipesCnt == 0);
        CHECK(pipe->locked == 1);
        CHECK(pipe->nodes[0].topSortData != nullptr);
    }

    // ---- AddFragment failures ----
    {
        ResetEngine(2);
        RxPipeline* pipe = MakePipeline();
        CHECK(RxLockedPipeAddFragment(pipe, nullptr,
                                      MakeDef("A", 0),
                                      nullptr) == nullptr);
        CHECK(g_lastErrorCode == 0x34); // not locked
        RxPipelineLock(pipe);
        CHECK(RxLockedPipeAddFragment(pipe, nullptr, nullptr) ==
              nullptr);
        // Exceeds maxNodesPerPipe.
        CHECK(RxLockedPipeAddFragment(pipe, nullptr,
                                      MakeDef("A", 0),
                                      MakeDef("B", 0),
                                      MakeDef("C", 0),
                                      nullptr) == nullptr);
        CHECK(g_lastErrorCode == 0x2A);
        CHECK(pipe->numNodes == 0);
        // numOutputs >= 33 rejected by _NodeCreate, created
        // nodes cleaned up.
        RxNodeDefinition* big = MakeDef("big", 33);
        CHECK(RxLockedPipeAddFragment(pipe, nullptr,
                                      MakeDef("A", 1), big,
                                      nullptr) == nullptr);
        // 0x29 fires first, then the maxNodes cap check
        // (33 >= 2) overwrites it with 0x2A (TERAMATI).
        CHECK(g_lastErrorCode == 0x2A);
        CHECK(Logged("nodeDestroy:0"));
        CHECK(pipe->numNodes == 0);
    }

    // ---- ReplaceNode / DeleteNode ----
    {
        ResetEngine();
        RxPipeline* pipe = MakePipeline();
        RxNodeDefinition* defA = MakeDef("A", 1);
        RxNodeDefinition* defB = MakeDef("B", 1);
        RxNodeDefinition* defC = MakeDef("C", 2);
        RxPipelineLock(pipe);
        RxLockedPipeAddFragment(pipe, nullptr, defA, defB,
                                nullptr);
        pipe->nodes[1].outputs[0] = ~0u;
        CHECK(RxLockedPipeReplaceNode(pipe, &pipe->nodes[1],
                                      defC) == pipe);
        CHECK(pipe->numNodes == 2); // destroy decremented
        CHECK(pipe->nodes[2].nodeDef == defC);
        CHECK(pipe->nodes[0].outputs[0] == 2); // remapped
        CHECK(Logged("nodeDestroy:1"));
        // Memset quirk: old node's second output slot set.
        CHECK(pipe->nodes[1].outputs[1] == ~0u);
        CHECK(RxLockedPipeDeleteNode(pipe, &pipe->nodes[2]) ==
              pipe);
        CHECK(Logged("nodeDestroy:2"));
        CHECK(RxLockedPipeDeleteNode(pipe, &pipe->nodes[2]) ==
              nullptr); // nodeDef now null
    }

    // ---- Clone ----
    {
        ResetEngine();
        RxPipeline* pipe = MakePipeline();
        pipe->pluginId = 0x1234;
        pipe->pluginData = 0x5678;
        RxPipelineLock(pipe);
        RxNodeDefinition* defA = MakeDef("A", 1);
        RxNodeDefinition* defB = MakeDef("B", 0);
        RxLockedPipeAddFragment(pipe, nullptr, defA, defB,
                                nullptr);
        CHECK(RxPipelineClone(pipe) == nullptr); // locked
        CHECK(RxLockedPipeUnlock(pipe) == pipe);
        void* init = RxPipelineNodeCreateInitData(
            &pipe->nodes[0], 4);
        std::memcpy(init, "abcd", 4);
        RxPipeline* clone = RxPipelineClone(pipe);
        CHECK(clone != nullptr && clone != pipe);
        CHECK(clone->locked == 0);
        CHECK(clone->numNodes == 2);
        CHECK(clone->pluginId == 0x1234);
        CHECK(clone->pluginData == 0x5678);
        CHECK(clone->nodes[0].nodeDef == defA);
        CHECK(clone->nodes[0].outputs[0] == 1);
        CHECK(clone->nodes[0].initializationData != init);
        CHECK(std::memcmp(clone->nodes[0].initializationData,
                          "abcd", 4) == 0);
        CHECK(RxPipelineClone(nullptr) == nullptr);
        RxPipeline* empty = MakePipeline();
        RxPipeline* emptyClone = RxPipelineClone(empty);
        CHECK(emptyClone != nullptr);
        CHECK(emptyClone->numNodes == 0);
    }

    // ---- InsertDebugNode ----
    {
        ResetEngine();
        RxClusterDefinition *x = MakeCluster("X"),
                            *y = MakeCluster("Y");
        RxPipeline* pipe = MakePipeline();
        pipe->packetNumClusterSlots = 2;
        RxPipelineLock(pipe);
        RxNodeDefinition* defBefore = MakeDef("before", 1);
        RxNodeDefinition* defAfter = MakeDef("after", 0);
        RxNodeDefinition* defDebug = MakeDef("debug", 1);
        defBefore->InputPipesCnt = 1;
        defAfter->InputPipesCnt = 1;
        RxLockedPipeAddFragment(pipe, nullptr, defBefore,
                                defAfter, nullptr);
        // Slot cluster refs as chase would have left them.
        RxPipelineCluster* refsBefore[2] = {
            new RxPipelineCluster{x, 0, 0}, nullptr};
        RxPipelineCluster* refsAfter[2] = {
            new RxPipelineCluster{y, 0, 0},
            new RxPipelineCluster{x, 0, 0}};
        pipe->nodes[0].slotClusterRefs = refsBefore;
        pipe->nodes[1].slotClusterRefs = refsAfter;
        pipe->locked = 0; // InsertDebug locks it itself
        RxPipeline* result = RxPipelineInsertDebugNode(
            pipe, &pipe->nodes[0], &pipe->nodes[1], defDebug);
        CHECK(result == pipe);
        CHECK(pipe->locked == 0);
        CHECK(pipe->numNodes == 3);
        // Unlock top-sorts: order is before, debug, after.
        CHECK(pipe->nodes[0].outputs[0] == 1); // before->debug
        CHECK(pipe->nodes[1].outputs[0] == 2); // debug->after
        // Debug def cloned with X and Y requested.
        RxNodeDefinition* debugDef = pipe->nodes[1].nodeDef;
        CHECK(debugDef != defDebug);
        CHECK(debugDef->io.numClustersOfInterest == 2);
        CHECK(debugDef->io.inputRequirements[0] ==
              rxCLREQ_OPTIONAL);
        CHECK(debugDef->io.inputRequirements[1] ==
              rxCLREQ_OPTIONAL);
        // Invalid arguments.
        CHECK(RxPipelineInsertDebugNode(pipe, nullptr, nullptr,
                                        defDebug) == nullptr);
        CHECK(RxPipelineInsertDebugNode(nullptr, &pipe->nodes[0],
                                        &pipe->nodes[1],
                                        defDebug) == nullptr);
    }

    if (failures == 0)
        std::printf("test_p2_define: all checks passed\n");
    return failures ? 1 : 0;
}
