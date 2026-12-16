// Host tests for BaWinEs2 (bawines2.cpp). No device, no
// game process. Already-reversed externals get weak
// recording stubs up front (out-of-line) so this TU links
// standalone; not-yet-reversed externals get strong
// recording fakes with the original mangled names. The
// globals dgGGlobals / RasterExtOffset / renderQueue /
// RQCaps / skipFrame are defined here and must not link
// BaIntoGl.cpp or the original TU definitions.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/BaWinEs2.h"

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
static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static int LogIndex(const std::string& s) {
    for (int i = 0; i < static_cast<int>(g_log.size()); ++i)
        if (g_log[i] == s)
            return i;
    return -1;
}

// ---- globals (see header note) -----------------------------------
RwRwDeviceGlobals dgGGlobals;
int32 RasterExtOffset = -777;
RenderQueue* renderQueue = nullptr;
bool RQCaps[16];
int32 skipFrame = 0;

// ---- weak stubs: already reversed --------------------------------
static int32 g_registerResult = 0x40;
static int32 g_registerSize = -1;
static uint32 g_registerPluginID = 0;
static void* g_registerCtor = nullptr;
static void* g_registerDtor = nullptr;
static void* g_registerCopy = nullptr;
__attribute__((weak)) int32 RwRasterRegisterPlugin(
    int32 size, uint32 pluginID, RwPluginObjectConstructor ctor,
    RwPluginObjectDestructor dtor, RwPluginObjectCopy copy) {
    g_registerSize = size;
    g_registerPluginID = pluginID;
    g_registerCtor = reinterpret_cast<void*>(ctor);
    g_registerDtor = reinterpret_cast<void*>(dtor);
    g_registerCopy = reinterpret_cast<void*>(copy);
    return g_registerResult;
}
static RwBool g_openResult = 1;
__attribute__((weak)) RwBool _rwOpenGLOpen() {
    Log("Open");
    return g_openResult;
}
__attribute__((weak)) void _rwOpenGLClose() { Log("Close"); }
__attribute__((weak)) void _rwOpenGLSetInitialRenderState() {
    Log("SetInitialRenderState");
}
__attribute__((weak)) void _rwOpenGLRenderStateClose() {
    Log("RenderStateClose");
}
static RwDevice g_handleDevice;
__attribute__((weak)) RwDevice* _rwDeviceGetHandle() {
    Log("GetHandle");
    return &g_handleDevice;
}
static bool g_altTarget = false;
__attribute__((weak)) bool emu_IsAltRenderTarget() {
    return g_altTarget;
}
__attribute__((weak)) void emu_SwapAltRenderTarget() {
    Log("SwapAlt");
}
__attribute__((weak)) void emu_BindAltRenderTarget() {
    Log("BindAlt");
}
__attribute__((weak)) void RenderQueue::Finish() {
    Log("Finish");
}
__attribute__((weak)) bool RenderQueue::Process() {
    Log("Process");
    return true;
}
__attribute__((weak)) void RenderQueue::Flush() { Log("Flush"); }
static RQRenderTarget* g_selectTarget = nullptr;
static bool g_selectForce = false;
__attribute__((weak)) void RQRenderTarget::Select(
    RQRenderTarget* target, bool force) {
    g_selectTarget = target;
    g_selectForce = force;
    Log("Select");
}

// ---- strong fakes: not yet reversed ------------------------------
enum RwPlatformID : int32;
void _rwSetES2TextureType(RwPlatformID platformID) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "SetTexType %d",
                  static_cast<int32>(platformID));
    Log(buf);
}
static RwDevice* g_im2dDevice = nullptr;
void _rwOpenGLIm2DOpen(RwDevice* device) {
    g_im2dDevice = device;
    Log("Im2DOpen");
}
static void* g_standards = nullptr;
static int32 g_standardsNum = -1;
void _rwOpenGLSetStandards(
    int32 (**standards)(void*, void*, int32), int32 num) {
    g_standards = reinterpret_cast<void*>(standards);
    g_standardsNum = num;
    Log("SetStandards");
}
int32 _rwOpenGLGetMaxSupportedTextureSize() {
    Log("MaxTexSize");
    return 4096;
}
int32 OS_ScreenGetWidth() { return 1920; }
int32 OS_ScreenGetHeight() { return 1080; }
static int g_arraysArg = -1;
void emu_ArraysProcessQueue(uint8 arg) {
    g_arraysArg = arg;
    Log("ArraysProcessQueue");
}
static void* g_mutexObtained = nullptr;
static void* g_mutexReleased = nullptr;
void OS_MutexObtain(void* mutex) {
    g_mutexObtained = mutex;
    Log("MutexObtain");
}
void OS_MutexRelease(void* mutex) {
    g_mutexReleased = mutex;
    Log("MutexRelease");
}

static void Reset() {
    g_log.clear();
    std::memset(RQCaps, 0, sizeof(RQCaps));
    skipFrame = 0;
    g_altTarget = false;
    g_arraysArg = -1;
    g_mutexObtained = g_mutexReleased = nullptr;
}

int main() {
    // Ctor: bare ret, object returned, memory untouched.
    unsigned char ext[0x28];
    std::memset(ext, 0xA5, sizeof(ext));
    CHECK(_rwGLRasterContextCtor(ext, 0x40, 0x28) == ext);
    for (unsigned char b : ext)
        CHECK(b == 0xA5);

    // RegisterPlugin: size 0x28, id 0x40C, ctor only.
    g_registerResult = 0x40;
    CHECK(_rwDeviceRegisterPlugin() == 1);
    CHECK(RasterExtOffset == 0x40);
    CHECK(g_registerSize == 0x28);
    CHECK(g_registerPluginID == 0x40C);
    CHECK(g_registerCtor ==
          reinterpret_cast<void*>(&_rwGLRasterContextCtor));
    CHECK(g_registerDtor == nullptr);
    CHECK(g_registerCopy == nullptr);
    g_registerResult = 0; // offset 0 is success (quirk)
    CHECK(_rwDeviceRegisterPlugin() == 1);
    CHECK(RasterExtOffset == 0);
    g_registerResult = -1; // stored even on failure
    CHECK(_rwDeviceRegisterPlugin() == 0);
    CHECK(RasterExtOffset == -1);

    // _rwOpenGLSystem: full request table.
    int32 out[4];
    auto sys = [&](int32 req, int32 numIn = 0) {
        std::memset(out, 0x5A, sizeof(out));
        return _rwOpenGLSystem(req, out, nullptr, numIn);
    };
    Reset();
    g_openResult = 1;
    CHECK(sys(0) == 1);
    CHECK(Logged("Open"));
    g_openResult = 0;
    CHECK(sys(0) == 0);
    g_openResult = 7; // any nonzero normalises to 1
    CHECK(sys(0) == 1);
    Reset();
    CHECK(sys(1) == 1);
    CHECK(Logged("Close"));

    // Case 2: caps checked 5, 4, 3; last match wins.
    Reset();
    RQCaps[3] = RQCaps[4] = RQCaps[5] = true;
    CHECK(sys(2) == 1);
    CHECK(LogIndex("SetTexType 11") >= 0);
    CHECK(LogIndex("SetTexType 11") < LogIndex("SetTexType 12"));
    CHECK(LogIndex("SetTexType 12") < LogIndex("SetTexType 10"));
    CHECK(LogIndex("SetTexType 10") <
          LogIndex("SetInitialRenderState"));
    Reset();
    RQCaps[4] = true;
    CHECK(sys(2) == 1);
    CHECK(Logged("SetTexType 12"));
    CHECK(!Logged("SetTexType 10"));
    CHECK(!Logged("SetTexType 11"));
    Reset();
    CHECK(sys(2) == 1);
    CHECK(Logged("SetInitialRenderState"));
    CHECK(g_log.size() == 1);

    Reset();
    CHECK(sys(3) == 1);
    CHECK(Logged("RenderStateClose"));

    // Case 4: device copied, Im2D opened on the copy,
    // memFuncs = in.
    Reset();
    std::memset(&g_handleDevice, 0x3C, sizeof(g_handleDevice));
    RwDevice deviceOut;
    std::memset(&deviceOut, 0, sizeof(deviceOut));
    int32 memFuncsSentinel = 0;
    dgGGlobals.memFuncs = nullptr;
    CHECK(_rwOpenGLSystem(4, &deviceOut, &memFuncsSentinel, 0) ==
          1);
    CHECK(std::memcmp(&deviceOut, &g_handleDevice,
                      sizeof(RwDevice)) == 0);
    CHECK(g_im2dDevice == &deviceOut);
    CHECK(dgGGlobals.memFuncs ==
          reinterpret_cast<RwMemoryFunctions*>(
              &memFuncsSentinel));

    CHECK(sys(5) == 1);
    CHECK(out[0] == 1);
    CHECK(sys(6, 0) == 1);
    CHECK(out[0] == 1920 && out[1] == 1080);
    CHECK(out[2] == 32 && out[3] == 1);
    CHECK(sys(6, 1) == 0);
    CHECK(out[0] == 0x5A5A5A5A); // untouched
    CHECK(sys(6, -1) == 0);
    for (int32 req : {7, 8, 9, 18}) {
        CHECK(sys(req) == 1);
        CHECK(out[0] == 0x5A5A5A5A);
    }
    for (int32 req : {10, 15}) {
        CHECK(sys(req) == 1);
        CHECK(out[0] == 0);
    }
    Reset();
    CHECK(sys(11, 42) == 1);
    CHECK(g_standards == static_cast<void*>(out));
    CHECK(g_standardsNum == 42);
    CHECK(Logged("SetStandards"));
    CHECK(sys(19) == 1);
    CHECK(out[0] == 4096);
    std::memset(out, 0xAB, sizeof(out));
    CHECK(_rwOpenGLSystem(22, out, nullptr, 0) == 1);
    CHECK(out[0] == static_cast<int32>(0xABAB0002)); // uint16 only
    for (int32 req : {12, 13, 14, 16, 17, 20, 21, 23, 100, -1}) {
        CHECK(sys(req) == 0);
        CHECK(out[0] == 0x5A5A5A5A);
    }

    // Getters / stencil.
    CHECK(_rwOpenGLGetEngineWindowHeight() == 1080);
    CHECK(_rwOpenGLGetEngineZBufferDepth() == 16);
    CHECK(_rwOpenGLSelectStencilBufferDepth(0) == 1);
    CHECK(_rwOpenGLSelectStencilBufferDepth(24) == 1);
    unsigned char depthBuf[2] = {0xEE, 0xEE};
    CHECK(_rwOpenGLGetStencilBufferDepth(depthBuf) == 1);
    CHECK(depthBuf[0] == 8);
    CHECK(depthBuf[1] == 0xEE);

    // ShowRaster: normal swap queueing.
    alignas(RenderQueue) static char queueStorage[sizeof(RenderQueue)];
    RenderQueue& queue =
        *reinterpret_cast<RenderQueue*>(queueStorage);
    static char buffer[0x2000];
    auto setupQueue = [&]() {
        std::memset(queueStorage, 0, sizeof(queueStorage));
        std::memset(buffer, 0x77, sizeof(buffer));
        queue.queueStart = buffer;
        queue.queueEnd = buffer + sizeof(buffer);
        queue.renderPointer = buffer;
        queue.mainPointer = buffer;
        queue.mainWorkPointer = buffer;
        queue.commandMutex =
            reinterpret_cast<void*>(static_cast<uintptr_t>(0x1234));
        renderQueue = &queue;
    };
    Reset();
    setupQueue();
    queue.useMutex = true;
    queue.multiThread = false;
    CHECK(_rwOpenGLRasterShowRaster(nullptr, nullptr, 0) == 1);
    CHECK(*reinterpret_cast<int32*>(buffer) == rqSwapBuffers);
    CHECK(queue.curQueueingCommand == rqSwapBuffers);
    CHECK(queue.mainWorkPointer == buffer + 4);
    CHECK(queue.mainPointer == buffer + 4);
    CHECK(g_mutexObtained == queue.commandMutex);
    CHECK(g_mutexReleased == queue.commandMutex);
    CHECK(LogIndex("Finish") < LogIndex("MutexObtain"));
    CHECK(LogIndex("MutexObtain") < LogIndex("MutexRelease"));
    CHECK(LogIndex("MutexRelease") < LogIndex("Process"));
    CHECK(LogIndex("Process") < LogIndex("ArraysProcessQueue"));
    CHECK(LogIndex("ArraysProcessQueue") < LogIndex("Select"));
    CHECK(!Logged("Flush"));
    CHECK(!Logged("SwapAlt"));
    CHECK(!Logged("BindAlt"));
    CHECK(g_arraysArg == 0);
    CHECK(g_selectTarget == nullptr);
    CHECK(g_selectForce == true);

    // Alt target: swap first, bind at the tail, no Select.
    Reset();
    setupQueue();
    g_altTarget = true;
    CHECK(_rwOpenGLRasterShowRaster(nullptr, nullptr, 0) == 1);
    CHECK(LogIndex("SwapAlt") == 0);
    CHECK(Logged("BindAlt"));
    CHECK(!Logged("Select"));
    CHECK(!Logged("MutexObtain")); // useMutex false

    // skipFrame: decremented, nothing queued, tail still runs.
    Reset();
    setupQueue();
    queue.useMutex = true;
    skipFrame = 2;
    CHECK(_rwOpenGLRasterShowRaster(nullptr, nullptr, 0) == 1);
    CHECK(skipFrame == 1);
    CHECK(buffer[0] == 0x77);
    CHECK(queue.mainWorkPointer == buffer);
    CHECK(queue.mainPointer == buffer);
    CHECK(Logged("Finish"));
    CHECK(!Logged("MutexObtain"));
    CHECK(!Logged("Process"));
    CHECK(Logged("ArraysProcessQueue"));
    CHECK(Logged("Select"));

    // multiThread: no Process. Near queue end: Flush.
    Reset();
    setupQueue();
    queue.multiThread = true;
    queue.queueEnd = buffer + 0x100;
    CHECK(_rwOpenGLRasterShowRaster(nullptr, nullptr, 0) == 1);
    CHECK(!Logged("Process"));
    CHECK(Logged("Flush"));

    // Exactly 0x400 of headroom after commit: no Flush
    // (unsigned <= in the target).
    Reset();
    setupQueue();
    queue.queueEnd = buffer + 4 + 0x400;
    CHECK(_rwOpenGLRasterShowRaster(nullptr, nullptr, 0) == 1);
    CHECK(!Logged("Flush"));

    if (failures == 0)
        std::printf("test_ba_win_es2: all checks passed\n");
    return failures ? 1 : 0;
}
