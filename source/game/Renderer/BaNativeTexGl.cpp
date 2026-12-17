#include "BaNativeTexGl.h"

#include <cstdlib> // free (PLT, TERAMATI)

// BaNativeTexGl.cpp — see BaNativeTexGl.h. All constants,
// call order and offsets TERAMATI from the disassembly /
// DWARF / PLT+GOT relocations.

// Externals (other TUs; mangling TERAMATI from the PLT
// relocations). RwStreamWrite: same signature as
// RwStreamFree.h (that header conflicts with TexCreate.h).
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length); // 0x280A84
RwBool _rwOpenGLNativeTextureReadD3D8(void* streamIn,
                                      void* textureIn); // 0x243444
RwBool _rwOpenGLNativeTextureReadXBOX(void* streamIn,
                                      void* textureIn); // 0x2476A0
// RwRasterGetNumLevels / RwRasterDestroy: RwRaster.h via
// TexCreate.h. RwTextureCreate / RwTextureSetName /
// RwTextureSetMaskName: RwTexture.h via TexCreate.h.
// CreateTextureData / ReadTextureDataRaster /
// _rwOpenGLNativeTextureReadD3D9 / RwStreamRead: TexCreate.h.
// RwStreamFindChunk / _rwStreamWriteVersionedChunkHeader:
// RwBinary.h. RwEngineInstance: RwTexture.h (extern "C").

// TU globals (bantexgl.cpp:192-194; .data init TERAMATI).
extern "C" {
RwPlatformID es2TextureType = rwID_ES2_UNC; // 0x852110, 13
int32 UncompressedRead = 1;                 // 0x852114
int32 ClearAfterSwap = 1;                   // 0x852118
}

// :152, 0x240000. Third argument never read. The level count
// is re-queried after every level, so a raster whose count
// changes mid-loop changes the total (quirk). Halving is an
// arithmetic shift: negative stride/height sign-extend.
RwBool _rwOpenGLNativeTextureGetSize(void* sizeOut,
                                     void* textureIn,
                                     int32 /*unused*/) {
    RwRaster* raster = ((RwTexture*)textureIn)->raster;
    int32 size;
    if (!raster) {
        size = 0x6C;
    } else {
        // Stride/height are loaded before the first
        // RwRasterGetNumLevels call (TERAMATI order).
        int32 stride = raster->stride;
        int32 height = raster->height;
        if (RwRasterGetNumLevels(raster) < 1) {
            size = 0x78;
            *(int32*)sizeOut = size;
            return 1;
        }
        int32 level = 0;
        size = 0xC;
        do {
            size = stride * height + size + 4;
            stride >>= 1;
            height >>= 1;
            ++level;
        } while (level < RwRasterGetNumLevels(raster));
        size += 0x6C;
    }
    *(int32*)sizeOut = size;
    return 1;
}

// :195, 0x240094. The argument is never read (quirk): the
// current es2TextureType decides whether ClearAfterSwap is
// also cleared. UncompressedRead is cleared either way.
void _rwSetES2TextureType(RwPlatformID /*type*/) {
    bool isPvr = es2TextureType == rwID_ES2_PVR;
    UncompressedRead = 0;
    if (!isPvr)
        ClearAfterSwap = 0;
}

// :203, 0x2400C4.
RwPlatformID _rwGetES2TextureType() {
    return es2TextureType;
}

// :218, 0x2400D4. Third argument never read. es2TextureType
// is read twice (CreateTextureData argument, then again for
// nativeTexture.id). nativeTexture.unused[4] is never
// written, so uninitialised stack goes to the stream
// (quirk, as in the original). The streamed NativeTextureInfo
// is a copy including the allPixelData pointer value. Any
// failed write returns 0 and leaks allPixelData; only the
// full-success path frees it.
RwBool _rwOpenGLNativeTextureWrite(void* streamIn,
                                   void* textureIn,
                                   int32 /*unused*/) {
    RwStream* stream = (RwStream*)streamIn;
    RwTexture* texture = (RwTexture*)textureIn;
    NativeTextureInfo info =
        CreateTextureData(es2TextureType, texture->raster);
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, 1, (int32)info.allPixelSize + 0x78, 0x36003,
            0xFFFF))
        return 0;
    _rwOpenGLNativeTexture nativeTexture;
    nativeTexture.id = es2TextureType;
    nativeTexture.filterMode = texture->filterAddressing & 0xFF;
    nativeTexture.addressModeU =
        (texture->filterAddressing >> 8) & 0xF;
    nativeTexture.addressModeV =
        (texture->filterAddressing >> 12) & 0xF;
    if (!RwStreamWrite(stream, &nativeTexture,
                       sizeof(nativeTexture)))
        return 0;
    // Engine stringFuncs strcpy slot at RwGlobals + 0x1E0
    // (TERAMATI offset; name INFERENSI, cf. RwDevice.h).
    using RwStrcpyFn = char* (*)(char*, const char*);
    RwStrcpyFn engineStrcpy =
        *(RwStrcpyFn*)((char*)RwEngineInstance + 0x1E0);
    char names[64];
    engineStrcpy(names, texture->name);
    engineStrcpy(names + 32, texture->mask);
    if (!RwStreamWrite(stream, names, sizeof(names)))
        return 0;
    if (!RwStreamWrite(stream, &info, sizeof(info)))
        return 0;
    if (!RwStreamWrite(stream, info.allPixelData,
                       info.allPixelSize))
        return 0;
    std::free(info.allPixelData);
    return 1;
}

// :326, 0x24022C. Third argument never read. Version gate:
// ((version - 0x34000) >> 2) > 0x800 unsigned rejects, i.e.
// only 0x34000..0x36003 pass. Ids 5 (XBOX), 8 (D3D8) and 9
// (D3D9) delegate with the stream positioned just after the
// id; their result is returned verbatim. Otherwise the
// streamed filterMode/unused are read and ignored: filter
// bits are forced to 6 and only the low 4 bits of each
// address mode are applied over the created texture's
// filterAddressing high half.
RwBool _rwOpenGLNativeTextureRead(void* streamIn,
                                  void* textureOut,
                                  int32 /*unused*/) {
    RwStream* stream = (RwStream*)streamIn;
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return 0;
    if (((version - 0x34000) >> 2) > 0x800)
        return 0;
    _rwOpenGLNativeTexture nativeTexture;
    if (RwStreamRead(stream, &nativeTexture.id,
                     sizeof(nativeTexture.id)) !=
        sizeof(nativeTexture.id))
        return 0;
    switch (nativeTexture.id) {
    case rwID_XBOX: // 5
        return _rwOpenGLNativeTextureReadXBOX(streamIn,
                                              textureOut);
    case rwID_PCD3D9: // 9
        return _rwOpenGLNativeTextureReadD3D9(streamIn,
                                              textureOut);
    case rwID_PCD3D8: // 8
        return _rwOpenGLNativeTextureReadD3D8(streamIn,
                                              textureOut);
    default:
        break;
    }
    if (RwStreamRead(stream, &nativeTexture.filterMode,
                     sizeof(nativeTexture) -
                         sizeof(nativeTexture.id)) !=
        sizeof(nativeTexture) - sizeof(nativeTexture.id))
        return 0;
    char names[64];
    if (RwStreamRead(stream, names, sizeof(names)) !=
        sizeof(names))
        return 0;
    RwRaster* raster =
        ReadTextureDataRaster((uint32)nativeTexture.id, stream,
                              0);
    if (!raster)
        return 0;
    RwTexture* texture = RwTextureCreate(raster);
    if (!texture) {
        RwRasterDestroy(raster);
        return 0;
    }
    texture->filterAddressing =
        (texture->filterAddressing & 0xFFFF0000) |
        ((nativeTexture.addressModeU & 0xF) << 8) |
        ((nativeTexture.addressModeV & 0xF) << 12) | 6;
    RwTextureSetName(texture, names);
    RwTextureSetMaskName(texture, names + 32);
    *(RwTexture**)textureOut = texture;
    return 1;
}
