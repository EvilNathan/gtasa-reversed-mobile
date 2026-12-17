// RtTileRd — see RtTileRd.h. Reimplemented from the arm64
// disassembly of the locked target at 0x2B7990..0x2B814C
// (RWMBR/SDK/tool/tilerd/rttilerd.cpp, 2 ledger symbols).
// Status: reversed, NOT yet verified on device.
//
// Engine function pointers (TERAMATI offsets into the block
// pointed to by RwEngineInstance): +0x248 malloc, +0x250 free
// (names INFERENSI). PLT/GOT targets TERAMATI via relocations.

#include "RtTileRd.h"

#include <cmath>
#include <cstring>

extern "C" void* RwEngineInstance; // 0x89A358

namespace {

template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(int64 size);
using FreeFn = void (*)(void* ptr);

// Big-endian dword store for the archive header (the original
// byte-reverses each field, TERAMATI).
void PutBE32(uint8* dst, uint32 value) {
    dst[0] = static_cast<uint8>(value >> 24);
    dst[1] = static_cast<uint8>(value >> 16);
    dst[2] = static_cast<uint8>(value >> 8);
    dst[3] = static_cast<uint8>(value);
}

} // namespace

// 0x2B7990
RwCamera* RtTileRender(RwCamera* camera, int32 width,
                       int32 height, int32 tileWidth,
                       int32 tileHeight,
                       RtTileRenderCallBack renderCB,
                       RtTileArchiveCallBack archiveCB,
                       void* data) {
    if (width < tileWidth || width < 1 || height < 1 ||
        tileWidth < 1 || tileHeight < 1 || !camera ||
        height < tileHeight || width % tileWidth > 0 ||
        height % tileHeight > 0)
        return nullptr;

    const int32 tilesX = width / tileWidth;
    const int32 tilesY = height / tileHeight;

    RtTileArchiveData archive{};
    archive.aspectCrop = 1;
    void* archiveData = data;
    RwStream* stream = nullptr;
    uint8* buffer = nullptr;

    RwCamera* tileCamera = RwCameraCreate(); // unchecked (quirk)
    RwRaster* frameBuffer = camera->frameBuffer;
    RwRaster* zBuffer = camera->zBuffer;
    const int32 projection = camera->projectionType;
    const RwV2d viewOffset{camera->viewOffset[0],
                           camera->viewOffset[1]};
    const RwV2d viewWindow{camera->viewWindow[0],
                           camera->viewWindow[1]};
    RwMatrixTag* parentLTM = RwFrameGetLTM(
        static_cast<RwFrame*>(camera->object.object.parent));
    tileCamera->beginUpdate = camera->beginUpdate;
    tileCamera->endUpdate = camera->endUpdate;
    RwCameraSetNearClipPlane(tileCamera, camera->nearPlane);
    RwCameraSetFarClipPlane(tileCamera, camera->farPlane);
    RwCameraSetProjection(
        tileCamera, static_cast<RwCameraProjection>(projection));

    RwRaster* subFrame = nullptr;
    RwRaster* subZ = nullptr;
    RwImage* image = nullptr;
    RwFrame* frame = nullptr;
    RwCamera* result = nullptr;

    if (frameBuffer->width < tileWidth ||
        frameBuffer->height < tileHeight)
        goto cleanup;

    {
        RwRect rect{0, 0, tileWidth, tileHeight};
        subFrame = RwRasterCreate(0, 0, 0, 2);
        if (!subFrame) {
            // Dead work in the original: the z raster is still
            // created on this failure path, then destroyed in
            // cleanup (TERAMATI).
            subZ = RwRasterCreate(0, 0, 0, 1);
            goto cleanup;
        }
        RwRasterSubRaster(subFrame, frameBuffer, &rect);
        tileCamera->frameBuffer = subFrame;
        subZ = RwRasterCreate(0, 0, 0, 1);
        RwRasterSubRaster(subZ, zBuffer, &rect);
        tileCamera->zBuffer = subZ;
    }

    image = RwImageCreate(tileWidth, tileHeight, 32);
    if (!image)
        goto cleanup;
    if (!RwImageAllocatePixels(image))
        goto cleanup;
    frame = RwFrameCreate();
    if (!frame)
        goto cleanup;
    // Modelling matrix (frame+0x20) starts as the parent LTM.
    std::memcpy(reinterpret_cast<char*>(frame) + 0x20, parentLTM,
                0x40);
    _rwObjectHasFrameSetFrame(tileCamera, frame);

    {
        RwV2d tileViewWindow;
        if (width > height) {
            tileViewWindow.y =
                viewWindow.y / static_cast<float>(tilesY);
            tileViewWindow.x =
                tileViewWindow.y *
                static_cast<float>(tileWidth) /
                static_cast<float>(tileHeight);
        } else {
            tileViewWindow.x =
                viewWindow.x / static_cast<float>(tilesX);
            tileViewWindow.y =
                tileViewWindow.x *
                static_cast<float>(tileHeight) /
                static_cast<float>(tileWidth);
        }

        const float windowAspect = viewWindow.y / viewWindow.x;
        const float imageAspect = static_cast<float>(height) /
                                  static_cast<float>(width);
        if (windowAspect > imageAspect) {
            archive.aspectWidth = static_cast<int32>(
                imageAspect / windowAspect *
                static_cast<float>(width));
            archive.aspectHeight = height;
        } else {
            archive.aspectWidth = width;
            archive.aspectHeight = static_cast<int32>(
                windowAspect / imageAspect *
                static_cast<float>(height));
        }

        RwCameraSetViewWindow(tileCamera, &tileViewWindow);

        if (archiveCB == &RtTileDefaultArchive && data) {
            archive.data = data;
            archive.width = width;
            archive.height = height;
            archive.tileWidth = tileWidth;
            archive.tileHeight = tileHeight;
            archive.tilesX = tilesX;
            archive.tilesY = tilesY;
            stream = RwStreamOpen(rwSTREAMFILENAME,
                                  rwSTREAMWRITE, data);
            archive.stream = stream;
            if (stream) {
                uint8 header[32];
                PutBE32(header + 0x00, 0x59A66A95);
                PutBE32(header + 0x04,
                        static_cast<uint32>(width));
                PutBE32(header + 0x08,
                        static_cast<uint32>(height));
                PutBE32(header + 0x0C, 24);
                PutBE32(header + 0x10,
                        static_cast<uint32>(
                            ((width * 3 + 1) & ~1) * height));
                PutBE32(header + 0x14, 1);
                PutBE32(header + 0x18, 1);
                PutBE32(header + 0x1C, 0);
                RwStreamWrite(stream, header, 32);
                archive.bufferSize = tileWidth * tileHeight *
                                     tilesX * 3;
                buffer = static_cast<uint8*>(
                    EngineFn<MallocFn>(0x248)(
                        archive.bufferSize));
                archive.buffer = buffer;
                // No null check before the memset (quirk).
                std::memset(buffer, 0,
                            static_cast<size_t>(
                                static_cast<int64>(
                                    archive.bufferSize)));
            }
            archiveData = &archive;
        }

        float offsetY = viewWindow.y - tileViewWindow.y;
        float remainingY = viewWindow.y;
        float currentY = tileViewWindow.y;
        const float* ltm =
            reinterpret_cast<const float*>(parentLTM);
        float* modellingPos = reinterpret_cast<float*>(
            reinterpret_cast<char*>(frame) + 0x50);

        for (int32 y = 0; y < tilesY; ++y) {
            float offsetX = viewWindow.x - tileViewWindow.x;
            float remainingX = viewWindow.x;
            float currentX = tileViewWindow.x;
            for (int32 x = 0; x < tilesX; ++x) {
                // <= skip tests: NaN renders (TERAMATI).
                if (!(currentY <= 0.0f) &&
                    !(currentX <= 0.0f)) {
                    for (int32 i = 0; i < 3; ++i)
                        modellingPos[i] =
                            ltm[0x30 / 4 + i] +
                            offsetX * ltm[i] +
                            (-offsetY) * ltm[0x10 / 4 + i];
                    RwMatrixOptimize(
                        reinterpret_cast<RwMatrixTag*>(
                            reinterpret_cast<char*>(frame) +
                            0x20),
                        nullptr);
                    if (projection == rwPERSPECTIVE) {
                        RwV2d tileViewOffset{
                            viewOffset.x + offsetX,
                            viewOffset.y + offsetY};
                        RwCameraSetViewOffset(tileCamera,
                                              &tileViewOffset);
                    }
                    RwFrameUpdateObjects(frame);
                    if (renderCB(tileCamera, x, y, data) !=
                        tileCamera)
                        goto cleanup;
                }
                RwImageSetFromRaster(image, subFrame);
                if (!archiveCB(image, x, y, archiveData))
                    goto cleanup;
                remainingX -= tileViewWindow.x;
                currentX =
                    std::fmin(remainingX, tileViewWindow.x);
                offsetX -= tileViewWindow.x * 2.0f;
            }
            remainingY -= tileViewWindow.y;
            currentY = std::fmin(remainingY, tileViewWindow.y);
            offsetY += tileViewWindow.y * 2.0f;
        }
        result = camera;
    }

cleanup:
    if (frame)
        RwFrameDestroy(frame);
    if (image)
        RwImageDestroy(image);
    if (subFrame)
        RwRasterDestroy(subFrame);
    if (subZ)
        RwRasterDestroy(subZ);
    if (tileCamera)
        RwCameraDestroy(tileCamera);
    if (stream)
        RwStreamClose(stream, nullptr);
    if (buffer)
        EngineFn<FreeFn>(0x250)(buffer);
    return result;
}

// 0x2B7FFC
RwImage* RtTileDefaultArchive(RwImage* image, int32 x, int32 y,
                              void* data) {
    if (!data)
        return image;
    RtTileArchiveData* archive =
        static_cast<RtTileArchiveData*>(data);

    if (archive->tilesX > x && archive->tileHeight >= 1) {
        // Row-start pointers advance by the full row stride;
        // the pixel loop walks copies of them (TERAMATI).
        uint8* dstRow = archive->buffer +
                        static_cast<int64>(x *
                                           archive->tileWidth *
                                           3);
        uint8* srcRow = image->cpPixels;
        int32 globalRow = archive->tileHeight * y;
        int32 row = 0;
        for (;;) {
            uint8* dst = dstRow;
            uint8* src = srcRow;
            for (int32 col = 0; col < archive->tileWidth;
                 ++col) {
                dst[0] = src[2];
                dst[1] = src[1];
                dst[2] = src[0];
                if (archive->aspectCrop == 1 &&
                    archive->tileWidth * x + col >
                        archive->aspectWidth)
                    break;
                src += 4;
                dst += 3;
            }
            dstRow += static_cast<int64>(archive->width) * 3;
            srcRow += static_cast<int64>(image->stride);
            if (archive->aspectCrop == 1 &&
                globalRow > archive->aspectHeight)
                break;
            if (++row >= archive->tileHeight)
                break;
            ++globalRow;
        }
    }

    if (archive->tilesX - 1 > x)
        return image;
    RwStreamWrite(archive->stream, archive->buffer,
                  static_cast<uint32>(archive->bufferSize));
    std::memset(archive->buffer, 0,
                static_cast<size_t>(static_cast<int64>(
                    archive->bufferSize)));
    return image;
}
