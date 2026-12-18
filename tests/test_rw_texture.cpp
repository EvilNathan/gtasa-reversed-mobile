// Host tests for RwTexture (batextur.cpp). No device, no game
// process. Symbols already reversed elsewhere
// (TextureDatabaseRuntime) are stubbed weak at the front so this TU
// links standalone; the not-yet-reversed RenderWare externals get
// strong recording fakes with the original mangled names.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwTexture.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording state ----------------------------------------------
static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}

// ---- weak stubs: already reversed ---------------------------------
static RwTexture* g_dbTexture = nullptr;
static void* g_canUnloadEntry = nullptr;
__attribute__((weak)) RwTexture*
TextureDatabaseRuntime::GetTexture(const char* name) {
    Log(std::string("dbGetTexture:") + name);
    return g_dbTexture;
}
__attribute__((weak)) void TextureDatabaseRuntime::CanUnloadTextureEntry(
    TextureDatabaseEntry* entry) {
    g_canUnloadEntry = entry;
    Log("canUnload");
}

// ---- strong fakes: not yet reversed -------------------------------
struct FakeFreeList {
    int32 entrySize;
    int32 entriesPerBlock;
    int32 alignment;
    int32 preallocBlocks;
};
static FakeFreeList g_textureFreeList, g_dictFreeList;
static int g_failFreeListCreateEntrySize = -1;
static bool g_failAlloc = false;

RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* /*storage*/) {
    Log("freeListCreate:" + std::to_string(entrySize) + ":" +
        std::to_string(entriesPerBlock) + ":" +
        std::to_string(alignment) + ":" + std::to_string(preallocBlocks));
    if (entrySize == g_failFreeListCreateEntrySize)
        return nullptr;
    FakeFreeList* fl =
        entrySize == 104 ? &g_textureFreeList : &g_dictFreeList;
    *fl = {entrySize, entriesPerBlock, alignment, preallocBlocks};
    return reinterpret_cast<RwFreeList*>(fl);
}
RwBool RwFreeListDestroy(RwFreeList* freeList) {
    Log("freeListDestroy:" +
        std::to_string(reinterpret_cast<FakeFreeList*>(freeList)->entrySize));
    return 1;
}
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* /*object*/) {
    Log(registry == &textureTKList ? "initObject:texture"
                                   : "initObject:dict");
}
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* /*object*/) {
    Log(registry == &textureTKList ? "deInitObject:texture"
                                   : "deInitObject:dict");
}
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry, int32 size,
                                 uint32 pluginID,
                                 RwPluginObjectConstructor,
                                 RwPluginObjectDestructor,
                                 RwPluginObjectCopy) {
    Log(std::string("addPlugin:") +
        (registry == &textureTKList ? "texture" : "dict") + ":" +
        std::to_string(size) + ":" + std::to_string(pluginID));
    return 0x68;
}
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry* registry,
                                       uint32 pluginID) {
    Log(std::string("pluginOffset:") +
        (registry == &textureTKList ? "texture" : "dict") + ":" +
        std::to_string(pluginID));
    return 0x30;
}
static int32 g_lastErrorCode = 0;
int32 _rwerror(int32 code, ...) {
    g_lastErrorCode = code;
    Log("rwerror");
    return 777;
}
void RwErrorSet(RwError* error) {
    Log("errorSet:" + std::to_string(error->pluginID) + ":" +
        std::to_string(error->errorCode));
}

// Images / rasters.
static RwImage* MakeImage(int32 w, int32 h, int32 d) {
    RwImage* image = new RwImage{};
    image->width = w;
    image->height = h;
    image->depth = d;
    image->stride = w * (d / 8 > 0 ? d / 8 : 1);
    return image;
}
static RwRaster* MakeRaster(int32 w, int32 h, int32 d, uint8 cType,
                            uint8 cFormat) {
    RwRaster* raster =
        reinterpret_cast<RwRaster*>(std::calloc(1, sizeof(RwRaster)));
    raster->width = w;
    raster->height = h;
    raster->depth = d;
    reinterpret_cast<uint8*>(raster)[0x2C] = cType;
    reinterpret_cast<uint8*>(raster)[0x2E] = cFormat;
    return raster;
}
RwImage* RwImageCreate(int32 w, int32 h, int32 d) {
    Log("imageCreate:" + std::to_string(w) + "x" + std::to_string(h) +
        "x" + std::to_string(d));
    return MakeImage(w, h, d);
}
RwBool RwImageDestroy(RwImage* image) {
    Log("imageDestroy");
    if (image) {
        delete[] image->cpPixels;
        // palette may point at a caller stack buffer (TERAMATI in
        // PalettizeMipmaps); the fake does not free it.
        delete image;
    }
    return 1;
}
RwImage* RwImageAllocatePixels(RwImage* image) {
    Log("imageAllocPixels");
    image->cpPixels = new uint8[image->stride * image->height]();
    if (image->depth <= 8)
        image->palette = new RwRGBA[256]();
    return image;
}
RwImage* RwImageCopy(RwImage* dst, const RwImage*) {
    Log("imageCopy");
    return dst;
}
RwImage* RwImageResample(RwImage* dst, const RwImage*) {
    Log("imageResample");
    return dst;
}
RwImage* RwImageCreateResample(const RwImage* image, int32 w, int32 h) {
    Log("imageCreateResample:" + std::to_string(w) + "x" +
        std::to_string(h));
    RwImage* result = MakeImage(w / 2, h / 2, image->depth);
    result->cpPixels = new uint8[result->stride * result->height]();
    return result;
}
RwImage* RwImageGammaCorrect(RwImage* image) {
    Log("gammaCorrect");
    return image;
}
const char* RwImageFindFileType(const char* name) {
    Log(std::string("findFileType:") + name);
    return std::strncmp(name, "tex", 3) == 0 ? ".bmp" : nullptr;
}
static int32 g_readImageW = 64, g_readImageH = 64, g_readImageD = 32;
static bool g_readImageNull = false;
RwImage* RwImageReadMaskedImage(const char* name, const char* maskName) {
    Log(std::string("readMasked:") + name + "|" + maskName);
    if (g_readImageNull)
        return nullptr;
    RwImage* image = MakeImage(g_readImageW, g_readImageH, g_readImageD);
    image->cpPixels = new uint8[image->stride * image->height]();
    return image;
}
static int32 g_formatFlags = 4;
static bool g_findFormatNull = false;
RwImage* RwImageFindRasterFormat(RwImage* image, int32 format, int32* w,
                                 int32* h, int32* d, int32* flags) {
    Log("findRasterFormat:" + std::to_string(format));
    if (g_findFormatNull)
        return nullptr;
    *w = 64;
    *h = 64;
    *d = 32;
    *flags = g_formatFlags;
    return image;
}
RwImage* RwImageSetFromRaster(RwImage* image, RwRaster*) {
    Log("imageSetFromRaster");
    return image;
}
static uint8 g_rasterCType = 5, g_rasterCFormat = 0;
RwRaster* RwRasterCreate(int32 w, int32 h, int32 d, int32 flags) {
    Log("rasterCreate:" + std::to_string(w) + "x" + std::to_string(h) +
        "x" + std::to_string(d) + ":" + std::to_string(flags));
    return MakeRaster(w, h, d, g_rasterCType, g_rasterCFormat);
}
RwBool RwRasterDestroy(RwRaster* raster) {
    Log("rasterDestroy");
    std::free(raster);
    return 1;
}
static int32 g_numLevels = 1;
static uint8 g_lockPixels[16];
uint8* RwRasterLock(RwRaster* raster, uint8 level, int32 mode) {
    Log("rasterLock:" + std::to_string(level) + ":" +
        std::to_string(mode));
    if (level > 0) {
        raster->width = 64 >> level;
        raster->height = 64 >> level;
    }
    return g_lockPixels;
}
RwRaster* RwRasterUnlock(RwRaster* raster) {
    Log("rasterUnlock");
    return raster;
}
int32 RwRasterGetNumLevels(RwRaster*) {
    Log("rasterNumLevels");
    return g_numLevels;
}
static bool g_setFromImageNull = false;
RwRaster* RwRasterSetFromImage(RwRaster* raster, RwImage*) {
    Log("rasterSetFromImage");
    return g_setFromImageNull ? nullptr : raster;
}
static bool g_palQuantInitOk = true;
RwBool _rwPalQuantInit(rwPalQuant*) {
    Log("palQuantInit");
    return g_palQuantInitOk ? 1 : 0;
}
void _rwPalQuantTerm(rwPalQuant*) { Log("palQuantTerm"); }
void _rwPalQuantAddImage(rwPalQuant*, RwImage*, float weight) {
    Log("palQuantAdd:" + std::to_string((int)weight));
}
void _rwPalQuantResolvePalette(RwRGBA* palette, int32 numEntries,
                               rwPalQuant*) {
    Log("palQuantResolve:" + std::to_string(numEntries));
    for (int32 i = 0; i < numEntries && i < 256; i++)
        palette[i] = {(uint8)i, (uint8)i, (uint8)i, 255};
}
void _rwPalQuantMatchImage(uint8*, int32 stride, int32 depth, int32,
                           rwPalQuant*, RwImage*) {
    Log("palQuantMatch:" + std::to_string(stride) + ":" +
        std::to_string(depth));
}

// ---- fake engine ---------------------------------------------------
alignas(8) static uint8 g_engine[0x400];
static void SetEngineFn(int32 offset, const void* fn) {
    std::memcpy(g_engine + offset, &fn, sizeof(fn));
}
static void* FakeFreeListAlloc(RwFreeList* freeList) {
    Log("freeListAlloc:" +
        std::to_string(reinterpret_cast<FakeFreeList*>(freeList)->entrySize));
    if (g_failAlloc)
        return nullptr;
    return std::calloc(
        1, reinterpret_cast<FakeFreeList*>(freeList)->entrySize + 64);
}
static void FakeFreeListFree(RwFreeList* freeList, void* entry) {
    Log("freeListFree:" +
        std::to_string(reinterpret_cast<FakeFreeList*>(freeList)->entrySize));
    std::free(entry);
}
static bool g_setRasterOk = true;
static RwBool FakeSetRaster(RwTexture* texture, RwRaster* raster, int32) {
    Log("engineSetRaster");
    if (g_setRasterOk)
        texture->raster = raster;
    return g_setRasterOk ? 1 : 0;
}
static void FakeFree(void* ptr) {
    Log(ptr ? "engineFree" : "engineFree:null");
}
static RwTextureGlobals* TestModule() {
    return reinterpret_cast<RwTextureGlobals*>(g_engine + 0x100);
}
static void SetupEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    SetEngineFn(0xC0, (const void*)&FakeSetRaster);
    SetEngineFn(0x1E8, (const void*)&std::strncpy);
    SetEngineFn(0x1F0, (const void*)&std::strcat);
    SetEngineFn(0x220, (const void*)&std::strlen);
    SetEngineFn(0x250, (const void*)&FakeFree);
    SetEngineFn(0x268, (const void*)&FakeFreeListAlloc);
    SetEngineFn(0x270, (const void*)&FakeFreeListFree);
}

int main() {
    SetupEngine();
    CHECK(_rwTextureOpen(g_engine, 0x100, 0) == g_engine);
    CHECK(Logged("freeListCreate:104:128:8:1"));
    CHECK(Logged("freeListCreate:48:5:8:1"));
    RwTexDictionary* dummy = RwTexDictionaryGetCurrent();
    CHECK(dummy != nullptr);
    CHECK(RwTexDictionaryGetNumTextures(dummy) == 0);
    CHECK(RwTextureGetFindCallBack() != nullptr);
    CHECK(RwTextureGetReadCallBack() != nullptr);
    CHECK(RwTextureGetMipmapGenerationCallBack() != nullptr);
    CHECK(RwTextureGetMipmapNameCallBack() != nullptr);
    CHECK(RwTextureGetMipmapping() == 0);
    CHECK(RwTextureGetAutoMipmapping() == 0);

    // Flags / callbacks roundtrip.
    CHECK(_rwTextureSetAutoMipMapState(1) == 1);
    CHECK(RwTextureGetMipmapping() == 1);
    CHECK(RwTextureGetAutoMipmapping() == 1);
    CHECK(_rwTextureGetAutoMipMapState() == 1);
    CHECK(RwTextureSetMipmapping(0) == 1);
    CHECK(RwTextureSetAutoMipmapping(0) == 1);

    // Create + naming (truncation error quirk).
    RwRaster* raster = MakeRaster(64, 64, 32, 5, 0);
    RwTexture* tex = RwTextureCreate(raster);
    CHECK(tex != nullptr && tex->raster == raster);
    CHECK(tex->refCount == 1);
    CHECK(tex->filterAddressing == 0x3302);
    RwRaster* raster2 = MakeRaster(32, 32, 32, 4, 0);
    RwTexture* tex2 = RwTextureCreate(raster2);
    CHECK(tex2->filterAddressing == 0x1102);
    g_log.clear();
    RwTextureSetName(tex, "abcdefghijklmnopqrstuvwxyz0123456789ABCD");
    CHECK(std::strlen(tex->name) == 31);
    CHECK(g_lastErrorCode == (int32)0x8000001E);
    CHECK(Logged("errorSet:0:777")); // pluginID 0 quirk
    RwTextureSetName(tex, "HeroTexture");
    RwTextureSetMaskName(tex, "HeroMask");
    CHECK(std::strcmp(tex->mask, "HeroMask") == 0);
    RwTextureSetName(tex2, "villain");

    // Dictionary membership.
    RwTexDictionary* dict = RwTexDictionaryCreate();
    CHECK(dict != nullptr);
    CHECK(RwTexDictionaryAddTexture(dict, tex) == tex);
    RwTexDictionaryAddTexture(dict, tex2);
    CHECK(RwTexDictionaryGetNumTextures(dict) == 2);
    CHECK(RwTexDictionaryFindNamedTexture(dict, "herotexture") == tex);
    CHECK(RwTexDictionaryFindNamedTexture(dict, "VILLAIN") == tex2);
    CHECK(RwTexDictionaryFindNamedTexture(dict, "nope") == nullptr);
    CHECK(RwTexDictionaryGetTextureByIndex(dict, 0) == tex2); // head insert
    CHECK(RwTexDictionaryGetTextureByIndex(dict, 1) == tex);
    CHECK(RwTexDictionaryGetTextureByIndex(dict, 2) == nullptr);
    CHECK(RwTexDictionaryGetTextureByIndex(dict, -1) == nullptr);
    int seen = 0;
    auto countCb = [](RwTexture* t, void* data) -> RwTexture* {
        (*(int*)data)++;
        return t;
    };
    CHECK(RwTexDictionaryForAllTextures(dict, countCb, &seen) == dict);
    CHECK(seen == 2);
    seen = 0;
    auto stopCb = [](RwTexture*, void* data) -> RwTexture* {
        (*(int*)data)++;
        return nullptr;
    };
    RwTexDictionaryForAllTextures(dict, stopCb, &seen);
    CHECK(seen == 1);
    int dictCount = 0;
    auto dictCb = [](RwTexDictionary* d, void* data) -> RwTexDictionary* {
        (*(int*)data)++;
        return d;
    };
    CHECK(RwTexDictionaryForAllTexDictionaries(dictCb, &dictCount) == 1);
    CHECK(dictCount == 2); // dummy + dict
    CHECK(RwTexDictionaryRemoveTexture(tex2) == tex2);
    CHECK(tex2->dict == nullptr);
    CHECK(RwTexDictionaryGetNumTextures(dict) == 1);
    RwTexDictionaryAddTexture(dict, tex2);

    // Default find: current dict only, else all dicts.
    RwTexDictionarySetCurrent(dict);
    CHECK(RwTextureGetFindCallBack()("HEROTEXTURE") == tex);
    RwTexDictionarySetCurrent(nullptr);
    CHECK(RwTextureGetFindCallBack()("villain") == tex2);
    RwTexDictionarySetCurrent(dummy);
    CHECK(RwTextureGetFindCallBack()("villain") == nullptr);

    // RwTextureRead paths.
    g_dbTexture = tex;
    tex->refCount = 5;
    CHECK(RwTextureRead("HeroTexture", nullptr) == tex);
    CHECK(tex->refCount == 6); // bumped
    g_dbTexture = nullptr;
    RwTexDictionarySetCurrent(dict);
    CHECK(RwTextureRead("villain", nullptr) == tex2);
    CHECK(tex2->refCount == 2); // find callback bump
    tex2->refCount = 1;
    tex->refCount = 1;

    // Destroy semantics.
    tex->refCount = 3;
    CHECK(RwTextureDestroy(tex) == 1);
    CHECK(tex->refCount == 2);
    void* fakeEntry = (void*)0x1234;
    std::memcpy((char*)raster + 0x38, &fakeEntry, sizeof(fakeEntry));
    CHECK(RwTextureDestroy(tex) == 1); // -> 1, notify
    CHECK(tex->refCount == 1);
    CHECK(g_canUnloadEntry == fakeEntry);
    g_canUnloadEntry = nullptr;
    CHECK(RwTextureDestroy(tex) == 1); // <=0 but dbEntry: reset to 1
    CHECK(tex->refCount == 1);
    CHECK(g_canUnloadEntry == fakeEntry);
    void* nullEntry = nullptr;
    std::memcpy((char*)raster + 0x38, &nullEntry, sizeof(nullEntry));
    g_log.clear();
    CHECK(RwTextureDestroy(tex) == 1); // annihilate
    CHECK(Logged("deInitObject:texture"));
    CHECK(Logged("rasterDestroy"));
    CHECK(Logged("freeListFree:104"));
    CHECK(RwTexDictionaryGetNumTextures(dict) == 1);

    // SetRaster.
    RwRaster* raster3 = MakeRaster(16, 16, 32, 5, 0);
    CHECK(RwTextureSetRaster(tex2, raster3) == tex2);
    CHECK(tex2->raster == raster3);
    g_setRasterOk = false;
    CHECK(RwTextureSetRaster(tex2, raster3) == nullptr);
    g_setRasterOk = true;
    CHECK(RwTextureSetRaster(tex2, nullptr) == tex2);
    CHECK(tex2->raster == nullptr);
    std::free(raster3);
    std::free(raster2);
    tex2->raster = nullptr;

    // Plugins.
    CHECK(RwTextureRegisterPlugin(8, 0x123, nullptr, nullptr, nullptr) ==
          0x68);
    CHECK(Logged("addPlugin:texture:8:291"));
    CHECK(RwTexDictionaryRegisterPlugin(4, 7, nullptr, nullptr, nullptr) ==
          0x68);
    CHECK(RwTextureGetPluginOffset(0x123) == 0x30);
    CHECK(RwTexDictionaryGetPluginOffset(7) == 0x30);
    CHECK(RwTextureValidatePlugins(tex2) == 1);
    CHECK(RwTexDictionaryValidatePlugins(dict) == 1);

    // Mipmap naming (default callback).
    char nameBuf[64] = "tex", maskBuf[64] = "mask";
    CHECK(RwTextureGenerateMipmapName(nameBuf, maskBuf, 1, 0) == 1);
    CHECK(std::strcmp(nameBuf, "texm1") == 0);
    CHECK(std::strcmp(maskBuf, "maskm1") == 0);
    std::strcpy(nameBuf, "tex");
    RwTextureGenerateMipmapName(nameBuf, nullptr, 15, 0);
    CHECK(std::strcmp(nameBuf, "texmf") == 0);
    // Level 0 and >= 16 skip both strcat calls entirely
    // (TERAMATI 0x2756D0: cmp (level-1)&0xff, #0xf; b.hs past
    // the appends), so the name is left untouched.
    std::strcpy(nameBuf, "tex");
    RwTextureGenerateMipmapName(nameBuf, nullptr, 16, 0);
    CHECK(std::strcmp(nameBuf, "tex") == 0);
    std::strcpy(nameBuf, "tex");
    RwTextureGenerateMipmapName(nameBuf, nullptr, 0, 0);
    CHECK(std::strcmp(nameBuf, "tex") == 0);
    RwTextureCallBackMipmapName savedNameCb =
        RwTextureGetMipmapNameCallBack();
    RwTextureSetMipmapNameCallBack(nullptr);
    CHECK(RwTextureGenerateMipmapName(nameBuf, nullptr, 1, 0) == 0);
    RwTextureSetMipmapNameCallBack(savedNameCb);

    // BuildMipmaps through the generation callback.
    g_log.clear();
    g_numLevels = 3;
    RwRaster* mipRaster = MakeRaster(64, 64, 32, 5, 0x10);
    RwImage* mipImage = MakeImage(64, 64, 32);
    mipImage->cpPixels = new uint8[64 * 64 * 4]();
    CHECK(RwTextureRasterGenerateMipmaps(mipRaster, mipImage) == 1);
    CHECK(LogCount("rasterLock:1:2") == 1);
    CHECK(LogCount("rasterLock:2:2") == 1);
    CHECK(LogCount("imageCreateResample") == 2);
    CHECK(LogCount("gammaCorrect") == 3);
    CHECK(LogCount("rasterSetFromImage") == 3);
    CHECK(LogCount("imageDestroy") == 2); // resamples only, not input
    CHECK((reinterpret_cast<uint8*>(mipRaster)[0x2E] & 0x10) != 0);
    RwImageDestroy(mipImage);
    std::free(mipRaster);

    // BuildMipmaps palettized (cFormat palette bits, depth 4).
    g_log.clear();
    g_numLevels = 2;
    RwRaster* palRaster = MakeRaster(64, 64, 32, 5, 0x40);
    RwImage* palImage = MakeImage(64, 64, 32);
    palImage->cpPixels = new uint8[64 * 64 * 4]();
    CHECK(RwTextureRasterGenerateMipmaps(palRaster, palImage) == 1);
    CHECK(Logged("palQuantInit"));
    CHECK(Logged("palQuantResolve:16"));
    CHECK(LogCount("palQuantMatch") == 2);
    CHECK(LogCount("gammaCorrect") == 1); // level 0 only
    RwImageDestroy(palImage);
    std::free(palRaster);

    // DefaultRead, no mipmapping.
    g_log.clear();
    g_readImageW = g_readImageH = 64;
    g_readImageD = 32;
    g_formatFlags = 4;
    g_rasterCFormat = 0;
    RwTexture* readTex = RwTextureGetReadCallBack()("tex", nullptr);
    CHECK(readTex != nullptr);
    CHECK(Logged("readMasked:tex.bmp|")); // level 0: no suffix, + ext
    CHECK(Logged("findRasterFormat:4"));
    CHECK(std::strcmp(readTex->name, "tex") == 0);
    CHECK(std::strcmp(readTex->mask, "") == 0);
    CHECK(readTex->refCount == 1);
    RwRasterDestroy(readTex->raster);
    readTex->raster = nullptr;
    TextureAnnihilate(readTex);

    // DefaultRead, mipmapping + auto: format 0x9004, level names.
    g_log.clear();
    RwTextureSetMipmapping(1);
    RwTextureSetAutoMipmapping(1);
    g_formatFlags = 0x8000;
    g_numLevels = 2;
    RwTexture* mipTex = RwTextureGetReadCallBack()("tex", "mask");
    CHECK(mipTex != nullptr);
    CHECK(Logged("findRasterFormat:36868")); // 0x9004
    CHECK(Logged("readMasked:texm1.bmp|maskm1"));
    CHECK(LogCount("rasterSetFromImage") == 2);
    RwTextureSetMipmapping(0);
    RwTextureSetAutoMipmapping(0);
    RwRasterDestroy(mipTex->raster);
    mipTex->raster = nullptr;
    TextureAnnihilate(mipTex);

    // DefaultRead resize + palettize (depth 8 image, 32x32 -> 64x64).
    g_log.clear();
    g_readImageW = g_readImageH = 32;
    g_readImageD = 8;
    g_formatFlags = 4;
    RwTexture* resized = RwTextureGetReadCallBack()("small", nullptr);
    CHECK(resized != nullptr);
    CHECK(Logged("imageResample"));
    CHECK(Logged("palQuantResolve:256"));
    RwRasterDestroy(resized->raster);
    resized->raster = nullptr;
    TextureAnnihilate(resized);
    g_readImageW = g_readImageH = 64;
    g_readImageD = 32;

    // Read failure paths.
    g_readImageNull = true;
    CHECK(RwTextureGetReadCallBack()("missing", nullptr) == nullptr);
    g_readImageNull = false;
    g_findFormatNull = true;
    CHECK(RwTextureGetReadCallBack()("tex", nullptr) == nullptr);
    CHECK(g_lastErrorCode == (int32)0x80000009);
    g_findFormatNull = false;

    // Dict destroy destroys its textures and clears current.
    RwTexDictionarySetCurrent(dict);
    g_log.clear();
    CHECK(RwTexDictionaryDestroy(dict) == 1);
    CHECK(RwTexDictionaryGetCurrent() == nullptr);
    CHECK(Logged("deInitObject:dict"));
    CHECK(Logged("freeListFree:48"));

    // Close: field40 freed, dummy + freelists destroyed.
    TestModule()->field40 = (void*)0x999;
    TestModule()->field48 = 7;
    g_log.clear();
    CHECK(_rwTextureClose(g_engine, 0x100, 0) == g_engine);
    CHECK(Logged("engineFree"));
    CHECK(Logged("freeListDestroy:104"));
    CHECK(Logged("freeListDestroy:48"));
    CHECK(TestModule()->textureFreeList == nullptr);
    CHECK(TestModule()->texDictFreeList == nullptr);

    // Reopen with custom free-list params, then open failure path.
    RwTextureSetFreeListCreateParams(64, 2);
    RwTexDictionarySetFreeListCreateParams(9, 3);
    g_log.clear();
    CHECK(_rwTextureOpen(g_engine, 0x100, 0) == g_engine);
    CHECK(Logged("freeListCreate:104:64:8:2"));
    CHECK(Logged("freeListCreate:48:9:8:3"));
    CHECK(_rwTextureClose(g_engine, 0x100, 0) == g_engine);
    g_failFreeListCreateEntrySize = 48;
    g_log.clear();
    CHECK(_rwTextureOpen(g_engine, 0x100, 0) == nullptr);
    CHECK(Logged("freeListDestroy:104")); // first list rolled back
    g_failFreeListCreateEntrySize = -1;

    if (failures == 0)
        std::printf("test_rw_texture: all checks passed\n");
    return failures ? 1 : 0;
}
