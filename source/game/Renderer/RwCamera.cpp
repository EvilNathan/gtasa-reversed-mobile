// RwCamera.cpp — see RwCamera.h. Bodies from the arm64
// disassembly of RWMBR/SDK/src/bacamera.cpp in the locked
// target (0x26CE3C..0x26E2C0). Status: reversed, NOT verified.

#include "RwCamera.h"

#if defined(__GNUC__) && !defined(__clang__)
#define RWCAMERA_NOINLINE __attribute__((noinline, noclone))
#else
#define RWCAMERA_NOINLINE __attribute__((noinline))
#endif

// --- externals (not yet reversed; exact original mangling) ---
void RwFreeListDestroy(RwFreeList* freeList);
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
float RwIm2DGetNearScreenZ();
float RwIm2DGetFarScreenZ();
RwRaster* RwRasterShowRaster(RwRaster* raster, void* device,
                             uint32 flags);
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry,
                                 int32 size, uint32 pluginID,
                                 RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB,
                                 RwPluginObjectCopy copyCB);
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID);
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);
void _rwPluginRegistryCopyObject(const RwPluginRegistry* registry,
                                 void* dst, const void* src);
void _rwObjectHasFrameReleaseFrame(void* object);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix,
                              const RwMatrixTolerance* tolerance);
float _rwInvSqrt(float value);
void RwBBoxCalculate(RwBBox* bbox, const RwV3d* points,
                     int32 numPoints);
RwV3d* RwV3dTransformPoints(RwV3d* pointsOut,
                            const RwV3d* pointsIn, int32 numPoints,
                            const RwMatrixTag* matrix);
void _rwFrameSyncDirty();
void _rwPipeInitForCamera(const RwCamera* camera);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

// --- module state (TERAMATI addresses/initial values) ---
// RwPluginRegistry layout (batkreg.h, size 0x20, DWARF);
// completed here only, forward-declared in the header.
struct RwPluginRegistry {
    int32 sizeOfStruct;     // 0x00
    int32 origSizeOfStruct; // 0x04
    int32 maxSizeOfStruct;  // 0x08
    int32 staticAlloc;      // 0x0C
    void* firstRegEntry;    // 0x10
    void* lastRegEntry;     // 0x18
};
VALIDATE_SIZE(RwPluginRegistry, 0x20);
VALIDATE_OFFSET(RwPluginRegistry, firstRegEntry, 0x10);
namespace {
struct CameraGlobals {
    RwFreeList* cameraFreeList; // 0x00
};
} // namespace
RwPluginRegistry cameraTKList = {
    0x1B0, 0x1B0, 0, 0, nullptr, nullptr};
static int32 _rwCameraFreeListBlockSize = 4;
static int32 _rwCameraFreeListPreallocBlocks = 1;
alignas(8) static unsigned char _rwCameraFreeList[0x38];
static RwModuleInfo cameraModule;

static RwPluginRegistry* CameraRegistry() {
    return reinterpret_cast<RwPluginRegistry*>(&cameraTKList);
}
static char* Engine() {
    return static_cast<char*>(RwEngineInstance);
}
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(Engine() + offset);
}
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);
using DeviceUpdateFn = RwBool (*)(void* device, RwCamera* camera,
                                  int32 flags);
using DeviceClearFn = RwBool (*)(RwCamera* camera, RwRGBA* color,
                                 int32 clearMode);
static CameraGlobals* ModuleGlobals() {
    return reinterpret_cast<CameraGlobals*>(
        Engine() + cameraModule.globalsOffset);
}
static RwCamera*& CurrentCamera() { // engine + 0x00
    return *reinterpret_cast<RwCamera**>(Engine());
}
static RwFrame* ParentFrame(RwCamera* camera) {
    return static_cast<RwFrame*>(camera->object.object.parent);
}
static void MarkFrameDirty(RwCamera* camera) {
    if (RwFrame* frame = ParentFrame(camera))
        RwFrameUpdateObjects(frame);
}

// Inlined zScale/zShift computation (TERAMATI, identical in
// Create/Clone/SetNearClipPlane/SetFarClipPlane/SetProjection).
static inline void CalcZScaleShift(RwCamera* camera) {
    const float nearScreenZ = RwIm2DGetNearScreenZ();
    const float farScreenZ = RwIm2DGetFarScreenZ();
    float farPlane = camera->farPlane;
    float nearPlane = camera->nearPlane;
    if (camera->projectionType != rwPARALLEL) {
        farPlane = 1.0f / farPlane;
        nearPlane = 1.0f / nearPlane;
    }
    const float epsilon = (farScreenZ - nearScreenZ) * 0.0001f;
    const float farZ = farScreenZ - epsilon;
    const float nearZ = nearScreenZ + epsilon;
    camera->zScale = (farZ - nearZ) / (farPlane - nearPlane);
    camera->zShift =
        0.5f * ((farZ + nearZ) -
                (farPlane + nearPlane) * camera->zScale);
}

void* _rwCameraClose(void* instance, int32 /*offset*/,
                     int32 /*size*/) {
    CameraGlobals* globals = ModuleGlobals();
    if (globals->cameraFreeList) {
        RwFreeListDestroy(globals->cameraFreeList);
        globals->cameraFreeList = nullptr;
    }
    cameraModule.numInstances--;
    return instance;
}

void RwCameraSetFreeListCreateParams(int32 blockSize,
                                     int32 numBlocksToPrealloc) {
    _rwCameraFreeListBlockSize = blockSize;
    _rwCameraFreeListPreallocBlocks = numBlocksToPrealloc;
}

void* _rwCameraOpen(void* instance, int32 offset, int32 /*size*/) {
    cameraModule.globalsOffset = offset;
    RwFreeList* freeList = RwFreeListCreateAndPreallocateSpace(
        cameraTKList.sizeOfStruct, _rwCameraFreeListBlockSize, 4,
        _rwCameraFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rwCameraFreeList));
    ModuleGlobals()->cameraFreeList = freeList;
    if (!freeList)
        return nullptr;
    cameraModule.numInstances++;
    return instance;
}

RwCamera* RwCameraEndUpdate(RwCamera* camera) {
    return camera->endUpdate(camera);
}

RwCamera* RwCameraBeginUpdate(RwCamera* camera) {
    return camera->beginUpdate(camera);
}

RwCamera* RwCameraSetViewOffset(RwCamera* camera,
                                const RwV2d* offset) {
    camera->viewOffset[0] = offset->x;
    camera->viewOffset[1] = offset->y;
    MarkFrameDirty(camera);
    return camera;
}

RwCamera* RwCameraSetNearClipPlane(RwCamera* camera,
                                   float nearPlane) {
    camera->nearPlane = nearPlane;
    CalcZScaleShift(camera);
    MarkFrameDirty(camera);
    return camera;
}

RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float farPlane) {
    camera->farPlane = farPlane;
    CalcZScaleShift(camera);
    MarkFrameDirty(camera);
    return camera;
}

RwFrustumTestResult RwCameraFrustumTestSphere(
    const RwCamera* camera, const RwSphere* sphere) {
    float distance[6];
    for (int32 i = 0; i < 6; i++) {
        const RwFrustumPlane& plane = camera->frustumPlanes[i];
        distance[i] = plane.plane.normal.x * sphere->center.x +
                      plane.plane.normal.y * sphere->center.y +
                      plane.plane.normal.z * sphere->center.z -
                      plane.plane.distance;
        if (distance[i] > sphere->radius)
            return rwSPHEREOUTSIDE;
    }
    const float negRadius = -sphere->radius;
    for (int32 i = 0; i < 6; i++) {
        if (!(distance[i] <= negRadius))
            return rwSPHEREBOUNDARY;
    }
    return rwSPHEREINSIDE;
}

RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* color,
                        int32 clearMode) {
    DeviceClearFn clear = EngineFn<DeviceClearFn>(0x128);
    return clear(camera, color, clearMode) ? camera : nullptr;
}

RwCamera* RwCameraShowRaster(RwCamera* camera, void* device,
                             uint32 flags) {
    return RwRasterShowRaster(camera->frameBuffer, device, flags)
               ? camera
               : nullptr;
}

RwCamera* RwCameraSetProjection(RwCamera* camera,
                                RwCameraProjection projection) {
    if (projection != rwPERSPECTIVE && projection != rwPARALLEL) {
        RwError error;
        error.pluginID = 0;
        error.errorCode =
            _rwerror(0x80000003, "Invalid projection type specified");
        RwErrorSet(&error);
        return nullptr;
    }
    camera->projectionType = projection;
    MarkFrameDirty(camera);
    CalcZScaleShift(camera);
    return camera;
}

RwCamera* RwCameraSetViewWindow(RwCamera* camera,
                                const RwV2d* viewWindow) {
    if (viewWindow->x == 0.0f && viewWindow->y == 0.0f) {
        // Quirk (TERAMATI): writes through the const pointer.
        RwV2d* window = const_cast<RwV2d*>(viewWindow);
        window->x = 1.0f;
        window->y = 1.0f;
    }
    camera->viewWindow[0] = viewWindow->x;
    camera->viewWindow[1] = viewWindow->y;
    camera->recipViewWindow[0] = 1.0f / viewWindow->x;
    camera->recipViewWindow[1] = 1.0f / viewWindow->y;
    MarkFrameDirty(camera);
    return camera;
}

int32 RwCameraRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor constructCB,
                             RwPluginObjectDestructor destructCB,
                             RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(CameraRegistry(), size,
                                      pluginID, constructCB,
                                      destructCB, copyCB);
}

int32 RwCameraGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(CameraRegistry(),
                                            pluginID);
}

RwBool RwCameraValidatePlugins(const RwCamera* /*camera*/) {
    return 1;
}

RwBool RwCameraDestroy(RwCamera* camera) {
    _rwPluginRegistryDeInitObject(CameraRegistry(), camera);
    _rwObjectHasFrameReleaseFrame(camera);
    EngineFn<FreeListFreeFn>(0x270)(ModuleGlobals()->cameraFreeList,
                                    camera);
    return 1;
}

// --- file-static callbacks installed by RwCameraCreate ---
static RWCAMERA_NOINLINE RwObjectHasFrame* CameraSync(
    RwObjectHasFrame* object);
static RWCAMERA_NOINLINE RwCamera* CameraBeginUpdate(
    RwCamera* camera);
static RWCAMERA_NOINLINE RwCamera* CameraEndUpdate(RwCamera* camera);

RwCamera* RwCameraCreate() {
    RwCamera* camera = static_cast<RwCamera*>(
        EngineFn<FreeListAllocFn>(0x268)(
            ModuleGlobals()->cameraFreeList));
    if (!camera)
        return nullptr;
    // Object type word only; the rest of the object header,
    // lFrame and renderFrame keep free-list garbage (quirk).
    *reinterpret_cast<uint32*>(camera) = 4;
    camera->object.sync = CameraSync;
    camera->beginUpdate = CameraBeginUpdate;
    camera->endUpdate = CameraEndUpdate;
    camera->fogPlane = 5.0f;
    camera->object.object.parent = nullptr;
    camera->frameBuffer = nullptr;
    camera->zBuffer = nullptr;
    camera->viewWindow[0] = 1.0f;
    camera->viewWindow[1] = 1.0f;
    camera->recipViewWindow[0] = 1.0f;
    camera->recipViewWindow[1] = 1.0f;
    camera->viewOffset[0] = 0.0f;
    camera->viewOffset[1] = 0.0f;
    camera->nearPlane = 0.05f;
    camera->farPlane = 10.0f;
    camera->projectionType = rwPERSPECTIVE;
    CalcZScaleShift(camera);
    // Only the first viewMatrix pad word is zeroed (quirk).
    reinterpret_cast<float*>(camera->viewMatrix)[3] = 0.0f;
    _rwPluginRegistryInitObject(CameraRegistry(), camera);
    return camera;
}

namespace {
float Dot(const RwV3d& a, const RwV3d& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
RwV3d Sub(const RwV3d& a, const RwV3d& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
// Plane through point with the given (already unit) normal.
// negatedClosest: closest flags compare the source normal
// against -0.0f instead of this normal against +0.0f
// (TERAMATI for planes 1 and, in parallel mode, 4/5).
void SetPlane(RwCamera* camera, int32 index, const RwV3d& normal,
              const RwV3d& point, bool negatedClosest = false) {
    RwFrustumPlane& plane = camera->frustumPlanes[index];
    plane.plane.normal = normal;
    plane.plane.distance = Dot(normal, point);
    if (negatedClosest) {
        plane.closestX = (-normal.x <= -0.0f) ? 1 : 0;
        plane.closestY = (-normal.y <= -0.0f) ? 1 : 0;
        plane.closestZ = (-normal.z <= -0.0f) ? 1 : 0;
    } else {
        plane.closestX = (normal.x >= 0.0f) ? 1 : 0;
        plane.closestY = (normal.y >= 0.0f) ? 1 : 0;
        plane.closestZ = (normal.z >= 0.0f) ? 1 : 0;
    }
}
// Side plane: normal = normalize(cross(u, v)) through point.
void SetCrossPlane(RwCamera* camera, int32 index, const RwV3d& u,
                   const RwV3d& v, const RwV3d& point) {
    RwV3d normal = {u.y * v.z - u.z * v.y,
                    u.z * v.x - u.x * v.z,
                    u.x * v.y - u.y * v.x};
    const float invLength = _rwInvSqrt(Dot(normal, normal));
    normal.x *= invLength;
    normal.y *= invLength;
    normal.z *= invLength;
    SetPlane(camera, index, normal, point);
}
} // namespace

static RWCAMERA_NOINLINE RwObjectHasFrame* CameraSync(
    RwObjectHasFrame* object) {
    RwCamera* camera = reinterpret_cast<RwCamera*>(object);
    // Parent frame LTM rows at frame+0x60 (right/up/at/pos,
    // each RwV3d + pad word).
    const float* ltm = reinterpret_cast<const float*>(
        static_cast<const char*>(camera->object.object.parent) +
        0x60);
    const RwV3d right = {ltm[0], ltm[1], ltm[2]};
    const RwV3d up = {ltm[4], ltm[5], ltm[6]};
    const RwV3d at = {ltm[8], ltm[9], ltm[10]};
    const RwV3d pos = {ltm[12], ltm[13], ltm[14]};
    float* view = reinterpret_cast<float*>(camera->viewMatrix);
    const bool perspective =
        camera->projectionType == rwPERSPECTIVE;

    if (perspective) {
        const float scaleX = -0.5f * camera->recipViewWindow[0];
        const float offsetX =
            0.5f - scaleX * camera->viewOffset[0];
        view[0] = right.x * scaleX + at.x * offsetX;
        view[4] = right.y * scaleX + at.y * offsetX;
        view[8] = right.z * scaleX + at.z * offsetX;
        view[12] = 0.5f - (offsetX + view[0] * pos.x +
                           view[4] * pos.y + view[8] * pos.z);
        const float scaleY = -0.5f * camera->recipViewWindow[1];
        const float offsetY =
            0.5f - scaleY * camera->viewOffset[1];
        view[1] = up.x * scaleY + at.x * offsetY;
        view[5] = up.y * scaleY + at.y * offsetY;
        view[9] = up.z * scaleY + at.z * offsetY;
        view[13] = 0.5f - (offsetY + view[1] * pos.x +
                           view[5] * pos.y + view[9] * pos.z);
    } else {
        // Every non-perspective value takes this path (quirk).
        const float scaleX = -0.5f * camera->recipViewWindow[0];
        const float offsetX = scaleX * camera->viewOffset[0];
        view[0] = right.x * scaleX - at.x * offsetX;
        view[4] = right.y * scaleX - at.y * offsetX;
        view[8] = right.z * scaleX - at.z * offsetX;
        view[12] = 0.5f - (view[0] * pos.x + view[4] * pos.y +
                           view[8] * pos.z - offsetX);
        const float scaleY = -0.5f * camera->recipViewWindow[1];
        const float offsetY = scaleY * camera->viewOffset[1];
        view[1] = up.x * scaleY - at.x * offsetY;
        view[5] = up.y * scaleY - at.y * offsetY;
        view[9] = up.z * scaleY - at.z * offsetY;
        view[13] = 0.5f - (view[1] * pos.x + view[5] * pos.y +
                           view[9] * pos.z - offsetY);
    }
    view[2] = at.x;
    view[6] = at.y;
    view[10] = at.z;
    view[14] = -Dot(pos, at);
    RwMatrixOptimize(
        reinterpret_cast<RwMatrixTag*>(camera->viewMatrix),
        nullptr);

    RwV3d* corners = camera->frustumCorners;
    if (perspective) {
        const float vwX = camera->viewWindow[0];
        const float vwY = camera->viewWindow[1];
        const RwV3d offset = {
            up.x * camera->viewOffset[1] -
                right.x * camera->viewOffset[0],
            up.y * camera->viewOffset[1] -
                right.y * camera->viewOffset[0],
            up.z * camera->viewOffset[1] -
                right.z * camera->viewOffset[0]};
        const RwV3d base = {pos.x + offset.x, pos.y + offset.y,
                            pos.z + offset.z};
        // Quirk (TERAMATI): corners 2/3 are asymmetric --
        // dir[2] subtracts 2*up*vwY (not up*vwY) and dir[3]
        // adds 2*right*vwX to dir[2] (not subtracts), unlike
        // the symmetric dir[0]/dir[1] pair.
        const RwV3d dir[4] = {
            {at.x + right.x * vwX + up.x * vwY,
             at.y + right.y * vwX + up.y * vwY,
             at.z + right.z * vwX + up.z * vwY},
            {at.x - right.x * vwX + up.x * vwY,
             at.y - right.y * vwX + up.y * vwY,
             at.z - right.z * vwX + up.z * vwY},
            {at.x + right.x * vwX - 2.0f * up.x * vwY,
             at.y + right.y * vwX - 2.0f * up.y * vwY,
             at.z + right.z * vwX - 2.0f * up.z * vwY},
            {at.x + 3.0f * right.x * vwX - 2.0f * up.x * vwY,
             at.y + 3.0f * right.y * vwX - 2.0f * up.y * vwY,
             at.z + 3.0f * right.z * vwX - 2.0f * up.z * vwY}};
        for (int32 i = 0; i < 4; i++) {
            const RwV3d d = Sub(dir[i], offset);
            corners[i] = {base.x + d.x * camera->nearPlane,
                          base.y + d.y * camera->nearPlane,
                          base.z + d.z * camera->nearPlane};
            corners[i + 4] = {base.x + d.x * camera->farPlane,
                              base.y + d.y * camera->farPlane,
                              base.z + d.z * camera->farPlane};
        }
    } else {
        const float nearX =
            (1.0f - camera->nearPlane) * -camera->viewOffset[0];
        const float farX =
            (1.0f - camera->farPlane) * -camera->viewOffset[0];
        const float nearY =
            (1.0f - camera->nearPlane) * camera->viewOffset[1];
        const float farY =
            (1.0f - camera->farPlane) * camera->viewOffset[1];
        const float vwX = camera->viewWindow[0];
        const float vwY = camera->viewWindow[1];
        corners[0] = {vwX + nearX, vwY + nearY, camera->nearPlane};
        corners[1] = {nearX - vwX, vwY + nearY, camera->nearPlane};
        corners[2] = {vwX + nearX, nearY - vwY, camera->nearPlane};
        corners[3] = {nearX - vwX, nearY - vwY, camera->nearPlane};
        corners[4] = {vwX + farX, vwY + farY, camera->farPlane};
        corners[5] = {farX - vwX, vwY + farY, camera->farPlane};
        corners[6] = {vwX + farX, farY - vwY, camera->farPlane};
        corners[7] = {farX - vwX, farY - vwY, camera->farPlane};
        RwV3dTransformPoints(
            corners, corners, 8,
            reinterpret_cast<const RwMatrixTag*>(ltm));
    }

    SetPlane(camera, 0, at, corners[4]);
    SetPlane(camera, 1, {-at.x, -at.y, -at.z}, corners[0],
             /*negatedClosest=*/true);
    SetCrossPlane(camera, 2, Sub(corners[1], corners[5]),
                  Sub(corners[6], corners[5]), corners[1]);
    // Planes 3/5 use the opposite cross order (TERAMATI).
    SetCrossPlane(camera, 3, Sub(corners[4], corners[5]),
                  Sub(corners[1], corners[5]), corners[1]);
    if (perspective) {
        SetCrossPlane(camera, 4, Sub(corners[3], corners[7]),
                      Sub(corners[4], corners[7]), corners[3]);
        SetCrossPlane(camera, 5, Sub(corners[6], corners[7]),
                      Sub(corners[3], corners[7]), corners[3]);
    } else {
        const RwV3d normal2 = camera->frustumPlanes[2].plane.normal;
        const RwV3d normal3 = camera->frustumPlanes[3].plane.normal;
        SetPlane(camera, 4, {-normal2.x, -normal2.y, -normal2.z},
                 corners[3], /*negatedClosest=*/true);
        SetPlane(camera, 5, {-normal3.x, -normal3.y, -normal3.z},
                 corners[3], /*negatedClosest=*/true);
    }
    RwBBoxCalculate(&camera->frustumBoundBox, corners, 8);
    return object;
}

static RWCAMERA_NOINLINE RwCamera* CameraBeginUpdate(
    RwCamera* camera) {
    CurrentCamera() = camera;
    _rwFrameSyncDirty();
    DeviceUpdateFn begin = EngineFn<DeviceUpdateFn>(0x88);
    if (!begin(nullptr, camera, 0))
        return nullptr; // currentCamera stays set (quirk)
    _rwPipeInitForCamera(camera);
    return camera;
}

static RWCAMERA_NOINLINE RwCamera* CameraEndUpdate(
    RwCamera* camera) {
    DeviceUpdateFn end = EngineFn<DeviceUpdateFn>(0xD0);
    if (!end(nullptr, camera, 0))
        return nullptr; // currentCamera stays set (quirk)
    CurrentCamera() = nullptr;
    return camera;
}

RwCamera* RwCameraClone(RwCamera* camera) {
    RwCamera* clone = RwCameraCreate();
    if (!clone)
        return nullptr;
    _rwObjectHasFrameSetFrame(clone, ParentFrame(camera));
    clone->beginUpdate = camera->beginUpdate;
    clone->endUpdate = camera->endUpdate;
    clone->viewWindow[0] = camera->viewWindow[0];
    clone->viewWindow[1] = camera->viewWindow[1];
    clone->recipViewWindow[0] = camera->recipViewWindow[0];
    clone->recipViewWindow[1] = camera->recipViewWindow[1];
    clone->viewOffset[0] = camera->viewOffset[0];
    clone->viewOffset[1] = camera->viewOffset[1];
    clone->nearPlane = camera->nearPlane;
    clone->farPlane = camera->farPlane;
    clone->fogPlane = camera->fogPlane;
    clone->frameBuffer = camera->frameBuffer;
    clone->zBuffer = camera->zBuffer;
    clone->projectionType = camera->projectionType;
    CalcZScaleShift(clone);
    _rwPluginRegistryCopyObject(CameraRegistry(), clone, camera);
    return clone;
}
