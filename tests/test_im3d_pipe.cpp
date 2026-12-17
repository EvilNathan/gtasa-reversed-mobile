// Host tests for Im3dPipe (im3dpipe.cpp). No device, no
// game process. All externals are already reversed
// elsewhere (P2Core/P2Define/RwIm3D/NodeOpenGLSubmitNoLight),
// so they get weak recording stubs and this TU links
// standalone with Im3dPipe.cpp only.
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/Im3dPipe.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static std::string Join() {
    std::string out;
    for (auto& e : g_log) {
        if (!out.empty())
            out += ",";
        out += e;
    }
    return out;
}

// ---- weak recording stubs: already reversed elsewhere ------------
static RxPipeline g_pipe{};    // created pipeline
static RxPipeline g_locked{};  // Lock result
static RxPipeline g_unlocked{}; // Unlock result
static RxPipeline* g_createResult = &g_pipe;
static RxPipeline* g_lockResult = &g_locked;
static RxPipeline* g_unlockResult = &g_unlocked;
static RxPipeline* g_lockArg = nullptr;
static RxPipeline* g_unlockArg = nullptr;
static RxPipeline* g_destroyArg = nullptr;
static int g_destroyCalls = 0;

__attribute__((weak)) RxPipeline* RxPipelineCreate() {
    Log("Create");
    return g_createResult;
}
__attribute__((weak)) void _rxPipelineDestroy(RxPipeline* pipeline) {
    Log(pipeline ? "Destroy" : "DestroyNull");
    g_destroyArg = pipeline;
    ++g_destroyCalls;
}
__attribute__((weak)) RxPipeline* RxPipelineLock(RxPipeline* pipeline) {
    Log("Lock");
    g_lockArg = pipeline;
    // pluginId must already be 1 when Lock is entered.
    CHECK(pipeline == &g_pipe && pipeline->pluginId == 1);
    return g_lockResult;
}
__attribute__((weak)) RxPipeline* RxLockedPipeUnlock(
    RxPipeline* pipeline) {
    Log("Unlock");
    g_unlockArg = pipeline;
    return g_unlockResult;
}

static RxNodeDefinition g_immDef{};
static RxNodeDefinition g_submitDef{};
__attribute__((weak)) RxNodeDefinition*
RxNodeDefinitionGetOpenGLImmInstance() {
    Log("GetImmDef");
    return &g_immDef;
}
__attribute__((weak)) RxNodeDefinition*
RxNodeDefinitionGetOpenGLSubmitNoLight() {
    Log("GetSubmitDef");
    return &g_submitDef;
}

static RxPipeline* g_fragPipe = nullptr;
static uint32* g_fragIndex = nullptr;
static RxNodeDefinition* g_fragDef = nullptr;
static void* g_fragTerminator = nullptr;
__attribute__((weak)) RxPipeline* RxLockedPipeAddFragment(
    RxPipeline* pipeline, uint32* nodeIndex,
    RxNodeDefinition* first, ...) {
    Log("AddFragment");
    g_fragPipe = pipeline;
    g_fragIndex = nodeIndex;
    g_fragDef = first;
    va_list ap;
    va_start(ap, first);
    g_fragTerminator = va_arg(ap, void*);
    va_end(ap);
    return nullptr; // result must be ignored by the caller
}

static RxPipeline* g_setTransformArg = nullptr;
__attribute__((weak)) RxPipeline* RwIm3DSetTransformPipeline(
    RxPipeline* pipeline) {
    Log(pipeline ? "SetTransform" : "SetTransformNull");
    g_setTransformArg = pipeline;
    return pipeline;
}
static std::vector<int> g_setRenderTypes;
static std::vector<RxPipeline*> g_setRenderPipes;
__attribute__((weak)) RxPipeline* RwIm3DSetRenderPipeline(
    RxPipeline* pipeline, RwPrimitiveType primType) {
    Log("SetRender" + std::to_string((int)primType));
    g_setRenderTypes.push_back((int)primType);
    g_setRenderPipes.push_back(pipeline);
    return pipeline;
}

static void Reset() {
    g_log.clear();
    g_setRenderTypes.clear();
    g_setRenderPipes.clear();
    g_createResult = &g_pipe;
    g_lockResult = &g_locked;
    g_unlockResult = &g_unlocked;
    g_destroyArg = nullptr;
    g_destroyCalls = 0;
    g_setTransformArg = nullptr;
    std::memset(&g_pipe, 0, sizeof(g_pipe));
}

static RxPipeline* Sentinel() { return (RxPipeline*)(uintptr_t)0xB000; }

int main() {
    // Layouts reused from the canonical headers.
    CHECK(sizeof(RxPipeline) == 0x48);
    CHECK(sizeof(rwIm3DRenderPipelines) == 0x30);

    // CreateTransform success: order, pluginId, fragment
    // args, out slot, current-pipeline install.
    Reset();
    RxPipeline* out = Sentinel();
    CHECK(_rwIm3DCreatePlatformTransformPipeline(&out) == 1);
    CHECK(out == &g_unlocked);
    CHECK(Join() ==
          "Create,Lock,GetImmDef,AddFragment,Unlock,SetTransform");
    CHECK(g_lockArg == &g_pipe && g_pipe.pluginId == 1);
    CHECK(g_fragPipe == &g_locked && g_fragIndex == nullptr);
    CHECK(g_fragDef == &g_immDef && g_fragTerminator == nullptr);
    CHECK(g_unlockArg == &g_locked);
    CHECK(g_setTransformArg == &g_unlocked);
    CHECK(g_destroyCalls == 0);

    // Create failure: returns 0, out untouched, nothing else.
    Reset();
    g_createResult = nullptr;
    out = Sentinel();
    CHECK(_rwIm3DCreatePlatformTransformPipeline(&out) == 0);
    CHECK(out == Sentinel());
    CHECK(Join() == "Create");

    // Lock failure: created pipeline destroyed, out untouched.
    Reset();
    g_lockResult = nullptr;
    out = Sentinel();
    CHECK(_rwIm3DCreatePlatformTransformPipeline(&out) == 0);
    CHECK(out == Sentinel());
    CHECK(Join() == "Create,Lock,Destroy");
    CHECK(g_destroyArg == &g_pipe);

    // Unlock failure: destroy(nullptr), locked pipe leaked,
    // out untouched, no Set call.
    Reset();
    g_unlockResult = nullptr;
    out = Sentinel();
    CHECK(_rwIm3DCreatePlatformTransformPipeline(&out) == 0);
    CHECK(out == Sentinel());
    CHECK(Join() ==
          "Create,Lock,GetImmDef,AddFragment,Unlock,DestroyNull");
    CHECK(g_destroyArg == nullptr && g_destroyCalls == 1);

    // CreateRender success: same pipeline in five slots,
    // pointList untouched, Set order 3,5,4,1,2.
    Reset();
    rwIm3DRenderPipelines pipes{};
    pipes.pointList = Sentinel();
    CHECK(_rwIm3DCreatePlatformRenderPipelines(&pipes) == 1);
    CHECK(pipes.triList == &g_unlocked &&
          pipes.triFan == &g_unlocked &&
          pipes.triStrip == &g_unlocked &&
          pipes.lineList == &g_unlocked &&
          pipes.polyLine == &g_unlocked);
    CHECK(pipes.pointList == Sentinel());
    CHECK(Join() ==
          "Create,Lock,GetSubmitDef,AddFragment,Unlock,"
          "SetRender3,SetRender5,SetRender4,SetRender1,SetRender2");
    CHECK(g_fragDef == &g_submitDef);
    for (auto* p : g_setRenderPipes)
        CHECK(p == &g_unlocked);

    // CreateRender failures leave every slot untouched.
    for (int stage = 0; stage < 3; ++stage) {
        Reset();
        if (stage == 0)
            g_createResult = nullptr;
        else if (stage == 1)
            g_lockResult = nullptr;
        else
            g_unlockResult = nullptr;
        rwIm3DRenderPipelines p2;
        for (int i = 0; i < 6; ++i)
            ((RxPipeline**)&p2)[i] = Sentinel();
        CHECK(_rwIm3DCreatePlatformRenderPipelines(&p2) == 0);
        for (int i = 0; i < 6; ++i)
            CHECK(((RxPipeline**)&p2)[i] == Sentinel());
        CHECK(g_setRenderTypes.empty());
    }

    // DestroyTransform: Set(nullptr) first, then destroy
    // and clear the slot.
    Reset();
    out = &g_unlocked;
    _rwIm3DDestroyPlatformTransformPipeline(&out);
    CHECK(out == nullptr);
    CHECK(Join() == "SetTransformNull,Destroy");
    CHECK(g_destroyArg == &g_unlocked);

    // DestroyTransform with null slot: Set still runs, no
    // destroy.
    Reset();
    out = nullptr;
    _rwIm3DDestroyPlatformTransformPipeline(&out);
    CHECK(out == nullptr);
    CHECK(Join() == "SetTransformNull");
    CHECK(g_destroyCalls == 0);

    // DestroyRender: Set(nullptr) x5 in order, destroy
    // triList, clear five slots, pointList untouched.
    Reset();
    rwIm3DRenderPipelines p3{};
    p3.triList = p3.triFan = p3.triStrip = p3.lineList =
        p3.polyLine = &g_unlocked;
    p3.pointList = Sentinel();
    _rwIm3DDestroyPlatformRenderPipelines(&p3);
    CHECK(Join() ==
          "SetRender3,SetRender5,SetRender4,SetRender1,"
          "SetRender2,Destroy");
    CHECK(g_destroyArg == &g_unlocked);
    for (auto* p : g_setRenderPipes)
        CHECK(p == nullptr);
    CHECK(p3.triList == nullptr && p3.triFan == nullptr &&
          p3.triStrip == nullptr && p3.lineList == nullptr &&
          p3.polyLine == nullptr);
    CHECK(p3.pointList == Sentinel());

    // DestroyRender with triList null: Set calls still run,
    // no destroy, other slots keep stale values.
    Reset();
    rwIm3DRenderPipelines p4{};
    p4.triFan = p4.triStrip = p4.lineList = p4.polyLine =
        Sentinel();
    p4.pointList = Sentinel();
    _rwIm3DDestroyPlatformRenderPipelines(&p4);
    CHECK(g_destroyCalls == 0);
    CHECK(g_setRenderTypes.size() == 5);
    CHECK(p4.triFan == Sentinel() && p4.polyLine == Sentinel() &&
          p4.pointList == Sentinel());

    if (failures == 0)
        std::printf("test_im3d_pipe: all checks passed\n");
    return failures ? 1 : 0;
}
