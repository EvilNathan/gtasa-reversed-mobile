#include "RwBinTex.h"

#include <cstring>

// babintex.cpp reimplementation; see RwBinTex.h for status/labels.

// ---- externals (other TUs, mangling TERAMATI) --------------------
// Already reversed in RwTexture.cpp (declared in RwTexture.h):
// RwTextureRead/Destroy, RwTexDictionaryCreate/Destroy/
// AddTexture/ForAllTextures, RwTextureGet/SetMipmapping,
// RwTextureGet/SetAutoMipmapping, textureTKList, texDictTKList,
// RwEngineInstance.
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamSkip(RwStream* stream, uint32 length);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwBool _rwStreamReadChunkHeader(RwStream* stream, uint32* type,
                                uint32* length, uint32* version,
                                uint32* buildNum);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void* RwMemNative32(void* mem, uint32 size);
void* RwMemLittleEndian32(void* mem, uint32 size);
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
RwStream* _rwPluginRegistrySkipDataChunks(
    const RwPluginRegistry* registry, RwStream* stream);

// ---- engine function table (offsets TERAMATI, names INFERENSI) ---
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(static_cast<char*>(RwEngineInstance) +
                                  offset);
}
using StrlenFn = uint64 (*)(const char* str);
using MallocFn = void* (*)(uint32 size);
using FreeFn = void (*)(void* ptr);
using NativeTextureGetSizeFn = RwBool (*)(int32* size,
                                          RwTexture* texture,
                                          int32 version);
using NativeTextureReadFn = RwBool (*)(RwStream* stream,
                                       RwTexture** texture,
                                       uint32 length);
using NativeTextureWriteFn = RwBool (*)(RwStream* stream,
                                        RwTexture* texture,
                                        int32 size);

static int32 EngineStrlen(const char* str) {
    return static_cast<int32>(EngineFn<StrlenFn>(0x220)(str));
}
static void SetError(int32 errorCode) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = errorCode;
    RwErrorSet(&error);
}
static bool VersionTooNew(uint32 version) {
    return ((version - 0x34000u) >> 2) > 0x800u;
}
static RwStream* WriteChunkHeader(RwStream* stream, int32 type,
                                  int32 size) {
    return _rwStreamWriteVersionedChunkHeader(stream, type, size,
                                              0x36003, 0xFFFF);
}
static int32 StringChunkSize(const char* string) {
    return (EngineStrlen(string) + 8) & ~7;
}
// Inlined _rwStringStreamWrite body (no null adjustment).
static bool WriteStringChunk(const char* string, RwStream* stream) {
    int32 size = StringChunkSize(string);
    if (!WriteChunkHeader(stream, 2, size))
        return false;
    return RwStreamWrite(stream, string,
                         static_cast<uint32>(size)) != nullptr;
}

// ---- string chunks ------------------------------------------------
RwBool _rwStringDestroy(char* string) {
    EngineFn<FreeFn>(0x250)(string);
    return 1;
}

int32 _rwStringStreamGetSize(const char* string) {
    return StringChunkSize(string ? string : "");
}

const char* _rwStringStreamWrite(const char* string, RwStream* stream) {
    const char* str = string ? string : "";
    return WriteStringChunk(str, stream) ? str : nullptr;
}

char* _rwStringStreamFindAndRead(char* string, RwStream* stream) {
    for (;;) {
        uint32 type, length, version;
        if (!_rwStreamReadChunkHeader(stream, &type, &length, &version,
                                      nullptr))
            return nullptr;
        if (type == 0x13) { // UTF-16 string
            bool allocated = false;
            if (!string) {
                string = static_cast<char*>(
                    EngineFn<MallocFn>(0x248)(length));
                if (!string) {
                    SetError(_rwerror(0x80000013, length));
                    return nullptr;
                }
                allocated = true;
            }
            char* dst = string;
            uint32 remaining = length;
            while (remaining) {
                uint32 chunk = remaining < 0x80 ? remaining : 0x80;
                char buffer[0x80];
                if (RwStreamRead(stream, buffer, chunk) != chunk) {
                    if (allocated)
                        EngineFn<FreeFn>(0x250)(string);
                    return nullptr;
                }
                for (uint32 i = 0; i < chunk / 2; ++i)
                    dst[i] = buffer[2 * i];
                dst += chunk / 2;
                remaining -= chunk;
            }
            return string;
        }
        if (type == 2) { // plain string
            if (!string) {
                string = static_cast<char*>(
                    EngineFn<MallocFn>(0x248)(length));
                if (!string) {
                    SetError(_rwerror(0x80000013, length));
                    return nullptr;
                }
            }
            char* dst = string;
            uint32 remaining = length;
            while (remaining) {
                uint32 chunk = remaining < 0x40 ? remaining : 0x40;
                char buffer[0x40];
                if (RwStreamRead(stream, buffer, chunk) != chunk)
                    return nullptr; // allocation leaks (quirk)
                std::memcpy(dst, buffer, chunk);
                dst += chunk;
                remaining -= chunk;
            }
            return string;
        }
        if (!RwStreamSkip(stream, length))
            return nullptr;
    }
}

// ---- RwTexture stream ---------------------------------------------
RwBool RwTextureRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(&textureTKList, pluginID,
                                            readCB, writeCB, getSizeCB);
}

RwBool RwTextureSetStreamAlwaysCallBack(
    uint32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(&textureTKList, pluginID,
                                              alwaysCB);
}

int32 RwTextureStreamGetSize(const RwTexture* texture) {
    int32 nameSize = StringChunkSize(texture->name);
    int32 maskSize = StringChunkSize(texture->mask);
    int32 pluginSize =
        _rwPluginRegistryGetSize(&textureTKList, texture);
    return nameSize + pluginSize + maskSize + 0x34;
}

const RwTexture* RwTextureStreamWrite(const RwTexture* texture,
                                      RwStream* stream) {
    int32 nameSize = StringChunkSize(texture->name);
    int32 maskSize = StringChunkSize(texture->mask);
    int32 pluginSize =
        _rwPluginRegistryGetSize(&textureTKList, texture);
    int32 size = nameSize + pluginSize + maskSize + 0x34;
    if (!WriteChunkHeader(stream, 6, size))
        return nullptr;
    if (!WriteChunkHeader(stream, 1, 4))
        return nullptr;
    uint32 filter = texture->filterAddressing & 0xFFFF;
    // cFormat at raster+0x2E (TERAMATI, past Sprite2d.h's pad).
    if (texture->raster &&
        !(reinterpret_cast<const uint8*>(texture->raster)[0x2E] &
          0x10))
        filter |= 0x10000;
    RwMemLittleEndian32(&filter, 4);
    if (!RwStreamWrite(stream, &filter, 4))
        return nullptr;
    if (!WriteStringChunk(texture->name, stream))
        return nullptr;
    if (!WriteStringChunk(texture->mask, stream))
        return nullptr;
    if (!_rwPluginRegistryWriteDataChunks(&textureTKList, stream,
                                          texture))
        return nullptr;
    return texture;
}

RwTexture* RwTextureStreamRead(RwStream* stream) {
    uint32 length, version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (VersionTooNew(version)) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    uint32 filter = 0;
    if (RwStreamRead(stream, &filter, length) != length)
        return nullptr;
    RwMemNative32(&filter, 4);
    if (!(filter & 0xF000))
        filter |= (filter << 4) & 0xF000;

    RwBool savedMipmapping = RwTextureGetMipmapping();
    RwBool savedAutoMipmapping = RwTextureGetAutoMipmapping();
    if ((filter & 0xFF) - 3u <= 3u) { // filter modes 3..6
        RwTextureSetMipmapping(1);
        RwTextureSetAutoMipmapping((filter & 0x10000) ? 0 : 1);
    } else {
        RwTextureSetMipmapping(0);
        RwTextureSetAutoMipmapping(0);
    }

    char name[0x80];
    char mask[0x80];
    RwTexture* texture = nullptr;
    if (_rwStringStreamFindAndRead(name, stream) &&
        _rwStringStreamFindAndRead(mask, stream)) {
        texture = RwTextureRead(name, mask);
        if (texture) {
            if (texture->refCount == 1)
                texture->filterAddressing = filter & 0xFFFF;
            RwTextureSetMipmapping(savedMipmapping);
            RwTextureSetAutoMipmapping(savedAutoMipmapping);
            if (!_rwPluginRegistryReadDataChunks(&textureTKList,
                                                 stream, texture))
                return nullptr; // texture not destroyed (quirk)
            return texture;
        }
        _rwPluginRegistrySkipDataChunks(&textureTKList, stream);
    }
    RwTextureSetMipmapping(savedMipmapping);
    RwTextureSetAutoMipmapping(savedAutoMipmapping);
    return nullptr;
}

// ---- RwTexDictionary stream ---------------------------------------
RwBool RwTexDictionaryRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(&texDictTKList, pluginID,
                                            readCB, writeCB, getSizeCB);
}

RwBool RwTexDictionarySetStreamAlwaysCallBack(
    uint32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(&texDictTKList, pluginID,
                                              alwaysCB);
}

namespace {
struct SizeData {
    int32 size;    // 0x00
    int32 pad04;
    int32 success; // 0x08
};
VALIDATE_SIZE(SizeData, 0xC);
VALIDATE_OFFSET(SizeData, success, 0x8);
struct WriteData {
    RwStream* stream; // 0x00
    int32 success;    // 0x08
    int32 pad0C;
};
VALIDATE_SIZE(WriteData, 0x10);
VALIDATE_OFFSET(WriteData, success, 0x8);
} // namespace

static RwTexture* addNativeTextureSize(RwTexture* texture, void* data) {
    SizeData* sizeData = static_cast<SizeData*>(data);
    int32 nativeSize;
    if (!EngineFn<NativeTextureGetSizeFn>(0x148)(&nativeSize, texture,
                                                 0)) {
        sizeData->success = 0;
        return nullptr;
    }
    sizeData->size += nativeSize + 0xC;
    sizeData->size +=
        _rwPluginRegistryGetSize(&textureTKList, texture) + 0xC;
    return texture;
}

int32 RwTexDictionaryStreamGetSize(const RwTexDictionary* dict) {
    SizeData data = {0x10, 0, 1};
    RwTexDictionaryForAllTextures(dict, addNativeTextureSize, &data);
    if (!data.success)
        return 0;
    data.size += _rwPluginRegistryGetSize(&texDictTKList, dict) + 0xC;
    return data.size;
}

static RwTexture* countTexturesInDictionary(RwTexture* texture,
                                            void* data) {
    ++*static_cast<int32*>(data);
    return texture;
}

static RwTexture* writeNativeTexture(RwTexture* texture, void* data) {
    WriteData* writeData = static_cast<WriteData*>(data);
    int32 nativeSize;
    if (!EngineFn<NativeTextureGetSizeFn>(0x148)(&nativeSize, texture,
                                                 0))
        goto fail;
    {
        int32 size = nativeSize +
                     _rwPluginRegistryGetSize(&textureTKList, texture) +
                     0xC;
        if (!WriteChunkHeader(writeData->stream, 0x15, size))
            goto fail;
        if (!EngineFn<NativeTextureWriteFn>(0x158)(writeData->stream,
                                                   texture, size))
            goto fail;
        if (!_rwPluginRegistryWriteDataChunks(&textureTKList,
                                              writeData->stream,
                                              texture))
            goto fail;
    }
    return texture;
fail:
    writeData->success = 0;
    return nullptr;
}

const RwTexDictionary* RwTexDictionaryStreamWrite(
    const RwTexDictionary* dict, RwStream* stream) {
    SizeData sizeData = {0x10, 0, 1};
    RwTexDictionaryForAllTextures(dict, addNativeTextureSize,
                                  &sizeData);
    if (!sizeData.success)
        return nullptr;
    int32 size = sizeData.size +
                 _rwPluginRegistryGetSize(&texDictTKList, dict) + 0xC;
    if (!size)
        return nullptr;
    if (!WriteChunkHeader(stream, 0x16, size))
        return nullptr;
    if (!WriteChunkHeader(stream, 1, 4))
        return nullptr;
    // Original counts into a uint16 slot through the int32
    // increment in countTexturesInDictionary and writes 4 bytes;
    // the upper bytes there are stack residue (see header note).
    uint32 numTextures = 0;
    RwTexDictionaryForAllTextures(dict, countTexturesInDictionary,
                                  &numTextures);
    RwMemLittleEndian32(&numTextures, 4);
    if (!RwStreamWrite(stream, &numTextures, 4))
        return nullptr;
    WriteData writeData = {stream, 1, 0};
    RwTexDictionaryForAllTextures(dict, writeNativeTexture,
                                  &writeData);
    if (!_rwPluginRegistryWriteDataChunks(&texDictTKList, stream,
                                          dict))
        return nullptr;
    return writeData.success ? dict : nullptr;
}

static RwTexture* destroyTexture(RwTexture* texture, void* /*data*/) {
    RwTextureDestroy(texture);
    return texture;
}

RwTexDictionary* RwTexDictionaryStreamRead(RwStream* stream) {
    uint32 length, version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (VersionTooNew(version)) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    uint32 numTextures = 0;
    if (RwStreamRead(stream, &numTextures, length) != length)
        return nullptr;
    RwMemNative32(&numTextures, 4);
    RwTexDictionary* dict = RwTexDictionaryCreate();
    if (!dict)
        return nullptr;

    uint16 remaining = static_cast<uint16>(numTextures);
    for (;;) {
        uint16 count = remaining;
        remaining = static_cast<uint16>(remaining - 1);
        if (!count)
            break;
        if (!RwStreamFindChunk(stream, 0x15, &length, &version))
            goto destroy;
        if (VersionTooNew(version)) {
            RwTexDictionaryForAllTextures(dict, destroyTexture,
                                          nullptr);
            RwTexDictionaryDestroy(dict);
            SetError(_rwerror(0x80000004));
            return nullptr;
        }
        RwTexture* texture;
        if (!EngineFn<NativeTextureReadFn>(0x150)(stream, &texture,
                                                  length))
            goto destroy;
        if (!texture)
            goto destroy;
        if (!_rwPluginRegistryReadDataChunks(&textureTKList, stream,
                                             texture))
            goto destroy; // texture never added, leaks (quirk)
        RwTexDictionaryAddTexture(dict, texture);
    }
    if (_rwPluginRegistryReadDataChunks(&texDictTKList, stream, dict))
        return dict;
destroy:
    RwTexDictionaryForAllTextures(dict, destroyTexture, nullptr);
    RwTexDictionaryDestroy(dict);
    return nullptr;
}

// ---- texture chunk info -------------------------------------------
rpTextureChunkInfo* _rwTextureChunkInfoRead(RwStream* stream,
                                            rpTextureChunkInfo* info,
                                            int32* size) {
    uint32 length;
    if (!RwStreamFindChunk(stream, 1, &length, nullptr))
        return nullptr;
    uint32 filter = 0;
    if (RwStreamRead(stream, &filter, 4) != 4)
        return nullptr;
    *size = static_cast<int32>(length) + 0xC;
    RwStreamSkip(stream, length - 4);
    RwMemNative32(&filter, 4);
    info->filterMode = static_cast<int32>(filter & 0xFF);
    info->addressingU = static_cast<int32>((filter >> 8) & 0xF);
    info->addressingV = static_cast<int32>((filter >> 12) & 0xF);
    return info;
}
