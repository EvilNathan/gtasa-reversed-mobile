// RpMatFX plugin — from arm64 disassembly at
// 0x259788..0x25B790 of the locked target (see RpMatFx.h).
// Status: reversed, NOT verified on device.
//
// The static plugin callbacks below keep their original
// internal linkage, so their mangled names match the _ZL*
// symbols in the binary. Helpers in the anonymous namespace
// were inlined in the original (slot selection, texture
// ref/destroy/store, the alternating-character name merge).

#include "RpMatFx.h"
#include "Sprite2d.h" // canonical RwTexture/RwRaster layouts

#include <cstring>

// ---- globals (TERAMATI addresses in RpMatFx.h) --------------

RwMatFXInfo MatFXInfo;          // 0x894748
int32 MatFXMaterialDataOffset;  // 0x894740
static int32 MatFXAtomicDataOffset;      // 0x894758
static int32 MatFXWorldSectorDataOffset; // 0x89475C
static RwFreeList _rpMatFXMaterialDataFreeList; // 0x894760
static int32 _rpMatFXMaterialDataFreeListBlockSize = 128;   // 0x8521DC
static int32 _rpMatFXMaterialDataFreeListPreallocBlocks = 1; // 0x8521E0

// ---- externals (other RW files, not reversed here) ----------

extern void* RwEngineInstance asm("RwEngineInstance"); // 0x89A358

RwStream* RwStreamWriteInt32(RwStream*, const int32*, uint32);
RwStream* RwStreamReadInt32(RwStream*, int32*, uint32);
RwStream* RwStreamWriteReal(RwStream*, const float*, uint32);
RwStream* RwStreamReadReal(RwStream*, float*, uint32);
RwBool RwStreamFindChunk(RwStream*, uint32, uint32*, uint32*);
void RwErrorGet(RwError*);
void RwErrorSet(RwError*);
const RwTexture* RwTextureStreamWrite(const RwTexture*, RwStream*);
RwTexture* RwTextureStreamRead(RwStream*);
int32 RwTextureStreamGetSize(const RwTexture*);
RwBool RwTextureDestroy(RwTexture*);
RwTexture* RwTextureCreate(RwRaster*);
RwTexture* RwTextureSetName(RwTexture*, const char*);
RwRaster* RwRasterCreate(int32, int32, int32, int32);
RwRaster* RwRasterSetFromImage(RwRaster*, RwImage*);
RwImage* RwImageCreate(int32, int32, int32);
RwImage* RwImageAllocatePixels(RwImage*);
RwImage* RwImageSetFromRaster(RwImage*, RwRaster*);
RwImage* RwImageResample(RwImage*, const RwImage*);
RwBool RwImageDestroy(RwImage*);
RwImage* RwImageMakeMask(RwImage*);
RwImage* RwImageApplyMask(RwImage*, const RwImage*);
RwBool RwImageFindRasterFormat(RwImage*, int32, int32*, int32*,
                               int32*, int32*);
RwTexDictionary* RwTexDictionaryGetCurrent();
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary*,
                                           const char*);
RwTexture* RwTexDictionaryAddTexture(RwTexDictionary*, RwTexture*);
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32, int32,
                                                int32, int32,
                                                RwFreeList*);
RwBool RwFreeListDestroy(RwFreeList*);
int32 RwEngineRegisterPlugin(int32, uint32,
                             void* (*)(void*, int32, int32),
                             void* (*)(void*, int32, int32));
int32 RpMaterialRegisterPlugin(
    int32, uint32, void* (*)(void*, int32, int32),
    void* (*)(void*, int32, int32),
    void* (*)(void*, const void*, int32, int32));
int32 RpMaterialRegisterPluginStream(
    uint32, RwStream* (*)(RwStream*, int32, void*, int32, int32),
    RwStream* (*)(RwStream*, int32, const void*, int32, int32),
    int32 (*)(const void*, int32, int32));
int32 RpAtomicRegisterPlugin(
    int32, uint32, void* (*)(void*, int32, int32),
    void* (*)(void*, int32, int32),
    void* (*)(void*, const void*, int32, int32));
int32 RpAtomicRegisterPluginStream(
    uint32, RwStream* (*)(RwStream*, int32, void*, int32, int32),
    RwStream* (*)(RwStream*, int32, const void*, int32, int32),
    int32 (*)(const void*, int32, int32));
int32 RpWorldSectorRegisterPlugin(
    int32, uint32, void* (*)(void*, int32, int32),
    void* (*)(void*, int32, int32),
    void* (*)(void*, const void*, int32, int32));
int32 RpWorldSectorRegisterPluginStream(
    uint32, RwStream* (*)(RwStream*, int32, void*, int32, int32),
    RwStream* (*)(RwStream*, int32, const void*, int32, int32),
    int32 (*)(const void*, int32, int32));
// effectPipesMBR.cpp externals (not this file):
RwBool _rpMatFXPipelinesCreate();
void _rpMatFXPipelinesDestroy();
RpAtomic* _rpMatFXPipelineAtomicSetup(RpAtomic*);
RpWorldSector* _rpMatFXPipelineWorldSectorSetup(RpWorldSector*);
RwTexture* _rpMatFXSetupBumpMapTexture(const RwTexture*,
                                       const RwTexture*);
void _rpMatFXSetupDualRenderState(MatFXDualData*, RwRenderState);

namespace {

// Plugin data accessors (inlined in the original).
rpMatFXMaterialData*& Data(RpMaterial* material) {
    return *reinterpret_cast<rpMatFXMaterialData**>(
        reinterpret_cast<char*>(material) +
        MatFXMaterialDataOffset);
}
rpMatFXMaterialData* Data(const RpMaterial* material) {
    return *reinterpret_cast<rpMatFXMaterialData* const*>(
        reinterpret_cast<const char*>(material) +
        MatFXMaterialDataOffset);
}
int32& AtomicData(RpAtomic* atomic) {
    return *reinterpret_cast<int32*>(
        reinterpret_cast<char*>(atomic) + MatFXAtomicDataOffset);
}
int32& WorldSectorData(RpWorldSector* worldSector) {
    return *reinterpret_cast<int32*>(
        reinterpret_cast<char*>(worldSector) +
        MatFXWorldSectorDataOffset);
}
// RpMaterial.texture at +0x00 (CarFXRenderer.h layout).
RwTexture* MaterialTexture(const RpMaterial* material) {
    return *reinterpret_cast<RwTexture* const*>(material);
}

// "Fast" slot: slot 1 whenever slot 0 is not the type, even
// if slot 1 is not either (quirk, TERAMATI).
MatFXEffectData* SlotFast(rpMatFXMaterialData* data,
                          RpMatFXMaterialFlags type) {
    return &data->data[data->data[0].flag != type ? 1 : 0];
}
// "Checked" slot: nullptr when neither slot has the type;
// callers dereference it anyway (quirk, TERAMATI).
MatFXEffectData* SlotChecked(rpMatFXMaterialData* data,
                             RpMatFXMaterialFlags type) {
    if (data->data[0].flag == type)
        return &data->data[0];
    if (data->data[1].flag == type)
        return &data->data[1];
    return nullptr;
}

// Material-data block alloc/free through the engine memory
// function table at RwEngineInstance+0x268/+0x270 (TERAMATI;
// the RW names freeListAlloc/freeListFree are INFERENSI).
rpMatFXMaterialData* AllocData() {
    using Fn = void* (*)(RwFreeList*);
    Fn fn = *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + 0x268);
    return static_cast<rpMatFXMaterialData*>(
        fn(MatFXInfo.MaterialData));
}
void FreeData(rpMatFXMaterialData* data) {
    using Fn = void (*)(RwFreeList*, void*);
    Fn fn = *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + 0x270);
    fn(MatFXInfo.MaterialData, data);
}

// Ensure the material has a zeroed data block; nullptr on
// alloc failure (the material is left without data).
rpMatFXMaterialData* EnsureData(RpMaterial* material) {
    rpMatFXMaterialData* data = Data(material);
    if (!data) {
        data = AllocData();
        if (!data)
            return nullptr;
        std::memset(data, 0, sizeof(*data));
        Data(material) = data;
    }
    return data;
}

// Texture store with refcounting (inlined in the original):
// ref++ the new texture first, destroy the old, store, then
// the caller destroys the new one again where the original
// does (net refcount unchanged for stream/copy paths).
void StoreTexture(RwTexture*& slot, RwTexture* texture) {
    texture->refCount++;
    if (slot) {
        RwTextureDestroy(slot);
        slot = nullptr;
    }
    slot = texture;
}

// Alternating-character name merge (inlined in the original,
// TERAMATI): copies a[0], b[0], a[1], b[1], ... up to 30
// chars into a zeroed 32-byte buffer. When a is null both
// pointers walk b's name, doubling every character (quirk).
void MergeNames(const RwTexture* a, const RwTexture* b,
                char (&name)[32]) {
    std::memset(name, 0, sizeof(name));
    const char* p1 = a ? a->name : b->name;
    const char* p2 = b->name;
    char* out = name;
    int32 i = 0;
    for (;;) {
        if (*p1) {
            *out++ = *p1++;
            i++;
            if (!*p2) {
                if (i < 30)
                    continue;
                break;
            }
        } else if (!*p2) {
            break;
        }
        *out++ = *p2++;
        i++;
        if (i >= 30)
            break;
    }
    *out = '\0';
}

} // namespace

// ---- free-list params / texture stream helpers --------------

void RpMatFXMaterialDataSetFreeListCreateParams(
    int32 blockSize, int32 numBlocksToPrealloc) {
    _rpMatFXMaterialDataFreeListBlockSize = blockSize;
    _rpMatFXMaterialDataFreeListPreallocBlocks =
        numBlocksToPrealloc;
}

RwStream* _rpMatFXStreamWriteTexture(RwStream* stream,
                                     const RwTexture* texture) {
    int32 hasTexture = texture != nullptr;
    if (!RwStreamWriteInt32(stream, &hasTexture, 4))
        return nullptr;
    if (hasTexture &&
        !RwTextureStreamWrite(texture, stream))
        return nullptr;
    return stream;
}

RwStream* _rpMatFXStreamReadTexture(RwStream* stream,
                                    RwTexture** texture) {
    int32 hasTexture;
    if (!RwStreamReadInt32(stream, &hasTexture, 4))
        return nullptr;
    if (!hasTexture) {
        *texture = nullptr;
        return stream;
    }
    // Chunk 6 = rwID_TEXTURE (INFERENSI name, value TERAMATI).
    if (!RwStreamFindChunk(stream, 6, nullptr, nullptr))
        return nullptr;
    RwError error;
    RwErrorGet(&error);
    *texture = RwTextureStreamRead(stream);
    if (!*texture) {
        // Quirk (TERAMATI): the saved error is overwritten by
        // a fresh RwErrorGet, so RwErrorSet below re-sets the
        // current error; codes 0x80000000 and 22 are forgiven
        // and the stream is returned as success.
        RwErrorGet(&error);
        if (error.errorCode == static_cast<int32>(0x80000000u) ||
            error.errorCode == 22)
            return stream;
        RwErrorSet(&error);
        return nullptr;
    }
    return stream;
}

int32 _rpMatFXStreamSizeTexture(const RwTexture* texture) {
    if (texture)
        return RwTextureStreamGetSize(texture) + 16;
    return 4;
}

// Masked copy of baseTexture (white when null) under
// maskTexture's alpha. No null checks on any create call
// (quirk, TERAMATI).
RwTexture* _rpMatFXTextureMaskCreate(const RwTexture* baseTexture,
                                     const RwTexture* maskTexture) {
    RwRaster* maskRaster = maskTexture->raster;
    int32 maskWidth = maskRaster->width;
    int32 maskHeight = maskRaster->height;
    RwImage* maskImage = RwImageCreate(maskWidth, maskHeight, 32);
    RwImageAllocatePixels(maskImage);
    RwImageSetFromRaster(maskImage, maskRaster);

    RwRaster* baseRaster = nullptr;
    int32 width, height;
    RwImage* image;
    if (baseTexture) {
        baseRaster = baseTexture->raster;
        width = baseRaster->width;
        height = baseRaster->height;
        image = RwImageCreate(width, height, 32);
        RwImageAllocatePixels(image);
        RwImageSetFromRaster(image, baseRaster);
    } else {
        width = maskWidth;
        height = maskHeight;
        image = RwImageCreate(width, height, 32);
        RwImageAllocatePixels(image);
        for (int32 y = 0; y < height; y++)
            for (int32 x = 0; x < width; x++)
                *reinterpret_cast<int32*>(
                    image->cpPixels + y * image->stride +
                    x * 4) = -1;
    }

    if (width != maskWidth || height != maskHeight) {
        RwImage* resampled = RwImageCreate(width, height, 32);
        RwImageAllocatePixels(resampled);
        RwImageResample(resampled, maskImage);
        RwImageDestroy(maskImage);
        maskImage = resampled;
    }

    RwImageMakeMask(maskImage);
    RwImageApplyMask(image, maskImage);

    int32 rasterWidth, rasterHeight, rasterDepth, rasterFormat;
    RwImageFindRasterFormat(image, 4, &rasterWidth, &rasterHeight,
                            &rasterDepth, &rasterFormat);
    // Keep the 0x9000 format bits of the source raster
    // (base, else mask) cFormat (byte at RwRaster+0x2E).
    const RwRaster* formatRaster =
        baseTexture ? baseRaster : maskRaster;
    rasterFormat |=
        0x9000 &
        (reinterpret_cast<const uint8*>(formatRaster)[0x2E] << 8);
    RwRaster* raster = RwRasterCreate(rasterWidth, rasterHeight,
                                      rasterDepth, rasterFormat);
    RwRasterSetFromImage(raster, image);
    RwTexture* texture = RwTextureCreate(raster);

    // Addressing nibbles survive only when U == V (quirk);
    // filter low byte and the high halfword are kept.
    uint32 filter = (baseTexture ? baseTexture : maskTexture)
                        ->filterAddressing;
    uint32 addressingU = (filter >> 8) & 0xF;
    uint32 addressingV = (filter >> 12) & 0xF;
    uint32 addressing = addressingU == addressingV
                            ? addressingV
                            : 0;
    texture->filterAddressing =
        (texture->filterAddressing & 0xFFFF0000u) |
        (addressing << 8) | (addressing << 12) |
        (filter & 0xFFu);

    RwImageDestroy(image);
    RwImageDestroy(maskImage);

    char name[32];
    MergeNames(baseTexture, maskTexture, name);
    RwTextureSetName(texture, name);
    return texture;
}

// ---- plugin attach / open / close ---------------------------

static void* MatFXOpen(void* instance, int32, int32);
static void* MatFXClose(void* instance, int32, int32);
static void* MatFXMaterialConstructor(void*, int32, int32);
static void* MatFXMaterialDestructor(void*, int32, int32);
static void* MatFXMaterialCopy(void*, const void*, int32, int32);
static RwStream* MatFXMaterialStreamRead(RwStream*, int32, void*,
                                         int32, int32);
static RwStream* MatFXMaterialStreamWrite(RwStream*, int32,
                                          const void*, int32,
                                          int32);
static int32 MatFXMaterialStreamGetSize(const void*, int32,
                                        int32);
static void* MatFXAtomicConstructor(void*, int32, int32);
static void* MatFXAtomicDestructor(void*, int32, int32);
static void* MatFXAtomicCopy(void*, const void*, int32, int32);
static RwStream* MatFXAtomicStreamRead(RwStream*, int32, void*,
                                       int32, int32);
static RwStream* MatFXAtomicStreamWrite(RwStream*, int32,
                                        const void*, int32,
                                        int32);
static int32 MatFXAtomicStreamGetSize(const void*, int32, int32);
static void* MatFXWorldSectorConstructor(void*, int32, int32);
static void* MatFXWorldSectorDestructor(void*, int32, int32);
static void* MatFXWorldSectorCopy(void*, const void*, int32,
                                  int32);
static RwStream* MatFXWorldSectorStreamRead(RwStream*, int32,
                                            void*, int32, int32);
static RwStream* MatFXWorldSectorStreamWrite(RwStream*, int32,
                                             const void*, int32,
                                             int32);
static int32 MatFXWorldSectorStreamGetSize(const void*, int32,
                                           int32);
static void MatFXMaterialDataClean(rpMatFXMaterialData* data);

// Plugin ID 0x120 everywhere (TERAMATI); each registration
// failure returns 0 immediately, offsets already stored stay.
RwBool RpMatFXPluginAttach() {
    int32 offset = RwEngineRegisterPlugin(0, 0x120, MatFXOpen,
                                          MatFXClose);
    if (offset < 0)
        return 0;
    offset = RpMaterialRegisterPlugin(
        8, 0x120, MatFXMaterialConstructor,
        MatFXMaterialDestructor, MatFXMaterialCopy);
    MatFXMaterialDataOffset = offset;
    if (offset < 0)
        return 0;
    offset = RpMaterialRegisterPluginStream(
        0x120, MatFXMaterialStreamRead, MatFXMaterialStreamWrite,
        MatFXMaterialStreamGetSize);
    if (offset < 0)
        return 0;
    offset = RpAtomicRegisterPlugin(4, 0x120,
                                    MatFXAtomicConstructor,
                                    MatFXAtomicDestructor,
                                    MatFXAtomicCopy);
    MatFXAtomicDataOffset = offset;
    if (offset < 0)
        return 0;
    offset = RpAtomicRegisterPluginStream(
        0x120, MatFXAtomicStreamRead, MatFXAtomicStreamWrite,
        MatFXAtomicStreamGetSize);
    if (offset < 0)
        return 0;
    offset = RpWorldSectorRegisterPlugin(
        4, 0x120, MatFXWorldSectorConstructor,
        MatFXWorldSectorDestructor, MatFXWorldSectorCopy);
    MatFXWorldSectorDataOffset = offset;
    if (offset < 0)
        return 0;
    offset = RpWorldSectorRegisterPluginStream(
        0x120, MatFXWorldSectorStreamRead,
        MatFXWorldSectorStreamWrite,
        MatFXWorldSectorStreamGetSize);
    return offset >= 0;
}

static void* MatFXOpen(void* instance, int32, int32) {
    if (MatFXInfo.numInstances) {
        MatFXInfo.numInstances++;
        return instance;
    }
    MatFXInfo.MaterialData = RwFreeListCreateAndPreallocateSpace(
        sizeof(rpMatFXMaterialData),
        _rpMatFXMaterialDataFreeListBlockSize, 4,
        _rpMatFXMaterialDataFreeListPreallocBlocks,
        &_rpMatFXMaterialDataFreeList);
    if (!MatFXInfo.MaterialData)
        return nullptr;
    if (!_rpMatFXPipelinesCreate())
        return nullptr; // free list kept, count stays 0
    MatFXInfo.numInstances++;
    return instance;
}

static void* MatFXClose(void* instance, int32, int32) {
    MatFXInfo.numInstances--;
    if (!MatFXInfo.numInstances)
        _rpMatFXPipelinesDestroy();
    // Quirk (TERAMATI): the free list is destroyed on every
    // close, not only when the count reaches zero.
    if (MatFXInfo.MaterialData) {
        RwFreeListDestroy(MatFXInfo.MaterialData);
        MatFXInfo.MaterialData = nullptr;
    }
    return instance;
}

// ---- material plugin callbacks ------------------------------

static void* MatFXMaterialConstructor(void* material, int32,
                                      int32) {
    Data(static_cast<RpMaterial*>(material)) = nullptr;
    return material;
}

static void* MatFXMaterialDestructor(void* material, int32,
                                     int32) {
    rpMatFXMaterialData* data =
        Data(static_cast<RpMaterial*>(material));
    if (data) {
        MatFXMaterialDataClean(data);
        FreeData(data);
        Data(static_cast<RpMaterial*>(material)) = nullptr;
    }
    return material;
}

// Copies each source slot by its flag. Old destination
// textures are only destroyed on the env/dual paths; bump
// textures are overwritten (leak quirk) and invBumpWidth is
// not copied (TERAMATI).
static void* MatFXMaterialCopy(void* dst, const void* src,
                               int32, int32) {
    rpMatFXMaterialData* srcData =
        Data(static_cast<const RpMaterial*>(src));
    if (!srcData)
        return nullptr;
    RpMaterial* dstMaterial = static_cast<RpMaterial*>(dst);
    rpMatFXMaterialData* dstData = EnsureData(dstMaterial);
    if (!dstData)
        return nullptr;
    RpMatFXMaterialSetEffects(dstMaterial, srcData->flags);

    for (int32 i = 0; i < 2; i++) {
        switch (srcData->data[i].flag) {
        case rpMATFXEFFECTBUMPMAP: {
            MatFXBumpMapData& s =
                SlotFast(srcData, rpMATFXEFFECTBUMPMAP)
                    ->data.bump;
            MatFXBumpMapData& d =
                SlotFast(dstData, rpMATFXEFFECTBUMPMAP)
                    ->data.bump;
            d.frame = s.frame;
            d.coef = s.coef;
            MatFXBumpMapData& ds = dstData->data[i].data.bump;
            MatFXBumpMapData& ss = srcData->data[i].data.bump;
            ds.texture = ss.texture;
            ds.bumpTexture = ss.bumpTexture;
            if (ds.texture)
                ds.texture->refCount++;
            if (ds.bumpTexture)
                ds.bumpTexture->refCount++;
            break;
        }
        case rpMATFXEFFECTENVMAP: {
            MatFXEnvMapData& s =
                SlotFast(srcData, rpMATFXEFFECTENVMAP)->data.env;
            RwFrame* frame = s.frame;
            RwTexture* texture = s.texture;
            float coef = s.coef;
            RwBool useFrameBufferAlpha = s.useFrameBufferAlpha;
            if (texture) {
                MatFXEnvMapData& d =
                    SlotChecked(dstData, rpMATFXEFFECTENVMAP)
                        ->data.env;
                StoreTexture(d.texture, texture);
            }
            MatFXEnvMapData& d =
                SlotFast(dstData, rpMATFXEFFECTENVMAP)->data.env;
            d.frame = frame;
            d.useFrameBufferAlpha = useFrameBufferAlpha;
            d.coef = coef;
            break;
        }
        case rpMATFXEFFECTDUAL: {
            MatFXDualData& s =
                SlotFast(srcData, rpMATFXEFFECTDUAL)->data.dual;
            RwTexture* texture = s.texture;
            RwBlendFunction srcBlend = s.srcBlendMode;
            RwBlendFunction dstBlend = s.dstBlendMode;
            if (texture) {
                MatFXDualData& d =
                    SlotChecked(dstData, rpMATFXEFFECTDUAL)
                        ->data.dual;
                StoreTexture(d.texture, texture);
                _rpMatFXSetupDualRenderState(
                    &d, rwRENDERSTATETEXTUREADDRESS);
                _rpMatFXSetupDualRenderState(
                    &d, rwRENDERSTATETEXTURERASTER);
            }
            MatFXDualData& d =
                SlotFast(dstData, rpMATFXEFFECTDUAL)->data.dual;
            d.srcBlendMode = srcBlend;
            d.dstBlendMode = dstBlend;
            _rpMatFXSetupDualRenderState(&d,
                                         rwRENDERSTATESRCBLEND);
            _rpMatFXSetupDualRenderState(&d,
                                         rwRENDERSTATEDESTBLEND);
            break;
        }
        case rpMATFXEFFECTUVTRANSFORM: {
            MatFXUVAnimData& s =
                SlotFast(srcData, rpMATFXEFFECTUVTRANSFORM)
                    ->data.uv;
            MatFXUVAnimData& d =
                SlotFast(dstData, rpMATFXEFFECTUVTRANSFORM)
                    ->data.uv;
            d.baseTransform = s.baseTransform;
            d.dualTransform = s.dualTransform;
            break;
        }
        default:
            break;
        }
    }
    return dst;
}

static RwStream* MatFXMaterialStreamRead(RwStream* stream,
                                         int32, void* material,
                                         int32, int32) {
    RpMaterial* mat = static_cast<RpMaterial*>(material);
    rpMatFXMaterialData* data = EnsureData(mat);
    if (!data)
        return nullptr;
    int32 flags;
    if (!RwStreamReadInt32(stream, &flags, 4))
        return nullptr;
    RpMatFXMaterialSetEffects(
        mat, static_cast<RpMatFXMaterialFlags>(flags));

    for (int32 i = 0; i < 2; i++) {
        int32 type;
        if (!RwStreamReadInt32(stream, &type, 4))
            return nullptr;
        switch (type) {
        case rpMATFXEFFECTBUMPMAP: {
            float coefficient;
            RwTexture* texture = nullptr;
            RwTexture* bumpTexture = nullptr;
            if (!RwStreamReadReal(stream, &coefficient, 4))
                return nullptr;
            if (!_rpMatFXStreamReadTexture(stream, &texture))
                return nullptr;
            if (!_rpMatFXStreamReadTexture(stream,
                                           &bumpTexture)) {
                if (texture)
                    RwTextureDestroy(texture);
                return nullptr;
            }
            if (texture) {
                // Direct store, no refcount change and old
                // textures are not destroyed (TERAMATI).
                MatFXBumpMapData& bump = data->data[i].data.bump;
                bump.texture = texture;
                bump.bumpTexture = bumpTexture;
                bump.invBumpWidth =
                    1.0f / static_cast<float>(
                               texture->raster->width);
            } else if (bumpTexture) {
                RpMatFXMaterialSetBumpMapTexture(mat,
                                                 bumpTexture);
                RwTextureDestroy(bumpTexture);
            } else {
                MatFXBumpMapData& bump = data->data[i].data.bump;
                bump.texture = nullptr;
                bump.bumpTexture = nullptr;
            }
            SlotFast(data, rpMATFXEFFECTBUMPMAP)->data.bump.coef =
                -coefficient;
            break;
        }
        case rpMATFXEFFECTENVMAP: {
            float coefficient;
            int32 useFrameBufferAlpha;
            RwTexture* texture = nullptr;
            if (!RwStreamReadReal(stream, &coefficient, 4))
                return nullptr;
            if (!RwStreamReadInt32(stream,
                                   &useFrameBufferAlpha, 4))
                return nullptr;
            if (!_rpMatFXStreamReadTexture(stream, &texture))
                return nullptr;
            if (texture) {
                MatFXEnvMapData& env =
                    SlotChecked(data, rpMATFXEFFECTENVMAP)
                        ->data.env;
                StoreTexture(env.texture, texture);
                RwTextureDestroy(texture);
            }
            MatFXEnvMapData& env =
                SlotFast(data, rpMATFXEFFECTENVMAP)->data.env;
            env.coef = coefficient;
            env.useFrameBufferAlpha = useFrameBufferAlpha;
            break;
        }
        case rpMATFXEFFECTDUAL: {
            int32 blendModes[2];
            RwTexture* texture = nullptr;
            if (!RwStreamReadInt32(stream, blendModes, 8))
                return nullptr;
            if (!_rpMatFXStreamReadTexture(stream, &texture))
                return nullptr;
            if (texture) {
                MatFXDualData& dual =
                    SlotChecked(data, rpMATFXEFFECTDUAL)
                        ->data.dual;
                StoreTexture(dual.texture, texture);
                _rpMatFXSetupDualRenderState(
                    &dual, rwRENDERSTATETEXTUREADDRESS);
                _rpMatFXSetupDualRenderState(
                    &dual, rwRENDERSTATETEXTURERASTER);
                RwTextureDestroy(texture);
            }
            MatFXDualData& dual =
                SlotFast(data, rpMATFXEFFECTDUAL)->data.dual;
            dual.srcBlendMode =
                static_cast<RwBlendFunction>(blendModes[0]);
            dual.dstBlendMode =
                static_cast<RwBlendFunction>(blendModes[1]);
            _rpMatFXSetupDualRenderState(&dual,
                                         rwRENDERSTATESRCBLEND);
            _rpMatFXSetupDualRenderState(&dual,
                                         rwRENDERSTATEDESTBLEND);
            break;
        }
        default:
            break;
        }
    }
    return stream;
}

static RwStream* MatFXMaterialStreamWrite(RwStream* stream,
                                          int32,
                                          const void* material,
                                          int32, int32) {
    // No null-data check (quirk, TERAMATI).
    rpMatFXMaterialData* data =
        Data(static_cast<const RpMaterial*>(material));
    int32 flags = data->flags;
    if (!RwStreamWriteInt32(stream, &flags, 4))
        return nullptr;
    for (int32 i = 0; i < 2; i++) {
        MatFXEffectData& slot = data->data[i];
        int32 type = slot.flag;
        if (!RwStreamWriteInt32(stream, &type, 4))
            return nullptr;
        switch (type) {
        case rpMATFXEFFECTBUMPMAP: {
            float coefficient = -slot.data.bump.coef;
            if (!RwStreamWriteReal(stream, &coefficient, 4))
                return nullptr;
            if (!_rpMatFXStreamWriteTexture(
                    stream, slot.data.bump.texture))
                return nullptr;
            if (!stream) // quirk check, TERAMATI
                return nullptr;
            if (!_rpMatFXStreamWriteTexture(
                    stream, slot.data.bump.bumpTexture))
                return nullptr;
            break;
        }
        case rpMATFXEFFECTENVMAP: {
            if (!RwStreamWriteReal(stream, &slot.data.env.coef,
                                   4))
                return nullptr;
            int32 useFrameBufferAlpha =
                slot.data.env.useFrameBufferAlpha;
            if (!RwStreamWriteInt32(stream,
                                    &useFrameBufferAlpha, 4))
                return nullptr;
            if (!_rpMatFXStreamWriteTexture(
                    stream, slot.data.env.texture))
                return nullptr;
            if (!stream)
                return nullptr;
            break;
        }
        case rpMATFXEFFECTDUAL: {
            int32 srcBlendMode = slot.data.dual.srcBlendMode;
            int32 dstBlendMode = slot.data.dual.dstBlendMode;
            if (!RwStreamWriteInt32(stream, &srcBlendMode, 4))
                return nullptr;
            if (!RwStreamWriteInt32(stream, &dstBlendMode, 4))
                return nullptr;
            if (!_rpMatFXStreamWriteTexture(
                    stream, slot.data.dual.texture))
                return nullptr;
            if (!stream)
                return nullptr;
            break;
        }
        default:
            break;
        }
    }
    return stream;
}

// Slot 0 carries the flags int32 in its base size, hence the
// asymmetric per-slot constants (TERAMATI).
static int32 MatFXMaterialStreamGetSize(const void* material,
                                        int32, int32) {
    rpMatFXMaterialData* data =
        Data(static_cast<const RpMaterial*>(material));
    if (!data || !data->flags)
        return 0;
    int32 size = 0;
    for (int32 i = 0; i < 2; i++) {
        MatFXEffectData& slot = data->data[i];
        switch (slot.flag) {
        case rpMATFXEFFECTBUMPMAP:
            size += (i == 0 ? 12 : 8) +
                    _rpMatFXStreamSizeTexture(
                        slot.data.bump.texture) +
                    _rpMatFXStreamSizeTexture(
                        slot.data.bump.bumpTexture);
            break;
        case rpMATFXEFFECTENVMAP:
            size += (i == 0 ? 16 : 12) +
                    _rpMatFXStreamSizeTexture(
                        slot.data.env.texture);
            break;
        case rpMATFXEFFECTDUAL:
            size += (i == 0 ? 16 : 12) +
                    _rpMatFXStreamSizeTexture(
                        slot.data.dual.texture);
            break;
        default:
            size += i == 0 ? 8 : 4;
            break;
        }
    }
    return size;
}

// ---- atomic / world-sector plugin callbacks -----------------
// Identical shapes; only the offset global and the pipeline
// setup call differ.

static void* MatFXAtomicConstructor(void* atomic, int32, int32) {
    AtomicData(static_cast<RpAtomic*>(atomic)) = 0;
    return atomic;
}
static void* MatFXAtomicDestructor(void* atomic, int32, int32) {
    AtomicData(static_cast<RpAtomic*>(atomic)) = 0;
    return atomic;
}
static void* MatFXAtomicCopy(void* dst, const void* src, int32,
                             int32) {
    if (AtomicData(
            const_cast<RpAtomic*>(
                static_cast<const RpAtomic*>(src))))
        AtomicData(static_cast<RpAtomic*>(dst)) = 1;
    return dst;
}
static RwStream* MatFXAtomicStreamRead(RwStream* stream, int32,
                                       void* atomic, int32,
                                       int32) {
    int32 enabled;
    if (!RwStreamReadInt32(stream, &enabled, 4))
        return nullptr;
    RpAtomic* at = static_cast<RpAtomic*>(atomic);
    if (enabled && !AtomicData(at) &&
        _rpMatFXPipelineAtomicSetup(at))
        AtomicData(at) = 1;
    return stream;
}
static RwStream* MatFXAtomicStreamWrite(RwStream* stream, int32,
                                        const void* atomic,
                                        int32, int32) {
    int32 enabled = AtomicData(const_cast<RpAtomic*>(
        static_cast<const RpAtomic*>(atomic)));
    return RwStreamWriteInt32(stream, &enabled, 4);
}
static int32 MatFXAtomicStreamGetSize(const void* atomic, int32,
                                      int32) {
    return AtomicData(const_cast<RpAtomic*>(
               static_cast<const RpAtomic*>(atomic)))
               ? 4
               : 0;
}

static void* MatFXWorldSectorConstructor(void* worldSector,
                                         int32, int32) {
    WorldSectorData(static_cast<RpWorldSector*>(worldSector)) = 0;
    return worldSector;
}
static void* MatFXWorldSectorDestructor(void* worldSector,
                                        int32, int32) {
    WorldSectorData(static_cast<RpWorldSector*>(worldSector)) = 0;
    return worldSector;
}
static void* MatFXWorldSectorCopy(void* dst, const void* src,
                                  int32, int32) {
    if (WorldSectorData(const_cast<RpWorldSector*>(
            static_cast<const RpWorldSector*>(src))))
        WorldSectorData(static_cast<RpWorldSector*>(dst)) = 1;
    return dst;
}
static RwStream* MatFXWorldSectorStreamRead(RwStream* stream,
                                            int32,
                                            void* worldSector,
                                            int32, int32) {
    int32 enabled;
    if (!RwStreamReadInt32(stream, &enabled, 4))
        return nullptr;
    RpWorldSector* ws = static_cast<RpWorldSector*>(worldSector);
    if (enabled && !WorldSectorData(ws) &&
        _rpMatFXPipelineWorldSectorSetup(ws))
        WorldSectorData(ws) = 1;
    return stream;
}
static RwStream* MatFXWorldSectorStreamWrite(
    RwStream* stream, int32, const void* worldSector, int32,
    int32) {
    int32 enabled = WorldSectorData(const_cast<RpWorldSector*>(
        static_cast<const RpWorldSector*>(worldSector)));
    return RwStreamWriteInt32(stream, &enabled, 4);
}
static int32 MatFXWorldSectorStreamGetSize(const void* worldSector,
                                           int32, int32) {
    return WorldSectorData(const_cast<RpWorldSector*>(
               static_cast<const RpWorldSector*>(worldSector)))
               ? 4
               : 0;
}

// ---- enable / query ------------------------------------------

RpAtomic* RpMatFXAtomicEnableEffects(RpAtomic* atomic) {
    if (!AtomicData(atomic)) {
        if (!_rpMatFXPipelineAtomicSetup(atomic))
            return nullptr;
        AtomicData(atomic) = 1;
    }
    return atomic;
}
RwBool RpMatFXAtomicQueryEffects(RpAtomic* atomic) {
    return AtomicData(atomic);
}
RpWorldSector* RpMatFXWorldSectorEnableEffects(
    RpWorldSector* worldSector) {
    if (!WorldSectorData(worldSector)) {
        if (!_rpMatFXPipelineWorldSectorSetup(worldSector))
            return nullptr;
        WorldSectorData(worldSector) = 1;
    }
    return worldSector;
}
RwBool RpMatFXWorldSectorQueryEffects(
    RpWorldSector* worldSector) {
    return WorldSectorData(worldSector);
}

// ---- set effects / clean --------------------------------------

static void MatFXMaterialDataClean(rpMatFXMaterialData* data) {
    for (int32 i = 0; i < 2; i++) {
        MatFXEffectData& slot = data->data[i];
        switch (slot.flag) {
        case rpMATFXEFFECTBUMPMAP:
            if (slot.data.bump.texture)
                RwTextureDestroy(slot.data.bump.texture);
            if (slot.data.bump.bumpTexture)
                RwTextureDestroy(slot.data.bump.bumpTexture);
            break;
        case rpMATFXEFFECTENVMAP:
            if (slot.data.env.texture)
                RwTextureDestroy(slot.data.env.texture);
            break;
        case rpMATFXEFFECTDUAL:
            if (slot.data.dual.texture)
                RwTextureDestroy(slot.data.dual.texture);
            break;
        case rpMATFXEFFECTUVTRANSFORM:
            slot.data.uv.baseTransform = nullptr;
            slot.data.uv.dualTransform = nullptr;
            break;
        default:
            break;
        }
    }
    std::memset(data, 0, sizeof(*data));
}

RpMaterial* RpMatFXMaterialSetEffects(
    RpMaterial* material, RpMatFXMaterialFlags flags) {
    rpMatFXMaterialData* data = EnsureData(material);
    if (!data)
        return nullptr;
    // Clean only on an actual change (or to NULL); re-setting
    // the same flags keeps the slot contents (TERAMATI).
    if (!flags || (data->flags && data->flags != flags))
        MatFXMaterialDataClean(data);
    data->flags = flags;
    switch (flags) {
    case rpMATFXEFFECTBUMPMAP:
        data->data[0].flag = rpMATFXEFFECTBUMPMAP;
        break;
    case rpMATFXEFFECTENVMAP:
        data->data[0].flag = rpMATFXEFFECTENVMAP;
        break;
    case rpMATFXEFFECTBUMPENVMAP:
        data->data[0].flag = rpMATFXEFFECTBUMPMAP;
        data->data[1].flag = rpMATFXEFFECTENVMAP;
        break;
    case rpMATFXEFFECTDUAL: {
        data->data[0].flag = rpMATFXEFFECTDUAL;
        MatFXDualData& dual =
            SlotFast(data, rpMATFXEFFECTDUAL)->data.dual;
        dual.srcBlendMode = rwBLENDINVSRCALPHA;
        dual.dstBlendMode = rwBLENDSRCALPHA;
        _rpMatFXSetupDualRenderState(&dual,
                                     rwRENDERSTATESRCBLEND);
        _rpMatFXSetupDualRenderState(&dual,
                                     rwRENDERSTATEDESTBLEND);
        break;
    }
    case rpMATFXEFFECTUVTRANSFORM:
        data->data[0].flag = rpMATFXEFFECTUVTRANSFORM;
        break;
    default:
        break;
    }
    return material;
}

// ---- dual blend modes -----------------------------------------

RpMaterial* RpMatFXMaterialSetDualBlendModes(
    RpMaterial* material, RwBlendFunction srcBlendMode,
    RwBlendFunction dstBlendMode) {
    MatFXDualData& dual =
        SlotChecked(Data(material), rpMATFXEFFECTDUAL)
            ->data.dual;
    dual.srcBlendMode = srcBlendMode;
    dual.dstBlendMode = dstBlendMode;
    _rpMatFXSetupDualRenderState(&dual, rwRENDERSTATESRCBLEND);
    _rpMatFXSetupDualRenderState(&dual, rwRENDERSTATEDESTBLEND);
    return material;
}

// ---- bump map --------------------------------------------------

RpMaterial* RpMatFXMaterialSetupBumpMap(RpMaterial* material,
                                        RwTexture* texture,
                                        RwFrame* frame,
                                        float coefficient) {
    if (!RpMatFXMaterialSetBumpMapTexture(material, texture))
        return nullptr;
    SlotFast(Data(material), rpMATFXEFFECTBUMPMAP)
        ->data.bump.frame = frame;
    if (material)
        SlotFast(Data(material), rpMATFXEFFECTBUMPMAP)
            ->data.bump.coef = -coefficient;
    return material;
}

// Sets bumpTexture and (re)creates the masked base texture,
// looked up in the current tex dictionary by the merged name
// first. See RpMatFx.h for the name-merge quirk.
RpMaterial* RpMatFXMaterialSetBumpMapTexture(
    RpMaterial* material, RwTexture* texture) {
    rpMatFXMaterialData* data = Data(material);
    MatFXBumpMapData& bump =
        SlotFast(data, rpMATFXEFFECTBUMPMAP)->data.bump;
    if (bump.bumpTexture) {
        RwTextureDestroy(bump.bumpTexture);
        bump.bumpTexture = nullptr;
    }
    if (bump.texture) {
        RwTextureDestroy(bump.texture);
        bump.texture = nullptr;
        bump.invBumpWidth = 0.0f;
    }
    if (!texture) {
        bump.invBumpWidth =
            1.0f / static_cast<float>(
                       MaterialTexture(material)->raster->width);
        return material;
    }
    bump.bumpTexture = texture;
    texture->refCount++;

    RwTexture* materialTexture = MaterialTexture(material);
    int32 width = texture->raster->width;
    if (materialTexture && width)
        width = materialTexture->raster->width;
    if (!width)
        return material;

    char name[32];
    MergeNames(materialTexture, texture, name);
    RwTexDictionary* dictionary = RwTexDictionaryGetCurrent();
    bump.texture = nullptr;
    if (dictionary) {
        bump.texture =
            RwTexDictionaryFindNamedTexture(dictionary, name);
        if (bump.texture)
            bump.texture->refCount++;
    }
    if (!bump.texture) {
        bump.texture =
            _rpMatFXSetupBumpMapTexture(materialTexture, texture);
        if (!bump.texture)
            return nullptr;
        if (dictionary)
            RwTexDictionaryAddTexture(dictionary, bump.texture);
    }
    bump.invBumpWidth =
        1.0f / static_cast<float>(bump.texture->raster->width);
    return material;
}

RpMaterial* RpMatFXMaterialSetBumpMapFrame(RpMaterial* material,
                                           RwFrame* frame) {
    SlotFast(Data(material), rpMATFXEFFECTBUMPMAP)
        ->data.bump.frame = frame;
    return material;
}

RpMaterial* RpMatFXMaterialSetBumpMapCoefficient(
    RpMaterial* material, float coefficient) {
    SlotFast(Data(material), rpMATFXEFFECTBUMPMAP)
        ->data.bump.coef = -coefficient;
    return material;
}

// ---- env map ---------------------------------------------------

RpMaterial* RpMatFXMaterialSetupEnvMap(
    RpMaterial* material, RwTexture* texture, RwFrame* frame,
    RwBool useFrameBufferAlpha, float coefficient) {
    // Texture arg is refcounted before any null check (quirk).
    MatFXEnvMapData& env =
        SlotChecked(Data(material), rpMATFXEFFECTENVMAP)
            ->data.env;
    StoreTexture(env.texture, texture);
    SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.frame = frame;
    SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.useFrameBufferAlpha = useFrameBufferAlpha;
    SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.coef = coefficient;
    return material;
}

RpMaterial* RpMatFXMaterialSetEnvMapTexture(RpMaterial* material,
                                            RwTexture* texture) {
    MatFXEnvMapData& env =
        SlotChecked(Data(material), rpMATFXEFFECTENVMAP)
            ->data.env;
    StoreTexture(env.texture, texture);
    return material;
}

RpMaterial* RpMatFXMaterialSetEnvMapFrame(RpMaterial* material,
                                          RwFrame* frame) {
    SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.frame = frame;
    return material;
}

RpMaterial* RpMatFXMaterialSetEnvMapFrameBufferAlpha(
    RpMaterial* material, RwBool useFrameBufferAlpha) {
    SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.useFrameBufferAlpha = useFrameBufferAlpha;
    return material;
}

RpMaterial* RpMatFXMaterialSetEnvMapCoefficient(
    RpMaterial* material, float coefficient) {
    SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.coef = coefficient;
    return material;
}

// ---- dual texture ----------------------------------------------

RpMaterial* RpMatFXMaterialSetupDualTexture(
    RpMaterial* material, RwTexture* texture,
    RwBlendFunction srcBlendMode, RwBlendFunction dstBlendMode) {
    MatFXDualData& dual =
        SlotChecked(Data(material), rpMATFXEFFECTDUAL)
            ->data.dual;
    StoreTexture(dual.texture, texture);
    _rpMatFXSetupDualRenderState(&dual,
                                 rwRENDERSTATETEXTUREADDRESS);
    _rpMatFXSetupDualRenderState(&dual,
                                 rwRENDERSTATETEXTURERASTER);
    MatFXDualData& fast =
        SlotFast(Data(material), rpMATFXEFFECTDUAL)->data.dual;
    fast.srcBlendMode = srcBlendMode;
    fast.dstBlendMode = dstBlendMode;
    _rpMatFXSetupDualRenderState(&fast, rwRENDERSTATESRCBLEND);
    _rpMatFXSetupDualRenderState(&fast, rwRENDERSTATEDESTBLEND);
    return material;
}

RpMaterial* RpMatFXMaterialSetDualTexture(RpMaterial* material,
                                          RwTexture* texture) {
    MatFXDualData& dual =
        SlotChecked(Data(material), rpMATFXEFFECTDUAL)
            ->data.dual;
    StoreTexture(dual.texture, texture);
    _rpMatFXSetupDualRenderState(&dual,
                                 rwRENDERSTATETEXTUREADDRESS);
    _rpMatFXSetupDualRenderState(&dual,
                                 rwRENDERSTATETEXTURERASTER);
    return material;
}

// ---- getters ---------------------------------------------------

RpMatFXMaterialFlags RpMatFXMaterialGetEffects(
    const RpMaterial* material) {
    rpMatFXMaterialData* data = Data(material);
    return data ? data->flags : rpMATFXEFFECTNULL;
}

// Swapped names vs the DWARF fields (TERAMATI, see header).
RwTexture* RpMatFXMaterialGetBumpMapBumpedTexture(
    const RpMaterial* material) {
    return SlotFast(Data(material), rpMATFXEFFECTBUMPMAP)
        ->data.bump.texture;
}
RwTexture* RpMatFXMaterialGetBumpMapTexture(
    const RpMaterial* material) {
    return SlotFast(Data(material), rpMATFXEFFECTBUMPMAP)
        ->data.bump.bumpTexture;
}
RwFrame* RpMatFXMaterialGetBumpMapFrame(
    const RpMaterial* material) {
    return SlotFast(Data(material), rpMATFXEFFECTBUMPMAP)
        ->data.bump.frame;
}
float RpMatFXMaterialGetBumpMapCoefficient(
    const RpMaterial* material) {
    return -SlotFast(Data(material), rpMATFXEFFECTBUMPMAP)
                ->data.bump.coef;
}
RwTexture* RpMatFXMaterialGetEnvMapTexture(
    const RpMaterial* material) {
    return SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.texture;
}
RwFrame* RpMatFXMaterialGetEnvMapFrame(
    const RpMaterial* material) {
    return SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.frame;
}
RwBool RpMatFXMaterialGetEnvMapFrameBufferAlpha(
    const RpMaterial* material) {
    return SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.useFrameBufferAlpha;
}
float RpMatFXMaterialGetEnvMapCoefficient(
    const RpMaterial* material) {
    return SlotFast(Data(material), rpMATFXEFFECTENVMAP)
        ->data.env.coef;
}
RwTexture* RpMatFXMaterialGetDualTexture(
    const RpMaterial* material) {
    return SlotFast(Data(material), rpMATFXEFFECTDUAL)
        ->data.dual.texture;
}
const RpMaterial* RpMatFXMaterialGetDualBlendModes(
    const RpMaterial* material, RwBlendFunction* srcBlendMode,
    RwBlendFunction* dstBlendMode) {
    MatFXDualData& dual =
        SlotChecked(Data(material), rpMATFXEFFECTDUAL)
            ->data.dual;
    *srcBlendMode = dual.srcBlendMode;
    *dstBlendMode = dual.dstBlendMode;
    return material;
}
RpMaterial* RpMatFXMaterialSetUVTransformMatrices(
    RpMaterial* material, RwMatrixTag* baseTransform,
    RwMatrixTag* dualTransform) {
    MatFXUVAnimData& uv =
        SlotFast(Data(material), rpMATFXEFFECTUVTRANSFORM)
            ->data.uv;
    uv.baseTransform = baseTransform;
    uv.dualTransform = dualTransform;
    return material;
}
const RpMaterial* RpMatFXMaterialGetUVTransformMatrices(
    const RpMaterial* material, RwMatrixTag** baseTransform,
    RwMatrixTag** dualTransform) {
    MatFXUVAnimData* uv =
        &SlotChecked(Data(material), rpMATFXEFFECTUVTRANSFORM)
             ->data.uv;
    if (baseTransform)
        *baseTransform = uv->baseTransform;
    if (dualTransform)
        *dualTransform = uv->dualTransform;
    return material;
}
