#pragma once

#include "RwWorldObj.h" // canonical RpWorld / RpWorldSector /
                        // RpPlaneSector / RpLight / RwBBox /
                        // RwLinkList / RwFreeList layouts

// RwWorld — original RWMBR/SDK/world/baworld.cpp.
// All 32 ledger symbols of that TU (0x2C5ABC..0x2C6E94)
// reimplemented in RwWorld.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// RpWorld::renderCallBack (RwWorldObj.h) is void* there; this
// TU casts it to RpSectorRenderCallBack (TERAMATI use). The
// RwPluginRegistry layout (batkreg.h, size 0x20) is defined in
// RwTexture.h, which cannot be included next to RwWorldObj.h
// (duplicate RwRGBA/RwLLLink/RwError/RwFreeList/RwBool), so it
// is only forward-declared here and completed in RwWorld.cpp;
// dedupe at integration. worldTKList (0x85BF90, this TU) and
// sectorTKList (0x85BF70, basector.cpp) start as
// {sizeOfStruct, origSizeOfStruct} = {0xA8, 0xA8} /
// {0xE8, 0xE8}, rest zero (TERAMATI .data bytes).
//
// Module state: static worldModule {globalsOffset,
// numInstances} (0x89B1F8, split .0/.1 in the binary) and
// static _rpWorldListFreeList (0x89B1C0). The globals block at
// RwEngineInstance + globalsOffset holds RpWorldGlobals below
// (name INFERENSI): the free list of registered-world entries
// plus the entry list head. Engine fields (TERAMATI offsets,
// INFERENSI names): RwEngineInstance+0x00 currentCamera,
// +0x08 currentWorld, +0x10 renderFrame (uint16), +0x248
// malloc, +0x250 free, +0x268 freeListAlloc, +0x270
// freeListFree. The default world pipeline is read from
// RwEngineInstance + _rxPipelineGlobalsOffset + 0x58
// (TERAMATI; field name INFERENSI).
//
// Quirks preserved (TERAMATI, details in RwWorld.cpp):
// - _rpWorldForAllGlobalLights always returns 1, even when
//   the callback stops the walk early.
// - RpWorldForAllLights stops entirely (skips the local
//   lightList) when a directional-light callback returns null.
// - RpWorldCreate reports a failed sector allocation with
//   _rwerror(0x80000013, 4) — the 4 is not the sector size.
// - RpWorldSectorGetWorld treats a world with object
//   privateFlags bit 0 as one contiguous block and matches
//   sector pointers up to world+size inclusive.
// - RpWorldDestroy/RpWorldCreate unregister/register inline;
//   a failed entry allocation in RpWorldCreate is silently
//   ignored and creation continues.
// - BSP walks use a fixed 64-entry stack (0x200 bytes);
//   deeper trees overrun in the original too.
// - WorldSectorRender ignores its data argument and skips
//   the atomic lists when RpWorldSectorRender returns null.
//
// BELUM TERBUKTI: exact DWARF names of RpWorldGlobals /
// RpWorldListEntry and of the pipeline-globals field at
// +0x58 (INFERENSI below).

struct RwPluginRegistry; // batkreg.h, size 0x20 (RwTexture.h)
struct RpBuildMesh;      // incomplete here

extern "C" RwPluginRegistry worldTKList;  // 0x85BF90, this TU
extern "C" RwPluginRegistry sectorTKList; // 0x85BF70, basector.cpp

using RpSectorRenderCallBack = RpWorldSector* (*)(RpWorldSector*);
using RpMaterialCallBack = RpMaterial* (*)(RpMaterial*, void*);

// RpPolygon (basector.h:99, size 0x08, DWARF; member order
// TERAMATI from RpWorldUnlock: matIndex first).
struct RpPolygon {
    uint16 matIndex;     // 0x00
    uint16 vertIndex[3]; // 0x02
};
VALIDATE_SIZE(RpPolygon, 0x8);
VALIDATE_OFFSET(RpPolygon, vertIndex, 0x2);

// Registered-world entry (size 0x20, TERAMATI from the free
// list entry size in WorldOpen; name INFERENSI). size is the
// world's plugin-extended size, used by the contiguous check
// in RpWorldSectorGetWorld.
struct RpWorldListEntry {
    RpWorld* world;  // 0x00
    uint32 size;     // 0x08
    uint32 pad0C;    // 0x0C
    RwLLLink link;   // 0x10
};
VALIDATE_SIZE(RpWorldListEntry, 0x20);
VALIDATE_OFFSET(RpWorldListEntry, size, 0x8);
VALIDATE_OFFSET(RpWorldListEntry, link, 0x10);

// Module globals block at RwEngineInstance +
// worldModule.globalsOffset (name INFERENSI, layout TERAMATI).
struct RpWorldGlobals {
    RwFreeList* worldListFreeList; // 0x00
    RwLinkList worldList;          // 0x08
};
VALIDATE_SIZE(RpWorldGlobals, 0x18);
VALIDATE_OFFSET(RpWorldGlobals, worldList, 0x8);

// ---- baworld.cpp API (addresses TERAMATI) -------------------
// The 3 file-static symbols (WorldSectorRender,
// WorldSectorDeinstanceAll, WorldSectorDestroyRecurse) plus
// WorldOpen/WorldClose are declared only in RwWorld.cpp; they
// are reached through RpWorldRender and the plugin
// registration in RpWorldPluginAttach.
RpWorldSector* _rpSectorDefaultRenderCallBack(
    RpWorldSector* sector);                             // 0x2C5ABC
RwBool _rpWorldForAllGlobalLights(RpLightCallBack callBack,
                                  void* data);          // 0x2C5B2C
RpWorldSector* _rpWorldSectorForAllLocalLights(
    RpWorldSector* sector, RpLightCallBack callBack,
    void* data);                                       // 0x2C5B8C
RwBool _rpWorldFindBBox(RpWorld* world, RwBBox* bbox);  // 0x2C5BF4
RpWorld* _rpWorldSetupSectorBoundingBoxes(RpWorld* world);
                                                        // 0x2C5C98
void _rpWorldRegisterWorld(RpWorld* world, uint32 size);// 0x2C5D5C
void _rpWorldUnregisterWorld(RpWorld* world);           // 0x2C5DD8
RpWorld* RpWorldLock(RpWorld* world);                   // 0x2C5E38
RpWorld* RpWorldUnlock(RpWorld* world);                 // 0x2C5EBC
RpWorld* RpWorldSectorGetWorld(const RpWorldSector* sector);
                                                        // 0x2C5FD4
RpWorld* RpWorldForAllWorldSectors(
    RpWorld* world, RpWorldSectorCallBack callBack,
    void* data);                                       // 0x2C608C
RpWorld* RpWorldRender(RpWorld* world);                 // 0x2C6114
RwBool RpWorldDestroy(RpWorld* world);                  // 0x2C6288
RpWorld* RpWorldSetSectorRenderCallBack(
    RpWorld* world, RpSectorRenderCallBack callBack);   // 0x2C66F4
RpSectorRenderCallBack RpWorldGetSectorRenderCallBack(
    const RpWorld* world);                              // 0x2C670C
RpWorld* RpWorldCreate(RwBBox* bbox);                   // 0x2C6714
RwBool RpWorldInstance(RpWorld* world);                 // 0x2C696C
RpWorld* RpWorldForAllClumps(RpWorld* world,
                             RpClumpCallBack callBack,
                             void* data);               // 0x2C6A14
RpWorld* RpWorldForAllMaterials(RpWorld* world,
                                RpMaterialCallBack callBack,
                                void* data);            // 0x2C6A7C
RpWorld* RpWorldForAllLights(RpWorld* world,
                             RpLightCallBack callBack,
                             void* data);               // 0x2C6AE4
int32 RpWorldRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*ctor)(void*, int32, int32),
    void* (*dtor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32));   // 0x2C6B80
int32 RpWorldRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32,
                       int32),
    int32 (*getSize)(const void*, int32, int32));       // 0x2C6BB8
int32 RpWorldSetStreamAlwaysCallBack(
    uint32 pluginID,
    int32 (*callBack)(void*, int32, int32));            // 0x2C6BE8
int32 RpWorldSetStreamRightsCallBack(
    uint32 pluginID,
    int32 (*callBack)(void*, int32, int32, uint32));    // 0x2C6C08
int32 RpWorldGetPluginOffset(uint32 pluginID);          // 0x2C6C28
RwBool RpWorldValidatePlugins(RpWorld* world);          // 0x2C6C40
RwBool RpWorldPluginAttach();                           // 0x2C6C48
