// Host tests for RwIm3D (baim3d.cpp). No device, no game
// process. Already-reversed externals (P2Core.cpp) get weak
// recording stubs up front (out-of-line) so this TU links
// standalone; not-yet-reversed externals get strong
// recording fakes with the original mangled names.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwIm3D.h"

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
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}

// ---- weak stubs: already reversed (P2Core.cpp) -------------------
__attribute__((weak)) void* RwEngineInstance = nullptr; // extern "C" via P2Core.h

static RxHeap g_heap{};
static RxPipeline* g_executeResult = nullptr;
static RxPipeline* g_lastPipeline = nullptr;
static void* g_lastData = nullptr;
static RwBool g_lastHeapReset = -1;
__attribute__((weak)) RxPipeline* RxPipelineExecute(RxPipeline* pipeline,
                                                    void* data,
                                                    RwBool heapReset) {
    Log("Execute");
    g_lastPipeline = pipeline;
    g_lastData = data;
    g_lastHeapReset = heapReset;
    return g_executeResult;
}
__attribute__((weak)) RxHeap* RxHeapGetGlobalHeap() {
    Log("GetGlobalHeap");
    return &g_heap;
}

// ---- strong fakes: not yet reversed ------------------------------
static uint16 g_allocBuf[8];
static uint32 g_lastAllocSize = 0;
static void* g_lastFree = nullptr;
void* RxHeapAlloc(RxHeap* heap, uint32 size) {
    Log("HeapAlloc");
    CHECK(heap == &g_heap);
    g_lastAllocSize = size;
    std::memset(g_allocBuf, 0xEE, sizeof(g_allocBuf));
    return g_allocBuf;
}
void RxHeapFree(RxHeap* heap, void* mem) {
    Log("HeapFree");
    CHECK(heap == &g_heap);
    g_lastFree = mem;
}

static int32 g_lastErrorCode = -1;
static int32 g_lastErrorArg = -1;
int32 _rwerror(int32 code, ...) {
    Log("rwerror");
    g_lastErrorCode = code;
    g_lastErrorArg = -1;
    if (code == 0x25) {
        va_list ap;
        va_start(ap, code);
        g_lastErrorArg = va_arg(ap, int32);
        va_end(ap);
    }
    return 0x1000 + code;
}
static RwError g_lastError{-1, -1};
void RwErrorSet(RwError* error) {
    Log("ErrorSet");
    g_lastError = *error;
}

static RxPipeline* Pipe(uintptr_t n) { return (RxPipeline*)n; }
static RwBool g_createTransformOk = 1;
static RwBool g_createRenderOk = 1;
RwBool _rwIm3DCreatePlatformTransformPipeline(RxPipeline** pipeline) {
    Log("CreateTransform");
    *pipeline = Pipe(0xA000);
    return g_createTransformOk;
}
RwBool _rwIm3DCreatePlatformRenderPipelines(
    rwIm3DRenderPipelines* pipelines) {
    Log("CreateRender");
    pipelines->triList = Pipe(0xA003);
    pipelines->triFan = Pipe(0xA005);
    pipelines->triStrip = Pipe(0xA004);
    pipelines->lineList = Pipe(0xA001);
    pipelines->polyLine = Pipe(0xA002);
    pipelines->pointList = Pipe(0xA006);
    return g_createRenderOk;
}
void _rwIm3DDestroyPlatformTransformPipeline(RxPipeline**) {
    Log("DestroyTransform");
}
void _rwIm3DDestroyPlatformRenderPipelines(rwIm3DRenderPipelines*) {
    Log("DestroyRender");
}

// ---- fixture ------------------------------------------------------
alignas(16) static uint8 g_storage[0x200];
static const int32 kOffset = 0x40;
static int32 g_instanceTag = 0;
static void* g_instance = &g_instanceTag;

static rwImmediGlobals* G() { return _rwIm3DGlobals; }

static void OpenOk() {
    g_log.clear();
    g_createTransformOk = 1;
    g_createRenderOk = 1;
    std::memset(g_storage, 0x5A, sizeof(g_storage));
    RwEngineInstance = g_storage;
    _rwIm3DModule = {0, 0};
    _rwIm3DGlobals = nullptr;
    CHECK(_rwIm3DOpen(g_instance, kOffset, 999) == g_instance);
    CHECK(_rwIm3DModule.globalsOffset == kOffset);
    CHECK(_rwIm3DModule.numInstances == 1);
    CHECK((uint8*)_rwIm3DGlobals == g_storage + kOffset);
    CHECK(LogCount("CreateTransform") == 1);
    CHECK(LogCount("CreateRender") == 1);
    // Current pipelines stay null; only platform ones exist.
    CHECK(G()->im3DTransformPipeline == nullptr);
    CHECK(G()->im3DRenderPipelines.triList == nullptr);
    CHECK(G()->platformIm3DTransformPipeline == Pipe(0xA000));
    CHECK(G()->curPool.elements == nullptr);
    CHECK(G()->curPool.numElements == 0);
}

int main() {
    // Open failure: transform create fails -> render create
    // skipped, both destroys still run, offset/globals kept.
    {
        std::memset(g_storage, 0x5A, sizeof(g_storage));
        RwEngineInstance = g_storage;
        _rwIm3DModule = {0, 0};
        g_createTransformOk = 0;
        g_createRenderOk = 1;
        g_log.clear();
        CHECK(_rwIm3DOpen(g_instance, kOffset, 0) == nullptr);
        CHECK(LogCount("CreateRender") == 0);
        CHECK(LogCount("DestroyRender") == 1);
        CHECK(LogCount("DestroyTransform") == 1);
        CHECK(_rwIm3DModule.numInstances == 0);
        CHECK(_rwIm3DModule.globalsOffset == kOffset);
        CHECK((uint8*)_rwIm3DGlobals == g_storage + kOffset);
    }
    // Open failure: render create fails.
    {
        _rwIm3DModule = {0, 0};
        g_createTransformOk = 1;
        g_createRenderOk = 0;
        g_log.clear();
        CHECK(_rwIm3DOpen(g_instance, kOffset, 0) == nullptr);
        CHECK(LogCount("CreateRender") == 1);
        CHECK(LogCount("DestroyRender") == 1);
        CHECK(LogCount("DestroyTransform") == 1);
        CHECK(_rwIm3DModule.numInstances == 0);
    }

    OpenOk();
    CHECK(_rwIm3DGetPool() == &G()->curPool);

    // Get/Set transform pipeline, null restores platform.
    CHECK(RwIm3DGetTransformPipeline() == nullptr);
    CHECK(RwIm3DSetTransformPipeline(Pipe(0xB000)) == Pipe(0xB000));
    CHECK(RwIm3DGetTransformPipeline() == Pipe(0xB000));
    CHECK(RwIm3DSetTransformPipeline(nullptr) == Pipe(0xA000));
    CHECK(RwIm3DGetTransformPipeline() == Pipe(0xA000));

    // Get/Set render pipelines for every prim type 1..6.
    const RwPrimitiveType kTypes[6] = {
        rwPRIMTYPELINELIST, rwPRIMTYPEPOLYLINE, rwPRIMTYPETRILIST,
        rwPRIMTYPETRISTRIP, rwPRIMTYPETRIFAN,    rwPRIMTYPEPOINTLIST};
    for (int i = 0; i < 6; i++) {
        CHECK(RwIm3DGetRenderPipeline(kTypes[i]) == nullptr);
        CHECK(RwIm3DSetRenderPipeline(nullptr, kTypes[i]) ==
              Pipe(0xA001 + i));
        CHECK(RwIm3DGetRenderPipeline(kTypes[i]) == Pipe(0xA001 + i));
        CHECK(RwIm3DSetRenderPipeline(Pipe(0xB001 + i), kTypes[i]) ==
              Pipe(0xB001 + i));
        CHECK(RwIm3DGetRenderPipeline(kTypes[i]) == Pipe(0xB001 + i));
    }
    // Invalid prim types error 0x25 with the type as argument.
    for (RwPrimitiveType bad :
         {rwPRIMTYPENAPRIMTYPE, (RwPrimitiveType)7, (RwPrimitiveType)-1}) {
        g_log.clear();
        CHECK(RwIm3DGetRenderPipeline(bad) == nullptr);
        CHECK(g_lastErrorCode == 0x25 && g_lastErrorArg == (int32)bad);
        CHECK(g_lastError.pluginID == 0);
        CHECK(g_lastError.errorCode == 0x1000 + 0x25);
        CHECK(RwIm3DSetRenderPipeline(Pipe(0xB000), bad) == nullptr);
        CHECK(RwIm3DSetRenderPipeline(nullptr, bad) == nullptr);
    }

    // Render calls without a transform: error 0x23. Primitive/
    // Triangle/Line still fetch the global heap, Indexed not.
    g_log.clear();
    CHECK(RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, nullptr, 3) == 0);
    CHECK(g_lastErrorCode == 0x23);
    CHECK(LogCount("GetGlobalHeap") == 0);
    CHECK(RwIm3DRenderPrimitive(rwPRIMTYPETRILIST) == 0);
    CHECK(LogCount("GetGlobalHeap") == 1);
    CHECK(RwIm3DRenderTriangle(0, 1, 2) == 0);
    CHECK(LogCount("GetGlobalHeap") == 2);
    CHECK(RwIm3DRenderLine(0, 1) == 0);
    CHECK(LogCount("GetGlobalHeap") == 3);
    CHECK(LogCount("Execute") == 0);
    CHECK(RwIm3DEnd() == 0);

    // Transform: too many vertices.
    static uint8 verts[0x100];
    auto* vptr = (RxObjSpace3DVertex*)verts;
    g_log.clear();
    CHECK(RwIm3DTransform(vptr, 0x10001, nullptr, 0) == nullptr);
    CHECK(g_lastErrorCode == 0x32);
    CHECK(LogCount("Execute") == 0);
    CHECK(G()->curPool.elements == nullptr);

    // Transform ok: flags get 0x18 ORed, packet is &curPool,
    // heapReset=1, returns the vertex pointer.
    g_executeResult = Pipe(0xC000);
    G()->curPool.pad = 0x1234;
    CHECK(RwIm3DTransform(vptr, 4, (RwMatrixTag*)0xD000, 0x01) == vptr);
    CHECK(G()->curPool.numElements == 4);
    CHECK(G()->curPool.elements == verts);
    CHECK(G()->curPool.stride == 0x24);
    CHECK(G()->curPool.pad == 0x1234); // untouched
    CHECK(G()->curPool.stash.flags == 0x19);
    CHECK(G()->curPool.stash.ltm == (RwMatrixTag*)0xD000);
    CHECK(g_lastPipeline == Pipe(0xA000));
    CHECK(g_lastData == (void*)&G()->curPool);
    CHECK(g_lastHeapReset == 1);

    // Execute failure returns null but keeps the pool filled.
    g_executeResult = nullptr;
    CHECK(RwIm3DTransform(vptr, 4, nullptr, 0) == nullptr);
    CHECK(G()->curPool.elements == verts);
    g_executeResult = Pipe(0xC000);

    // 0x10000 vertices pass and truncate numElements to 0.
    CHECK(RwIm3DTransform(vptr, 0x10000, nullptr, 0) == vptr);
    CHECK(G()->curPool.numElements == 0);
    CHECK(RwIm3DTransform(vptr, 4, nullptr, 0x01) == vptr);

    // IndexedPrimitive: pipeline per type, count truncation.
    static uint16 indices[16];
    struct {
        RwPrimitiveType type;
        int32 numIn;
        uint32 numOut;
        uintptr_t pipe;
    } kIndexed[] = {
        {rwPRIMTYPELINELIST, 7, 6, 0xB001},
        {rwPRIMTYPELINELIST, -3, (uint32)-2, 0xB001},
        {rwPRIMTYPEPOLYLINE, 7, 7, 0xB002},
        {rwPRIMTYPETRILIST, 8, 6, 0xB003},
        {rwPRIMTYPETRILIST, -4, (uint32)-3, 0xB003},
        {rwPRIMTYPETRISTRIP, -5, (uint32)-5, 0xB004},
        {rwPRIMTYPETRIFAN, 5, 5, 0xB005},
    };
    for (auto& c : kIndexed) {
        g_log.clear();
        CHECK(RwIm3DRenderIndexedPrimitive(c.type, indices, c.numIn) == 1);
        CHECK(g_lastPipeline == Pipe(c.pipe));
        CHECK(g_lastData == (void*)&G()->curPool.stash);
        CHECK(g_lastHeapReset == 0);
        CHECK(G()->curPool.stash.pipeline == Pipe(c.pipe));
        CHECK(G()->curPool.stash.primType == c.type);
        CHECK(G()->curPool.stash.indices == indices);
        CHECK(G()->curPool.stash.numIndices == c.numOut);
        CHECK(G()->curPool.stash.flags == 0x19); // survives
        CHECK(LogCount("GetGlobalHeap") == 0);
    }
    // Point list / invalid: error, null pipeline executed.
    for (RwPrimitiveType bad : {rwPRIMTYPEPOINTLIST,
                                rwPRIMTYPENAPRIMTYPE}) {
        CHECK(RwIm3DRenderIndexedPrimitive(bad, indices, 9) == 1);
        CHECK(g_lastErrorCode == 0x25 && g_lastErrorArg == (int32)bad);
        CHECK(g_lastPipeline == nullptr);
        CHECK(G()->curPool.stash.numIndices == 9);
    }
    g_executeResult = nullptr;
    CHECK(RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, indices, 3) == 0);
    g_executeResult = Pipe(0xC000);

    // RenderPrimitive: indices null, count = numElements.
    g_log.clear();
    CHECK(RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP) == 1);
    CHECK(LogCount("GetGlobalHeap") == 1); // fetched, discarded
    CHECK(g_lastPipeline == Pipe(0xB004));
    CHECK(G()->curPool.stash.indices == nullptr);
    CHECK(G()->curPool.stash.numIndices == 4);
    CHECK(RwIm3DRenderPrimitive(rwPRIMTYPEPOINTLIST) == 1);
    CHECK(g_lastErrorCode == 0x25);
    CHECK(g_lastPipeline == nullptr);
    CHECK(G()->curPool.stash.numIndices == 4);

    // Triangle: heap indices, truncated to uint16, freed after.
    g_log.clear();
    CHECK(RwIm3DRenderTriangle(0x10001, 2, -1) == 1);
    CHECK(g_lastAllocSize == 6);
    CHECK(g_allocBuf[0] == 1 && g_allocBuf[1] == 2 &&
          g_allocBuf[2] == 0xFFFF);
    CHECK(g_lastPipeline == Pipe(0xB003));
    CHECK(G()->curPool.stash.primType == rwPRIMTYPETRILIST);
    CHECK(G()->curPool.stash.numIndices == 3);
    CHECK(g_lastFree == g_allocBuf);
    CHECK(LogCount("HeapFree") == 1);

    // Line.
    g_log.clear();
    CHECK(RwIm3DRenderLine(5, 0x10006) == 1);
    CHECK(g_lastAllocSize == 4);
    CHECK(g_allocBuf[0] == 5 && g_allocBuf[1] == 6);
    CHECK(g_lastPipeline == Pipe(0xB001));
    CHECK(G()->curPool.stash.primType == rwPRIMTYPELINELIST);
    CHECK(G()->curPool.stash.numIndices == 2);
    CHECK(g_lastFree == g_allocBuf);

    // End clears the whole pool once.
    CHECK(RwIm3DEnd() == 1);
    CHECK(G()->curPool.elements == nullptr);
    CHECK(G()->curPool.numElements == 0);
    CHECK(G()->curPool.stash.flags == 0);
    CHECK(RwIm3DEnd() == 0);

    // Close destroys platform pipelines, decrements, returns
    // the instance; arguments ignored.
    g_log.clear();
    CHECK(_rwIm3DClose(g_instance, 123, 456) == g_instance);
    CHECK(LogCount("DestroyRender") == 1);
    CHECK(LogCount("DestroyTransform") == 1);
    CHECK(_rwIm3DModule.numInstances == 0);

    if (failures == 0)
        std::printf("test_rw_im3d: all checks passed\n");
    return failures ? 1 : 0;
}
