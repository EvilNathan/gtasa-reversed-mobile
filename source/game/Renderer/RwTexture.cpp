#include "RwTexture.h"

#include <cstring>

#include "TextureDatabaseRuntime.h" // GetTexture / CanUnloadTextureEntry

// batextur.cpp reimplementation; see RwTexture.h for status/labels.


// File statics (forward declarations; definitions below).
static RwTexture* TextureDefaultFind(const char* name);
static RwTexture* TextureDefaultRead(const char* name,
                                     const char* maskName);
static RwRaster* TextureRasterDefaultBuildMipmaps(RwRaster* raster,
                                                  RwImage* image);
static RwBool TextureDefaultMipmapName(char* name, char* maskName,
                                       uint8 mipLevel, int32 format);
static RwImage* TextureImageReadAndSize(const char* name,
                                        const char* maskName,
                                        int32 format, int32* width,
                                        int32* height, int32* depth,
                                        int32* flags);
static RwBool PalettizeMipmaps(RwRGBA* palette, RwImage* baseImage,
                               RwImage** images, int32 numImages,
                               int32 depth);
static void PalettizeImage(RwImage** image, int32 depth);

// ---- externals (other TUs, mangling TERAMATI) --------------------
RwBool RwRasterDestroy(RwRaster* raster);
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry, int32 size,
                                 uint32 pluginID,
                                 RwPluginObjectConstructor ctor,
                                 RwPluginObjectDestructor dtor,
                                 RwPluginObjectCopy copy);
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry* registry,
                                       uint32 pluginID);
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* freeList);
RwBool RwFreeListDestroy(RwFreeList* freeList);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);
RwImage* RwImageCreate(int32 width, int32 height, int32 depth);
RwBool RwImageDestroy(RwImage* image);
RwImage* RwImageAllocatePixels(RwImage* image);
RwImage* RwImageCopy(RwImage* dst, const RwImage* src);
RwImage* RwImageResample(RwImage* dst, const RwImage* src);
RwImage* RwImageCreateResample(const RwImage* image, int32 width,
                               int32 height);
RwImage* RwImageGammaCorrect(RwImage* image);
const char* RwImageFindFileType(const char* name);
RwImage* RwImageReadMaskedImage(const char* name, const char* maskName);
RwImage* RwImageFindRasterFormat(RwImage* image, int32 format,
                                 int32* width, int32* height,
                                 int32* depth, int32* flags);
RwImage* RwImageSetFromRaster(RwImage* image, RwRaster* raster);
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags);
uint8* RwRasterLock(RwRaster* raster, uint8 level, int32 lockMode);
RwRaster* RwRasterUnlock(RwRaster* raster);
int32 RwRasterGetNumLevels(RwRaster* raster);
RwRaster* RwRasterSetFromImage(RwRaster* raster, RwImage* image);
RwBool _rwPalQuantInit(rwPalQuant* palQuant);
void _rwPalQuantTerm(rwPalQuant* palQuant);
void _rwPalQuantAddImage(rwPalQuant* palQuant, RwImage* image,
                         float weight);
void _rwPalQuantResolvePalette(RwRGBA* palette, int32 numEntries,
                               rwPalQuant* palQuant);
void _rwPalQuantMatchImage(uint8* pixels, int32 stride, int32 depth,
                           int32 flags, rwPalQuant* palQuant,
                           RwImage* image);

// ---- globals (initial values TERAMATI from .data) ----------------
extern "C" {
void* RwEngineInstance = nullptr;
RwPluginRegistry textureTKList = {104, 104, 0, 0, nullptr, nullptr};
RwPluginRegistry texDictTKList = {48, 48, 0, 0, nullptr, nullptr};
}


// RwModuleInfo split by the compiler into .0/.1 (TERAMATI).
struct TextureModule {
    int32 globalsOffset; // 0x89A760
    int32 numInstances;  // 0x89A764
};
static TextureModule textureModule = {0, 0};
static RwTexDictionary* dummyTexDict = nullptr; // 0x89A6E8
// Static RwFreeList storage, 0x38 bytes each (INFERENSI size).
alignas(8) static uint8 _rwTextureFreeList[0x38] = {};
alignas(8) static uint8 _rwTexDictionaryFreeList[0x38] = {};
static int32 _rwTextureFreeListBlockSize = 128;        // 0x85A6E8
static int32 _rwTextureFreeListPreallocBlocks = 1;     // 0x85A6EC
static int32 _rwTexDictionaryFreeListBlockSize = 5;    // 0x85A6F0
static int32 _rwTexDictionaryFreeListPreallocBlocks = 1; // 0x85A6F4

static RwTextureGlobals* Module() {
    return reinterpret_cast<RwTextureGlobals*>(
        static_cast<char*>(RwEngineInstance) + textureModule.globalsOffset);
}

template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(static_cast<char*>(RwEngineInstance) +
                                  offset);
}

using StrncpyFn = char* (*)(char* dst, const char* src, int32 count);
using StrcatFn = char* (*)(char* dst, const char* src);
using StrlenFn = uint64 (*)(const char* str);
using FreeFn = void (*)(void* ptr);
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);
using TextureSetRasterFn = RwBool (*)(RwTexture* texture, RwRaster* raster,
                                      int32 flags);

static void* FreeListAlloc(RwFreeList* freeList) {
    return EngineFn<FreeListAllocFn>(0x268)(freeList);
}
static void FreeListFree(RwFreeList* freeList, void* entry) {
    EngineFn<FreeListFreeFn>(0x270)(freeList, entry);
}

// RwTexDictionary / RwRaster fields past the canonical headers.
static RwLLLink* DictTextures(RwTexDictionary* dict) {
    return reinterpret_cast<RwLLLink*>(reinterpret_cast<char*>(dict) + 0x10);
}
static RwLLLink* DictInstanceLink(RwTexDictionary* dict) {
    return reinterpret_cast<RwLLLink*>(reinterpret_cast<char*>(dict) + 0x20);
}
static RwLLLink* TexDictLink(RwTexture* texture) {
    return reinterpret_cast<RwLLLink*>(texture->lInDictionary);
}
static uint8 RasterCType(RwRaster* raster) {
    return reinterpret_cast<uint8*>(raster)[0x2C];
}
static uint8& RasterCFormat(RwRaster* raster) {
    return reinterpret_cast<uint8*>(raster)[0x2E];
}
static void* RasterDbEntry(RwRaster* raster) {
    return *reinterpret_cast<void**>(reinterpret_cast<char*>(raster) + 0x38);
}

static void LinkInsertAfter(RwLLLink* head, RwLLLink* link) {
    link->next = head->next;
    link->prev = head;
    head->next->prev = link;
    head->next = link;
}
static void LinkRemove(RwLLLink* link) {
    link->prev->next = link->next;
    link->next->prev = link->prev;
}

// Inlined RwStrncpy + truncation error (TERAMATI at every site):
// pluginID is stored 0, errorCode is the _rwerror result (quirk).
static void CopyNameChecked(char* dst, const char* src, int32 size) {
    EngineFn<StrncpyFn>(0x1E8)(dst, src, size);
    if (EngineFn<StrlenFn>(0x220)(src) >= (uint64)size) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror((int32)0x8000001E, src, size, size - 1,
                                   (int32)(uint8)src[size - 1]);
        RwErrorSet(&error);
        dst[size - 1] = '\0';
    }
}

static char FoldUpper(char c) {
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}
static bool NameEqualNoCase(const char* a, const char* b) {
    for (;;) {
        char ca = *a, cb = *b;
        if (!ca)
            return cb == '\0';
        if (!cb || FoldUpper(ca) != FoldUpper(cb))
            return false;
        ++a;
        ++b;
    }
}

static RwTexture* FindInDict(RwTexDictionary* dict, const char* name) {
    RwLLLink* head = DictTextures(dict);
    for (RwLLLink* link = head->next; link != head; link = link->next) {
        RwTexture* texture = reinterpret_cast<RwTexture*>(
            reinterpret_cast<char*>(link) - 0x10);
        if (NameEqualNoCase(texture->name, name))
            return texture;
    }
    return nullptr;
}

// Shared tail of TextureAnnihilate / RwTextureDestroy (inlined in
// both, TERAMATI). Caller adjusted refCount as the original does.
static void AnnihilateBody(RwTexture* texture) {
    _rwPluginRegistryDeInitObject(&textureTKList, texture);
    if (texture->dict)
        LinkRemove(TexDictLink(texture));
    if (texture->raster) {
        RwRasterDestroy(texture->raster);
        texture->raster = nullptr;
    }
    texture->refCount--;
    FreeListFree(Module()->textureFreeList, texture);
}

static RwTexture* CreateTextureFromRaster(RwRaster* raster) {
    RwTexture* texture =
        static_cast<RwTexture*>(FreeListAlloc(Module()->textureFreeList));
    if (!texture)
        return nullptr;
    texture->raster = raster;
    texture->dict = nullptr;
    texture->name[0] = '\0';
    texture->mask[0] = '\0';
    texture->filterAddressing = 0;
    texture->refCount = 1;
    texture->filterAddressing = RasterCType(raster) == 5 ? 0x3302 : 0x1102;
    _rwPluginRegistryInitObject(&textureTKList, texture);
    return texture;
}


RwBool TextureAnnihilate(RwTexture* texture) {
    texture->refCount++;
    AnnihilateBody(texture);
    return 1;
}

RwBool RwTextureSetFindCallBack(RwTextureCallBackFind cb) {
    Module()->textureFind = cb;
    return 1;
}
RwTextureCallBackFind RwTextureGetFindCallBack() {
    return Module()->textureFind;
}
RwBool RwTextureSetReadCallBack(RwTextureCallBackRead cb) {
    Module()->textureRead = cb;
    return 1;
}
RwTextureCallBackRead RwTextureGetReadCallBack() {
    return Module()->textureRead;
}
RwBool RwTextureSetMipmapping(RwBool enable) {
    Module()->mipmapping = enable;
    return 1;
}
RwBool RwTextureGetMipmapping() { return Module()->mipmapping; }
RwBool RwTextureSetAutoMipmapping(RwBool enable) {
    Module()->autoMipmapping = enable;
    return 1;
}
RwBool RwTextureGetAutoMipmapping() { return Module()->autoMipmapping; }
RwBool _rwTextureSetAutoMipMapState(RwBool enable) {
    Module()->mipmapping = enable;
    Module()->autoMipmapping = enable;
    return 1;
}
RwBool _rwTextureGetAutoMipMapState() { return Module()->autoMipmapping; }

RwTexture* RwTextureSetRaster(RwTexture* texture, RwRaster* raster) {
    if (!raster) {
        texture->raster = nullptr;
        return texture;
    }
    RwBool ok = EngineFn<TextureSetRasterFn>(0xC0)(texture, raster, 0);
    return ok ? texture : nullptr;
}

RwTexDictionary* RwTexDictionaryCreate() {
    RwTextureGlobals* module = Module();
    RwTexDictionary* dict = static_cast<RwTexDictionary*>(
        FreeListAlloc(module->texDictFreeList));
    if (!dict)
        return nullptr;
    *reinterpret_cast<void**>(reinterpret_cast<char*>(dict) + 0x8) = nullptr;
    *reinterpret_cast<int32*>(dict) = 6; // rwTEXDICTIONARY (INFERENSI name)
    LinkInsertAfter(&module->texDicts, DictInstanceLink(dict));
    RwLLLink* textures = DictTextures(dict);
    textures->next = textures;
    textures->prev = textures;
    _rwPluginRegistryInitObject(&texDictTKList, dict);
    return dict;
}

RwBool RwTexDictionaryDestroy(RwTexDictionary* dict) {
    RwTextureGlobals* module = Module();
    if (module->currentTexDict == dict)
        module->currentTexDict = nullptr;
    RwLLLink* head = DictTextures(dict);
    RwLLLink* link = head->next;
    while (link != head) {
        RwLLLink* next = link->next;
        RwTexture* texture = reinterpret_cast<RwTexture*>(
            reinterpret_cast<char*>(link) - 0x10);
        if (!RwTextureDestroy(texture))
            break;
        link = next;
    }
    _rwPluginRegistryDeInitObject(&texDictTKList, dict);
    LinkRemove(DictInstanceLink(dict));
    FreeListFree(module->texDictFreeList, dict);
    return 1;
}

const RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*cb)(RwTexture* texture, void* data), void* data) {
    RwLLLink* head = DictTextures(const_cast<RwTexDictionary*>(dict));
    RwLLLink* link = head->next;
    while (link != head) {
        RwLLLink* next = link->next;
        RwTexture* texture = reinterpret_cast<RwTexture*>(
            reinterpret_cast<char*>(link) - 0x10);
        if (!cb(texture, data))
            break;
        link = next;
    }
    return dict;
}

RwBool RwTextureDestroy(RwTexture* texture) {
    int32 oldRefCount = texture->refCount;
    texture->refCount = oldRefCount - 1;
    if (oldRefCount - 1 > 0) {
        if (oldRefCount - 1 == 1 && texture->raster &&
            RasterDbEntry(texture->raster))
            TextureDatabaseRuntime::CanUnloadTextureEntry(
                static_cast<TextureDatabaseEntry*>(
                    RasterDbEntry(texture->raster)));
        return 1;
    }
    if (texture->raster && RasterDbEntry(texture->raster)) {
        texture->refCount = 1;
        TextureDatabaseRuntime::CanUnloadTextureEntry(
            static_cast<TextureDatabaseEntry*>(
                RasterDbEntry(texture->raster)));
        return 1;
    }
    texture->refCount = oldRefCount;
    AnnihilateBody(texture);
    return 1;
}

RwBool RwTexDictionaryForAllTexDictionaries(
    RwTexDictionary* (*cb)(RwTexDictionary* dict, void* data), void* data) {
    RwLLLink* head = &Module()->texDicts;
    RwLLLink* link = head->next;
    while (link != head) {
        RwLLLink* next = link->next;
        RwTexDictionary* dict = reinterpret_cast<RwTexDictionary*>(
            reinterpret_cast<char*>(link) - 0x20);
        if (!cb(dict, data))
            break;
        link = next;
    }
    return 1;
}

RwTexture* RwTextureCreate(RwRaster* raster) {
    return CreateTextureFromRaster(raster);
}

RwTexture* RwTextureSetName(RwTexture* texture, const char* name) {
    CopyNameChecked(texture->name, name, 32);
    return texture;
}
RwTexture* RwTextureSetMaskName(RwTexture* texture, const char* maskName) {
    CopyNameChecked(texture->mask, maskName, 32);
    return texture;
}

RwTexture* RwTexDictionaryAddTexture(RwTexDictionary* dict,
                                     RwTexture* texture) {
    if (texture->dict)
        LinkRemove(TexDictLink(texture));
    texture->dict = dict;
    LinkInsertAfter(DictTextures(dict), TexDictLink(texture));
    return texture;
}

RwTexture* RwTexDictionaryRemoveTexture(RwTexture* texture) {
    if (texture->dict) {
        texture->dict = nullptr;
        LinkRemove(TexDictLink(texture));
    }
    return texture;
}

RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict,
                                           const char* name) {
    return FindInDict(dict, name);
}

int32 RwTexDictionaryGetNumTextures(RwTexDictionary* dict) {
    RwLLLink* head = DictTextures(dict);
    int32 count = -1;
    RwLLLink* link = head;
    do {
        link = link->next;
        count++;
    } while (link != head);
    return count;
}

RwTexture* RwTexDictionaryGetTextureByIndex(RwTexDictionary* dict,
                                            int32 index) {
    RwLLLink* head = DictTextures(dict);
    int32 remaining = index + 1;
    for (RwLLLink* link = head->next; link != head; link = link->next) {
        if (--remaining == 0)
            return reinterpret_cast<RwTexture*>(
                reinterpret_cast<char*>(link) - 0x10);
    }
    return nullptr;
}

RwTexDictionary* RwTexDictionarySetCurrent(RwTexDictionary* dict) {
    Module()->currentTexDict = dict;
    return dict;
}
RwTexDictionary* RwTexDictionaryGetCurrent() {
    return Module()->currentTexDict;
}

RwBool RwTextureGenerateMipmapName(char* name, char* maskName,
                                   uint8 mipLevel, int32 format) {
    RwTextureCallBackMipmapName cb = Module()->mipmapName;
    if (!cb)
        return 0;
    return cb(name, maskName, mipLevel, format);
}

RwTexture* RwTextureRead(const char* name, const char* maskName) {
    RwTexture* texture = TextureDatabaseRuntime::GetTexture(name);
    if (texture) {
        texture->refCount++;
        return texture;
    }
    texture = Module()->textureFind(name);
    if (texture) {
        texture->refCount++;
        return texture;
    }
    texture = Module()->textureRead(name, maskName);
    if (!texture)
        return nullptr;
    if (Module()->currentTexDict)
        RwTexDictionaryAddTexture(Module()->currentTexDict, texture);
    return texture;
}

int32 RwTextureRegisterPlugin(int32 size, uint32 pluginID,
                              RwPluginObjectConstructor ctor,
                              RwPluginObjectDestructor dtor,
                              RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&textureTKList, size, pluginID, ctor,
                                      dtor, copy);
}
int32 RwTextureGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(&textureTKList, pluginID);
}
RwBool RwTextureValidatePlugins(const RwTexture* /*texture*/) { return 1; }
int32 RwTexDictionaryRegisterPlugin(int32 size, uint32 pluginID,
                                    RwPluginObjectConstructor ctor,
                                    RwPluginObjectDestructor dtor,
                                    RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&texDictTKList, size, pluginID, ctor,
                                      dtor, copy);
}
int32 RwTexDictionaryGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(&texDictTKList, pluginID);
}
RwBool RwTexDictionaryValidatePlugins(const RwTexDictionary* /*dict*/) {
    return 1;
}

RwBool RwTextureSetMipmapGenerationCallBack(
    RwTextureCallBackMipmapGeneration cb) {
    Module()->mipmapGeneration = cb;
    return 1;
}
RwTextureCallBackMipmapGeneration RwTextureGetMipmapGenerationCallBack() {
    return Module()->mipmapGeneration;
}
RwBool RwTextureSetMipmapNameCallBack(RwTextureCallBackMipmapName cb) {
    Module()->mipmapName = cb;
    return 1;
}
RwTextureCallBackMipmapName RwTextureGetMipmapNameCallBack() {
    return Module()->mipmapName;
}

RwBool RwTextureRasterGenerateMipmaps(RwRaster* raster, RwImage* image) {
    return Module()->mipmapGeneration(raster, image) != nullptr;
}

void RwTextureSetFreeListCreateParams(int32 blockSize,
                                      int32 preallocBlocks) {
    _rwTextureFreeListBlockSize = blockSize;
    _rwTextureFreeListPreallocBlocks = preallocBlocks;
}
void RwTexDictionarySetFreeListCreateParams(int32 blockSize,
                                            int32 preallocBlocks) {
    _rwTexDictionaryFreeListBlockSize = blockSize;
    _rwTexDictionaryFreeListPreallocBlocks = preallocBlocks;
}

void* _rwTextureClose(void* instance, int32 /*offset*/, int32 /*size*/) {
    RwTextureGlobals* module = Module();
    if (module->field40) {
        EngineFn<FreeFn>(0x250)(module->field40);
        module->field40 = nullptr;
        module->field48 = 0;
    }
    if (module->textureFreeList && module->texDictFreeList) {
        // Destroy the dummy dictionary if it is still registered.
        RwLLLink* head = &module->texDicts;
        bool found = false;
        for (RwLLLink* link = head->next; link != head; link = link->next) {
            if (reinterpret_cast<RwTexDictionary*>(
                    reinterpret_cast<char*>(link) - 0x20) == dummyTexDict) {
                found = true;
                break;
            }
        }
        if (found) {
            RwTexDictionaryDestroy(dummyTexDict);
            dummyTexDict = nullptr;
        }
    }
    if (module->textureFreeList) {
        RwFreeListDestroy(module->textureFreeList);
        module->textureFreeList = nullptr;
    }
    if (module->texDictFreeList) {
        RwFreeListDestroy(module->texDictFreeList);
        module->texDictFreeList = nullptr;
    }
    textureModule.numInstances--;
    return instance;
}

void* _rwTextureOpen(void* instance, int32 offset, int32 /*size*/) {
    textureModule.globalsOffset = offset;
    RwTextureGlobals* module = Module();
    module->textureFreeList = RwFreeListCreateAndPreallocateSpace(
        textureTKList.sizeOfStruct, _rwTextureFreeListBlockSize, 8,
        _rwTextureFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rwTextureFreeList));
    if (!module->textureFreeList)
        return nullptr;
    module->texDictFreeList = RwFreeListCreateAndPreallocateSpace(
        texDictTKList.sizeOfStruct, _rwTexDictionaryFreeListBlockSize, 8,
        _rwTexDictionaryFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rwTexDictionaryFreeList));
    if (!module->texDictFreeList) {
        RwFreeListDestroy(module->textureFreeList);
        module->textureFreeList = nullptr;
        return nullptr;
    }
    module->texDicts.next = &module->texDicts;
    module->texDicts.prev = &module->texDicts;
    textureModule.numInstances++;
    dummyTexDict = RwTexDictionaryCreate();
    module->currentTexDict = dummyTexDict;
    if (!dummyTexDict) {
        // numInstances is not decremented on this path (quirk).
        RwFreeListDestroy(module->texDictFreeList);
        module->texDictFreeList = nullptr;
        RwFreeListDestroy(module->textureFreeList);
        module->textureFreeList = nullptr;
        return nullptr;
    }
    module->mipmapping = 0;
    module->autoMipmapping = 0;
    module->textureFind = TextureDefaultFind;
    module->textureRead = TextureDefaultRead;
    module->mipmapGeneration = TextureRasterDefaultBuildMipmaps;
    module->mipmapName = TextureDefaultMipmapName;
    module->field40 = nullptr;
    module->field48 = 0;
    return instance;
}

// ---- file statics -------------------------------------------------

static RwTexture* TextureDefaultFind(const char* name) {
    RwTextureGlobals* module = Module();
    if (module->currentTexDict)
        return FindInDict(module->currentTexDict, name);
    RwLLLink* head = &module->texDicts;
    for (RwLLLink* link = head->next; link != head; link = link->next) {
        RwTexDictionary* dict = reinterpret_cast<RwTexDictionary*>(
            reinterpret_cast<char*>(link) - 0x20);
        if (RwTexture* texture = FindInDict(dict, name))
            return texture;
    }
    return nullptr;
}

static RwBool TextureDefaultMipmapName(char* name, char* maskName,
                                       uint8 mipLevel, int32 /*format*/) {
    // TERAMATI 0x2756B0: (uint8)(mipLevel - 1) >= 15 branches
    // past both strcat calls, so level 0 and levels >= 16 leave
    // name/maskName untouched (r5 texture: orig 'brick/mask').
    if ((uint8)(mipLevel - 1) >= 15)
        return 1;
    char suffix[3];
    suffix[0] = 'm';
    suffix[1] = "0123456789abcdef"[mipLevel];
    suffix[2] = '\0';
    EngineFn<StrcatFn>(0x1F0)(name, suffix);
    if (maskName && maskName[0])
        EngineFn<StrcatFn>(0x1F0)(maskName, suffix);
    return 1;
}

static void PalettizeImage(RwImage** image, int32 depth) {
    rwPalQuant palQuant;
    RwRGBA palette[256];
    if (!_rwPalQuantInit(&palQuant))
        return;
    _rwPalQuantAddImage(&palQuant, *image, 1.0f);
    int32 numEntries = (int32)(1ull << ((uint32)depth & 63));
    _rwPalQuantResolvePalette(palette, numEntries, &palQuant);
    RwImage* newImage =
        RwImageCreate((*image)->width, (*image)->height, depth);
    if (!newImage)
        return; // palQuant not terminated on this path (quirk)
    RwImageAllocatePixels(newImage);
    _rwPalQuantMatchImage(newImage->cpPixels, newImage->stride,
                          newImage->depth, 0, &palQuant, *image);
    std::memcpy(newImage->palette, palette, (size_t)numEntries * 4);
    RwImageDestroy(*image);
    *image = newImage;
    _rwPalQuantTerm(&palQuant);
}

static RwBool PalettizeMipmaps(RwRGBA* palette, RwImage* baseImage,
                               RwImage** images, int32 numImages,
                               int32 depth) {
    if (images[0]->palette) {
        // Reuse the first palette when every level shares it. The
        // i = 0x40 sentinel on mismatch/null is TERAMATI, including
        // its interaction with numImages around 64/65 (quirk).
        int32 i = 1;
        if (numImages >= 2) {
            for (; i < numImages; i++) {
                RwRGBA* levelPalette = images[i]->palette;
                if (!levelPalette) {
                    i = 0x40;
                    if (i == numImages)
                        goto copyPalette;
                    goto quantize;
                }
                if (depth != 31) {
                    int32 entries = (int32)(1u << (depth & 31));
                    int32 j;
                    for (j = 0; j < entries; j++) {
                        if (std::memcmp(&images[0]->palette[j],
                                        &levelPalette[j], 4) != 0)
                            break;
                    }
                    if (j < entries)
                        i = 0x40;
                }
            }
        }
        if (i != numImages)
            goto quantize;
    copyPalette:
        std::memcpy(palette, images[0]->palette,
                    (size_t)(4ull << ((uint32)images[0]->depth & 63)));
        return 1;
    }
quantize:;
    rwPalQuant palQuant;
    if (!_rwPalQuantInit(&palQuant))
        return 0;
    if (numImages >= 1) {
        for (int32 i = 0; i < numImages; i++)
            _rwPalQuantAddImage(&palQuant, images[i], 1.0f);
    }
    _rwPalQuantResolvePalette(palette, (int32)(1u << (depth & 31)), &palQuant);
    if (numImages >= 1) {
        for (int32 i = 0; i < numImages; i++) {
            RwImage* oldImage = images[i];
            RwImage* newImage =
                RwImageCreate(oldImage->width, oldImage->height, depth);
            if (!newImage)
                return 0; // palQuant not terminated (quirk)
            RwImageAllocatePixels(newImage);
            _rwPalQuantMatchImage(newImage->cpPixels, newImage->stride,
                                  newImage->depth, 0, &palQuant, oldImage);
            newImage->palette = palette;
            images[i] = newImage;
            if (oldImage != baseImage)
                RwImageDestroy(oldImage);
        }
    }
    _rwPalQuantTerm(&palQuant);
    return 1;
}

static RwImage* TextureImageReadAndSize(const char* name,
                                        const char* maskName, int32 format,
                                        int32* width, int32* height,
                                        int32* depth, int32* flags) {
    char nameBuffer[256];
    char maskBuffer[256];
    CopyNameChecked(nameBuffer, name, 256);
    if (const char* ext = RwImageFindFileType(name))
        EngineFn<StrcatFn>(0x1F0)(nameBuffer, ext);
    maskBuffer[0] = '\0';
    if (maskName && maskName[0]) {
        CopyNameChecked(maskBuffer, maskName, 256);
        if (const char* ext = RwImageFindFileType(maskName))
            EngineFn<StrcatFn>(0x1F0)(maskBuffer, ext);
    }
    RwImage* image = RwImageReadMaskedImage(nameBuffer, maskBuffer);
    if (!image)
        return nullptr;
    if (*width == 0 || *height == 0) {
        if (!RwImageFindRasterFormat(image, format, width, height, depth,
                                     flags)) {
            RwImageDestroy(image);
            RwError error;
            error.pluginID = 0;
            error.errorCode = _rwerror((int32)0x80000009);
            RwErrorSet(&error);
            return nullptr;
        }
    }
    if (image->width == *width && image->height == *height)
        return image;
    int32 imageDepth = image->depth;
    RwImage* srcImage;
    if (imageDepth == 32) {
        srcImage = image;
    } else {
        srcImage = RwImageCreate(image->width, image->height, 32);
        if (!srcImage) {
            RwImageDestroy(image);
            return nullptr;
        }
        if (!RwImageAllocatePixels(srcImage)) {
            RwImageDestroy(srcImage);
            RwImageDestroy(image);
            return nullptr;
        }
        RwImageCopy(srcImage, image);
        RwImageDestroy(image);
    }
    RwImage* dstImage = RwImageCreate(*width, *height, 32);
    if (!dstImage) {
        RwImageDestroy(srcImage);
        return nullptr;
    }
    if (!RwImageAllocatePixels(dstImage)) {
        RwImageDestroy(dstImage);
        RwImageDestroy(srcImage);
        return nullptr;
    }
    RwImageResample(dstImage, srcImage);
    RwImageDestroy(srcImage);
    image = dstImage;
    if (imageDepth == 8)
        PalettizeImage(&image, 8);
    else if (imageDepth == 4)
        PalettizeImage(&image, 4);
    return image;
}

static RwRaster* TextureRasterDefaultBuildMipmaps(RwRaster* raster,
                                                  RwImage* image) {
    RwImage* images[16]; // 0x80 bytes in the original (TERAMATI)
    RwImage* curImage;
    if (image && image->depth == 32) {
        curImage = image;
    } else {
        curImage = RwImageCreate(raster->width, raster->height, 32);
        if (!curImage)
            return nullptr;
        if (!RwImageAllocatePixels(curImage))
            return nullptr; // curImage leaked on this path (quirk)
        if (image)
            RwImageCopy(curImage, image);
        else
            RwImageSetFromRaster(curImage, raster);
    }
    images[0] = curImage;
    uint8 savedFormatBit = RasterCFormat(raster) & 0x10;
    RasterCFormat(raster) &= (uint8)~0x10;
    int32 numLevels = RwRasterGetNumLevels(raster);
    if (numLevels >= 2) {
        for (int32 level = 1; level < numLevels; level++) {
            images[level] = nullptr;
            if (!RwRasterLock(raster, (uint8)level, 2)) {
                for (int32 i = level - 1; i >= 0; i--)
                    if (images[i] != image)
                        RwImageDestroy(images[i]);
                RasterCFormat(raster) |= savedFormatBit;
                return nullptr;
            }
            curImage = RwImageCreateResample(curImage, raster->width,
                                             raster->height);
            images[level] = curImage;
            RwRasterUnlock(raster);
            if (!curImage) {
                for (int32 i = level - 1; i >= 0; i--)
                    if (images[i] != image)
                        RwImageDestroy(images[i]);
                RasterCFormat(raster) |= savedFormatBit;
                return nullptr;
            }
        }
    }
    RwRGBA palette[256];
    if ((RasterCFormat(raster) << 8) & 0x6000) {
        int32 depth = (RasterCFormat(raster) << 8) & 0x4000 ? 4 : 8;
        RwBool ok = PalettizeMipmaps(palette, image, images, numLevels,
                                     depth);
        if (numLevels >= 1 && !ok) {
            if (images[0] != image)
                RwImageDestroy(images[0]);
            RasterCFormat(raster) |= savedFormatBit;
            return nullptr;
        }
        if (numLevels >= 1)
            RwImageGammaCorrect(images[0]);
    } else if (numLevels >= 1) {
        for (int32 i = 0; i < numLevels; i++)
            RwImageGammaCorrect(images[i]);
    }
    if (numLevels >= 1) {
        for (int32 i = 0; i < numLevels; i++) {
            if (RwRasterLock(raster, (uint8)i, 5)) {
                RwRasterSetFromImage(raster, images[i]); // result ignored
                RwRasterUnlock(raster);
            }
            if (images[i] != image)
                RwImageDestroy(images[i]);
        }
    }
    RasterCFormat(raster) |= savedFormatBit;
    return raster;
}

static RwTexture* TextureDefaultRead(const char* name, const char* maskName) {
    RwTextureGlobals* module = Module();
    char nameBuffer[256];
    char maskBuffer[256];
    CopyNameChecked(nameBuffer, name, 256);
    maskBuffer[0] = '\0';
    if (maskName && maskName[0])
        CopyNameChecked(maskBuffer, maskName, 256);
    int32 format;
    if (module->mipmapping)
        format = module->autoMipmapping ? 0x9004 : 0x8004;
    else
        format = 4;
    if (module->mipmapName)
        module->mipmapName(nameBuffer, maskBuffer, 0, format);
    int32 width = 0, height = 0, depth = 0, flags = 0;
    RwImage* image = TextureImageReadAndSize(nameBuffer, maskBuffer, format,
                                             &width, &height, &depth,
                                             &flags);
    if (!image)
        return nullptr;
    RwRaster* raster = RwRasterCreate(width, height, depth, flags);
    if (!raster) {
        RwImageDestroy(image);
        return nullptr;
    }
    RwImage* images[16]; // 0x80 bytes in the original (TERAMATI)
    RwRGBA palette[256];
    if (module->mipmapping) {
        if (!(flags & 0x8000)) {
            RwImageGammaCorrect(image);
            goto setFromImage;
        }
        if (flags & 0x1000)
            goto setFromImage;
        {
            int32 numLevels = RwRasterGetNumLevels(raster);
            images[0] = image;
            if (numLevels > 1) {
                for (int32 level = 1; level < numLevels; level++) {
                    CopyNameChecked(nameBuffer, name, 256);
                    maskBuffer[0] = '\0';
                    if (maskName && maskName[0])
                        CopyNameChecked(maskBuffer, maskName, 256);
                    if (module->mipmapName)
                        module->mipmapName(nameBuffer, maskBuffer,
                                           (uint8)level, format);
                    RwRasterLock(raster, (uint8)level, 5);
                    width = raster->width;
                    height = raster->height;
                    depth = raster->depth;
                    flags = (RasterCFormat(raster) << 8) |
                            RasterCType(raster);
                    RwRasterUnlock(raster);
                    images[level] = TextureImageReadAndSize(
                        nameBuffer, maskBuffer, format, &width, &height,
                        &depth, &flags);
                    if (!images[level]) {
                        for (int32 i = level - 1; i >= 0; i--)
                            RwImageDestroy(images[i]);
                        RwRasterDestroy(raster);
                        return nullptr;
                    }
                }
            }
            if ((RasterCFormat(raster) << 8) & 0x6000) {
                int32 palDepth =
                    (RasterCFormat(raster) << 8) & 0x4000 ? 4 : 8;
                PalettizeMipmaps(palette, nullptr, images, numLevels,
                                 palDepth);
                RwImageGammaCorrect(images[0]);
            } else if (numLevels >= 1) {
                for (int32 i = 0; i < numLevels; i++)
                    RwImageGammaCorrect(images[i]);
            }
            if (numLevels >= 1) {
                for (int32 i = 0; i < numLevels; i++) {
                    if (RwRasterLock(raster, (uint8)i, 5)) {
                        if (!RwRasterSetFromImage(raster, images[i])) {
                            for (int32 j = i; j < numLevels; j++)
                                RwImageDestroy(images[j]);
                            RwRasterDestroy(raster);
                            return nullptr;
                        }
                        RwRasterUnlock(raster);
                    }
                    RwImageDestroy(images[i]);
                }
            }
            goto createTexture;
        }
    }
    if ((RasterCFormat(raster) << 8) & 0x6000) {
        int32 palDepth = (RasterCFormat(raster) << 8) & 0x4000 ? 4 : 8;
        RwImage* single = image;
        PalettizeMipmaps(palette, nullptr, &single, 1, palDepth);
        image = single;
        image->palette = palette;
    }
    RwImageGammaCorrect(image);
setFromImage:
    if (!RwRasterSetFromImage(raster, image)) {
        RwRasterDestroy(raster);
        RwImageDestroy(image);
        return nullptr;
    }
    RwImageDestroy(image);
createTexture:;
    RwTexture* texture = CreateTextureFromRaster(raster);
    if (!texture) {
        RwRasterDestroy(raster);
        return nullptr;
    }
    RwTextureSetName(texture, name);
    RwTextureSetMaskName(texture, maskName ? maskName : "");
    return texture;
}
