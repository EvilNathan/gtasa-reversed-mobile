// Host tests for RwDevice (badevice.cpp). No device, no game
// process. Symbols already reversed in other TUs (frame/image/
// texture module open/close, RwImageSetGamma) are stubbed weak at
// the front so this TU links standalone; the not-yet-reversed
// RenderWare externals get strong recording fakes with the
// original mangled names.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwDevice.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// RwEngineInstance is defined by RwTexture.cpp in the full build;
// this standalone test provides it.
void* RwEngineInstance = nullptr;

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}

// ---- weak stubs: already reversed elsewhere -----------------------
__attribute__((weak)) void* _rwFrameOpen(void* i, int32, int32) { return i; }
__attribute__((weak)) void* _rwFrameClose(void* i, int32, int32) { return i; }
__attribute__((weak)) void* _rwImageOpen(void* i, int32, int32) { return i; }
__attribute__((weak)) void* _rwImageClose(void* i, int32, int32) { return i; }
__attribute__((weak)) void* _rwTextureOpen(void* i, int32, int32) { return i; }
__attribute__((weak)) void* _rwTextureClose(void* i, int32, int32) {
    return i;
}
static float g_gamma = 0;
__attribute__((weak)) RwBool RwImageSetGamma(float gamma) {
    g_gamma = gamma;
    Log("setGamma");
    return 1;
}

// ---- strong fakes: not yet reversed -------------------------------
static int32 g_lastErrorArg = 0;
int32 _rwerror(int32 code, ...) {
    g_lastErrorArg = code;
    Log("rwerror:" + std::to_string(code));
    return 777;
}
void RwErrorSet(RwError* error) {
    Log("errorSet:" + std::to_string(error->pluginID) + ":" +
        std::to_string(error->errorCode));
}
static int32 g_addPluginResult = 0x288;
static int g_addPluginCalls = 0;
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry*, int32 size,
                                 uint32 pluginID, RwPluginObjectConstructor,
                                 RwPluginObjectDestructor,
                                 RwPluginObjectCopy copy) {
    Log("addPlugin:" + std::to_string(size) + ":" +
        std::to_string(pluginID) + ":" + (copy ? "copy" : "nocopy"));
    g_addPluginCalls++;
    return g_addPluginResult;
}
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry*,
                                       uint32 pluginID) {
    Log("pluginOffset:" + std::to_string(pluginID));
    return 0x30;
}
static bool g_initObjectOk = true;
void* _rwPluginRegistryInitObject(const RwPluginRegistry*, void* object) {
    Log("initObject");
    return g_initObjectOk ? object : nullptr;
}
void _rwPluginRegistryDeInitObject(const RwPluginRegistry*, void*) {
    Log("deInitObject");
}

// Fake device: fpSystem records requests, fails those in g_failReq.
static int g_failReq = -1;
static int32 g_reqOutValue = 42;
static RwBool FakeSystem(int32 request, void* out, void* in, int32 numIn) {
    Log("req:" + std::to_string(request) + ":" + std::to_string(numIn));
    if (request == g_failReq)
        return 0;
    if (request == 4) { // fill the open device
        auto* device = static_cast<RwDevice*>(out);
        device->gammaCorrection = 2.2f;
        device->fpSystem = FakeSystem;
    }
    if (out && request != 4 && request != 6 && request != 11 &&
        request != 14)
        *static_cast<int32*>(out) = g_reqOutValue;
    (void)in;
    return 1;
}
static RwDevice g_device = {};
static bool g_deviceOk = true;
RwDevice* _rwDeviceGetHandle() {
    Log("getHandle");
    return g_deviceOk ? &g_device : nullptr;
}

static int g_mallocCalls = 0, g_freeCalls = 0;
static bool g_mallocOk = true;
static void* FakeMalloc(unsigned long size) {
    g_mallocCalls++;
    Log("malloc:" + std::to_string(size));
    return g_mallocOk ? std::calloc(1, size) : nullptr;
}
static void FakeFree(void* ptr) {
    g_freeCalls++;
    Log("free");
    std::free(ptr);
}
static void* FakeRealloc(void* ptr, unsigned long size) {
    return std::realloc(ptr, size);
}
static void* FakeCalloc(unsigned long n, unsigned long size) {
    return std::calloc(n, size);
}
static RwMemoryFunctions g_memFuncs = {FakeMalloc, FakeFree, FakeRealloc,
                                       FakeCalloc};

void _rwFreeListEnable(int32 enable) {
    Log("freeListEnable:" + std::to_string(enable));
}
void* _rwFreeListAllocReal(RwFreeList*) { return nullptr; }
RwFreeList* _rwFreeListFreeReal(RwFreeList* fl, void*) { return fl; }

static std::string g_failStage;
static RwBool Stage(const char* name) {
    Log(name);
    return g_failStage != name;
}
RwBool _rwStringOpen() { return Stage("stringOpen"); }
void _rwStringClose() { Log("stringClose"); }
RwBool _rwMemoryOpen(const RwMemoryFunctions* functions) {
    // The real one installs the functions into the instance.
    auto* globals = static_cast<RwGlobals*>(RwEngineInstance);
    if (functions)
        globals->memoryFuncs = *functions;
    return Stage("memoryOpen");
}
void _rwMemoryClose() { Log("memoryClose"); }
RwBool _rwFileSystemOpen() { return Stage("fileOpen"); }
void _rwFileSystemClose() { Log("fileClose"); }
RwBool _rwPluginRegistryOpen() { return Stage("pluginOpen"); }
void _rwPluginRegistryClose() { Log("pluginClose"); }
int32 _rwPipeAttach() {
    Log("pipeAttach");
    return g_failStage == "pipeAttach" ? -1 : 0;
}
RwBool _rwDeviceRegisterPlugin() { return Stage("deviceRegister"); }

#define MODULE_FAKE(name)                                              \
    void* name(void* i, int32, int32) { return i; }
MODULE_FAKE(_rwErrorOpen)
MODULE_FAKE(_rwErrorClose)
MODULE_FAKE(_rwVectorOpen)
MODULE_FAKE(_rwVectorClose)
MODULE_FAKE(_rwColorOpen)
MODULE_FAKE(_rwColorClose)
MODULE_FAKE(_rwMatrixOpen)
MODULE_FAKE(_rwMatrixClose)
MODULE_FAKE(_rwStreamModuleOpen)
MODULE_FAKE(_rwStreamModuleClose)
MODULE_FAKE(_rwCameraOpen)
MODULE_FAKE(_rwCameraClose)
MODULE_FAKE(_rwRasterOpen)
MODULE_FAKE(_rwRasterClose)
MODULE_FAKE(_rwRenderPipelineOpen)
MODULE_FAKE(_rwRenderPipelineClose)
MODULE_FAKE(_rwIm3DOpen)
MODULE_FAKE(_rwIm3DClose)
MODULE_FAKE(_rwResourcesOpen)
MODULE_FAKE(_rwResourcesClose)

static RwGlobals* Globals() {
    return static_cast<RwGlobals*>(RwEngineInstance);
}
static void InstallStrcpy() {
    using StrcpyFn = char* (*)(char*, const char*);
    *reinterpret_cast<StrcpyFn*>(reinterpret_cast<char*>(RwEngineInstance) +
                                 0x1E0) =
        [](char* dst, const char* src) { return std::strcpy(dst, src); };
}

int main() {
    g_device.fpSystem = FakeSystem;

    CHECK(RwEngineGetVersion() == 0x03060003);
    CHECK(_rwGetNumEngineInstances() == 0);

    // Init: registers 13 modules, pipe attach in the middle.
    CHECK(RwEngineInit(&g_memFuncs, 0, 0x400000) == 1);
    CHECK(Logged("freeListEnable:1"));
    CHECK(g_addPluginCalls == 13);
    CHECK(Logged("addPlugin:8:1039:nocopy"));   // error 0x40F
    CHECK(Logged("addPlugin:48:1025:nocopy"));  // vector 0x401
    CHECK(Logged("addPlugin:0:1037:nocopy"));   // color 0x40D
    CHECK(Logged("addPlugin:568:1030:nocopy")); // image 0x406
    CHECK(Logged("addPlugin:72:1035:nocopy"));  // resources 0x40B
    CHECK(Logged("pipeAttach"));
    CHECK(Logged("deviceRegister"));
    CHECK(Globals()->engineStatus == 1);
    CHECK(Globals()->resArenaInitSize == 0x400000);
    CHECK(Globals()->memoryAlloc == _rwFreeListAllocReal);
    // Second init while initialised: refused, resArena still stored.
    CHECK(RwEngineInit(&g_memFuncs, 1, 123) == 0);
    CHECK(Globals()->resArenaInitSize == 123);
    CHECK(Globals()->memoryAlloc != _rwFreeListAllocReal); // wrappers

    // Open with no params / no device / failing malloc.
    g_log.clear();
    CHECK(RwEngineOpen(nullptr) == 0);
    CHECK(g_lastErrorArg == static_cast<int32>(0x80000016));
    g_deviceOk = false;
    CHECK(RwEngineOpen(reinterpret_cast<RwEngineOpenParams*>(0x1)) == 0);
    g_deviceOk = true;
    g_mallocOk = false;
    RwEngineOpenParams params = {nullptr};
    CHECK(RwEngineOpen(&params) == 0);
    CHECK(g_lastErrorArg == static_cast<int32>(0x80000013));
    g_mallocOk = true;
    CHECK(RwEngineInstance == nullptr); // quirk: left null on alloc fail

    // Successful open; request 4/11 failures would not abort.
    CHECK(RwEngineOpen(&params) == 1);
    InstallStrcpy();
    CHECK(_rwGetNumEngineInstances() == 1);
    CHECK(Globals()->engineStatus == 2);
    CHECK(Logged("req:4:0") && Logged("req:0:0") && Logged("req:11:29"));
    CHECK(Logged("malloc:648"));
    // Opening again: status != 1.
    CHECK(RwEngineOpen(&params) == 0);
    CHECK(g_lastErrorArg == static_cast<int32>(0x80000001));

    // Public request wrappers.
    g_reqOutValue = 7;
    CHECK(RwEngineGetNumSubSystems() == 7);
    CHECK(RwEngineGetCurrentSubSystem() == 7);
    CHECK(RwEngineGetNumVideoModes() == 7);
    CHECK(RwEngineGetCurrentVideoMode() == 7);
    CHECK(RwEngineGetTextureMemorySize() == 7);
    CHECK(RwEngineGetMaxTextureSize() == 7);
    CHECK(RwEngineSetSubSystem(2) == 1);
    CHECK(RwEngineSetVideoMode(3) == 1);
    CHECK(RwEngineSetFocus(1) == 1);
    RwVideoMode mode = {};
    CHECK(RwEngineGetVideoModeInfo(&mode, 0) == &mode);
    RwSubSystemInfo info = {};
    CHECK(RwEngineGetSubSystemInfo(&info, 0) == &info);
    CHECK(RwEngineGetMetrics() == nullptr);
    CHECK(RwEngineRegisterPlugin(16, 0x123, nullptr, nullptr) == 0x288);
    CHECK(RwEngineGetPluginOffset(0x123) == 0x30);

    // Failure quirks per request.
    g_failReq = 13;
    CHECK(RwEngineGetNumSubSystems() == 1); // no error
    g_failReq = 15;
    CHECK(RwEngineGetCurrentSubSystem() == 0); // no error
    g_failReq = 16;
    CHECK(RwEngineSetSubSystem(0) == 1); // quirk
    CHECK(RwEngineSetSubSystem(1) == 0);
    g_failReq = 14;
    std::memset(&info, 0, sizeof(info));
    CHECK(RwEngineGetSubSystemInfo(&info, 0) == &info);
    CHECK(std::strcmp(info.name, "Only rendering sub system") == 0);
    CHECK(RwEngineGetSubSystemInfo(&info, 1) == nullptr);
    g_failReq = 5;
    CHECK(RwEngineGetNumVideoModes() == -1);
    g_failReq = 6;
    CHECK(RwEngineGetVideoModeInfo(&mode, 0) == nullptr);
    g_failReq = 7;
    CHECK(RwEngineSetVideoMode(0) == 0);
    CHECK(Logged("errorSet:0:777"));
    g_failReq = -1;

    // _rwDeviceSystemRequest fallback table.
    RwDevice failing = {};
    failing.fpSystem = [](int32, void*, void*, int32) -> RwBool { return 0; };
    int32 out = 99;
    CHECK(_rwDeviceSystemRequest(&failing, 13, &out, nullptr, 0) == 1);
    CHECK(out == 1);
    char name[80] = {};
    CHECK(_rwDeviceSystemRequest(&failing, 14, name, nullptr, 0) == 1);
    CHECK(std::strcmp(name, "Only rendering sub system") == 0);
    CHECK(_rwDeviceSystemRequest(&failing, 14, name, nullptr, 1) == 0);
    out = 99;
    CHECK(_rwDeviceSystemRequest(&failing, 15, &out, nullptr, 0) == 1);
    CHECK(out == 0);
    CHECK(_rwDeviceSystemRequest(&failing, 16, nullptr, nullptr, 0) == 1);
    CHECK(_rwDeviceSystemRequest(&failing, 16, nullptr, nullptr, 2) == 0);
    CHECK(_rwDeviceSystemRequest(&failing, 17, nullptr, nullptr, 0) == 1);
    CHECK(_rwDeviceSystemRequest(&failing, 18, nullptr, nullptr, 0) == 1);
    CHECK(_rwDeviceSystemRequest(&failing, 99, nullptr, nullptr, 0) == 0);
    // Forwarding success passes through untouched.
    CHECK(_rwDeviceSystemRequest(&g_device, 13, &out, nullptr, 0) == 1);

    // Start / Stop.
    CHECK(RwEngineStart() == 1);
    CHECK(Globals()->engineStatus == 3);
    CHECK(g_gamma == 2.2f);
    CHECK(Logged("req:2:0") && Logged("req:17:0") && Logged("initObject"));
    CHECK(RwEngineStop() == 1);
    CHECK(Globals()->engineStatus == 2);
    CHECK(Logged("req:18:0") && Logged("req:3:0") && Logged("deInitObject"));

    // Term refused while an instance is open.
    CHECK(RwEngineTerm() == 0);
    // Close copies back to staticGlobals and frees the heap block.
    int freesBefore = g_freeCalls;
    CHECK(RwEngineClose() == 1);
    CHECK(g_freeCalls == freesBefore + 1);
    CHECK(_rwGetNumEngineInstances() == 0);
    CHECK(Globals()->engineStatus == 1);
    CHECK(RwEngineTerm() == 1);
    CHECK(Globals()->engineStatus == 0);
    CHECK(Logged("pluginClose") && Logged("fileClose") &&
          Logged("memoryClose"));

    // Init failure unwinds.
    g_log.clear();
    g_failStage = "stringOpen";
    CHECK(RwEngineInit(&g_memFuncs, 0, 0) == 0);
    CHECK(LogCount("stringClose") == 0); // quirk: no cleanup
    g_failStage = "memoryOpen";
    CHECK(RwEngineInit(&g_memFuncs, 0, 0) == 0);
    CHECK(LogCount("stringClose") == 1);
    g_failStage = "pluginOpen";
    CHECK(RwEngineInit(&g_memFuncs, 0, 0) == 0);
    CHECK(Logged("fileClose") && Logged("memoryClose"));
    g_failStage = "";
    g_addPluginResult = -1;
    g_log.clear();
    CHECK(RwEngineInit(&g_memFuncs, 0, 0) == 0);
    CHECK(Logged("pluginClose"));
    CHECK(!Logged("deviceRegister")); // short-circuit
    g_addPluginResult = 0x288;
    g_failStage = "deviceRegister";
    CHECK(RwEngineInit(&g_memFuncs, 0, 0) == 0);
    g_failStage = "";

    // Open rollback when request 0 fails.
    CHECK(RwEngineInit(&g_memFuncs, 0, 0) == 1);
    InstallStrcpy();
    g_failReq = 0;
    freesBefore = g_freeCalls;
    CHECK(RwEngineOpen(&params) == 0);
    CHECK(g_freeCalls == freesBefore + 1);
    CHECK(_rwGetNumEngineInstances() == 0);
    CHECK(Globals()->engineStatus == 1);
    // Request 4 failure does not abort the open (quirk).
    g_failReq = 4;
    CHECK(RwEngineOpen(&params) == 1);
    g_failReq = -1;
    CHECK(RwEngineClose() == 1);
    CHECK(RwEngineTerm() == 1);

    if (failures == 0)
        std::printf("test_rw_device: all checks passed\n");
    return failures ? 1 : 0;
}
