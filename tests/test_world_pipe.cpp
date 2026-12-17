// Host tests for WorldPipe (wrldpipe.cpp, reversed, NOT
// device-verified). Symbols already reversed elsewhere
// (P2Core.cpp RxPipelineCreate/_rxPipelineDestroy +
// _rxPipelineGlobalsOffset, P2Define.cpp RxPipelineLock /
// RxLockedPipeUnlock / RxLockedPipeAddFragment,
// RpPipeWorld.cpp default-pipeline setters, OpenGLLights.cpp
// lights trio, RwTexture.cpp RwEngineInstance) get weak
// recording fakes so the strong definitions win when linked
// together; the not-yet-reversed node-definition getters
// (nodeOpenGL*AllInOne.cpp) get strong recording fakes. The
// setter fakes mimic RpPipeWorld.cpp exactly (nullptr
// substitutes the platform pipeline) so the destroyer
// quirks are observable. No libc/libm/std::/new/delete
// stubs.

#undef NDEBUG
#include "../source/game/Renderer/WorldPipe.h"

#include <cstdarg>
#include <cstdio>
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
static std::string JoinLog() {
    std::string joined;
    for (auto& entry : g_log) {
        if (!joined.empty())
            joined += ",";
        joined += entry;
    }
    return joined;
}
#define CHECK_LOG(expected)                                        \
    do {                                                           \
        if (JoinLog() != (expected)) {                             \
            std::printf("FAIL %s:%d log [%s] != [%s]\n",           \
                        __FILE__, __LINE__, JoinLog().c_str(),     \
                        expected);                                 \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- fake engine + rwPipeGlobals block -----------------------
alignas(16) static unsigned char g_engine[0x400];
extern "C" {
__attribute__((weak)) void* RwEngineInstance = g_engine;
__attribute__((weak)) int32 _rxPipelineGlobalsOffset = 0x100;
}
static rwPipeGlobals& Globals() {
    return *reinterpret_cast<rwPipeGlobals*>(g_engine + 0x100);
}

// ---- fake pipelines / node definitions -----------------------
static RxPipeline g_pool[16];
static int g_poolUsed;
static RxPipeline g_lockedSentinel;
static RxPipeline g_fragmentSentinel;
static RxPipeline g_unlockSentinel;
static RxPipeline g_oldPlatform;
static RxNodeDefinition g_atomicNodeDef;
static RxNodeDefinition g_worldSectorNodeDef;

static bool g_createFails;
static bool g_lockFails;
static bool g_fragmentReturnsNull;
static bool g_unlockFails;
static RwBool g_attachResult;
static RwBool g_lightsOpenResult;
static RxPipeline* g_unlockArg;
static uint32* g_addNodeIndex;
static RxNodeDefinition* g_addNodeDef;
static void* g_addTerminator;
static RxPipeline* g_addArg;
static RxPipeline* g_destroyed[16];
static int g_destroyCalls;

static void Reset() {
    g_log.clear();
    std::memset(g_engine, 0, sizeof(g_engine));
    std::memset(g_pool, 0, sizeof(g_pool));
    g_poolUsed = 0;
    g_createFails = g_lockFails = g_fragmentReturnsNull =
        g_unlockFails = false;
    g_attachResult = 1;
    g_lightsOpenResult = 1;
    g_unlockArg = nullptr;
    g_addNodeIndex = reinterpret_cast<uint32*>(1);
    g_addNodeDef = nullptr;
    g_addTerminator = reinterpret_cast<void*>(1);
    g_addArg = nullptr;
    g_destroyCalls = 0;
}

// ---- weak fakes: already reversed ----------------------------
__attribute__((weak)) RxPipeline* RxPipelineCreate() {
    g_log.push_back("create");
    if (g_createFails)
        return nullptr;
    return &g_pool[g_poolUsed++];
}
__attribute__((weak)) void _rxPipelineDestroy(
    RxPipeline* pipeline) {
    g_log.push_back("destroy");
    g_destroyed[g_destroyCalls++] = pipeline;
}
__attribute__((weak)) RxPipeline* RxPipelineLock(
    RxPipeline* pipeline) {
    g_log.push_back("lock");
    CHECK(pipeline == &g_pool[g_poolUsed - 1]);
    CHECK(pipeline->pluginId == 2); // stamped before locking
    return g_lockFails ? nullptr : &g_lockedSentinel;
}
__attribute__((weak)) RxPipeline* RxLockedPipeAddFragment(
    RxPipeline* pipeline, uint32* nodeIndex,
    RxNodeDefinition* first, ...) {
    g_log.push_back("addFragment");
    g_addArg = pipeline;
    g_addNodeIndex = nodeIndex;
    g_addNodeDef = first;
    va_list ap;
    va_start(ap, first);
    g_addTerminator = va_arg(ap, void*);
    va_end(ap);
    return g_fragmentReturnsNull ? nullptr : &g_fragmentSentinel;
}
__attribute__((weak)) RxPipeline* RxLockedPipeUnlock(
    RxPipeline* pipeline) {
    g_log.push_back("unlock");
    g_unlockArg = pipeline;
    return g_unlockFails ? nullptr : &g_unlockSentinel;
}
// Setters mimic RpPipeWorld.cpp: nullptr substitutes the
// platform pipeline.
__attribute__((weak)) RxPipeline* RpWorldSetDefaultSectorPipeline(
    RxPipeline* pipeline) {
    g_log.push_back(pipeline ? "setSector" : "setSectorNull");
    if (!pipeline)
        pipeline = Globals().platformWorldSectorPipeline;
    Globals().currentWorldSectorPipeline = pipeline;
    return pipeline;
}
__attribute__((weak)) RxPipeline* RpAtomicSetDefaultPipeline(
    RxPipeline* pipeline) {
    g_log.push_back(pipeline ? "setAtomic" : "setAtomicNull");
    if (!pipeline)
        pipeline = Globals().platformAtomicPipeline;
    Globals().currentAtomicPipeline = pipeline;
    return pipeline;
}
__attribute__((weak)) RwBool _rpOpenGLLightPluginAttach() {
    g_log.push_back("lightAttach");
    return g_attachResult;
}
__attribute__((weak)) RwBool _rwOpenGLLightsOpen() {
    g_log.push_back("lightsOpen");
    return g_lightsOpenResult;
}
__attribute__((weak)) RwBool _rwOpenGLLightsClose() {
    g_log.push_back("lightsClose");
    return 1;
}

// ---- strong fakes: not yet reversed --------------------------
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne() {
    g_log.push_back("nodeAtomic");
    return &g_atomicNodeDef;
}
RxNodeDefinition* RxNodeDefinitionGetOpenGLWorldSectorAllInOne() {
    g_log.push_back("nodeWorldSector");
    return &g_worldSectorNodeDef;
}

int main() {
    // _rxWorldDevicePluginAttach forwards the callee result.
    Reset();
    g_attachResult = 7;
    CHECK(_rxWorldDevicePluginAttach() == 7);
    CHECK_LOG("lightAttach");
    Reset();
    g_attachResult = 0;
    CHECK(_rxWorldDevicePluginAttach() == 0);

    // Material pair: create always 1, destroy empty, the
    // platform material slot is never touched.
    Reset();
    Globals().platformMaterialPipeline = &g_oldPlatform;
    CHECK(_rpCreatePlatformMaterialPipelines() == 1);
    _rpDestroyPlatformMaterialPipelines();
    CHECK_LOG("");
    CHECK(Globals().platformMaterialPipeline == &g_oldPlatform);

    // World-sector create success: stored/default pipeline
    // is the Create pointer, not Lock/AddFragment/Unlock's.
    Reset();
    CHECK(_rpCreatePlatformWorldSectorPipelines() == 1);
    CHECK_LOG("create,lock,nodeWorldSector,addFragment,unlock,"
              "setSector");
    CHECK(Globals().platformWorldSectorPipeline == &g_pool[0]);
    CHECK(Globals().currentWorldSectorPipeline == &g_pool[0]);
    CHECK(g_pool[0].pluginId == 2);
    CHECK(g_addArg == &g_lockedSentinel);
    CHECK(g_addNodeIndex == nullptr);
    CHECK(g_addNodeDef == &g_worldSectorNodeDef);
    CHECK(g_addTerminator == nullptr);
    CHECK(g_unlockArg == &g_fragmentSentinel);
    CHECK(g_destroyCalls == 0);

    // Existing platform pipeline is overwritten, not
    // destroyed.
    Reset();
    Globals().platformWorldSectorPipeline = &g_oldPlatform;
    CHECK(_rpCreatePlatformWorldSectorPipelines() == 1);
    CHECK(Globals().platformWorldSectorPipeline == &g_pool[0]);
    CHECK(g_destroyCalls == 0);

    // World-sector create failures.
    Reset();
    g_createFails = true;
    Globals().platformWorldSectorPipeline = &g_oldPlatform;
    CHECK(_rpCreatePlatformWorldSectorPipelines() == 0);
    CHECK_LOG("create");
    CHECK(Globals().platformWorldSectorPipeline == &g_oldPlatform);

    Reset();
    g_lockFails = true;
    Globals().platformWorldSectorPipeline = &g_oldPlatform;
    CHECK(_rpCreatePlatformWorldSectorPipelines() == 0);
    CHECK_LOG("create,lock,destroy");
    CHECK(g_destroyed[0] == &g_pool[0]);
    CHECK(Globals().platformWorldSectorPipeline == &g_oldPlatform);

    // AddFragment null feeds Unlock(null) unchecked.
    Reset();
    g_fragmentReturnsNull = true;
    g_unlockFails = true;
    CHECK(_rpCreatePlatformWorldSectorPipelines() == 0);
    CHECK_LOG("create,lock,nodeWorldSector,addFragment,unlock,"
              "destroy");
    CHECK(g_unlockArg == nullptr);
    CHECK(g_destroyed[0] == &g_pool[0]);
    CHECK(Globals().platformWorldSectorPipeline == nullptr);

    Reset();
    g_unlockFails = true;
    CHECK(_rpCreatePlatformWorldSectorPipelines() == 0);
    CHECK(g_unlockArg == &g_fragmentSentinel);
    CHECK(g_destroyed[0] == &g_pool[0]);

    // World-sector destroy: setter(nullptr) substitutes the
    // platform pipeline into current, which then dangles.
    Reset();
    Globals().platformWorldSectorPipeline = &g_pool[0];
    Globals().currentWorldSectorPipeline = &g_oldPlatform;
    _rpDestroyPlatformWorldSectorPipelines();
    CHECK_LOG("setSectorNull,destroy");
    CHECK(g_destroyed[0] == &g_pool[0]);
    CHECK(Globals().platformWorldSectorPipeline == nullptr);
    CHECK(Globals().currentWorldSectorPipeline == &g_pool[0]);
    // Second destroy: no platform pipeline, current cleared
    // by the substitution, nothing destroyed.
    g_log.clear();
    _rpDestroyPlatformWorldSectorPipelines();
    CHECK_LOG("setSectorNull");
    CHECK(Globals().currentWorldSectorPipeline == nullptr);
    CHECK(g_destroyCalls == 1);

    // Atomic create success: lights open after store+default.
    Reset();
    CHECK(_rpCreatePlatformAtomicPipelines() == 1);
    CHECK_LOG("create,lock,nodeAtomic,addFragment,unlock,"
              "setAtomic,lightsOpen");
    CHECK(Globals().platformAtomicPipeline == &g_pool[0]);
    CHECK(Globals().currentAtomicPipeline == &g_pool[0]);
    CHECK(g_pool[0].pluginId == 2);
    CHECK(g_addNodeDef == &g_atomicNodeDef);
    CHECK(g_destroyCalls == 0);

    // Atomic lights-open failure: pipeline destroyed, both
    // slots dangle (quirk).
    Reset();
    g_lightsOpenResult = 0;
    CHECK(_rpCreatePlatformAtomicPipelines() == 0);
    CHECK_LOG("create,lock,nodeAtomic,addFragment,unlock,"
              "setAtomic,lightsOpen,destroy");
    CHECK(g_destroyed[0] == &g_pool[0]);
    CHECK(Globals().platformAtomicPipeline == &g_pool[0]);
    CHECK(Globals().currentAtomicPipeline == &g_pool[0]);

    // Atomic early failures never reach lights-open and keep
    // the old platform slot.
    Reset();
    g_createFails = true;
    Globals().platformAtomicPipeline = &g_oldPlatform;
    CHECK(_rpCreatePlatformAtomicPipelines() == 0);
    CHECK_LOG("create");
    CHECK(Globals().platformAtomicPipeline == &g_oldPlatform);

    Reset();
    g_lockFails = true;
    Globals().platformAtomicPipeline = &g_oldPlatform;
    CHECK(_rpCreatePlatformAtomicPipelines() == 0);
    CHECK_LOG("create,lock,destroy");
    CHECK(Globals().platformAtomicPipeline == &g_oldPlatform);

    Reset();
    g_unlockFails = true;
    Globals().platformAtomicPipeline = &g_oldPlatform;
    CHECK(_rpCreatePlatformAtomicPipelines() == 0);
    CHECK_LOG("create,lock,nodeAtomic,addFragment,unlock,"
              "destroy");
    CHECK(Globals().platformAtomicPipeline == &g_oldPlatform);

    // Atomic destroy: setter(nullptr), destroy+clear, lights
    // close last; current dangles.
    Reset();
    Globals().platformAtomicPipeline = &g_pool[0];
    Globals().currentAtomicPipeline = &g_oldPlatform;
    _rpDestroyPlatformAtomicPipelines();
    CHECK_LOG("setAtomicNull,destroy,lightsClose");
    CHECK(g_destroyed[0] == &g_pool[0]);
    CHECK(Globals().platformAtomicPipeline == nullptr);
    CHECK(Globals().currentAtomicPipeline == &g_pool[0]);
    // Again with no platform pipeline: lights still close.
    g_log.clear();
    _rpDestroyPlatformAtomicPipelines();
    CHECK_LOG("setAtomicNull,lightsClose");
    CHECK(Globals().currentAtomicPipeline == nullptr);
    CHECK(g_destroyCalls == 1);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all world pipe tests passed\n");
    return 0;
}
