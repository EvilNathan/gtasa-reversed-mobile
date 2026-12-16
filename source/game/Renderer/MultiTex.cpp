// RpMultiTexture material plugin — from arm64 disassembly
// at 0x257B14..0x258574 of the locked target (see
// MultiTex.h). Status: reversed, NOT verified on device.
//
// The static plugin callbacks keep their original internal
// linkage, so their mangled names match the _ZL* symbols.
// Helpers in the anonymous namespace were inlined in the
// original (MultiTextureDestroy, allocation, effect store).

#include "MultiTex.h"
// RwTexture layout (refCount) comes via MultiTexEffect.h
// -> Peds/ClothesBuilder.h; Sprite2d.h duplicates it.

#include <cstring>

// ---- globals (TERAMATI addresses in MultiTex.h) -------------

rpMultiTextureRegEntry RegEntries[9] asm("RegEntries");
RwModuleInfo _rpMultiTextureModule asm("_rpMultiTextureModule");

// ---- externals (other RW files, not reversed here) ----------

extern void* RwEngineInstance asm("RwEngineInstance"); // 0x89A358

int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);
RwBool RwTextureDestroy(RwTexture* texture);
RwStream* RwStreamReadInt32(RwStream*, int32*, uint32);
RwStream* RwStreamWriteInt32(RwStream*, const int32*, uint32);
uint32 RwStreamRead(RwStream*, void*, uint32);
RwStream* RwStreamWrite(RwStream*, const void*, uint32);
uint32 RwEngineGetVersion();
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
// RpMatFx.cpp / MultiTexEffect.cpp (already reversed):
RwStream* _rpMatFXStreamWriteTexture(RwStream*,
                                     const RwTexture*);
RwStream* _rpMatFXStreamReadTexture(RwStream*, RwTexture**);
int32 _rpMatFXStreamSizeTexture(const RwTexture*);
const char* _rwStringStreamWrite(const char*, RwStream*);
int32 _rwStringStreamGetSize(const char*);
char* _rwStringStreamFindAndRead(char*, RwStream*);

namespace {

// Engine malloc/free at RwEngineInstance+0x248/+0x250
// (TERAMATI offsets, INFERENSI names).
template <typename Fn>
Fn EngineFn(uintptr_t offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint64);
using FreeFn = void (*)(void*);

// Alloc failure report (inlined): pluginID stored 0,
// errorCode is the _rwerror result (quirk).
void AllocError(int32 size) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(static_cast<int32>(0x80000013u),
                               size);
    RwErrorSet(&error);
}

// MultiTextureDestroy body (inlined everywhere): destroy
// textures and effect, free the block. numTextures is
// re-read each iteration; no index bounds check (quirk).
void Destroy(RpMultiTexture* multiTexture) {
    for (uint32 i = 0; i < multiTexture->numTextures; i++) {
        if (multiTexture->textures[i]) {
            RwTextureDestroy(multiTexture->textures[i]);
            multiTexture->textures[i] = nullptr;
        }
    }
    if (multiTexture->effect) {
        RpMTEffectDestroy(multiTexture->effect);
        multiTexture->effect = nullptr;
    }
    EngineFn<FreeFn>(0x250)(multiTexture);
}

// Allocation body (inlined into Copy/StreamRead/Create):
// 0x68+extensionSize, zeroed, extension past the struct
// when extensionSize != 0. Null + AllocError on failure.
RpMultiTexture* Create(rpMultiTextureRegEntry* regEntry,
                       uint32 numTextures) {
    int32 size = static_cast<int32>(regEntry->extensionSize +
                                    sizeof(RpMultiTexture));
    RpMultiTexture* multiTexture =
        static_cast<RpMultiTexture*>(
            EngineFn<MallocFn>(0x248)(size));
    if (!multiTexture) {
        AllocError(size);
        return nullptr;
    }
    std::memset(multiTexture, 0, size);
    multiTexture->regEntry = regEntry;
    multiTexture->numTextures = numTextures;
    if (regEntry->extensionSize)
        multiTexture->extension =
            reinterpret_cast<char*>(multiTexture) +
            sizeof(RpMultiTexture);
    return multiTexture;
}

// Effect store (inlined): destroy old, store, AddRef new.
void SetEffect(RpMultiTexture* multiTexture,
               RpMTEffect* effect) {
    if (multiTexture->effect)
        RpMTEffectDestroy(multiTexture->effect);
    multiTexture->effect = effect;
    if (effect)
        RpMTEffectAddRef(effect);
}

// Plugin slot in a material/object (materialOffset is
// zero-extended, TERAMATI).
RpMultiTexture*& Slot(void* object,
                      const rpMultiTextureRegEntry& entry) {
    return *reinterpret_cast<RpMultiTexture**>(
        static_cast<char*>(object) + entry.materialOffset);
}
RpMultiTexture* Slot(const void* object,
                     const rpMultiTextureRegEntry& entry) {
    return *reinterpret_cast<RpMultiTexture* const*>(
        static_cast<const char*>(object) +
        entry.materialOffset);
}

} // namespace

// ---- plugin registration ------------------------------------

static void* MultiTextureOpen(void* object, int32, int32) {
    _rpMultiTextureModule.numInstances++;
    _rpMTEffectOpen(); // result ignored (quirk)
    return object;
}

static void* MultiTextureClose(void* object, int32, int32) {
    _rpMTEffectClose(); // result ignored (quirk)
    _rpMultiTextureModule.numInstances--;
    return object;
}

RwBool _rpMultiTexturePluginAttach() {
    if (!_rpMTEffectSystemInit())
        return 0;
    std::memset(RegEntries, 0, sizeof(RegEntries));
    int32 offset = RwEngineRegisterPlugin(
        0x30, 0x12C, MultiTextureOpen, MultiTextureClose);
    _rpMultiTextureModule.globalsOffset = offset;
    return offset >= 0;
}

static void* MultiTextureConstructor(void* object,
                                     int32 offsetInObject,
                                     int32) {
    *reinterpret_cast<RpMultiTexture**>(
        static_cast<char*>(object) + offsetInObject) = nullptr;
    return object;
}

static void* MultiTextureDestructor(void* object,
                                    int32 offsetInObject,
                                    int32) {
    RpMultiTexture*& slot = *reinterpret_cast<RpMultiTexture**>(
        static_cast<char*>(object) + offsetInObject);
    if (slot) {
        Destroy(slot);
        slot = nullptr;
    }
    return object;
}

static void* MultiTextureCopy(void* dstObject,
                              const void* srcObject,
                              int32 offsetInObject, int32) {
    const RpMultiTexture* src =
        *reinterpret_cast<RpMultiTexture* const*>(
            static_cast<const char*>(srcObject) +
            offsetInObject);
    if (!src)
        return dstObject; // dst slot untouched (quirk)
    RpMultiTexture* dst = Create(src->regEntry,
                                 src->numTextures);
    if (!dst)
        return nullptr; // dst slot untouched (quirk)
    *reinterpret_cast<RpMultiTexture**>(
        static_cast<char*>(dstObject) + offsetInObject) = dst;
    for (uint32 i = 0; i < src->numTextures; i++) {
        if (dst->textures[i]) // always null (zeroed)
            RwTextureDestroy(dst->textures[i]);
        dst->textures[i] = src->textures[i];
        if (dst->textures[i])
            dst->textures[i]->refCount++;
        dst->coordMap[i] = src->coordMap[i];
    }
    SetEffect(dst, src->effect);
    return dstObject;
}

static RwStream* MultiTextureStreamRead(RwStream* stream,
                                        int32, void* object,
                                        int32 offsetInObject,
                                        int32) {
    int32 version;
    if (!RwStreamReadInt32(stream, &version, 4))
        return nullptr;
    uint8 header[4];
    if (!RwStreamRead(stream, header, 4))
        return nullptr;
    // header: [0] platformID, [1] numTextures,
    // [2] flags (bit 0: has effect), [3] unused. The
    // platform byte indexes RegEntries unchecked (quirk).
    RpMultiTexture* multiTexture =
        Create(&RegEntries[header[0]], header[1]);
    if (!multiTexture)
        return nullptr;
    if (header[1]) {
        if (!RwStreamRead(stream, multiTexture->coordMap,
                          header[1]))
            goto fail;
        for (uint32 i = 0; i < multiTexture->numTextures;
             i++) {
            if (!_rpMatFXStreamReadTexture(
                    stream, &multiTexture->textures[i]))
                goto fail;
        }
    }
    if (header[2] & 1) {
        char name[32];
        if (!_rwStringStreamFindAndRead(name, stream))
            goto fail;
        RpMTEffect* effect = RpMTEffectFind(name);
        if (!effect) {
            effect = RpMTEffectCreateDummy();
            if (!effect)
                goto fail;
            RpMTEffectSetName(effect, name);
        }
        SetEffect(multiTexture, effect);
        RpMTEffectDestroy(effect); // balances the find
    }
    *reinterpret_cast<RpMultiTexture**>(
        static_cast<char*>(object) + offsetInObject) =
        multiTexture;
    return stream;
fail:
    Destroy(multiTexture);
    return nullptr; // object slot untouched (quirk)
}

static RwStream* MultiTextureStreamWrite(RwStream* stream,
                                         int32,
                                         const void* object,
                                         int32 offsetInObject,
                                         int32) {
    const RpMultiTexture* multiTexture =
        *reinterpret_cast<RpMultiTexture* const*>(
            static_cast<const char*>(object) +
            offsetInObject);
    if (!multiTexture)
        return stream;
    int32 version = static_cast<int32>(RwEngineGetVersion());
    if (!RwStreamWriteInt32(stream, &version, 4))
        return nullptr;
    uint8 header[4] = {
        static_cast<uint8>(multiTexture->regEntry->platformID),
        static_cast<uint8>(multiTexture->numTextures),
        static_cast<uint8>(multiTexture->effect ? 1 : 0), 0};
    if (!RwStreamWrite(stream, header, 4))
        return nullptr;
    if (multiTexture->numTextures) {
        if (!RwStreamWrite(stream, multiTexture->coordMap,
                           multiTexture->numTextures))
            return nullptr;
        for (uint32 i = 0; i < multiTexture->numTextures; i++)
            _rpMatFXStreamWriteTexture(
                stream, multiTexture->textures[i]); // ignored
    }
    if (multiTexture->effect &&
        !_rwStringStreamWrite(multiTexture->effect->name,
                              stream))
        return nullptr;
    return stream;
}

static int32 MultiTextureStreamGetSize(const void* object,
                                       int32 offsetInObject,
                                       int32) {
    const RpMultiTexture* multiTexture =
        *reinterpret_cast<RpMultiTexture* const*>(
            static_cast<const char*>(object) +
            offsetInObject);
    if (!multiTexture)
        return 0;
    int32 size = static_cast<int32>(multiTexture->numTextures) +
                 8;
    for (uint32 i = 0; i < multiTexture->numTextures; i++)
        size += _rpMatFXStreamSizeTexture(
            multiTexture->textures[i]);
    if (multiTexture->effect)
        size += _rwStringStreamGetSize(
                    multiTexture->effect->name) +
                0xC;
    return size;
}

RwBool _rpMaterialRegisterMultiTexturePlugin(
    RwPlatformID platformID, uint32 pluginID,
    uint32 extensionSize) {
    int32 offset = RpMaterialRegisterPlugin(
        8, pluginID, MultiTextureConstructor,
        MultiTextureDestructor, MultiTextureCopy);
    if (offset < 0)
        return 0;
    // Stored before stream registration can fail (quirk).
    RegEntries[platformID].materialOffset =
        static_cast<uint32>(offset);
    if (RpMaterialRegisterPluginStream(
            pluginID, MultiTextureStreamRead,
            MultiTextureStreamWrite,
            MultiTextureStreamGetSize) < 0)
        return 0;
    RegEntries[platformID].platformID = platformID;
    RegEntries[platformID].pluginID = pluginID;
    RegEntries[platformID].extensionSize = extensionSize;
    return 1;
}

// ---- accessors ----------------------------------------------

uint32 RpMultiTextureGetNumTextures(
    const RpMultiTexture* multiTexture) {
    return multiTexture->numTextures;
}

RpMultiTexture* RpMultiTextureSetEffect(
    RpMultiTexture* multiTexture, RpMTEffect* effect) {
    SetEffect(multiTexture, effect);
    return multiTexture;
}

RpMTEffect* RpMultiTextureGetEffect(
    const RpMultiTexture* multiTexture) {
    return multiTexture->effect;
}

RpMultiTexture* RpMultiTextureSetTexture(
    RpMultiTexture* multiTexture, uint32 index,
    RwTexture* texture) {
    if (multiTexture->textures[index])
        RwTextureDestroy(multiTexture->textures[index]);
    multiTexture->textures[index] = texture;
    if (texture)
        texture->refCount++;
    return multiTexture;
}

RwTexture* RpMultiTextureGetTexture(
    const RpMultiTexture* multiTexture, uint32 index) {
    return multiTexture->textures[index];
}

RpMultiTexture* RpMultiTextureSetCoords(
    RpMultiTexture* multiTexture, uint32 index,
    uint32 coords) {
    multiTexture->coordMap[index] =
        static_cast<uint8>(coords);
    return multiTexture;
}

uint32 RpMultiTextureGetCoords(
    const RpMultiTexture* multiTexture, uint32 index) {
    return multiTexture->coordMap[index];
}

// ---- material level -----------------------------------------

RpMaterial* RpMaterialCreateMultiTexture(
    RpMaterial* material, RwPlatformID platformID,
    uint32 numTextures) {
    rpMultiTextureRegEntry& entry = RegEntries[platformID];
    if (Slot(material, entry))
        Destroy(Slot(material, entry)); // slot not cleared
    RpMultiTexture* multiTexture = Create(&entry, numTextures);
    Slot(material, entry) = multiTexture; // even on failure
    return multiTexture ? material : nullptr;
}

RpMaterial* RpMaterialDestroyMultiTexture(
    RpMaterial* material, RwPlatformID platformID) {
    rpMultiTextureRegEntry& entry = RegEntries[platformID];
    if (Slot(material, entry)) {
        Destroy(Slot(material, entry));
        Slot(material, entry) = nullptr;
    }
    return material;
}

RpMultiTexture* RpMaterialGetMultiTexture(
    const RpMaterial* material, RwPlatformID platformID) {
    const rpMultiTextureRegEntry& entry =
        RegEntries[platformID];
    if (!entry.pluginID)
        return nullptr;
    return Slot(material, entry);
}

RwBool RpMaterialQueryMultiTexturePlatform(
    RwPlatformID platformID) {
    return RegEntries[platformID].pluginID != 0;
}
