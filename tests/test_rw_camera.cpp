// Host tests for RwCamera (bacamera.cpp). No device, no game
// process. RwEngineInstance (Renderer/RwTexture.cpp) and
// RwFrameUpdateObjects (Renderer/RwFrame.cpp) are already
// reversed elsewhere, so their stubs here are weak and
// out-of-line at the front. Every other external is not
// reversed yet (ledger unmapped/wrapper-known), so the
// recording stubs below are strong definitions.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwCamera.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

// ---- weak stubs (already reversed elsewhere) ----------------
static std::map<std::string, int> g_calls;
static void Call(const char* name) { g_calls[name]++; }
static int Calls(const char* name) { return g_calls[name]; }
static RwFrame* g_lastDirtyFrame;

__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = nullptr;
__attribute__((weak)) RwFrame* stub_RwFrameUpdateObjects(
    RwFrame* frame) asm("_Z20RwFrameUpdateObjectsP7RwFrame");
__attribute__((weak)) RwFrame* stub_RwFrameUpdateObjects(
    RwFrame* frame) {
    Call("frameUpdateObjects");
    g_lastDirtyFrame = frame;
    return frame;
}

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECKF(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// ---- engine block -------------------------------------------
alignas(16) static unsigned char g_engine[0x400];
static void*& GlobalsFreeList() { return At<void*>(g_engine, 0x300); }
static RwCamera*& CurrentCamera() {
    return At<RwCamera*>(g_engine, 0x00);
}
static bool g_failAlloc;
static void* FakeFreeListAlloc(RwFreeList*) {
    Call("freeListAlloc");
    if (g_failAlloc)
        return nullptr;
    void* entry = std::malloc(sizeof(RwCamera));
    std::memset(entry, 0xAB, sizeof(RwCamera));
    return entry;
}
static void FakeFreeListFree(RwFreeList*, void* entry) {
    Call("freeListFree");
    std::free(entry);
}
static bool g_deviceBeginOk = true;
static bool g_deviceEndOk = true;
static bool g_deviceClearOk = true;
static RwRGBA* g_lastClearColor;
static int32 g_lastClearMode;
static RwBool FakeDeviceBegin(void* device, RwCamera*, int32 flags) {
    Call("deviceBegin");
    CHECK(device == nullptr && flags == 0);
    return g_deviceBeginOk ? 1 : 0;
}
static RwBool FakeDeviceEnd(void* device, RwCamera*, int32 flags) {
    Call("deviceEnd");
    CHECK(device == nullptr && flags == 0);
    return g_deviceEndOk ? 1 : 0;
}
static RwBool FakeDeviceClear(RwCamera*, RwRGBA* color,
                              int32 clearMode) {
    Call("deviceClear");
    g_lastClearColor = color;
    g_lastClearMode = clearMode;
    return g_deviceClearOk ? 1 : 0;
}
static void InstallEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    At<void*>(g_engine, 0x88) = (void*)&FakeDeviceBegin;
    At<void*>(g_engine, 0xD0) = (void*)&FakeDeviceEnd;
    At<void*>(g_engine, 0x128) = (void*)&FakeDeviceClear;
    At<void*>(g_engine, 0x268) = (void*)&FakeFreeListAlloc;
    At<void*>(g_engine, 0x270) = (void*)&FakeFreeListFree;
}

// ---- strong recording stubs (not yet reversed) --------------
static int32 g_createEntrySize, g_createBlockSize, g_createAlign;
static int32 g_createPrealloc;
static bool g_failCreate;
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList) {
    Call("freeListCreate");
    g_createEntrySize = entrySize;
    g_createBlockSize = entriesPerBlock;
    g_createAlign = alignment;
    g_createPrealloc = numBlocksToPrealloc;
    return g_failCreate ? nullptr : freeList;
}
void RwFreeListDestroy(RwFreeList*) { Call("freeListDestroy"); }
float RwIm2DGetNearScreenZ() { return 0.0f; }
float RwIm2DGetFarScreenZ() { return 1.0f; }
static bool g_showRasterOk = true;
RwRaster* RwRasterShowRaster(RwRaster* raster, void*, uint32) {
    Call("rasterShow");
    return g_showRasterOk ? raster : nullptr;
}
static int32 g_registrySizeOfStruct;
static void* g_lastPluginObject;
static void* g_lastCopyDst;
static const void* g_lastCopySrc;
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry,
                                 int32, uint32,
                                 RwPluginObjectConstructor,
                                 RwPluginObjectDestructor,
                                 RwPluginObjectCopy) {
    Call("pluginAdd");
    g_registrySizeOfStruct = *reinterpret_cast<int32*>(registry);
    return 0x1B0;
}
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry*,
                                       uint32) {
    Call("pluginOffset");
    return 0x1C0;
}
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object) {
    Call("pluginInit");
    g_registrySizeOfStruct =
        *reinterpret_cast<const int32*>(registry);
    g_lastPluginObject = object;
}
void _rwPluginRegistryDeInitObject(const RwPluginRegistry*,
                                   void* object) {
    Call("pluginDeInit");
    g_lastPluginObject = object;
}
void _rwPluginRegistryCopyObject(const RwPluginRegistry*, void* dst,
                                 const void* src) {
    Call("pluginCopy");
    g_lastCopyDst = dst;
    g_lastCopySrc = src;
}
void _rwObjectHasFrameReleaseFrame(void*) { Call("releaseFrame"); }
static RwFrame* g_lastSetFrame;
void _rwObjectHasFrameSetFrame(void*, RwFrame* frame) {
    Call("setFrame");
    g_lastSetFrame = frame;
}
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix,
                              const RwMatrixTolerance* tolerance) {
    Call("matrixOptimize");
    CHECK(tolerance == nullptr);
    return matrix;
}
float _rwInvSqrt(float value) { return 1.0f / std::sqrt(value); }
void RwBBoxCalculate(RwBBox* bbox, const RwV3d* points,
                     int32 numPoints) {
    Call("bboxCalculate");
    bbox->sup = points[0];
    bbox->inf = points[0];
    for (int32 i = 1; i < numPoints; i++) {
        if (points[i].x > bbox->sup.x) bbox->sup.x = points[i].x;
        if (points[i].y > bbox->sup.y) bbox->sup.y = points[i].y;
        if (points[i].z > bbox->sup.z) bbox->sup.z = points[i].z;
        if (points[i].x < bbox->inf.x) bbox->inf.x = points[i].x;
        if (points[i].y < bbox->inf.y) bbox->inf.y = points[i].y;
        if (points[i].z < bbox->inf.z) bbox->inf.z = points[i].z;
    }
}
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 numPoints,
                            const RwMatrixTag* matrix) {
    Call("transformPoints");
    const float* m = reinterpret_cast<const float*>(matrix);
    for (int32 i = 0; i < numPoints; i++) {
        const RwV3d p = in[i];
        out[i] = {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
                  m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
                  m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
    }
    return out;
}
void _rwFrameSyncDirty() { Call("frameSyncDirty"); }
void _rwPipeInitForCamera(const RwCamera*) { Call("pipeInit"); }
static int32 g_lastErrorCode;
int32 _rwerror(int32 code, ...) {
    Call("rwerror");
    g_lastErrorCode = code;
    return 0x1234;
}
static RwError g_lastErrorSet;
void RwErrorSet(RwError* error) {
    Call("errorSet");
    g_lastErrorSet = *error;
}

// Identity LTM frame at pos, in a 0xC8-byte block.
alignas(16) static unsigned char g_frame[0xC8];
static RwFrame* MakeFrame(float px, float py, float pz) {
    std::memset(g_frame, 0, sizeof(g_frame));
    float* ltm = reinterpret_cast<float*>(g_frame + 0x60);
    ltm[0] = ltm[5] = ltm[10] = 1.0f;
    ltm[12] = px;
    ltm[13] = py;
    ltm[14] = pz;
    return reinterpret_cast<RwFrame*>(g_frame);
}

int main() {
    InstallEngine();
    int32 instance = 0;

    // Open/close + free-list params.
    RwCameraSetFreeListCreateParams(7, 3);
    CHECK(_rwCameraOpen(&instance, 0x300, 999) == &instance);
    CHECK(g_createEntrySize == 0x1B0 && g_createBlockSize == 7);
    CHECK(g_createAlign == 4 && g_createPrealloc == 3);
    CHECK(GlobalsFreeList() != nullptr);
    CHECK(_rwCameraClose(&instance, 0x300, 999) == &instance);
    CHECK(Calls("freeListDestroy") == 1);
    CHECK(GlobalsFreeList() == nullptr);
    _rwCameraClose(&instance, 0x300, 999); // no second destroy
    CHECK(Calls("freeListDestroy") == 1);
    g_failCreate = true;
    CHECK(_rwCameraOpen(&instance, 0x300, 0) == nullptr);
    g_failCreate = false;
    CHECK(_rwCameraOpen(&instance, 0x300, 0) == &instance);

    // Create defaults; garbage fields stay garbage.
    RwCamera* camera = RwCameraCreate();
    CHECK(camera != nullptr);
    CHECK(*reinterpret_cast<uint32*>(camera) == 4);
    CHECK(camera->object.sync != nullptr);
    CHECK(camera->beginUpdate != nullptr);
    CHECK(camera->endUpdate != nullptr);
    CHECK(camera->object.object.parent == nullptr);
    CHECK(camera->frameBuffer == nullptr &&
          camera->zBuffer == nullptr);
    CHECK(camera->projectionType == rwPERSPECTIVE);
    CHECKF(camera->viewWindow[0], 1.0f);
    CHECKF(camera->recipViewWindow[1], 1.0f);
    CHECKF(camera->viewOffset[0], 0.0f);
    CHECKF(camera->nearPlane, 0.05f);
    CHECKF(camera->farPlane, 10.0f);
    CHECKF(camera->fogPlane, 5.0f);
    CHECK(camera->renderFrame == 0xABAB); // quirk: untouched
    float* view = reinterpret_cast<float*>(camera->viewMatrix);
    CHECK(view[3] == 0.0f);
    CHECK(Calls("pluginInit") == 1);
    CHECK(g_registrySizeOfStruct == 0x1B0);
    CHECK(g_lastPluginObject == camera);
    // zScale: near/far screen 0/1, reciprocal planes 20 / 0.1.
    const float eps = 0.0001f;
    const float zScale = (1.0f - 2 * eps) / (0.1f - 20.0f);
    CHECKF(camera->zScale, zScale);
    CHECKF(camera->zShift, 0.5f * (1.0f - 20.1f * zScale));

    // Setters mark the parent frame dirty.
    RwFrame* frame = MakeFrame(0, 0, 0);
    camera->object.object.parent = frame;
    RwV2d offset = {0.25f, -0.5f};
    CHECK(RwCameraSetViewOffset(camera, &offset) == camera);
    CHECKF(camera->viewOffset[0], 0.25f);
    CHECK(g_lastDirtyFrame == frame);
    RwV2d window = {0.0f, 0.0f};
    CHECK(RwCameraSetViewWindow(camera, &window) == camera);
    CHECKF(window.x, 1.0f); // quirk: const input rewritten
    CHECKF(window.y, 1.0f);
    window = {2.0f, 4.0f};
    RwCameraSetViewWindow(camera, &window);
    CHECKF(camera->recipViewWindow[0], 0.5f);
    CHECKF(camera->recipViewWindow[1], 0.25f);
    window = {1.0f, 1.0f};
    RwCameraSetViewWindow(camera, &window);
    offset = {0.0f, 0.0f};
    RwCameraSetViewOffset(camera, &offset);

    // Projection validation + parallel z calc.
    CHECK(RwCameraSetProjection(camera, (RwCameraProjection)3) ==
          nullptr);
    CHECK(camera->projectionType == rwPERSPECTIVE);
    CHECK(g_lastErrorCode == (int32)0x80000003);
    CHECK(g_lastErrorSet.pluginID == 0 &&
          g_lastErrorSet.errorCode == 0x1234);
    CHECK(RwCameraSetProjection(camera, rwPARALLEL) == camera);
    const float parZScale = (1.0f - 2 * eps) / (10.0f - 0.05f);
    CHECKF(camera->zScale, parZScale);
    RwCameraSetNearClipPlane(camera, 1.0f);
    RwCameraSetFarClipPlane(camera, 11.0f);
    CHECKF(camera->nearPlane, 1.0f);
    CHECKF(camera->farPlane, 11.0f);

    // Parallel CameraSync (identity frame at x=10).
    MakeFrame(10, 0, 0);
    CHECK(camera->object.sync(&camera->object) == &camera->object);
    CHECK(Calls("matrixOptimize") == 1);
    CHECK(Calls("transformPoints") == 1);
    CHECK(Calls("bboxCalculate") == 1);
    CHECKF(camera->frustumCorners[0].x, 11.0f);
    CHECKF(camera->frustumCorners[0].y, 1.0f);
    CHECKF(camera->frustumCorners[0].z, 1.0f);
    CHECKF(camera->frustumCorners[7].x, 9.0f);
    CHECKF(camera->frustumCorners[7].y, -1.0f);
    CHECKF(camera->frustumCorners[7].z, 11.0f);
    CHECKF(camera->frustumBoundBox.sup.x, 11.0f);
    CHECKF(camera->frustumBoundBox.inf.z, 1.0f);
    // Planes 4/5 are the negated 2/3 in parallel mode.
    for (int32 i = 0; i < 3; i++) {
        const float* n2 =
            &camera->frustumPlanes[2].plane.normal.x;
        const float* n4 =
            &camera->frustumPlanes[4].plane.normal.x;
        CHECKF(n4[i], -n2[i]);
    }
    CHECKF(camera->frustumPlanes[0].plane.normal.z, 1.0f);
    CHECKF(camera->frustumPlanes[0].plane.distance, 11.0f);
    CHECKF(camera->frustumPlanes[1].plane.normal.z, -1.0f);
    CHECKF(camera->frustumPlanes[1].plane.distance, -1.0f);
    CHECK(camera->frustumPlanes[0].closestZ == 1);
    CHECK(camera->frustumPlanes[1].closestZ == 0);

    // Perspective CameraSync.
    RwCameraSetProjection(camera, rwPERSPECTIVE);
    RwCameraSetNearClipPlane(camera, 0.05f);
    RwCameraSetFarClipPlane(camera, 10.0f);
    MakeFrame(0, 0, 0);
    camera->object.sync(&camera->object);
    CHECKF(view[0], -0.5f);
    CHECKF(view[8], 0.5f);
    CHECKF(view[12], 0.0f);
    CHECKF(view[5], -0.5f);
    CHECKF(view[9], 0.5f);
    CHECKF(view[10], 1.0f);
    CHECKF(view[14], 0.0f);
    CHECKF(camera->frustumCorners[0].x, 0.05f);
    CHECKF(camera->frustumCorners[0].z, 0.05f);
    CHECKF(camera->frustumCorners[1].x, -0.05f);
    CHECKF(camera->frustumCorners[4].x, 10.0f);
    CHECKF(camera->frustumCorners[6].y, -20.0f); // quirk: -2*vwY
    CHECKF(camera->frustumCorners[3].x, 0.15f);  // quirk: +3*vwX
    CHECKF(camera->frustumCorners[7].x, 30.0f);
    CHECKF(camera->frustumPlanes[0].plane.distance, 10.0f);
    CHECKF(camera->frustumPlanes[1].plane.distance, -0.05f);

    // Frustum sphere test against the synced planes.
    RwSphere inside = {{0, 0, 5}, 1.0f};
    RwSphere outside = {{0, 0, 20}, 1.0f};
    RwSphere boundary = {{0, 0, 10}, 1.0f};
    CHECK(RwCameraFrustumTestSphere(camera, &inside) ==
          rwSPHEREINSIDE);
    CHECK(RwCameraFrustumTestSphere(camera, &outside) ==
          rwSPHEREOUTSIDE);
    CHECK(RwCameraFrustumTestSphere(camera, &boundary) ==
          rwSPHEREBOUNDARY);

    // Begin/end update through the installed callbacks.
    g_deviceBeginOk = false;
    CHECK(RwCameraBeginUpdate(camera) == nullptr);
    CHECK(CurrentCamera() == camera); // quirk: stays set
    CHECK(Calls("pipeInit") == 0);
    g_deviceBeginOk = true;
    CHECK(RwCameraBeginUpdate(camera) == camera);
    CHECK(Calls("frameSyncDirty") == 2);
    CHECK(Calls("pipeInit") == 1);
    g_deviceEndOk = false;
    CHECK(RwCameraEndUpdate(camera) == nullptr);
    CHECK(CurrentCamera() == camera); // quirk: stays set
    g_deviceEndOk = true;
    CHECK(RwCameraEndUpdate(camera) == camera);
    CHECK(CurrentCamera() == nullptr);

    // Clear / show raster.
    RwRGBA color = {1, 2, 3, 4};
    CHECK(RwCameraClear(camera, &color, 7) == camera);
    CHECK(g_lastClearColor == &color && g_lastClearMode == 7);
    g_deviceClearOk = false;
    CHECK(RwCameraClear(camera, &color, 7) == nullptr);
    g_deviceClearOk = true;
    camera->frameBuffer =
        reinterpret_cast<RwRaster*>(g_frame);
    CHECK(RwCameraShowRaster(camera, nullptr, 0) == camera);
    g_showRasterOk = false;
    CHECK(RwCameraShowRaster(camera, nullptr, 0) == nullptr);
    g_showRasterOk = true;

    // Plugin registration forwarding.
    CHECK(RwCameraRegisterPlugin(16, 0x123, nullptr, nullptr,
                                 nullptr) == 0x1B0);
    CHECK(RwCameraGetPluginOffset(0x123) == 0x1C0);
    CHECK(RwCameraValidatePlugins(camera) == 1);
    CHECK(RwCameraValidatePlugins(nullptr) == 1);

    // Clone copies fields but not sync.
    auto sentinelSync = [](RwObjectHasFrame* o) { return o; };
    camera->object.sync = sentinelSync;
    RwCamera* clone = RwCameraClone(camera);
    CHECK(clone != nullptr && clone != camera);
    CHECK(clone->object.sync != sentinelSync);
    CHECK(clone->beginUpdate == camera->beginUpdate);
    CHECK(clone->frameBuffer == camera->frameBuffer);
    CHECKF(clone->nearPlane, camera->nearPlane);
    CHECK(g_lastSetFrame == frame);
    CHECK(g_lastCopyDst == clone && g_lastCopySrc == camera);
    CHECK(RwCameraDestroy(clone) == 1);
    CHECK(Calls("pluginDeInit") == 1);
    CHECK(Calls("releaseFrame") == 1);
    CHECK(Calls("freeListFree") == 1);

    // Alloc failure paths.
    g_failAlloc = true;
    CHECK(RwCameraCreate() == nullptr);
    CHECK(RwCameraClone(camera) == nullptr);
    g_failAlloc = false;

    CHECK(RwCameraDestroy(camera) == 1);
    _rwCameraClose(&instance, 0x300, 0);

    if (failures == 0)
        std::printf("test_rw_camera: all checks passed\n");
    return failures ? 1 : 0;
}
