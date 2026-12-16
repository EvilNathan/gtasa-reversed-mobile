// Host tests for Skeleton (skeleton/skeleton.cpp). No device.
// CMemoryMgr (already reversed) is stubbed weak, first and
// out-of-line, so the real definition wins if linked in; every
// not-yet-reversed external gets a strong inert stub with
// counters/controls. libc/libm/std are never stubbed: the engine
// string-function table points at the real libc functions.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../source/game/Core/Skeleton.h"
#include "../source/game/Core/MemoryMgr.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// --- weak stub: CMemoryMgr (already reversed) -------------------
static int g_mallocFailAt = -1; // countdown; 0 = fail this call
WEAK void* CMemoryMgr::Malloc(unsigned long size) {
    if (g_mallocFailAt == 0)
        return nullptr;
    if (g_mallocFailAt > 0)
        --g_mallocFailAt;
    return std::malloc(size);
}
WEAK void CMemoryMgr::Free(void* ptr) { std::free(ptr); }

// --- strong inert stubs: not yet reversed -----------------------
struct RwFrame;
struct RwMatrixTag;
struct RwMemoryFunctions;
struct RwEngineOpenParams {
    void* param;
};
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};
struct RwV3d {
    float x, y, z;
};

static std::string g_log;
static int32 g_psInitialize = 1, g_psTerminate = 1;
static int32 g_psSelectDevice = 1, g_engineInit = 1;
static int32 g_engineOpen = 1, g_engineStart = 1;
static RsEventStatus g_appStatus = rsEVENTNOTPROCESSED;
static int32 g_appFailEvent = -1; // event returning rsEVENTERROR

uint32 psTimer() { return 4242; }
void OS_SystemSetEmulatorTitle(const char* t) { g_log += t; }
void psErrorMessage(const char* m) { g_log += "ERR:"; g_log += m; g_log += ";"; }
void psWarningMessage(const char* m) { g_log += "WARN:"; g_log += m; g_log += ";"; }
char psPathGetSeparator() { return '/'; }
int32 psCameraShowRaster(RwCamera*) { return 11; }
int32 psCameraBeginUpdate(RwCamera*) { return 12; }
void psAlwaysOnTop(int32) { g_log += "top;"; }
void psMouseSetVisibility(int32) { g_log += "vis;"; }
int32 psSelectDevice() { g_log += "sel;"; return g_psSelectDevice; }
int32 psInitialize() { g_log += "psInit;"; return g_psInitialize; }
int32 psTerminate() { g_log += "psTerm;"; return g_psTerminate; }
int32 psGrabScreen(RwCamera*) { return 13; }
char* psPathnameCreate(const char* p) { return const_cast<char*>(p); }
void psPathnameDestroy(char*) {}
RsEventStatus AppEventHandler(RsEvent event, void*) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "app%d;", static_cast<int>(event));
    g_log += buf;
    if (static_cast<int32>(event) == g_appFailEvent)
        return rsEVENTERROR;
    return g_appStatus;
}
const RwMemoryFunctions* psGetMemoryFunctions() { return nullptr; }
int32 RwEngineInit(const RwMemoryFunctions*, uint32, uint32 maxSub) {
    CHECK(maxSub == 0x400000);
    g_log += "engInit;";
    return g_engineInit;
}
void psInstallFileSystem() { g_log += "fs;"; }
int32 RwEngineOpen(RwEngineOpenParams* p) {
    CHECK(p && p->param == reinterpret_cast<void*>(0x1234));
    g_log += "engOpen;";
    return g_engineOpen;
}
int32 RwEngineStart() { g_log += "engStart;"; return g_engineStart; }
void RwEngineStop() { g_log += "engStop;"; }
void RwEngineClose() { g_log += "engClose;"; }
void RwEngineTerm() { g_log += "engTerm;"; }
void psNativeTextureSupport() { g_log += "natTex;"; }
void RwTextureSetMipmapping(int32 e) { CHECK(e == 1); }
void RwTextureSetAutoMipmapping(int32 e) { CHECK(e == 0); }
static std::string g_imagePath;
void RwImageSetPath(const char* p) { g_imagePath = p; }

static float g_rotateAngle[4];
static int g_rotateCount = 0, g_translateCount = 0;
static float g_translatePos[3], g_nearClip = 0, g_farClip = 0;
RwFrame* RwFrameSetIdentity(RwFrame* f) { g_log += "ident;"; return f; }
RwFrame* RwFrameRotate(RwFrame* f, const RwV3d* axis, float angle,
                       RwOpCombineType combine) {
    (void)axis;
    (void)combine;
    if (g_rotateCount < 4)
        g_rotateAngle[g_rotateCount] = angle;
    ++g_rotateCount;
    return f;
}
// Skeleton.cpp spells the axis RwV3d (ClothesBuilder.h); the
// mangled name only needs the type name, declared here via asm.
RwFrame* RwFrameTranslate(RwFrame* f, const RwV3d* t,
                          RwOpCombineType) {
    g_translatePos[0] = t->x;
    g_translatePos[1] = t->y;
    g_translatePos[2] = t->z;
    ++g_translateCount;
    return f;
}
RwFrame* RwFrameUpdateObjects(RwFrame* f) { return f; }
static float g_ltm[16] = {};
RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return reinterpret_cast<RwMatrixTag*>(g_ltm);
}
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    float len = std::sqrt(in->x * in->x + in->y * in->y + in->z * in->z);
    if (len > 0) {
        out->x = in->x / len;
        out->y = in->y / len;
        out->z = in->z / len;
    }
    return out;
}
RwCamera* RwCameraSetNearClipPlane(RwCamera* c, float v) {
    g_nearClip = v;
    return c;
}
RwCamera* RwCameraSetFarClipPlane(RwCamera* c, float v) {
    g_farClip = v;
    return c;
}

// Engine globals: string functions at the observed offsets,
// pointing at real libc.
static char g_engineGlobals[0x260] = {};
void* RwEngineInstance asm("RwEngineInstance") = g_engineGlobals;
static void installEngineStringFuncs() {
    auto put = [](std::size_t off, void* fn) {
        *reinterpret_cast<void**>(g_engineGlobals + off) = fn;
    };
    put(0x1D0, reinterpret_cast<void*>(&std::sprintf));
    put(0x1E0, reinterpret_cast<void*>(&std::strcpy));
    put(0x1F0, reinterpret_cast<void*>(&std::strcat));
    put(0x220, reinterpret_cast<void*>(
                  static_cast<std::size_t (*)(const char*)>(
                      &std::strlen)));
    put(0x240, reinterpret_cast<void*>(&std::sscanf));
}

// In-memory views.txt behind RwOsGetFileInterface.
struct RwFileFunctions {
    void* pad00;
    void* (*fopen)(const char*, const char*);
    int32 (*fclose)(void*);
    void* pad18;
    void* pad20;
    char* (*fgets)(char*, int32, void*);
    int32 (*fputs)(const char*, void*);
};
static std::string g_viewsFile;
static std::size_t g_viewsPos = 0;
static bool g_viewsAppend = false;
static int g_fcloseCount = 0;
static void* fakeFopen(const char* name, const char* mode) {
    CHECK(std::strcmp(name, "./views.txt") == 0);
    g_viewsAppend = std::strcmp(mode, "a") == 0;
    g_viewsPos = 0;
    return reinterpret_cast<void*>(0x99);
}
static int32 fakeFclose(void*) { ++g_fcloseCount; return 0; }
static char* fakeFgets(char* buf, int32 size, void*) {
    if (g_viewsPos >= g_viewsFile.size())
        return nullptr;
    std::size_t end = g_viewsFile.find('\n', g_viewsPos);
    if (end == std::string::npos)
        end = g_viewsFile.size() - 1;
    std::size_t len = end - g_viewsPos + 1;
    if (len >= static_cast<std::size_t>(size))
        len = size - 1;
    std::memcpy(buf, g_viewsFile.data() + g_viewsPos, len);
    buf[len] = '\0';
    g_viewsPos += len;
    return buf;
}
static int32 fakeFputs(const char* buf, void*) {
    if (!g_viewsAppend)
        return -1;
    g_viewsFile += buf;
    return 1;
}
static RwFileFunctions g_fileInterface = {nullptr, &fakeFopen,
                                          &fakeFclose, nullptr,
                                          nullptr, &fakeFgets,
                                          &fakeFputs};
static bool g_noFileInterface = false;
RwFileFunctions* RwOsGetFileInterface() {
    return g_noFileInterface ? nullptr : &g_fileInterface;
}

static RsEventStatus fakeHandler(RsEvent event, void* param) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "h%d:%d;",
                  static_cast<int>(event),
                  param ? *static_cast<int32*>(param) : -1);
    g_log += buf;
    return rsEVENTPROCESSED;
}

int main() {
    installEngineStringFuncs();

    // Key tables (spot values from .rodata).
    CHECK(RsKeyFromScanCode(0x71, 0) == 'q');
    CHECK(RsKeyFromScanCode(0x71, 1) == 'Q');
    CHECK(RsKeyFromScanCode(0x31, 0) == '1');
    CHECK(RsKeyFromScanCode(0x31, 1) == '!');
    CHECK(RsKeyFromScanCode(0x20, 0) == ' ');
    CHECK(RsTimer() == 4242);
    CHECK(RsRegisterImageLoader() == 1);
    RsMouseSetPos(nullptr); // empty, must not crash

    // RsInitialize fills RsGlobal, leaves ps untouched.
    RsGlobal.ps = reinterpret_cast<void*>(0x77);
    g_log.clear();
    CHECK(RsInitialize() == 1);
    CHECK(std::strcmp(RsGlobal.appName, "GTA: San Andreas") == 0);
    CHECK(RsGlobal.maximumWidth == 640);
    CHECK(RsGlobal.maximumHeight == 480);
    CHECK(RsGlobal.maxFPS == 30);
    CHECK(RsGlobal.quit == 0);
    CHECK(RsGlobal.ps == reinterpret_cast<void*>(0x77));
    CHECK(RsGlobal.keyboard.inputDeviceType == rsKEYBOARD);
    CHECK(RsGlobal.mouse.inputDeviceType == rsMOUSE);
    CHECK(RsGlobal.pad.inputDeviceType == rsPAD);
    CHECK(!RsGlobal.keyboard.attached && !RsGlobal.mouse.attached);

    // Attach + dispatch; bad type rejected.
    CHECK(RsKeyboardEventHandler(rsIDLE, nullptr) ==
          rsEVENTNOTPROCESSED);
    CHECK(RsInputDeviceAttach(rsKEYBOARD, &fakeHandler) == 1);
    CHECK(RsInputDeviceAttach(static_cast<RsInputDeviceType>(3),
                              &fakeHandler) == 0);
    CHECK(RsInputDeviceAttach(static_cast<RsInputDeviceType>(-1),
                              &fakeHandler) == 0);
    int32 param = 5;
    g_log.clear();
    CHECK(RsKeyboardEventHandler(rsIDLE, &param) == rsEVENTPROCESSED);
    CHECK(g_log == "h9:5;");
    CHECK(RsMouseEventHandler(rsIDLE, nullptr) ==
          rsEVENTNOTPROCESSED);
    CHECK(RsPadEventHandler(rsIDLE, nullptr) == rsEVENTNOTPROCESSED);

    // Error/warning poke keyboard handler (event 29, 0x420).
    g_log.clear();
    RsErrorMessage("boom");
    CHECK(g_log == "h29:1056;ERR:boom;");
    g_log.clear();
    RsWarningMessage("careful");
    CHECK(g_log == "h29:1056;WARN:careful;");

    // QuitApp + RsEventHandler dispatch.
    QuitApp();
    CHECK(RsGlobal.quit == 1);
    RsGlobal.quit = 0;
    g_appStatus = rsEVENTPROCESSED;
    CHECK(RsEventHandler(rsQUITAPP, nullptr) == rsEVENTPROCESSED);
    CHECK(RsGlobal.quit == 1);
    g_appStatus = rsEVENTNOTPROCESSED;
    g_log.clear();
    CHECK(RsEventHandler(rsINPUTDEVICEATTACH, nullptr) ==
          rsEVENTPROCESSED);
    CHECK(g_log == "app1;app2;");
    CHECK(RsEventHandler(rsREGISTERIMAGELOADER, nullptr) ==
          rsEVENTPROCESSED);
    CHECK(RsEventHandler(rsFRONTENDIDLE, nullptr) ==
          rsEVENTPROCESSED);
    CHECK(RsEventHandler(rsIDLE, nullptr) == rsEVENTNOTPROCESSED);
    CHECK(RsEventHandler(static_cast<RsEvent>(99), nullptr) ==
          rsEVENTNOTPROCESSED);
    char vms[] = "-vms";
    char other[] = "-x";
    CHECK(RsEventHandler(rsCOMMANDLINE, vms) == rsEVENTPROCESSED);
    CHECK(RsEventHandler(rsCOMMANDLINE, other) == rsEVENTERROR);
    g_log.clear();
    CHECK(RsEventHandler(rsRWTERMINATE, nullptr) ==
          rsEVENTPROCESSED);
    CHECK(g_log == "app22;engStop;engClose;engTerm;");
    g_log.clear();
    CHECK(RsEventHandler(rsTERMINATE, nullptr) == rsEVENTPROCESSED);
    CHECK(g_log == "app25;psTerm;");

    // RsRwInitialize success sequence.
    g_log.clear();
    CHECK(RsRwInitialize(reinterpret_cast<void*>(0x1234)) == 1);
    CHECK(g_log ==
          "engInit;app3;fs;app9;app4;engOpen;app23;sel;engStart;"
          "app10;natTex;");
    // Engine init failure: no close/term.
    g_engineInit = 0;
    g_log.clear();
    CHECK(RsRwInitialize(reinterpret_cast<void*>(0x1234)) == 0);
    CHECK(g_log == "engInit;");
    g_engineInit = 1;
    // rsIDLE failure: close + term.
    g_appFailEvent = 9;
    g_log.clear();
    CHECK(RsRwInitialize(reinterpret_cast<void*>(0x1234)) == 0);
    CHECK(g_log == "engInit;app3;fs;app9;engClose;engTerm;");
    g_appFailEvent = -1;
    // Engine open failure: term only.
    g_engineOpen = 0;
    g_log.clear();
    CHECK(RsRwInitialize(reinterpret_cast<void*>(0x1234)) == 0);
    CHECK(g_log.find("engClose") == std::string::npos);
    CHECK(g_log.find("engTerm") != std::string::npos);
    g_engineOpen = 1;

    // RsSetModelTexturePath quirk string.
    CHECK(RsSetModelTexturePath("models/gta3.img") == 1);
    CHECK(g_imagePath == "models/gta3/i;models/textures/");
    CHECK(RsSetModelTexturePath("gta3") == 1);
    CHECK(g_imagePath == "gta3gta3textures/");

    // Preset views: load two lines (head insertion reverses).
    alignas(16) static char cameraBuf[0x1B0] = {};
    auto* camera = reinterpret_cast<RwCamera*>(cameraBuf);
    *reinterpret_cast<void**>(cameraBuf + 0x08) =
        reinterpret_cast<void*>(0x55); // frame
    *reinterpret_cast<float*>(cameraBuf + 0xA8) = 0.5f;
    *reinterpret_cast<float*>(cameraBuf + 0xAC) = 500.0f;
    g_viewsFile =
        "1 2 3 10 20 0.1 100 first\n"
        "garbage line\n"
        "4 5 6 30 40 0.2 200 second\n";
    CHECK(RsLoadPresetViews() == 1);
    CHECK(RsGetPresetViewDescription() == nullptr); // current -1
    g_rotateCount = 0;
    g_translateCount = 0;
    CHECK(RsSetPresetView(camera, 0) == 1); // first file line
    CHECK(g_translatePos[0] == 1 && g_translatePos[1] == 2 &&
          g_translatePos[2] == 3);
    CHECK(g_rotateAngle[0] == -10.0f && g_rotateAngle[1] == 20.0f);
    CHECK(g_nearClip == 0.1f && g_farClip == 100.0f);
    // Unterminated scanset: description auto-named View<index>.
    CHECK(std::strcmp(RsGetPresetViewDescription(), "View0") == 0);
    CHECK(RsSetPresetView(camera, 1) == 1);
    CHECK(g_translatePos[0] == 4);
    CHECK(std::strcmp(RsGetPresetViewDescription(), "View1") == 0);
    CHECK(RsSetPresetView(camera, 2) == 0);
    CHECK(RsSetPresetView(camera, -1) == 0);
    CHECK(RsSetPresetView(nullptr, 0) == 0);

    // Next quirk: from 1 (last) wraps to 1; from 0 stays 0.
    CHECK(RsSetNextPresetView(camera) == 1);
    CHECK(g_translatePos[0] == 4); // still index 1
    CHECK(RsSetPresetView(camera, 0) == 1);
    CHECK(RsSetNextPresetView(camera) == 1);
    CHECK(g_translatePos[0] == 1); // stayed at 0 (quirk)
    // Previous wraps normally.
    CHECK(RsSetPreviousPresetView(camera) == 1);
    CHECK(g_translatePos[0] == 4);
    CHECK(RsSetPreviousPresetView(camera) == 1);
    CHECK(g_translatePos[0] == 1);

    // Save appends a line, reloads, selects last.
    std::memset(g_ltm, 0, sizeof(g_ltm));
    g_ltm[0x20 / 4] = 0.0f; // at = (0,0,1)
    g_ltm[0x24 / 4] = 0.0f;
    g_ltm[0x28 / 4] = 1.0f;
    g_ltm[0x30 / 4] = 7.0f; // pos
    g_ltm[0x34 / 4] = 8.0f;
    g_ltm[0x38 / 4] = 9.0f;
    CHECK(RsSavePresetView(camera) == 1);
    CHECK(g_viewsFile.find("7.000000 8.000000 9.000000") !=
          std::string::npos);
    CHECK(g_translatePos[0] == 7); // newly saved view selected
    CHECK(RsDestroyPresetViews() == 1);
    CHECK(RsSetPresetView(camera, 0) == 0);
    CHECK(RsGetPresetViewDescription() == nullptr);

    // Load with no file interface / empty file.
    g_noFileInterface = true;
    CHECK(RsLoadPresetViews() == 0);
    CHECK(RsSavePresetView(camera) == 0);
    g_noFileInterface = false;
    g_viewsFile.clear();
    CHECK(RsLoadPresetViews() == 0);

    // Malloc failure during load: returns 0, file left open.
    g_viewsFile = "1 2 3 10 20 0.1 100 first\n";
    g_fcloseCount = 0;
    g_mallocFailAt = 0;
    g_log.clear();
    CHECK(RsLoadPresetViews() == 0);
    CHECK(g_fcloseCount == 0);
    CHECK(g_log.find("Out of memory") != std::string::npos);
    g_mallocFailAt = -1;
    CHECK(RsLoadPresetViews() == 1);
    CHECK(RsDestroyPresetViews() == 1);

    if (failures == 0)
        std::printf("test_skeleton: all checks passed\n");
    return failures ? 1 : 0;
}
