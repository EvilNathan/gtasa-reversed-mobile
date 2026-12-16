#pragma once

#include "../../core/Types.h"
#include "Sprite2d.h"  // RwTexture / RwRaster (canonical, DWARF layout)
#include "TxdStore.h"  // RwTexDictionary (size 0x30 pad, canonical)

// RwTexture free functions — original in RWMBR/SDK/src/batextur.cpp.
// All 51 ledger symbols of that TU (0x273A1C..0x275CEC) are
// reimplemented in RwTexture.cpp from the arm64 disassembly of the
// locked target. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// RwTexture/RwRaster come from Sprite2d.h and RwTexDictionary from
// TxdStore.h (only its size is pinned there; fields are reached by
// byte offset in the .cpp: object type +0x00, parent +0x08,
// texturesInDict +0x10, lInInstance +0x20 — TERAMATI).
// RwRaster fields past Sprite2d.h's pad are likewise offset-reached:
// cType +0x2C, cFormat +0x2E, dbEntry +0x38 (TERAMATI; the fuller
// layout exists in Peds/ClothesBuilder.h — dedupe at integration).
//
// Integration conflicts (do not edit those files from here):
// - RwRGBA / RwLLLink below duplicate Peds/ClothesBuilder.h,
//   Renderer/PostEffects.h, Renderer/Sprite.h and others (same
//   DWARF layouts); including any of them next to this header is a
//   redefinition until deduped.
// - tests/collision_stubs.cpp may weak-stub functions here; the
//   strong definitions in RwTexture.cpp win.
//
// Module state lives inside the RwGlobals block pointed to by
// RwEngineInstance at byte offset textureModule.globalsOffset
// (TERAMATI). Engine function pointers used by this TU (TERAMATI
// offsets, INFERENSI names): +0xC0 textureSetRaster, +0x1E8
// strncpy, +0x1F0 strcat, +0x220 strlen, +0x250 free,
// +0x268 freeListAlloc, +0x270 freeListFree.

// RwRGBA (bacolor.h, size 0x04).
struct RwRGBA {
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03
};
VALIDATE_SIZE(RwRGBA, 0x4);
VALIDATE_OFFSET(RwRGBA, a, 0x3);

// RwLLLink (batypes.h, size 0x10); RwLinkList is the same layout.
struct RwLLLink {
    RwLLLink* next; // 0x00
    RwLLLink* prev; // 0x08
};
VALIDATE_SIZE(RwLLLink, 0x10);
VALIDATE_OFFSET(RwLLLink, prev, 0x8);

// RwImage (baimage.h:52, size 0x28, DWARF members TERAMATI).
struct RwImage {
    int32 flags;     // 0x00
    int32 width;     // 0x04
    int32 height;    // 0x08
    int32 depth;     // 0x0C
    int32 stride;    // 0x10
    uint8 pad14[4];
    uint8* cpPixels; // 0x18
    RwRGBA* palette; // 0x20
};
VALIDATE_SIZE(RwImage, 0x28);
VALIDATE_OFFSET(RwImage, width, 0x4);
VALIDATE_OFFSET(RwImage, depth, 0xC);
VALIDATE_OFFSET(RwImage, cpPixels, 0x18);
VALIDATE_OFFSET(RwImage, palette, 0x20);

// RwError (plcore/baerr.h:39, size 0x08, DWARF).
struct RwError {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);
VALIDATE_OFFSET(RwError, errorCode, 0x4);

struct RwPluginRegEntry;

// RwPluginRegistry (plcore/batkreg.h:212, size 0x20, DWARF).
struct RwPluginRegistry {
    int32 sizeOfStruct;     // 0x00
    int32 origSizeOfStruct; // 0x04
    int32 maxSizeOfStruct;  // 0x08
    int32 staticAlloc;      // 0x0C
    RwPluginRegEntry* firstRegEntry; // 0x10
    RwPluginRegEntry* lastRegEntry;  // 0x18
};
VALIDATE_SIZE(RwPluginRegistry, 0x20);
VALIDATE_OFFSET(RwPluginRegistry, firstRegEntry, 0x10);

// Opaque in this TU. RwFreeList static instances are 0x38 bytes
// (INFERENSI from adjacent static addresses); rwPalQuant is 0x20
// (DWARF palquant.h:70), only stack-allocated here.
struct RwFreeList;
struct rwPalQuant {
    uint8 pad00[0x20];
};
VALIDATE_SIZE(rwPalQuant, 0x20);

using RwBool = int32;
using RwTextureCallBackFind = RwTexture* (*)(const char* name);
using RwTextureCallBackRead = RwTexture* (*)(const char* name,
                                             const char* maskName);
using RwTextureCallBackMipmapGeneration = RwRaster* (*)(RwRaster* raster,
                                                        RwImage* image);
using RwTextureCallBackMipmapName = RwBool (*)(char* name, char* maskName,
                                               uint8 mipLevel, int32 format);
using RwPluginObjectConstructor = void* (*)(void* object, int32 offset,
                                            int32 size);
using RwPluginObjectDestructor = void* (*)(void* object, int32 offset,
                                           int32 size);
using RwPluginObjectCopy = void* (*)(void* dst, const void* src,
                                     int32 offset, int32 size);

// Texture module globals inside RwGlobals (layout TERAMATI from
// every access; struct name INFERENSI, DWARF name not recovered).
// field40/field48: freed via engine+0x250 and zeroed in Close,
// zeroed in Open; exact meaning BELUM TERBUKTI.
struct RwTextureGlobals {
    RwLLLink texDicts;                    // 0x00
    RwFreeList* textureFreeList;          // 0x10
    RwFreeList* texDictFreeList;          // 0x18
    RwTexDictionary* currentTexDict;      // 0x20
    RwTextureCallBackRead textureRead;    // 0x28
    RwTextureCallBackFind textureFind;    // 0x30
    RwBool mipmapping;                    // 0x38
    RwBool autoMipmapping;                // 0x3C
    void* field40;                        // 0x40
    uint16 field48;                       // 0x48
    uint8 pad4A[6];
    RwTextureCallBackMipmapGeneration mipmapGeneration; // 0x50
    RwTextureCallBackMipmapName mipmapName;             // 0x58
};
VALIDATE_SIZE(RwTextureGlobals, 0x60);
VALIDATE_OFFSET(RwTextureGlobals, textureFreeList, 0x10);
VALIDATE_OFFSET(RwTextureGlobals, currentTexDict, 0x20);
VALIDATE_OFFSET(RwTextureGlobals, textureFind, 0x30);
VALIDATE_OFFSET(RwTextureGlobals, mipmapping, 0x38);
VALIDATE_OFFSET(RwTextureGlobals, mipmapName, 0x58);

// Plain (unmangled) symbols in the target (TERAMATI via nm).
extern "C" {
extern void* RwEngineInstance;          // 0x89A358
extern RwPluginRegistry textureTKList;  // 0x85A6A8, {104,104,0,0,0,0}
extern RwPluginRegistry texDictTKList;  // 0x85A6C8, {48,48,0,0,0,0}
}

// ---- batextur.cpp API (addresses TERAMATI) -----------------------
// refCount++/-- around plugin deinit + unlink + raster destroy +
// freelist free; returns 1. Dict pointer is NOT nulled (quirk).
RwBool TextureAnnihilate(RwTexture* texture); // 0x273A1C
RwBool RwTextureSetFindCallBack(RwTextureCallBackFind cb);   // 0x273AB4
RwTextureCallBackFind RwTextureGetFindCallBack();            // 0x273ADC
RwBool RwTextureSetReadCallBack(RwTextureCallBackRead cb);   // 0x273AFC
RwTextureCallBackRead RwTextureGetReadCallBack();            // 0x273B24
RwBool RwTextureSetMipmapping(RwBool enable);                // 0x273B44
RwBool RwTextureGetMipmapping();                             // 0x273B6C
RwBool RwTextureSetAutoMipmapping(RwBool enable);            // 0x273B8C
RwBool RwTextureGetAutoMipmapping();                         // 0x273BB4
// Sets BOTH mipmapping and autoMipmapping (TERAMATI).
RwBool _rwTextureSetAutoMipMapState(RwBool enable);          // 0x273BD4
RwBool _rwTextureGetAutoMipMapState();                       // 0x273C08
// raster != nullptr: engine+0xC0(texture, raster, 0), returns
// texture on success, nullptr on failure. raster == nullptr:
// texture->raster = nullptr, returns texture.
RwTexture* RwTextureSetRaster(RwTexture* texture,
                              RwRaster* raster);             // 0x273C28
RwTexDictionary* RwTexDictionaryCreate();                    // 0x273C78
RwBool RwTexDictionaryDestroy(RwTexDictionary* dict);        // 0x273D10
const RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*cb)(RwTexture* texture, void* data),
    void* data);                                             // 0x273DCC
// refCount--; >0 keeps alive (==1 + dbEntry notifies
// CanUnloadTextureEntry). <=0 with a dbEntry raster resets
// refCount to 1 and notifies instead of destroying (quirk).
RwBool RwTextureDestroy(RwTexture* texture);                 // 0x273E2C
RwBool RwTexDictionaryForAllTexDictionaries(
    RwTexDictionary* (*cb)(RwTexDictionary* dict, void* data),
    void* data);                                             // 0x273F0C
// Dereferences raster->cType with no null check (quirk).
// filterAddressing = cType == 5 ? 0x3302 : 0x1102, refCount = 1.
RwTexture* RwTextureCreate(RwRaster* raster);                // 0x273F74
RwTexture* RwTextureSetName(RwTexture* texture,
                            const char* name);               // 0x274000
RwTexture* RwTextureSetMaskName(RwTexture* texture,
                                const char* maskName);       // 0x274090
RwTexture* RwTexDictionaryAddTexture(RwTexDictionary* dict,
                                     RwTexture* texture);    // 0x274120
RwTexture* RwTexDictionaryRemoveTexture(RwTexture* texture); // 0x27415C
// Case-insensitive (a-z folded to A-Z) name match.
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict,
                                           const char* name); // 0x27417C
int32 RwTexDictionaryGetNumTextures(RwTexDictionary* dict);  // 0x274200
RwTexture* RwTexDictionaryGetTextureByIndex(RwTexDictionary* dict,
                                            int32 index);    // 0x274220
RwTexDictionary* RwTexDictionarySetCurrent(RwTexDictionary* dict); // 0x27425C
RwTexDictionary* RwTexDictionaryGetCurrent();                // 0x27427C
// No callback installed: returns 0.
RwBool RwTextureGenerateMipmapName(char* name, char* maskName,
                                   uint8 mipLevel,
                                   int32 format);            // 0x27429C
// TextureDatabaseRuntime first, then find callback (both bump
// refCount), then read callback (no bump; added to current dict).
RwTexture* RwTextureRead(const char* name,
                         const char* maskName);              // 0x2742C8
int32 RwTextureRegisterPlugin(int32 size, uint32 pluginID,
                              RwPluginObjectConstructor ctor,
                              RwPluginObjectDestructor dtor,
                              RwPluginObjectCopy copy);      // 0x274398
int32 RwTextureGetPluginOffset(uint32 pluginID);             // 0x2743D0
RwBool RwTextureValidatePlugins(const RwTexture* texture);   // 0x2743E8, =1
int32 RwTexDictionaryRegisterPlugin(int32 size, uint32 pluginID,
                                    RwPluginObjectConstructor ctor,
                                    RwPluginObjectDestructor dtor,
                                    RwPluginObjectCopy copy); // 0x2743F0
int32 RwTexDictionaryGetPluginOffset(uint32 pluginID);       // 0x274428
RwBool RwTexDictionaryValidatePlugins(
    const RwTexDictionary* dict);                            // 0x274440, =1
RwBool RwTextureSetMipmapGenerationCallBack(
    RwTextureCallBackMipmapGeneration cb);                   // 0x274448
RwTextureCallBackMipmapGeneration
RwTextureGetMipmapGenerationCallBack();                      // 0x274470
RwBool RwTextureSetMipmapNameCallBack(
    RwTextureCallBackMipmapName cb);                         // 0x274490
RwTextureCallBackMipmapName RwTextureGetMipmapNameCallBack(); // 0x2744B8
// Calls the generation callback with no null check (quirk);
// returns callback result != nullptr.
RwBool RwTextureRasterGenerateMipmaps(RwRaster* raster,
                                      RwImage* image);       // 0x2744D8
void* _rwTextureClose(void* instance, int32 offset,
                      int32 size);                           // 0x274510
void RwTextureSetFreeListCreateParams(int32 blockSize,
                                      int32 preallocBlocks); // 0x2746A0
void RwTexDictionarySetFreeListCreateParams(
    int32 blockSize, int32 preallocBlocks);                  // 0x2746B4
void* _rwTextureOpen(void* instance, int32 offset,
                     int32 size);                            // 0x2746C8

// ---- file statics (internal linkage, TERAMATI; declared and
// defined in RwTexture.cpp, reached through the callbacks) ------
// TextureDefaultFind 0x274910, TextureDefaultRead 0x274A58,
// TextureRasterDefaultBuildMipmaps 0x275400,
// TextureDefaultMipmapName 0x2756B0 (appends "m"+hex digit of
// level 1..15, plain "m" otherwise — including level 0, so
// TextureDefaultRead looks up "<name>m"; format ignored),
// TextureImageReadAndSize 0x275748, PalettizeMipmaps 0x275A64,
// PalettizeImage 0x275C2C.
