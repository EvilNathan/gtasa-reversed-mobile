// Host tests for RwImage (baimage.cpp). No device, no game
// process. RwEngineInstance (already reversed in RwTexture.cpp)
// is stubbed weak at the front so this TU links standalone; the
// not-yet-reversed RenderWare externals get strong recording
// fakes with the original mangled names. The engine function
// table inside the fake RwGlobals block is filled with recording
// libc-backed fakes at the TERAMATI offsets.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwImage.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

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

// ---- weak stub: already reversed ---------------------------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

// ---- strong fakes: not yet reversed ------------------------------
struct FakeFreeList {
    int32 entrySize;
    int32 entriesPerBlock;
    int32 alignment;
    int32 preallocBlocks;
    void* storage;
};
static FakeFreeList g_imageFreeList, g_formatFreeList;
static int g_failFreeListEntrySize = -1;

RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* storage) {
    Log("freeListCreate:" + std::to_string(entrySize) + ":" +
        std::to_string(entriesPerBlock) + ":" +
        std::to_string(alignment) + ":" +
        std::to_string(preallocBlocks));
    if (entrySize == g_failFreeListEntrySize)
        return nullptr;
    FakeFreeList* fl =
        entrySize == 40 ? &g_imageFreeList : &g_formatFreeList;
    *fl = {entrySize, entriesPerBlock, alignment, preallocBlocks,
           storage};
    return reinterpret_cast<RwFreeList*>(fl);
}
RwBool RwFreeListDestroy(RwFreeList* freeList) {
    Log("freeListDestroy:" +
        std::to_string(
            reinterpret_cast<FakeFreeList*>(freeList)->entrySize));
    return 1;
}
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object) {
    Log("pluginInit:" + std::to_string(registry->sizeOfStruct));
    std::memset(static_cast<char*>(object) + 40, 0x5A, 8);
}
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* /*object*/) {
    Log("pluginDeInit:" + std::to_string(registry->sizeOfStruct));
}
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry, int32 size,
                                 uint32 pluginID,
                                 RwPluginObjectConstructor,
                                 RwPluginObjectDestructor,
                                 RwPluginObjectCopy) {
    Log("pluginAdd:" + std::to_string(registry->sizeOfStruct) + ":" +
        std::to_string(size) + ":" + std::to_string(pluginID));
    return 40;
}
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry* registry,
                                       uint32 pluginID) {
    Log("pluginOffset:" + std::to_string(registry->sizeOfStruct) +
        ":" + std::to_string(pluginID));
    return 44;
}
static int32 g_lastErrorCode = 0;
static int32 g_lastErrorArg = 0;
int32 _rwerror(int32 code, ...) {
    g_lastErrorCode = code;
    Log("rwerror");
    return code;
}
void RwErrorSet(RwError* error) {
    Log("errorSet:" + std::to_string(error->pluginID));
    g_lastErrorArg = error->errorCode;
}
RwBool _rwpathisabsolute(const char* path) {
    return path[0] == '/' ? 1 : 0;
}

// Fake stream: byte buffer with a read cursor.
struct FakeStream {
    std::vector<uint8> data;
    size_t pos = 0;
    bool findChunkOk = true;
    bool headerOk = true;
};
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version) {
    Log("findChunk:" + std::to_string(type));
    *length = 0;
    *version = 0x36003;
    return reinterpret_cast<FakeStream*>(stream)->findChunkOk ? 1 : 0;
}
RwStream* RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    FakeStream* fake = reinterpret_cast<FakeStream*>(stream);
    Log("streamRead:" + std::to_string(length));
    std::memcpy(buffer, fake->data.data() + fake->pos, length);
    fake->pos += length;
    return stream;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    FakeStream* fake = reinterpret_cast<FakeStream*>(stream);
    Log("streamWrite:" + std::to_string(length));
    const uint8* bytes = static_cast<const uint8*>(buffer);
    fake->data.insert(fake->data.end(), bytes, bytes + length);
    return stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 length) {
    FakeStream* fake = reinterpret_cast<FakeStream*>(stream);
    Log("streamSkip:" + std::to_string(length));
    fake->pos += length;
    return stream;
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    Log("chunkHeader:" + std::to_string(type) + ":" +
        std::to_string(size) + ":" + std::to_string(version) + ":" +
        std::to_string(buildNum));
    return reinterpret_cast<FakeStream*>(stream)->headerOk ? stream
                                                           : nullptr;
}
void RwMemNative32(void* /*buffer*/, uint32 length) {
    Log("memNative32:" + std::to_string(length));
}
void RwMemLittleEndian32(void* /*buffer*/, uint32 length) {
    Log("memLittleEndian32:" + std::to_string(length));
}

// ---- fake engine block -------------------------------------------
alignas(16) static uint8 g_engine[0x1000];
static const int32 kGlobalsOffset = 0x400;
static rwImageGlobals* Globals() {
    return reinterpret_cast<rwImageGlobals*>(g_engine + kGlobalsOffset);
}
template <typename Fn>
static void SetEngineFn(int32 offset, Fn fn) {
    *reinterpret_cast<Fn*>(g_engine + offset) = fn;
}

static bool g_failMalloc = false;
static int g_mallocCount = 0;
static std::vector<std::string> g_existingFiles;
static void* FakeMalloc(uint64 size) {
    g_mallocCount++;
    if (g_failMalloc)
        return nullptr;
    return std::malloc(size);
}
static void FakeFree(void* ptr) { std::free(ptr); }
static void* FakeRealloc(void* ptr, uint64 size) {
    if (g_failMalloc)
        return nullptr;
    return std::realloc(ptr, size);
}
static void* FakeFreeListAlloc(RwFreeList* freeList) {
    FakeFreeList* fl = reinterpret_cast<FakeFreeList*>(freeList);
    Log("freeListAlloc:" + std::to_string(fl->entrySize));
    if (g_failMalloc)
        return nullptr;
    return std::calloc(1, fl->entrySize + 16);
}
static void FakeFreeListFree(RwFreeList* freeList, void* entry) {
    Log("freeListFree:" +
        std::to_string(
            reinterpret_cast<FakeFreeList*>(freeList)->entrySize));
    std::free(entry);
}
static RwBool FakeFexists(const char* name) {
    Log(std::string("fexists:") + name);
    for (auto& file : g_existingFiles)
        if (file == name)
            return 1;
    return 0;
}
static char* FakeStrlwr(char* str) {
    for (char* p = str; *p; p++)
        if (*p >= 'A' && *p <= 'Z')
            *p += 'a' - 'A';
    return str;
}
static void FakeRgbaToPixel(uint32* pixel, RwRGBA* rgba, int32 format) {
    Log("rgbaToPixel:" + std::to_string(format));
    *pixel = rgba->r | (rgba->g << 8) | (rgba->b << 16) |
             (rgba->a << 24);
}
static void FakeRgbaSetFromPixel(RwRGBA* rgba, uint32* pixel,
                                 int32 format) {
    Log("rgbaSetFromPixel:" + std::to_string(format));
    rgba->r = *pixel & 0xFF;
    rgba->g = (*pixel >> 8) & 0xFF;
    rgba->b = (*pixel >> 16) & 0xFF;
    rgba->a = (*pixel >> 24) & 0xFF;
}

static void SetupEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    SetEngineFn(0x90, &FakeRgbaToPixel);
    SetEngineFn(0x98, &FakeRgbaSetFromPixel);
    SetEngineFn(0x178, &FakeFexists);
    SetEngineFn(0x1E0, static_cast<char* (*)(char*, const char*)>(
                           &std::strcpy));
    SetEngineFn(0x1E8,
                static_cast<char* (*)(char*, const char*, size_t)>(
                    &std::strncpy));
    SetEngineFn(0x200, static_cast<const char* (*)(const char*, int)>(
                           &std::strrchr));
    SetEngineFn(0x208, static_cast<const char* (*)(const char*, int)>(
                           &std::strchr));
    SetEngineFn(0x210, static_cast<int (*)(const char*, const char*)>(
                           &std::strcmp));
    SetEngineFn(0x220,
                static_cast<size_t (*)(const char*)>(&std::strlen));
    SetEngineFn(0x230, &FakeStrlwr);
    SetEngineFn(0x248, &FakeMalloc);
    SetEngineFn(0x250, &FakeFree);
    SetEngineFn(0x258, &FakeRealloc);
    SetEngineFn(0x268, &FakeFreeListAlloc);
    SetEngineFn(0x270, &FakeFreeListFree);
}

static RwImage* g_readResult = nullptr;
static RwImage* FakeReadImage(const char* name) {
    Log(std::string("readImage:") + name);
    return g_readResult;
}
static RwImage* FakeWriteImage(RwImage* image, const char* name) {
    Log(std::string("writeImage:") + name);
    return image;
}

int main() {
    SetupEngine();
    int32 instance = 0;

    // Free-list params: format blockSize ignored (quirk).
    RwImageSetFreeListCreateParams(64, 2);
    RwImageFormatSetFreeListCreateParams(999, 3);

    // Open.
    CHECK(_rwImageOpen(&instance, kGlobalsOffset, 0x238) == &instance);
    CHECK(Logged("freeListCreate:40:64:4:2"));
    // Format free list reuses image blockSize 64, prealloc 3.
    CHECK(Logged("freeListCreate:64:64:4:3"));
    CHECK(Globals()->imagePath != nullptr);
    CHECK(Globals()->imagePath[0] == '\0');
    CHECK(Globals()->imagePathSize == 0x100);
    CHECK(Globals()->scratchMem != nullptr);
    CHECK(Globals()->scratchMemSize == 0x100);
    CHECK(Globals()->imageFormats == nullptr);
    CHECK(RwImageGetGamma() == 1.0f);
    CHECK(Globals()->gammaTable[0] == 0);
    CHECK(Globals()->gammaTable[128] == 128);
    CHECK(Globals()->gammaTable[255] == 255);
    CHECK(Globals()->invGammaTable[200] == 200);

    // Gamma.
    CHECK(RwImageSetGamma(2.0f) == 1);
    CHECK(RwImageGetGamma() == 2.0f);
    uint8 expectGamma = static_cast<uint8>(
        powf(128.0f / 255.0f, 0.5f) * 255.0f + 0.5f);
    uint8 expectInv = static_cast<uint8>(
        powf(128.0f / 255.0f, 2.0f) * 255.0f + 0.5f);
    CHECK(Globals()->gammaTable[128] == expectGamma);
    CHECK(Globals()->invGammaTable[128] == expectInv);
    CHECK(Globals()->gammaTable[0] == 0);

    // Gamma arrays + single RGBA (alpha untouched).
    RwRGBA src[2] = {{128, 64, 255, 77}, {0, 10, 20, 30}};
    RwRGBA dst[2] = {};
    _rwImageGammaCorrectArrayOfRGBA(dst, src, 2);
    CHECK(dst[0].r == expectGamma);
    CHECK(dst[0].a == 77);
    CHECK(dst[1].r == 0);
    _rwImageGammaUnCorrectArrayOfRGBA(dst, src, 1);
    CHECK(dst[0].r == expectInv);
    _rwImageGammaCorrectArrayOfRGBA(dst, src, 0);
    RwRGBA single = {128, 128, 128, 9};
    CHECK(RwRGBAGammaCorrect(&single) == &single);
    CHECK(single.r == expectGamma && single.a == 9);
    RwImageSetGamma(1.0f);

    // Create / allocate / free / destroy.
    RwImage* image = RwImageCreate(3, 2, 32);
    CHECK(image != nullptr);
    CHECK(image->flags == 0 && image->width == 3 &&
          image->height == 2 && image->depth == 32);
    CHECK(image->cpPixels == nullptr && image->palette == nullptr);
    CHECK(Logged("pluginInit:40"));
    CHECK(RwImageAllocatePixels(image) == image);
    CHECK(image->stride == 12);
    CHECK(image->palette == nullptr);
    CHECK(image->flags & 1);
    std::memset(image->cpPixels, 0xAB, 24);
    CHECK(RwImageFreePixels(image) == image);
    CHECK(image->cpPixels == nullptr && !(image->flags & 1));
    CHECK(RwImageAllocatePixels(image) == image);
    CHECK(RwImageDestroy(image) == 1);
    CHECK(Logged("pluginDeInit:40"));

    // Palettized allocate: palette after pixels.
    RwImage* pal = RwImageCreate(5, 2, 8);
    CHECK(RwImageAllocatePixels(pal) == pal);
    CHECK(pal->stride == 8);
    CHECK(reinterpret_cast<uint8*>(pal->palette) ==
          pal->cpPixels + 16);
    RwImage* pal4 = RwImageCreate(5, 2, 4);
    CHECK(RwImageAllocatePixels(pal4) == pal4);
    CHECK(pal4->stride == 8);
    CHECK(reinterpret_cast<uint8*>(pal4->palette) ==
          pal4->cpPixels + 16);

    // Allocate failure.
    RwImage* noMem = RwImageCreate(4, 4, 32);
    g_failMalloc = true;
    CHECK(RwImageAllocatePixels(noMem) == nullptr);
    g_failMalloc = false;
    CHECK(g_lastErrorCode == static_cast<int32>(0x80000013));
    RwImageDestroy(noMem);

    // Resize with pixels: overlap copied, palette copied.
    for (int i = 0; i < 16; i++)
        pal->cpPixels[i] = static_cast<uint8>(i);
    pal->palette[3] = {1, 2, 3, 4};
    CHECK(RwImageResize(pal, 3, 1) == pal);
    CHECK(pal->width == 3 && pal->height == 1 && pal->stride == 4);
    CHECK(pal->cpPixels[0] == 0 && pal->cpPixels[2] == 2);
    CHECK(pal->palette[3].b == 3);
    // Resize without pixels only changes dims.
    RwImage* bare = RwImageCreate(2, 2, 32);
    CHECK(RwImageResize(bare, 7, 9) == bare);
    CHECK(bare->width == 7 && bare->height == 9);
    RwImageDestroy(bare);
    // Resize alloc failure keeps dims.
    g_failMalloc = true;
    CHECK(RwImageResize(pal, 10, 10) == nullptr);
    g_failMalloc = false;
    CHECK(pal->width == 3 && pal->height == 1);
    RwImageResize(pal, 5, 2);

    // MakeMask palette + 32bpp + other depth no-op.
    pal->palette[0] = {10, 200, 30, 0};
    pal->palette[1] = {255, 0, 0, 0};
    CHECK(RwImageMakeMask(pal) == pal);
    CHECK(pal->palette[0].a == 200);
    CHECK(pal->palette[1].a == 255);
    RwImage* img32 = RwImageCreate(2, 1, 32);
    RwImageAllocatePixels(img32);
    RwRGBA* px = reinterpret_cast<RwRGBA*>(img32->cpPixels);
    px[0] = {1, 2, 99, 0};
    px[1] = {50, 40, 30, 0};
    RwImageMakeMask(img32);
    CHECK(px[0].a == 99 && px[1].a == 50);
    RwImage* img16 = RwImageCreate(2, 1, 16);
    CHECK(RwImageMakeMask(img16) == img16);
    RwImageDestroy(img16);

    // Copy same depth (palette + rows + gamma flag merge).
    RwImage* copyDst = RwImageCreate(5, 2, 8);
    RwImageAllocatePixels(copyDst);
    pal->flags |= 2;
    CHECK(RwImageCopy(copyDst, pal) == copyDst);
    CHECK(copyDst->palette[0].a == 200);
    CHECK(copyDst->flags & 2);
    pal->flags &= ~2;
    CHECK(RwImageCopy(copyDst, pal) == copyDst);
    CHECK(!(copyDst->flags & 2));
    // Copy 8 -> 32 via palette, 4 -> 8 raw, 4 -> 32 via palette.
    RwImage* dst32 = RwImageCreate(5, 2, 32);
    RwImageAllocatePixels(dst32);
    pal->cpPixels[0] = 1;
    CHECK(RwImageCopy(dst32, pal) == dst32);
    RwRGBA* dstPx = reinterpret_cast<RwRGBA*>(dst32->cpPixels);
    CHECK(dstPx[0].r == 255 && dstPx[0].a == 255);
    RwImage* dst8 = RwImageCreate(5, 2, 8);
    RwImageAllocatePixels(dst8);
    pal4->cpPixels[0] = 0x21;
    CHECK(RwImageCopy(dst8, pal4) == dst8);
    CHECK(dst8->cpPixels[0] == 0x21);
    RwImageDestroy(dst8);
    RwImageDestroy(dst32);
    RwImageDestroy(copyDst);

    // ApplyMask 32bpp image, 32bpp mask.
    RwImage* mask32 = RwImageCreate(2, 1, 32);
    RwImageAllocatePixels(mask32);
    RwRGBA* maskPx = reinterpret_cast<RwRGBA*>(mask32->cpPixels);
    maskPx[0] = {0, 0, 0, 111};
    maskPx[1] = {0, 0, 0, 222};
    CHECK(RwImageApplyMask(img32, mask32) == img32);
    CHECK(px[0].a == 111 && px[1].a == 222);
    RwImageDestroy(mask32);
    // ApplyMask palettized image converts to 32bpp first.
    RwImage* maskPal = RwImageCreate(5, 2, 8);
    RwImageAllocatePixels(maskPal);
    maskPal->palette[7] = {0, 0, 0, 77};
    std::memset(maskPal->cpPixels, 7, 16);
    pal->cpPixels[0] = 1;
    CHECK(RwImageApplyMask(pal, maskPal) == pal);
    CHECK(pal->depth == 32 && pal->stride == 20);
    CHECK(pal->palette == nullptr);
    RwRGBA* palPx = reinterpret_cast<RwRGBA*>(pal->cpPixels);
    CHECK(palPx[0].r == 255 && palPx[0].a == 77);
    RwImageDestroy(maskPal);
    // Size mismatch + bad depth errors.
    RwImage* small = RwImageCreate(1, 1, 32);
    RwImageAllocatePixels(small);
    CHECK(RwImageApplyMask(img32, small) == nullptr);
    CHECK(g_lastErrorCode == static_cast<int32>(0x8000000A));
    RwImage* img16b = RwImageCreate(2, 1, 16);
    RwImageAllocatePixels(img16b);
    CHECK(RwImageApplyMask(img16b, img32) == nullptr);
    CHECK(g_lastErrorCode == static_cast<int32>(0x80000009));
    RwImageDestroy(img16b);
    RwImageDestroy(small);
    RwImageDestroy(pal);
    RwImageDestroy(pal4);

    // Path set/get/swap (swap is a no-op quirk).
    CHECK(RwImageSetPath("data/;other/") != nullptr);
    CHECK(std::strcmp(RwImageGetPath(), "data/;other/") == 0);
    char* swapPath = const_cast<char*>("elsewhere/");
    int32 swapSize = 999;
    _rwImageSwapPath(&swapPath, &swapSize);
    CHECK(std::strcmp(swapPath, "data/;other/") == 0);
    CHECK(swapSize == Globals()->imagePathSize);
    CHECK(std::strcmp(RwImageGetPath(), "data/;other/") == 0);
    // Long path reallocs.
    std::string longPath(300, 'x');
    CHECK(RwImageSetPath(longPath.c_str()) == longPath.c_str());
    CHECK(Globals()->imagePathSize == 301);
    CHECK(std::strcmp(RwImageGetPath(), longPath.c_str()) == 0);
    RwImageSetPath("data/;other/");

    // Register format (lc/uc both lowercase quirk), re-register.
    CHECK(RwImageRegisterImageFormat("PNG", &FakeReadImage,
                                     &FakeWriteImage) == 1);
    rwImageFormat* format = Globals()->imageFormats;
    CHECK(format != nullptr);
    CHECK(std::strcmp(format->lcExtension, ".png") == 0);
    CHECK(std::strcmp(format->ucExtension, ".png") == 0);
    CHECK(format->readImage == &FakeReadImage);
    CHECK(RwImageRegisterImageFormat("png", nullptr, nullptr) == 1);
    CHECK(Globals()->imageFormats == format);
    CHECK(format->readImage == &FakeReadImage);
    CHECK(RwImageRegisterImageFormat("bmp", nullptr,
                                     &FakeWriteImage) == 1);
    CHECK(Globals()->imageFormats != format);
    CHECK(Globals()->imageFormats->nextFormat == format);

    // Read: extension match, path segments tried in order.
    g_readResult = img32;
    g_existingFiles = {"other/pic.png"};
    CHECK(RwImageRead("pic.png") == img32);
    CHECK(Logged("fexists:data/pic.png"));
    CHECK(Logged("fexists:other/pic.png"));
    CHECK(Logged("readImage:other/pic.png"));
    // No dot, unknown extension, matched format without reader.
    CHECK(RwImageRead("pic") == nullptr);
    CHECK(RwImageRead("pic.gif") == nullptr);
    CHECK(RwImageRead("pic.bmp") == nullptr);
    // Absolute path skips segments.
    g_existingFiles = {"/abs/pic.png"};
    CHECK(RwImageRead("/abs/pic.png") == img32);
    CHECK(Logged("fexists:/abs/pic.png"));

    // FindFileType appends extensions (bmp registered last, first
    // in list; png second).
    RwImageSetPath("");
    g_existingFiles = {"pic.png"};
    const char* fileType = RwImageFindFileType("pic");
    CHECK(fileType != nullptr && std::strcmp(fileType, ".png") == 0);
    g_existingFiles = {};
    CHECK(RwImageFindFileType("pic") == nullptr);

    // Write: matched format without writer keeps searching.
    CHECK(RwImageWrite(img32, "out.png") == img32);
    CHECK(Logged("writeImage:out.png"));
    CHECK(RwImageWrite(img32, "out.gif") == nullptr);
    CHECK(RwImageWrite(img32, "out") == nullptr);

    // ReadMaskedImage.
    RwImage* masked = RwImageCreate(2, 1, 32);
    RwImageAllocatePixels(masked);
    RwRGBA* maskedPx = reinterpret_cast<RwRGBA*>(masked->cpPixels);
    maskedPx[0] = {10, 20, 30, 0};
    maskedPx[1] = {40, 50, 60, 0};
    RwImage* maskImg = RwImageCreate(2, 1, 32);
    RwImageAllocatePixels(maskImg);
    RwRGBA* maskImgPx = reinterpret_cast<RwRGBA*>(maskImg->cpPixels);
    maskImgPx[0] = {0, 90, 0, 0};
    maskImgPx[1] = {80, 0, 0, 0};
    // FakeReadImage returns g_readResult for both reads; use a
    // queue via two registrations is overkill — instead verify
    // the no-mask and empty-mask paths, plus mask-read failure.
    g_readResult = masked;
    g_existingFiles = {"a.png"};
    CHECK(RwImageReadMaskedImage("a.png", nullptr) == masked);
    CHECK(RwImageReadMaskedImage("a.png", "") == masked);
    g_existingFiles = {"a.png"};
    int deinitBefore = LogCount("pluginDeInit");
    CHECK(RwImageReadMaskedImage("a.png", "missing.png") == nullptr);
    CHECK(LogCount("pluginDeInit") == deinitBefore + 1);
    RwImageDestroy(maskImg);

    // RGBA pixel conversion goes through the engine table.
    RwRGBA rgba = {1, 2, 3, 4};
    CHECK(RwRGBAToPixel(&rgba, 5) == 0x04030201u);
    RwRGBA roundTrip = {};
    CHECK(RwRGBASetFromPixel(&roundTrip, 0x04030201u, 5) ==
          &roundTrip);
    CHECK(roundTrip.r == 1 && roundTrip.a == 4);

    // Plugin registry forwarding + validate.
    CHECK(RwImageRegisterPlugin(8, 0x1234, nullptr, nullptr,
                                nullptr) == 40);
    CHECK(Logged("pluginAdd:40:8:4660"));
    CHECK(RwImageGetPluginOffset(0x1234) == 44);
    CHECK(RwImageValidatePlugins(img32) == 1);

    // Stream size / write / read round trip (32bpp + palettized).
    CHECK(RwImageStreamGetSize(img32) == 8 * 1 + 0x1C);
    RwImage* streamPal = RwImageCreate(4, 2, 8);
    RwImageAllocatePixels(streamPal);
    CHECK(RwImageStreamGetSize(streamPal) == 4 * 2 + 0x400 + 0x1C);
    FakeStream out;
    CHECK(RwImageStreamWrite(streamPal,
                             reinterpret_cast<RwStream*>(&out)) ==
          streamPal);
    CHECK(Logged("chunkHeader:24:" +
                 std::to_string(RwImageStreamGetSize(streamPal)) +
                 ":221187:65535"));
    CHECK(Logged("chunkHeader:1:16:221187:65535"));
    CHECK(out.data.size() == 16u + 8u + 0x400u);
    FakeStream in;
    in.data = out.data;
    RwImage* readBack =
        RwImageStreamRead(reinterpret_cast<RwStream*>(&in));
    CHECK(readBack != nullptr);
    CHECK(readBack->width == 4 && readBack->height == 2 &&
          readBack->depth == 8 && readBack->stride == 4);
    CHECK(readBack->palette != nullptr);
    RwImageDestroy(readBack);
    // Stream read with wider file stride skips padding per row.
    FakeStream padded;
    int32 header[4] = {2, 2, 32, 16};
    padded.data.assign(reinterpret_cast<uint8*>(header),
                       reinterpret_cast<uint8*>(header) + 16);
    for (int i = 0; i < 32; i++)
        padded.data.push_back(static_cast<uint8>(i));
    RwImage* paddedImg =
        RwImageStreamRead(reinterpret_cast<RwStream*>(&padded));
    CHECK(paddedImg != nullptr && paddedImg->stride == 8);
    CHECK(paddedImg->cpPixels[0] == 0);
    CHECK(paddedImg->cpPixels[8] == 16);
    CHECK(LogCount("streamSkip:8") == 2);
    RwImageDestroy(paddedImg);
    // FindChunk failure / header failure.
    FakeStream bad;
    bad.findChunkOk = false;
    CHECK(RwImageStreamRead(reinterpret_cast<RwStream*>(&bad)) ==
          nullptr);
    FakeStream badOut;
    badOut.headerOk = false;
    CHECK(RwImageStreamWrite(img32,
                             reinterpret_cast<RwStream*>(&badOut)) ==
          nullptr);
    RwImageDestroy(streamPal);

    // GammaCorrect image: palette, 32bpp, errors.
    RwImageSetGamma(2.0f);
    RwImage* gammaPal = RwImageCreate(2, 1, 8);
    RwImageAllocatePixels(gammaPal);
    gammaPal->palette[5] = {128, 128, 128, 44};
    CHECK(RwImageGammaCorrect(gammaPal) == gammaPal);
    CHECK(gammaPal->palette[5].r == expectGamma);
    CHECK(gammaPal->palette[5].a == 44);
    CHECK(gammaPal->flags & 2);
    RwImageDestroy(gammaPal);
    px[0] = {128, 0, 255, 3};
    CHECK(RwImageGammaCorrect(img32) == img32);
    CHECK(px[0].r == expectGamma && px[0].a == 3);
    RwImage* gammaBare = RwImageCreate(2, 1, 32);
    CHECK(RwImageGammaCorrect(gammaBare) == nullptr);
    CHECK(g_lastErrorCode == static_cast<int32>(0x80000016));
    RwImageDestroy(gammaBare);
    RwImage* gamma16 = RwImageCreate(2, 1, 16);
    RwImageAllocatePixels(gamma16);
    CHECK(RwImageGammaCorrect(gamma16) == nullptr);
    CHECK(g_lastErrorCode == static_cast<int32>(0x80000008));
    RwImageDestroy(gamma16);
    RwImageSetGamma(1.0f);
    RwImageDestroy(img32);

    // Close frees path/scratch/formats and both free lists.
    int formatFreesBefore = LogCount("freeListFree:64");
    CHECK(_rwImageClose(&instance, kGlobalsOffset, 0x238) ==
          &instance);
    CHECK(Globals()->scratchMem == nullptr);
    CHECK(Globals()->imagePath == nullptr);
    CHECK(Globals()->imageFormats == nullptr);
    CHECK(Globals()->imageFreeList == nullptr);
    CHECK(Globals()->imageFormatFreeList == nullptr);
    CHECK(LogCount("freeListFree:64") == formatFreesBefore + 2);
    CHECK(Logged("freeListDestroy:40"));
    CHECK(Logged("freeListDestroy:64"));

    // Open failure paths.
    g_failFreeListEntrySize = 40;
    CHECK(_rwImageOpen(&instance, kGlobalsOffset, 0x238) == nullptr);
    g_failFreeListEntrySize = 64;
    CHECK(_rwImageOpen(&instance, kGlobalsOffset, 0x238) == nullptr);
    CHECK(Globals()->imageFreeList == nullptr);
    g_failFreeListEntrySize = -1;
    g_failMalloc = true;
    CHECK(_rwImageOpen(&instance, kGlobalsOffset, 0x238) == nullptr);
    g_failMalloc = false;
    CHECK(Globals()->imageFormatFreeList == nullptr);

    if (failures == 0)
        std::printf("test_rw_image: all checks passed\n");
    return failures ? 1 : 0;
}
