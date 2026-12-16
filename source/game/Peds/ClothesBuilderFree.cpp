#include "ClothesBuilderFree.h"

#include <strings.h> // strcasecmp

// Bodies from the arm64 disassembly of the locked target
// (0x541AB4..0x5465DC). Reversed, NOT verified. Quirks kept
// and marked in the header. External declarations carry the
// original C++ mangling (plain declarations, no asm labels
// needed); minimal stand-ins conflict with the owning headers
// if included together (dedupe at integration).

struct RwImage;  // incomplete, RenderWare
struct RwCamera; // incomplete, RenderWare
struct RwStream { // only +0x10 is touched (TERAMATI)
    uint8 pad00[0x10];
    int32 field10; // 0x10, zeroed before RpClumpStreamWrite;
                   // original field name BELUM TERBUKTI
};
VALIDATE_OFFSET(RwStream, field10, 0x10);

enum RwOpCombineType : int32;    // mangling only
enum RwStreamType : int32;       // mangling only
enum RwStreamAccessType : int32; // mangling only

// RenderWare / game free functions (original mangling).
RwImage* RwImageCreate(int32 width, int32 height, int32 depth);
RwImage* RwImageAllocatePixels(RwImage* image);
RwImage* RwImageSetFromRaster(RwImage* image, RwRaster* raster);
RwImage* RtPNGImageWrite(RwImage* image, const char* name);
int32 RwImageDestroy(RwImage* image);
RwFrame* RwFrameScale(RwFrame* frame, const RwV3d* scale,
                       RwOpCombineType combine);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
RpClump* RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*),
    void* data);
RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType access, const void* data);
RpClump* RpClumpStreamWrite(RpClump* clump, RwStream* stream);
int32 RwStreamClose(RwStream* stream, void* data);
int32 RpClumpDestroy(RpClump* clump);
int32 RwStreamFindChunk(RwStream* stream, uint32 type,
                        uint32* length, uint32* version);
RpClump* RpClumpStreamRead(RwStream* stream);
RpAtomic* RpAtomicInstance(RpAtomic* atomic);
RwTexture* RwTexDictionaryRemoveTexture(RwTexture* texture);
void RwTextureDestroy(RwTexture* texture);
RwTexture* RwTexDictionaryAddTexture(RwTexDictionary* dict,
                                     RwTexture* texture);
char* GetFrameNodeName(RwFrame* frame);

// CStreaming stand-in (Core/Streaming.h owns the real class;
// only these three symbols are touched, TERAMATI relocations).
class CStreaming {
public:
    static void FlushChannels();           // 0x396D1C
    static char* ms_pStreamingBuffer[2];   // 0x972BD8
    static int32 ms_streamingBufferSize;   // 0x972BD0
};
class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char* str);
};

// Scene (0xC9B370, size 0x10): camera at +0x08 (TERAMATI here
// and in Core/Camera.cpp's stand-in; +0x00 INFERENSI world).
struct SceneType {
    void* world;      // 0x00
    RwCamera* camera; // 0x08
};
VALIDATE_SIZE(SceneType, 0x10);
VALIDATE_OFFSET(SceneType, camera, 0x8);
extern SceneType Scene asm("Scene");

// clothesIDs entry (TERAMATI stride 0x10, name/hash,
// null-name terminated; same layout as ClothesBuilder.cpp's
// stand-in).
struct ClothesId {
    const char* name; // 0x00
    uint32 hash;      // 0x08
    uint32 pad0C;
};
VALIDATE_SIZE(ClothesId, 0x10);
VALIDATE_OFFSET(ClothesId, hash, 0x8);
extern ClothesId clothesIDs[] asm("clothesIDs"); // 0x889F38

void WriteRaster(RwRaster* raster, const char* name) {
    RwImage* image = RwImageCreate(raster->width, raster->height,
                                   raster->depth);
    RwImageAllocatePixels(image);
    RwImageSetFromRaster(image, raster);
    RtPNGImageWrite(image, name);
    RwImageDestroy(image); // tail call in the original
}

RpClump* PreInstanceClump(RpClump* clump) {
    RwFrame* frame =
        static_cast<RwFrame*>(clump->object.parent);
    CStreaming::FlushChannels();
    const RwV3d zeroScale{0.0f, 0.0f, 0.0f}; // quirk, TERAMATI
    RwFrameScale(frame, &zeroScale,
                 static_cast<RwOpCombineType>(0));
    RwCameraBeginUpdate(Scene.camera);
    RpClumpForAllAtomics(clump, InstanceAtomicCB, nullptr);
    RwCameraEndUpdate(Scene.camera);

    // Memory-stream descriptor (TERAMATI stack layout).
    struct {
        void* buffer; // ms_pStreamingBuffer[0]
        uint32 size;  // ms_streamingBufferSize << 12
    } memory{CStreaming::ms_pStreamingBuffer[0],
             static_cast<uint32>(CStreaming::ms_streamingBufferSize)
                 << 12};

    RwStream* stream = RwStreamOpen(
        static_cast<RwStreamType>(3),
        static_cast<RwStreamAccessType>(3), &memory);
    if (stream) {
        stream->field10 = 0;
        RpClumpStreamWrite(clump, stream);
        RwStreamClose(stream, &memory);
    }
    RpClumpDestroy(clump); // unconditional, TERAMATI

    stream = RwStreamOpen(static_cast<RwStreamType>(3),
                          static_cast<RwStreamAccessType>(1),
                          &memory);
    if (!stream)
        return nullptr;
    RpClump* result = nullptr;
    if (RwStreamFindChunk(stream, 0x10, nullptr, nullptr))
        result = RpClumpStreamRead(stream);
    RwStreamClose(stream, nullptr);
    return result;
}

RpAtomic* InstanceAtomicCB(RpAtomic* atomic, void*) {
    RpAtomicInstance(atomic);
    return atomic;
}

RwTexture* RemoveTexturesCB(RwTexture* texture, void*) {
    RwTexDictionaryRemoveTexture(texture);
    RwTextureDestroy(texture);
    return texture; // destroyed pointer, TERAMATI quirk
}

void AddPlayerTexture(RwTexDictionary* dict, RwTexture* texture) {
    RwTexDictionaryAddTexture(dict, texture);
}

RpAtomic* FindAtomicFromNameCB(RpAtomic* atomic, void* data) {
    auto* find = static_cast<FindAtomicData*>(data);
    if (strcasecmp(find->name,
                   GetFrameNodeName(atomic->frame)) == 0) {
        find->atomic = atomic;
        return nullptr; // stops the walk
    }
    return atomic;
}

RpAtomic* GetAtomicWithName(RpClump* clump, const char* name) {
    FindAtomicData find{name, nullptr};
    RpClumpForAllAtomics(clump, FindAtomicFromNameCB, &find);
    return find.atomic;
}

void ResolveClothesIDs() {
    for (ClothesId* id = clothesIDs; id->name; ++id)
        id->hash = CKeyGen::GetUppercaseKey(id->name);
}
