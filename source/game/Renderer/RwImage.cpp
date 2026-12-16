#include "RwImage.h"

#include <cmath>
#include <cstring>

// baimage.cpp reimplementation; see RwImage.h for status/labels.

// Keep the file statics out-of-line so their symbols match the
// original TU (same pattern as RwClump.cpp).
#if defined(__GNUC__) && !defined(__clang__)
#define RWIMAGE_NOINLINE __attribute__((noinline, noclone))
#else
#define RWIMAGE_NOINLINE __attribute__((noinline))
#endif

// File statics (forward declarations; definitions below).
RWIMAGE_NOINLINE static char* ImagePathForAllFullNames(
    const char* name, int32 extraLength,
                                      char* (*cb)(char*, void*),
                                      void* data);
static char* ImageAttempRead(char* name, void* data);
static char* ImageDetermineExtender(char* name, void* data);

// ---- externals (other TUs, mangling TERAMATI) --------------------
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* freeList);
RwBool RwFreeListDestroy(RwFreeList* freeList);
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
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);
RwBool _rwpathisabsolute(const char* path);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamSkip(RwStream* stream, uint32 length);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void RwMemNative32(void* buffer, uint32 length);
void RwMemLittleEndian32(void* buffer, uint32 length);

// ---- file statics (initial values TERAMATI from .data) -----------
// RwModuleInfo split by the compiler into .0/.1 (TERAMATI).
struct ImageModule {
    int32 globalsOffset; // 0x89A6A0
    int32 numInstances;  // 0x89A6A4
};
static ImageModule imageModule = {0, 0};
static RwPluginRegistry imageTKList = {40, 40, 0, 0, nullptr, nullptr};
// Static RwFreeList storage, 0x38 bytes each (TERAMATI addresses
// 0x89A630 / 0x89A668, INFERENSI size).
alignas(8) static uint8 _rwImageFreeList[0x38] = {};
alignas(8) static uint8 _rwImageFormatFreeList[0x38] = {};
static int32 _rwImageFreeListBlockSize = 128;          // 0x85A650
static int32 _rwImageFreeListPreallocBlocks = 1;       // 0x85A654
static int32 _rwImageFormatFreeListPreallocBlocks = 1; // 0x85A658

static rwImageGlobals* Module() {
    return reinterpret_cast<rwImageGlobals*>(
        static_cast<char*>(RwEngineInstance) + imageModule.globalsOffset);
}

template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(static_cast<char*>(RwEngineInstance) +
                                  offset);
}

using RgbaToPixelFn = void (*)(uint32* pixel, RwRGBA* rgba, int32 format);
using RgbaSetFromPixelFn = void (*)(RwRGBA* rgba, uint32* pixel,
                                    int32 format);
using FexistsFn = RwBool (*)(const char* name);
using StrcpyFn = char* (*)(char* dst, const char* src);
using StrncpyFn = char* (*)(char* dst, const char* src, int32 count);
using StrrchrFn = char* (*)(const char* str, int32 ch);
using StrchrFn = char* (*)(const char* str, int32 ch);
using StrcmpFn = int32 (*)(const char* a, const char* b);
using StrlenFn = uint64 (*)(const char* str);
using StrlwrFn = char* (*)(char* str);
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* ptr);
using ReallocFn = void* (*)(void* ptr, uint64 size);
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);

static void* EngineMalloc(int32 size) {
    return EngineFn<MallocFn>(0x248)(static_cast<uint64>(size));
}
static void EngineFree(void* ptr) {
    EngineFn<FreeFn>(0x250)(ptr);
}

static void SetError(int32 code) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code);
    RwErrorSet(&error);
}
static void SetAllocError(int32 size) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(static_cast<int32>(0x80000013), size);
    RwErrorSet(&error);
}

// Palette byte size for depth 4/8, else 0 (TERAMATI pattern).
static int32 PaletteSize(int32 depth) {
    if (depth == 8)
        return 0x400;
    if (depth == 4)
        return 0x40;
    return 0;
}

// AllocatePixels body shared with the inlined copies in
// RwImageApplyMask / RwImageStreamRead, which keep the image on
// allocation failure where the public entry returns nullptr.
static bool AllocatePixelsInternal(RwImage* image) {
    image->stride =
        (((image->depth + 7) >> 3) * image->width + 3) & ~3;
    int32 size = image->stride * image->height +
                 PaletteSize(image->depth);
    image->cpPixels = static_cast<uint8*>(EngineMalloc(size));
    if (!image->cpPixels) {
        SetAllocError(size);
        return false;
    }
    image->palette =
        (image->depth == 8 || image->depth == 4)
            ? reinterpret_cast<RwRGBA*>(image->cpPixels +
                                        image->stride * image->height)
            : nullptr;
    image->flags |= 1;
    return true;
}

void RwImageSetFreeListCreateParams(int32 blockSize,
                                    int32 preallocBlocks) {
    _rwImageFreeListBlockSize = blockSize;
    _rwImageFreeListPreallocBlocks = preallocBlocks;
}

void RwImageFormatSetFreeListCreateParams(int32 /*blockSize*/,
                                          int32 preallocBlocks) {
    _rwImageFormatFreeListPreallocBlocks = preallocBlocks;
}

void* _rwImageOpen(void* instance, int32 offset, int32 /*size*/) {
    rwImageGlobals* globals;
    imageModule.globalsOffset = offset;
    globals = Module();
    globals->imageFreeList = RwFreeListCreateAndPreallocateSpace(
        imageTKList.sizeOfStruct, _rwImageFreeListBlockSize, 4,
        _rwImageFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rwImageFreeList));
    if (!globals->imageFreeList)
        return nullptr;
    // entriesPerBlock reuses the image blockSize (quirk, TERAMATI).
    globals->imageFormatFreeList = RwFreeListCreateAndPreallocateSpace(
        sizeof(rwImageFormat), _rwImageFreeListBlockSize, 4,
        _rwImageFormatFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rwImageFormatFreeList));
    if (!globals->imageFormatFreeList) {
        RwFreeListDestroy(globals->imageFreeList);
        globals->imageFreeList = nullptr;
        return nullptr;
    }
    globals->imagePathSize = 0x100;
    globals->imagePath = static_cast<char*>(EngineMalloc(0x100));
    if (!globals->imagePath) {
        RwFreeListDestroy(globals->imageFormatFreeList);
        globals->imageFormatFreeList = nullptr;
        RwFreeListDestroy(globals->imageFreeList);
        globals->imageFreeList = nullptr;
        return nullptr;
    }
    globals->imagePath[0] = '\0';
    imageModule.numInstances++;
    globals->gammaVal = 1.0f;
    globals->gammaTable[0] = 0;
    globals->invGammaTable[0] = 0;
    for (int32 i = 0; i < 255; i++) {
        float value = static_cast<float>(i + 1) / 255.0f;
        uint8 entry = static_cast<uint8>(value * 255.0f + 0.5f);
        globals->gammaTable[i + 1] = entry;
        globals->invGammaTable[i + 1] = entry;
    }
    globals->imageFormats = nullptr;
    globals->scratchMemSize = 0x100;
    globals->scratchMem = static_cast<uint8*>(EngineMalloc(0x100));
    if (!globals->scratchMem) {
        EngineFree(globals->imagePath);
        globals->imagePath = nullptr;
        globals->imagePathSize = 0;
        RwFreeListDestroy(globals->imageFormatFreeList);
        globals->imageFormatFreeList = nullptr;
        RwFreeListDestroy(globals->imageFreeList);
        globals->imageFreeList = nullptr;
        return nullptr;
    }
    return instance;
}

RwBool RwImageSetGamma(float gamma) {
    rwImageGlobals* globals = Module();
    float invGamma = 1.0f / gamma;
    globals->gammaVal = gamma;
    globals->gammaTable[0] = 0;
    globals->invGammaTable[0] = 0;
    for (int32 i = 1; i < 256; i++) {
        float base = static_cast<float>(i) / 255.0f;
        globals->gammaTable[i] = static_cast<uint8>(
            powf(base, invGamma) * 255.0f + 0.5f);
        globals->invGammaTable[i] =
            static_cast<uint8>(powf(base, gamma) * 255.0f + 0.5f);
    }
    return 1;
}

void* _rwImageClose(void* instance, int32 /*offset*/, int32 /*size*/) {
    rwImageGlobals* globals = Module();
    if (globals->scratchMem) {
        EngineFree(globals->scratchMem);
        globals->scratchMem = nullptr;
        globals->scratchMemSize = 0;
    }
    if (globals->imagePath) {
        EngineFree(globals->imagePath);
        globals->imagePath = nullptr;
        globals->imagePathSize = 0;
    }
    while (globals->imageFormats) {
        rwImageFormat* format = globals->imageFormats;
        globals->imageFormats = format->nextFormat;
        EngineFn<FreeListFreeFn>(0x270)(globals->imageFormatFreeList,
                                        format);
    }
    if (globals->imageFormatFreeList) {
        RwFreeListDestroy(globals->imageFormatFreeList);
        globals->imageFormatFreeList = nullptr;
    }
    if (globals->imageFreeList) {
        RwFreeListDestroy(globals->imageFreeList);
        globals->imageFreeList = nullptr;
    }
    imageModule.numInstances--;
    return instance;
}

static void GammaArrayOfRGBA(RwRGBA* dst, RwRGBA* src, int32 count,
                             const uint8* table) {
    if (count == 0)
        return;
    do {
        dst->r = table[src->r];
        dst->g = table[src->g];
        dst->b = table[src->b];
        dst->a = src->a;
        dst++;
        src++;
    } while (--count != 0);
}

void _rwImageGammaUnCorrectArrayOfRGBA(RwRGBA* dst, RwRGBA* src,
                                       int32 count) {
    GammaArrayOfRGBA(dst, src, count, Module()->invGammaTable);
}

void _rwImageGammaCorrectArrayOfRGBA(RwRGBA* dst, RwRGBA* src,
                                     int32 count) {
    GammaArrayOfRGBA(dst, src, count, Module()->gammaTable);
}

RwImage* RwImageCreate(int32 width, int32 height, int32 depth) {
    RwImage* image = static_cast<RwImage*>(
        EngineFn<FreeListAllocFn>(0x268)(Module()->imageFreeList));
    if (image) {
        image->flags = 0;
        image->width = width;
        image->height = height;
        image->depth = depth;
        image->cpPixels = nullptr;
        image->palette = nullptr;
        _rwPluginRegistryInitObject(&imageTKList, image);
    }
    return image;
}

RwBool RwImageDestroy(RwImage* image) {
    if (image->flags & 1) {
        EngineFree(image->cpPixels);
        image->cpPixels = nullptr;
        image->palette = nullptr;
        image->flags &= ~1;
    }
    _rwPluginRegistryDeInitObject(&imageTKList, image);
    EngineFn<FreeListFreeFn>(0x270)(Module()->imageFreeList, image);
    return 1;
}

RwImage* RwImageFreePixels(RwImage* image) {
    EngineFree(image->cpPixels);
    image->cpPixels = nullptr;
    image->palette = nullptr;
    image->flags &= ~1;
    return image;
}

RwImage* RwImageAllocatePixels(RwImage* image) {
    if (!AllocatePixelsInternal(image))
        return nullptr;
    return image;
}

RwImage* RwImageResize(RwImage* image, int32 width, int32 height) {
    if ((image->flags & 1) && image->cpPixels) {
        int32 newStride =
            (((image->depth + 7) >> 3) * width + 3) & ~3;
        int32 paletteSize = PaletteSize(image->depth);
        int32 size = newStride * height + paletteSize;
        uint8* newPixels = static_cast<uint8*>(EngineMalloc(size));
        if (!newPixels) {
            SetAllocError(size);
            return nullptr;
        }
        RwRGBA* newPalette =
            paletteSize ? reinterpret_cast<RwRGBA*>(
                              newPixels + newStride * height)
                        : nullptr;
        if (image->depth == 8 || image->depth == 4)
            std::memcpy(newPalette, image->palette, paletteSize);
        int32 rows = image->height < height ? image->height : height;
        if (rows > 0) {
            int32 copyWidth =
                image->width < width ? image->width : width;
            int32 bytes = ((image->depth + 7) >> 3) * copyWidth;
            uint8* dst = newPixels;
            uint8* src = image->cpPixels;
            for (int32 y = 0; y < rows; y++) {
                std::memcpy(dst, src, bytes);
                dst += newStride;
                src += image->stride;
            }
        }
        EngineFree(image->cpPixels);
        image->cpPixels = newPixels;
        image->palette = newPalette;
        image->stride = newStride;
    }
    image->width = width;
    image->height = height;
    return image;
}

RwImage* RwImageMakeMask(RwImage* image) {
    if (image->depth == 4 || image->depth == 8) {
        int32 count = 1 << image->depth;
        for (int32 i = 0; i < count; i++) {
            RwRGBA* entry = &image->palette[i];
            uint8 max = entry->r > entry->g ? entry->r : entry->g;
            entry->a = max > entry->b ? max : entry->b;
        }
    } else if (image->depth == 32) {
        uint8* row = image->cpPixels;
        for (int32 y = 0; y < image->height; y++) {
            RwRGBA* pixels = reinterpret_cast<RwRGBA*>(row);
            for (int32 x = 0; x < image->width; x++) {
                RwRGBA* pixel = &pixels[x];
                uint8 max = pixel->r > pixel->g ? pixel->r : pixel->g;
                pixel->a = max > pixel->b ? max : pixel->b;
            }
            row += image->stride;
        }
    }
    return image;
}

RwImage* RwImageApplyMask(RwImage* image, const RwImage* mask) {
    if (image->width != mask->width || image->height != mask->height) {
        SetError(static_cast<int32>(0x8000000A));
        return nullptr;
    }
    if (image->depth == 4 || image->depth == 8) {
        RwImage* temp =
            RwImageCreate(image->width, image->height, image->depth);
        if (!temp)
            return nullptr;
        if (!AllocatePixelsInternal(temp)) {
            RwImageDestroy(temp);
            return nullptr;
        }
        RwImageCopy(temp, image);
        if (image->flags & 1)
            RwImageFreePixels(image);
        image->depth = 32;
        image->stride = image->width * 4;
        int32 size = image->height * image->stride;
        image->cpPixels = static_cast<uint8*>(EngineMalloc(size));
        if (image->cpPixels) {
            image->palette = nullptr;
            image->flags |= 1;
        } else {
            SetAllocError(size);
        }
        RwImageCopy(image, temp);
        RwImageDestroy(temp);
    } else if (image->depth != 32) {
        SetError(static_cast<int32>(0x80000009));
        return nullptr;
    }
    uint8* dstRow = image->cpPixels;
    const uint8* maskRow = mask->cpPixels;
    for (int32 y = 0; y < image->height; y++) {
        RwRGBA* dst = reinterpret_cast<RwRGBA*>(dstRow);
        if (mask->depth == 4 || mask->depth == 8) {
            for (int32 x = 0; x < image->width; x++)
                dst[x].a = mask->palette[maskRow[x]].a;
        } else if (mask->depth == 32) {
            const RwRGBA* src =
                reinterpret_cast<const RwRGBA*>(maskRow);
            for (int32 x = 0; x < image->width; x++)
                dst[x].a = src[x].a;
        }
        dstRow += image->stride;
        maskRow += mask->stride;
    }
    return image;
}

RwImage* RwImageCopy(RwImage* dst, const RwImage* src) {
    if (dst->depth == src->depth) {
        if (dst->palette && dst->depth <= 8 && src->palette)
            std::memcpy(dst->palette, src->palette, 4 << dst->depth);
        if (dst->height >= 1) {
            int32 bytes = ((dst->depth + 7) >> 3) * dst->width;
            uint8* dstRow = dst->cpPixels;
            const uint8* srcRow = src->cpPixels;
            for (int32 y = 0; y < dst->height; y++) {
                std::memcpy(dstRow, srcRow, bytes);
                dstRow += dst->stride;
                srcRow += src->stride;
            }
        }
    } else if ((dst->depth == 32 && src->depth == 4) ||
               (dst->depth == 32 && src->depth == 8)) {
        uint8* dstRow = dst->cpPixels;
        const uint8* srcRow = src->cpPixels;
        for (int32 y = 0; y < dst->height; y++) {
            uint32* dstPixels = reinterpret_cast<uint32*>(dstRow);
            for (int32 x = 0; x < dst->width; x++)
                dstPixels[x] =
                    reinterpret_cast<const uint32*>(src->palette)
                        [srcRow[x]];
            dstRow += dst->stride;
            srcRow += src->stride;
        }
    } else if (dst->depth == 8 && src->depth == 4) {
        uint8* dstRow = dst->cpPixels;
        const uint8* srcRow = src->cpPixels;
        for (int32 y = 0; y < dst->height; y++) {
            std::memcpy(dstRow, srcRow, dst->width);
            dstRow += dst->stride;
            srcRow += src->stride;
        }
    } else {
        SetError(static_cast<int32>(0x80000009));
        dst = nullptr;
        // Falls into the flag merge below and dereferences the
        // nulled dst, exactly as the original (quirk, TERAMATI).
    }
    dst->flags = (dst->flags & ~2) | (src->flags & 2);
    return dst;
}

const char* RwImageSetPath(const char* path) {
    rwImageGlobals* globals = Module();
    int32 length =
        static_cast<int32>(EngineFn<StrlenFn>(0x220)(path)) + 1;
    if (globals->imagePathSize < length) {
        char* newPath = static_cast<char*>(EngineFn<ReallocFn>(0x258)(
            globals->imagePath, static_cast<uint64>(length)));
        if (!newPath) {
            SetAllocError(length);
            return nullptr;
        }
        globals->imagePath = newPath;
        globals->imagePathSize = length;
    }
    std::memcpy(globals->imagePath, path, length);
    return path;
}

char* RwImageGetPath() {
    return Module()->imagePath;
}

void _rwImageSwapPath(char** path, int32* size) {
    rwImageGlobals* globals = Module();
    // Literal original order: *path/*size are overwritten before
    // being read back, so the globals keep their old values and
    // only the caller's variables change (quirk, TERAMATI).
    *path = globals->imagePath;
    *size = globals->imagePathSize;
    globals->imagePath = *path;
    globals->imagePathSize = *size;
}

RwImage* RwImageRead(const char* name) {
    const char* base = name;
    const char* found = EngineFn<StrrchrFn>(0x200)(base, ':');
    if (found)
        base = found;
    found = EngineFn<StrrchrFn>(0x200)(base, '/');
    if (found)
        base = found;
    found = EngineFn<StrrchrFn>(0x200)(base, '\\');
    if (found)
        base = found;
    const char* extension = EngineFn<StrrchrFn>(0x200)(base, '.');
    if (!extension)
        return nullptr;
    for (rwImageFormat* format = Module()->imageFormats; format;
         format = format->nextFormat) {
        if (EngineFn<StrcmpFn>(0x210)(format->lcExtension,
                                      extension) == 0 ||
            EngineFn<StrcmpFn>(0x210)(format->ucExtension,
                                      extension) == 0) {
            if (!format->readImage)
                return nullptr;
            struct {
                RwImageCallBackRead readImage;
                RwImage* image;
            } data = {format->readImage, nullptr};
            ImagePathForAllFullNames(name, 5, ImageAttempRead, &data);
            return data.image;
        }
    }
    return nullptr;
}

static bool EnsureScratch(rwImageGlobals* globals, int32 needed) {
    if (globals->scratchMemSize >= needed)
        return true;
    uint8* scratch;
    if (globals->scratchMem)
        scratch = static_cast<uint8*>(EngineFn<ReallocFn>(0x258)(
            globals->scratchMem, static_cast<uint64>(needed)));
    else
        scratch = static_cast<uint8*>(EngineMalloc(needed));
    if (!scratch) {
        SetAllocError(needed);
        return false;
    }
    globals->scratchMem = scratch;
    globals->scratchMemSize = needed;
    return true;
}

// extraLength is added to the scratch size but the terminating
// NUL of the strcpy is not accounted for (quirk, TERAMATI).
RWIMAGE_NOINLINE static char* ImagePathForAllFullNames(
    const char* name, int32 extraLength,
                                      char* (*cb)(char*, void*),
                                      void* data) {
    rwImageGlobals* globals = Module();
    char* path = globals->imagePath;
    if (path && !_rwpathisabsolute(name) && path[0] != '\0') {
        char* segment = path;
        while (segment && segment[0] != '\0') {
            // The original calls strchr twice, discarding the
            // first result (quirk, TERAMATI).
            EngineFn<StrchrFn>(0x208)(segment, ';');
            char* separator = EngineFn<StrchrFn>(0x208)(segment, ';');
            int32 segmentLength;
            char* next;
            if (separator) {
                segmentLength = static_cast<int32>(separator - segment);
                next = separator + 1;
            } else {
                segmentLength = static_cast<int32>(
                    EngineFn<StrlenFn>(0x220)(segment));
                next = nullptr;
            }
            int32 needed = segmentLength + extraLength +
                           static_cast<int32>(
                               EngineFn<StrlenFn>(0x220)(name));
            if (!EnsureScratch(globals, needed))
                return nullptr;
            if (!globals->scratchMem)
                return nullptr;
            char* fullName =
                reinterpret_cast<char*>(globals->scratchMem);
            std::memcpy(fullName, segment, segmentLength);
            EngineFn<StrcpyFn>(0x1E0)(fullName + segmentLength, name);
            char* result = cb(fullName, data);
            segment = next;
            if (!result)
                return result;
        }
        return segment;
    }
    int32 needed = extraLength +
                   static_cast<int32>(EngineFn<StrlenFn>(0x220)(name));
    if (!EnsureScratch(globals, needed))
        return nullptr;
    if (!globals->scratchMem)
        return nullptr;
    char* fullName = reinterpret_cast<char*>(globals->scratchMem);
    EngineFn<StrcpyFn>(0x1E0)(fullName, name);
    return cb(fullName, data);
}

RWIMAGE_NOINLINE static char* ImageAttempRead(char* name,
                                              void* data) {
    struct Data {
        RwImageCallBackRead readImage;
        RwImage* image;
    };
    Data* attempt = static_cast<Data*>(data);
    if (EngineFn<FexistsFn>(0x178)(name)) {
        attempt->image = attempt->readImage(name);
        if (attempt->image)
            return nullptr;
    }
    return name;
}

const char* RwImageFindFileType(const char* name) {
    const char* extension = nullptr;
    ImagePathForAllFullNames(name, 0x14, ImageDetermineExtender,
                             &extension);
    return extension;
}

RWIMAGE_NOINLINE static char* ImageDetermineExtender(
    char* name, void* data) {
    char* end = name + EngineFn<StrlenFn>(0x220)(name);
    for (rwImageFormat* format = Module()->imageFormats; format;
         format = format->nextFormat) {
        EngineFn<StrcpyFn>(0x1E0)(end, format->lcExtension);
        if (EngineFn<FexistsFn>(0x178)(name)) {
            *static_cast<const char**>(data) = format->lcExtension;
            return nullptr;
        }
        EngineFn<StrcpyFn>(0x1E0)(end, format->ucExtension);
        if (EngineFn<FexistsFn>(0x178)(name)) {
            *static_cast<const char**>(data) = format->ucExtension;
            return nullptr;
        }
    }
    return name;
}

RwBool RwImageRegisterImageFormat(const char* extension,
                                  RwImageCallBackRead read,
                                  RwImageCallBackWrite write) {
    rwImageGlobals* globals = Module();
    char lcExtension[20];
    lcExtension[0] = '.';
    EngineFn<StrncpyFn>(0x1E8)(lcExtension + 1, extension, 18);
    lcExtension[19] = '\0';
    EngineFn<StrlwrFn>(0x230)(lcExtension);
    rwImageFormat* format = nullptr;
    for (rwImageFormat* entry = globals->imageFormats; entry;
         entry = entry->nextFormat) {
        if (EngineFn<StrcmpFn>(0x210)(entry->lcExtension,
                                      lcExtension) == 0) {
            format = entry;
            break;
        }
    }
    if (!format) {
        format = static_cast<rwImageFormat*>(
            EngineFn<FreeListAllocFn>(0x268)(
                globals->imageFormatFreeList));
        if (!format)
            return 1; // allocation failure still reports success
        std::memcpy(format->lcExtension, lcExtension, 20);
        format->ucExtension[0] = '.';
        EngineFn<StrncpyFn>(0x1E8)(format->ucExtension + 1, extension,
                                   18);
        format->ucExtension[19] = '\0';
        // Same strlwr as lcExtension, so uc stays lowercase (quirk).
        EngineFn<StrlwrFn>(0x230)(format->ucExtension);
        format->readImage = nullptr;
        format->writeImage = nullptr;
        format->nextFormat = globals->imageFormats;
        globals->imageFormats = format;
    }
    if (read)
        format->readImage = read;
    if (write)
        format->writeImage = write;
    return 1;
}

RwImage* RwImageWrite(RwImage* image, const char* name) {
    const char* extension = EngineFn<StrrchrFn>(0x200)(name, '.');
    if (!extension)
        return nullptr;
    for (rwImageFormat* format = Module()->imageFormats; format;
         format = format->nextFormat) {
        if (EngineFn<StrcmpFn>(0x210)(format->lcExtension,
                                      extension) == 0 ||
            EngineFn<StrcmpFn>(0x210)(format->ucExtension,
                                      extension) == 0) {
            // A match without a write callback keeps searching,
            // unlike RwImageRead (quirk, TERAMATI).
            if (format->writeImage)
                return format->writeImage(image, name);
        }
    }
    return nullptr;
}

RwImage* RwImageReadMaskedImage(const char* name,
                                const char* maskName) {
    RwImage* image = RwImageRead(name);
    if (!image)
        return nullptr;
    if (maskName && maskName[0] != '\0') {
        RwImage* mask = RwImageRead(maskName);
        if (!mask) {
            RwImageDestroy(image);
            return nullptr;
        }
        RwImageMakeMask(mask);
        if (!RwImageApplyMask(image, mask)) {
            RwImageDestroy(image);
            RwImageDestroy(mask);
            return nullptr;
        }
        RwImageDestroy(mask);
    }
    return image;
}

uint32 RwRGBAToPixel(RwRGBA* rgba, int32 format) {
    uint32 pixel;
    EngineFn<RgbaToPixelFn>(0x90)(&pixel, rgba, format);
    return pixel;
}

RwRGBA* RwRGBASetFromPixel(RwRGBA* rgba, uint32 pixel, int32 format) {
    EngineFn<RgbaSetFromPixelFn>(0x98)(rgba, &pixel, format);
    return rgba;
}

int32 RwImageRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor ctor,
                            RwPluginObjectDestructor dtor,
                            RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&imageTKList, size, pluginID,
                                      ctor, dtor, copy);
}

int32 RwImageGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(&imageTKList, pluginID);
}

RwBool RwImageValidatePlugins(const RwImage* /*image*/) {
    return 1;
}

int32 RwImageStreamGetSize(const RwImage* image) {
    int32 paletteSize = image->depth < 9 ? (4 << image->depth) : 0;
    return image->stride * image->height + paletteSize + 0x1C;
}

RwImage* RwImageStreamRead(RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    struct {
        int32 width;
        int32 height;
        int32 depth;
        int32 stride;
    } header;
    RwStreamRead(stream, &header, 0x10);
    RwMemNative32(&header, 0x10);
    RwImage* image =
        RwImageCreate(header.width, header.height, header.depth);
    // The original inlines Create+AllocatePixels and keeps the
    // image (dereferencing it) even when either allocation fails.
    AllocatePixelsInternal(image);
    if (image->stride == header.stride) {
        RwStreamRead(stream, image->cpPixels,
                     image->height * image->stride);
    } else if (header.height >= 1) {
        uint8* row = image->cpPixels;
        for (int32 y = 0; y < header.height; y++) {
            if (image->stride > header.stride) {
                RwStreamRead(stream, row, header.stride);
            } else {
                RwStreamRead(stream, row, image->stride);
                RwStreamSkip(stream, header.stride - image->stride);
            }
            row += image->stride;
        }
    }
    if (image->depth <= 8)
        RwStreamRead(stream, image->palette, 4 << image->depth);
    return image;
}

const RwImage* RwImageStreamWrite(const RwImage* image,
                                  RwStream* stream) {
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, 0x18, RwImageStreamGetSize(image), 0x36003,
            0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, 0x10, 0x36003,
                                            0xFFFF))
        return nullptr;
    struct {
        int32 width;
        int32 height;
        int32 depth;
        int32 stride;
    } header = {image->width, image->height, image->depth,
                image->stride};
    RwMemLittleEndian32(&header, 0x10);
    RwStreamWrite(stream, &header, 0x10);
    RwStreamWrite(stream, image->cpPixels,
                  image->stride * image->height);
    if (image->depth <= 8)
        RwStreamWrite(stream, image->palette, 4 << image->depth);
    return image;
}

RwRGBA* RwRGBAGammaCorrect(RwRGBA* rgba) {
    const uint8* table = Module()->gammaTable;
    rgba->r = table[rgba->r];
    rgba->g = table[rgba->g];
    rgba->b = table[rgba->b];
    return rgba;
}

RwImage* RwImageGammaCorrect(RwImage* image) {
    const uint8* table = Module()->gammaTable;
    if (image->depth == 4 || image->depth == 8) {
        if (!image->palette) {
            SetError(static_cast<int32>(0x80000016));
            return nullptr;
        }
        int32 count = 1 << image->depth;
        for (int32 i = 0; i < count; i++) {
            RwRGBA* entry = &image->palette[i];
            entry->r = table[entry->r];
            entry->g = table[entry->g];
            entry->b = table[entry->b];
        }
    } else if (image->depth == 32) {
        if (!image->cpPixels) {
            SetError(static_cast<int32>(0x80000016));
            return nullptr;
        }
        uint8* row = image->cpPixels;
        for (int32 y = 0; y < image->height; y++) {
            RwRGBA* pixels = reinterpret_cast<RwRGBA*>(row);
            for (int32 x = 0; x < image->width; x++) {
                pixels[x].r = table[pixels[x].r];
                pixels[x].g = table[pixels[x].g];
                pixels[x].b = table[pixels[x].b];
            }
            row += image->stride;
        }
    } else {
        SetError(static_cast<int32>(0x80000008));
        return nullptr;
    }
    image->flags |= 2;
    return image;
}

float RwImageGetGamma() {
    return Module()->gammaVal;
}
