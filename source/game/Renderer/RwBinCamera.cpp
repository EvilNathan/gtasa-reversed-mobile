// RwBinCamera.cpp — see RwBinCamera.h. Bodies from the arm64
// disassembly of RWMBR/SDK/src/babincam.cpp in the locked
// target (0x26B4AC..0x26B888). Status: reversed, NOT verified.

#include "RwBinCamera.h"

// ---- externals (other TUs, mangling TERAMATI) --------------------
// Already reversed: RwCameraCreate and the RwCamera setters
// (RwCamera.cpp, declared in RwCamera.h), the RwMem*
// conversions / RwStreamFindChunk /
// _rwStreamWriteVersionedChunkHeader (RwBinary.cpp).
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamSkip(RwStream* stream, uint32 length);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void* RwMemNative32(void* mem, uint32 size);
void* RwMemLittleEndian32(void* mem, uint32 size);
void* RwMemRealToFloat32(void* mem, uint32 size);
void* RwMemFloat32ToReal(void* mem, uint32 size);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB);
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object);
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object);
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, void* object);

namespace {
RwStream* WriteChunkHeader(RwStream* stream, int32 type, int32 size) {
    return _rwStreamWriteVersionedChunkHeader(stream, type, size,
                                              0x36003, 0xFFFF);
}
// The five real fields, in the original conversion order;
// projection is only covered by the whole-struct endian pass.
void ConvertReals(rwStreamCamera* chunk,
                  void* (*convert)(void*, uint32)) {
    convert(&chunk->viewWindow, 8);
    convert(&chunk->viewOffset, 8);
    convert(&chunk->nearPlane, 4);
    convert(&chunk->farPlane, 4);
    convert(&chunk->fogPlane, 4);
}
} // namespace

RwBool RwCameraRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(&cameraTKList, pluginID,
                                            readCB, writeCB, getSizeCB);
}

RwBool RwCameraSetStreamAlwaysCallBack(
    uint32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(&cameraTKList, pluginID,
                                              alwaysCB);
}

int32 RwCameraStreamGetSize(const RwCamera* camera) {
    return _rwPluginRegistryGetSize(&cameraTKList, camera) + 0x38;
}

const RwCamera* RwCameraStreamWrite(const RwCamera* camera,
                                    RwStream* stream) {
    int32 pluginSize =
        _rwPluginRegistryGetSize(&cameraTKList, camera);
    if (!WriteChunkHeader(stream, 5, pluginSize + 0x38))
        return nullptr;
    if (!WriteChunkHeader(stream, 1, 0x20))
        return nullptr;
    rwStreamCamera chunk;
    chunk.viewWindow = {camera->viewWindow[0], camera->viewWindow[1]};
    chunk.viewOffset = {camera->viewOffset[0], camera->viewOffset[1]};
    chunk.nearPlane = camera->nearPlane;
    chunk.farPlane = camera->farPlane;
    chunk.fogPlane = camera->fogPlane;
    chunk.projection = static_cast<uint32>(camera->projectionType);
    ConvertReals(&chunk, RwMemRealToFloat32);
    RwMemLittleEndian32(&chunk, 0x20);
    if (!RwStreamWrite(stream, &chunk, 0x20))
        return nullptr;
    if (!_rwPluginRegistryWriteDataChunks(&cameraTKList, stream,
                                          camera))
        return nullptr;
    return camera;
}

RwCamera* RwCameraStreamRead(RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (((version - 0x34000u) >> 2) > 0x800u) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(0x80000004);
        RwErrorSet(&error);
        return nullptr;
    }
    // Zeroed first: a chunk shorter than 0x20 leaves the tail
    // zero. A longer chunk overruns this struct in the
    // original too (quirk, kept).
    rwStreamCamera chunk{};
    if (RwStreamRead(stream, &chunk, length) != length)
        return nullptr;
    RwMemNative32(&chunk, 0x20);
    ConvertReals(&chunk, RwMemFloat32ToReal);
    RwCamera* camera = RwCameraCreate();
    if (!camera)
        return nullptr;
    // Plugin chunks are read before any field is applied; on
    // failure the camera leaks (no destroy, quirk).
    if (!_rwPluginRegistryReadDataChunks(&cameraTKList, stream,
                                         camera))
        return nullptr;
    RwCameraSetViewWindow(camera, &chunk.viewWindow);
    RwCameraSetViewOffset(camera, &chunk.viewOffset);
    RwCameraSetNearClipPlane(camera, chunk.nearPlane);
    RwCameraSetFarClipPlane(camera, chunk.farPlane);
    camera->fogPlane = chunk.fogPlane;
    RwCameraSetProjection(
        camera, static_cast<RwCameraProjection>(chunk.projection));
    return camera;
}

rwStreamCamera* RwCameraChunkInfoRead(RwStream* stream,
                                      rwStreamCamera* info,
                                      int32* bytes) {
    uint32 length;
    if (!RwStreamFindChunk(stream, 1, &length, nullptr))
        return nullptr;
    *info = rwStreamCamera{}; // zeroed before the read (quirk)
    if (RwStreamRead(stream, info, 0x20) != 0x20)
        return nullptr;
    *bytes = static_cast<int32>(length) + 0xC;
    RwStreamSkip(stream, length - 0x20); // result ignored (quirk)
    RwMemNative32(info, 0x20);
    ConvertReals(info, RwMemFloat32ToReal);
    return info;
}
