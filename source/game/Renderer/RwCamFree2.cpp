#include "RwCamFree2.h"

void CameraSize(RwCamera* camera, RwRect* rect, float tanHalfFov,
                float aspect) {
    if (!camera)
        return;
    RwVideoMode mode;
    RwEngineGetVideoModeInfo(&mode, RwEngineGetCurrentVideoMode());
    RwRaster* frameBuffer = camera->frameBuffer; // unchecked
    RwRect local{0, 0, 0, 0};
    if (!rect) {
        // flags&1: video-mode size; else keep frameBuffer size.
        local.w = (mode.flags & 1) ? mode.width : frameBuffer->width;
        local.h =
            (mode.flags & 1) ? mode.height : frameBuffer->height;
        rect = &local;
    }
    if (frameBuffer->width != rect->w ||
        frameBuffer->height != rect->h) {
        RwRaster* zBuffer = camera->zBuffer; // unchecked
        zBuffer->width = rect->w;
        frameBuffer->width = rect->w;
        zBuffer->height = rect->h;
        frameBuffer->height = rect->h;
    }
    RwV2d viewWindow;
    if (mode.flags & 1) {
        viewWindow = {tanHalfFov / aspect, tanHalfFov};
    } else if (rect->w > rect->h) {
        viewWindow = {tanHalfFov,
                      static_cast<float>(rect->h) * tanHalfFov /
                          static_cast<float>(rect->w)};
    } else {
        viewWindow = {static_cast<float>(rect->w) * tanHalfFov /
                          static_cast<float>(rect->h),
                      tanHalfFov};
    }
    RwCameraSetViewWindow(camera, &viewWindow);
    RsGlobal.maximumWidth = rect->w;
    RsGlobal.maximumHeight = rect->h;
}

namespace {
void DestroyRasterAndParent(RwRaster* raster) {
    if (!raster)
        return;
    RwRaster* parent = raster->parent; // read before destroy
    RwRasterDestroy(raster);
    if (parent && parent != raster)
        RwRasterDestroy(parent);
}
} // namespace

void CameraDestroy(RwCamera* camera) {
    if (!camera)
        return;
    if (void* frame = camera->object.object.parent) {
        _rwObjectHasFrameSetFrame(camera, nullptr);
        RwFrameDestroy(static_cast<RwFrame*>(frame));
    }
    DestroyRasterAndParent(camera->frameBuffer);
    DestroyRasterAndParent(camera->zBuffer);
    RwCameraDestroy(camera);
}
