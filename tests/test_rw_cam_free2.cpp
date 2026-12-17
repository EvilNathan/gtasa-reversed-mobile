// Host tests for RwCamFree2 (CameraSize/CameraDestroy). The RW
// dependencies (reversed in their own TUs) are faked weak here so
// the real definitions would win if linked; RsGlobal (base data)
// is strong. No libc/std::/vtable stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwCamFree2.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-6f)

RsGlobalType RsGlobal{}; // strong base data

static std::vector<std::string> g_log;
static RwVideoMode g_mode{1920, 1080, 32, 0};
static RwV2d g_viewWindow{-1, -1};

__attribute__((weak)) int32 RwEngineGetCurrentVideoMode() {
    g_log.push_back("curMode");
    return 7;
}
__attribute__((weak)) RwVideoMode* RwEngineGetVideoModeInfo(
    RwVideoMode* mode, int32 modeIndex) {
    g_log.push_back("modeInfo:" + std::to_string(modeIndex));
    *mode = g_mode;
    return mode;
}
__attribute__((weak)) RwCamera* RwCameraSetViewWindow(
    RwCamera* camera, const RwV2d* viewWindow) {
    g_log.push_back("setViewWindow");
    g_viewWindow = *viewWindow;
    return camera;
}
__attribute__((weak)) RwBool RwRasterDestroy(RwRaster* raster) {
    g_log.push_back("rasterDestroy:" +
                    std::to_string(raster->width));
    return 1;
}
__attribute__((weak)) RwBool RwFrameDestroy(RwFrame* frame) {
    (void)frame;
    g_log.push_back("frameDestroy");
    return 1;
}
__attribute__((weak)) void _rwObjectHasFrameSetFrame(
    void* object, RwFrame* frame) {
    g_log.push_back(std::string("setFrame:") +
                    (object && !frame ? "detach" : "other"));
}
__attribute__((weak)) RwBool RwCameraDestroy(RwCamera* camera) {
    (void)camera;
    g_log.push_back("cameraDestroy");
    return 1;
}

static RwRaster MakeRaster(int32 w, int32 h, RwRaster* parent) {
    RwRaster r{};
    r.parent = parent;
    r.width = w;
    r.height = h;
    return r;
}

int main() {
    CHECK(sizeof(RwRect) == 0x10);
    CHECK(sizeof(RwVideoMode) == 0x10);
    CHECK(sizeof(RwCamera) == 0x1B0);

    // ---- CameraSize: null camera, no calls at all ---------------
    g_log.clear();
    CameraSize(nullptr, nullptr, 0.7f, 1.333f);
    CHECK(g_log.empty());

    RwCamera camera{};
    RwRaster fb = MakeRaster(800, 600, nullptr);
    RwRaster zb = MakeRaster(800, 600, nullptr);
    camera.frameBuffer = &fb;
    camera.zBuffer = &zb;

    // ---- rect given, size differs: both rasters resized ---------
    g_mode = {1920, 1080, 32, 0};
    RwRect rect{0, 0, 1280, 720};
    CameraSize(&camera, &rect, 0.7f, 1.333f);
    CHECK(fb.width == 1280 && fb.height == 720);
    CHECK(zb.width == 1280 && zb.height == 720);
    // flags clear, w>h: x=tan, y=h*tan/w.
    CHECK_F(g_viewWindow.x, 0.7f);
    CHECK_F(g_viewWindow.y, 720.0f * 0.7f / 1280.0f);
    CHECK(RsGlobal.maximumWidth == 1280);
    CHECK(RsGlobal.maximumHeight == 720);
    CHECK(g_log.size() == 3 && g_log[0] == "curMode" &&
          g_log[1] == "modeInfo:7" && g_log[2] == "setViewWindow");

    // ---- rect equal to frameBuffer: zBuffer untouched -----------
    zb.width = 111;
    zb.height = 222;
    CameraSize(&camera, &rect, 0.7f, 1.333f);
    CHECK(zb.width == 111 && zb.height == 222);

    // ---- portrait rect: x=w*tan/h, y=tan ------------------------
    RwRect portrait{0, 0, 600, 800};
    CameraSize(&camera, &portrait, 0.5f, 0.75f);
    CHECK(fb.width == 600 && fb.height == 800);
    CHECK_F(g_viewWindow.x, 600.0f * 0.5f / 800.0f);
    CHECK_F(g_viewWindow.y, 0.5f);
    CHECK(RsGlobal.maximumWidth == 600 &&
          RsGlobal.maximumHeight == 800);

    // ---- null rect, flags clear: keep frameBuffer size ----------
    g_mode = {1920, 1080, 32, 0};
    CameraSize(&camera, nullptr, 0.5f, 0.75f);
    CHECK(fb.width == 600 && fb.height == 800);
    CHECK(RsGlobal.maximumWidth == 600 &&
          RsGlobal.maximumHeight == 800);
    CHECK_F(g_viewWindow.x, 600.0f * 0.5f / 800.0f);

    // ---- null rect, flags&1: video-mode size, tan/aspect --------
    g_mode = {1920, 1080, 32, 1};
    CameraSize(&camera, nullptr, 0.7f, 1.4f);
    CHECK(fb.width == 1920 && fb.height == 1080);
    CHECK(zb.width == 1920 && zb.height == 1080);
    CHECK_F(g_viewWindow.x, 0.7f / 1.4f);
    CHECK_F(g_viewWindow.y, 0.7f);
    CHECK(RsGlobal.maximumWidth == 1920 &&
          RsGlobal.maximumHeight == 1080);

    // ---- rect given but flags&1: still tan/aspect ---------------
    RwRect small{0, 0, 640, 480};
    CameraSize(&camera, &small, 0.7f, 1.4f);
    CHECK(fb.width == 640 && fb.height == 480);
    CHECK_F(g_viewWindow.x, 0.5f);
    CHECK(RsGlobal.maximumWidth == 640 &&
          RsGlobal.maximumHeight == 480);

    // ---- CameraDestroy: null is a no-op -------------------------
    g_log.clear();
    CameraDestroy(nullptr);
    CHECK(g_log.empty());

    // ---- full destroy: frame, fb+parent, zb self-parent ---------
    RwFrame frame{};
    RwRaster fbParent = MakeRaster(1, 1, nullptr);
    RwRaster fb2 = MakeRaster(2, 2, &fbParent);
    RwRaster zb2 = MakeRaster(3, 3, nullptr);
    zb2.parent = &zb2; // self-parent: destroyed once only
    RwCamera cam2{};
    cam2.object.object.parent = &frame;
    cam2.frameBuffer = &fb2;
    cam2.zBuffer = &zb2;
    g_log.clear();
    CameraDestroy(&cam2);
    std::vector<std::string> want = {
        "setFrame:detach", "frameDestroy", "rasterDestroy:2",
        "rasterDestroy:1", "rasterDestroy:3", "cameraDestroy"};
    CHECK(g_log == want);

    // ---- no frame, null rasters: only RwCameraDestroy -----------
    RwCamera cam3{};
    g_log.clear();
    CameraDestroy(&cam3);
    CHECK(g_log.size() == 1 && g_log[0] == "cameraDestroy");

    if (failures == 0)
        std::printf("test_rw_cam_free2: all checks passed\n");
    return failures ? 1 : 0;
}
