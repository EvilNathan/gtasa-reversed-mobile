#pragma once

#include "RwTexture.h" // RwImage / RwRGBA / RwPluginRegistry / RwError /
                       // RwFreeList (fwd) / RwBool / plugin typedefs /
                       // RwEngineInstance (canonical, DWARF layout)

// RwImage free functions — original in RWMBR/SDK/src/baimage.cpp.
// All 37 ledger symbols of that TU (0x270488..0x272568) are
// reimplemented in RwImage.cpp from the arm64 disassembly of the
// locked target. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// RwImage/RwRGBA/RwPluginRegistry/RwError are reused from
// RwTexture.h (same DWARF layouts); do not redefine them here.
// Integration conflicts (do not edit those files from here):
// - RwTexture.cpp / RpMatFx.cpp declare some functions below as
//   externals with matching signatures; the definitions here win.
// - tests/collision_stubs.cpp weak-stubs RwImageCreate /
//   RwImageDestroy / RwImageMakeMask / RwImageAllocatePixels;
//   the strong definitions here win.
//
// Module state lives inside the RwGlobals block pointed to by
// RwEngineInstance at byte offset imageModule.globalsOffset
// (TERAMATI). Engine function pointers used by this TU (TERAMATI
// offsets, INFERENSI names): +0x90 rgbaToPixel, +0x98
// rgbaSetFromPixel, +0x178 fexists, +0x1E0 strcpy, +0x1E8
// strncpy, +0x200 strrchr, +0x208 strchr, +0x210 strcmp,
// +0x220 strlen, +0x230 strlwr, +0x248 malloc, +0x250 free,
// +0x258 realloc, +0x268 freeListAlloc, +0x270 freeListFree.

struct RwStream; // incomplete here (bastream.h)

using RwImageCallBackRead = RwImage* (*)(const char* name);
using RwImageCallBackWrite = RwImage* (*)(RwImage* image,
                                          const char* name);

// rwImageFormat (baimage.h:106, size 0x40, DWARF members TERAMATI).
// Both extensions are stored with a leading '.' and BOTH are run
// through the engine strlwr (+0x230), so ucExtension is lowercase
// too in this build (quirk, TERAMATI).
struct rwImageFormat {
    char lcExtension[20];           // 0x00
    char ucExtension[20];           // 0x14
    RwImageCallBackRead readImage;  // 0x28
    RwImageCallBackWrite writeImage; // 0x30
    rwImageFormat* nextFormat;      // 0x38
};
VALIDATE_SIZE(rwImageFormat, 0x40);
VALIDATE_OFFSET(rwImageFormat, ucExtension, 0x14);
VALIDATE_OFFSET(rwImageFormat, readImage, 0x28);
VALIDATE_OFFSET(rwImageFormat, nextFormat, 0x38);

// rwImageGlobals (baimage.h:116, size 0x238, DWARF members
// TERAMATI). gammaTable is the 1/gamma table, invGammaTable the
// gamma table (TERAMATI from RwImageSetGamma).
struct rwImageGlobals {
    RwFreeList* imageFreeList;       // 0x000
    char* imagePath;                 // 0x008
    int32 imagePathSize;             // 0x010
    uint8 gammaTable[256];           // 0x014
    uint8 invGammaTable[256];        // 0x114
    float gammaVal;                  // 0x214
    uint8* scratchMem;               // 0x218
    int32 scratchMemSize;            // 0x220
    uint8 pad224[4];
    RwFreeList* imageFormatFreeList; // 0x228
    rwImageFormat* imageFormats;     // 0x230
};
VALIDATE_SIZE(rwImageGlobals, 0x238);
VALIDATE_OFFSET(rwImageGlobals, imagePath, 0x8);
VALIDATE_OFFSET(rwImageGlobals, gammaTable, 0x14);
VALIDATE_OFFSET(rwImageGlobals, invGammaTable, 0x114);
VALIDATE_OFFSET(rwImageGlobals, gammaVal, 0x214);
VALIDATE_OFFSET(rwImageGlobals, scratchMem, 0x218);
VALIDATE_OFFSET(rwImageGlobals, imageFormatFreeList, 0x228);
VALIDATE_OFFSET(rwImageGlobals, imageFormats, 0x230);

// ---- baimage.cpp API (addresses TERAMATI) ------------------------
void RwImageSetFreeListCreateParams(int32 blockSize,
                                    int32 preallocBlocks); // 0x270488
// blockSize argument is ignored (quirk); only preallocBlocks is
// stored, and the format free list reuses the image blockSize as
// its entriesPerBlock in _rwImageOpen (TERAMATI).
void RwImageFormatSetFreeListCreateParams(
    int32 blockSize, int32 preallocBlocks);                // 0x27049C
void* _rwImageOpen(void* instance, int32 offset,
                   int32 size);                            // 0x2704A8
RwBool RwImageSetGamma(float gamma);                       // 0x2706F8, =1
void* _rwImageClose(void* instance, int32 offset,
                    int32 size);                           // 0x2707E4
// Alpha channel copied through uncorrected (TERAMATI).
void _rwImageGammaUnCorrectArrayOfRGBA(RwRGBA* dst, RwRGBA* src,
                                       int32 count);       // 0x270918
void _rwImageGammaCorrectArrayOfRGBA(RwRGBA* dst, RwRGBA* src,
                                     int32 count);         // 0x270978
RwImage* RwImageCreate(int32 width, int32 height,
                       int32 depth);                       // 0x2709D8
RwBool RwImageDestroy(RwImage* image);                     // 0x270A50, =1
RwImage* RwImageFreePixels(RwImage* image);                // 0x270AD4
RwImage* RwImageAllocatePixels(RwImage* image);            // 0x270B1C
RwImage* RwImageResize(RwImage* image, int32 width,
                       int32 height);                      // 0x270C00
// a = max(r, g, b) on palette (depth 4/8) or pixels (depth 32);
// other depths are a no-op. Returns image (x0 preserved).
RwImage* RwImageMakeMask(RwImage* image);                  // 0x270DC0
RwImage* RwImageApplyMask(RwImage* image,
                          const RwImage* mask);            // 0x270F58
// Unsupported depth pair sets error 0x80000009 and then
// dereferences the nulled dst in the flag merge (quirk).
RwImage* RwImageCopy(RwImage* dst, const RwImage* src);    // 0x2712F8
const char* RwImageSetPath(const char* path);              // 0x2714E0
char* RwImageGetPath();                                    // 0x2715C0
// Stores the current globals into *path/*size and then reads them
// back, so the globals never change (quirk, TERAMATI).
void _rwImageSwapPath(char** path, int32* size);           // 0x2715E0
RwImage* RwImageRead(const char* name);                    // 0x271634
// File-local in the original (internal linkage, TERAMATI);
// declared here only so the header documents the TU. Defined
// static in RwImage.cpp, reached via RwImageRead/FindFileType.
// ImagePathForAllFullNames 0x271758, ImageAttempRead 0x2719E8,
// ImageDetermineExtender 0x271A70.
const char* RwImageFindFileType(const char* name);         // 0x271A3C
RwBool RwImageRegisterImageFormat(const char* extension,
                                  RwImageCallBackRead read,
                                  RwImageCallBackWrite write); // 0x271B48
RwImage* RwImageWrite(RwImage* image, const char* name);   // 0x271CDC
RwImage* RwImageReadMaskedImage(const char* name,
                                const char* maskName);     // 0x271DAC
uint32 RwRGBAToPixel(RwRGBA* rgba, int32 format);          // 0x271F94
RwRGBA* RwRGBASetFromPixel(RwRGBA* rgba, uint32 pixel,
                           int32 format);                  // 0x271FD8
int32 RwImageRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor ctor,
                            RwPluginObjectDestructor dtor,
                            RwPluginObjectCopy copy);      // 0x272014
int32 RwImageGetPluginOffset(uint32 pluginID);             // 0x27204C
RwBool RwImageValidatePlugins(const RwImage* image);       // 0x272064, =1
int32 RwImageStreamGetSize(const RwImage* image);          // 0x27206C
RwImage* RwImageStreamRead(RwStream* stream);              // 0x272090
const RwImage* RwImageStreamWrite(const RwImage* image,
                                  RwStream* stream);       // 0x2722A0
RwRGBA* RwRGBAGammaCorrect(RwRGBA* rgba);                  // 0x27238C
RwImage* RwImageGammaCorrect(RwImage* image);              // 0x2723E8
float RwImageGetGamma();                                   // 0x272548
