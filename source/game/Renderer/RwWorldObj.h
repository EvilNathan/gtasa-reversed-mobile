#pragma once

#include "../Peds/ClothesBuilder.h" // canonical minimal RwObject /
                                    // RwLLLink / RwFrame / RpClump /
                                    // RpAtomic / RpGeometry /
                                    // RwSphere / RwV3d layouts

// RwWorldObj — original RWMBR/SDK/world/baworobj.cpp (baworobj.h).
// All 62 ledger symbols of that TU (0x2C6E94..0x2C8F00)
// reimplemented in RwWorldObj.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts below are DWARF (arm64). RpAtomic/RpClump/RwFrame from
// ClothesBuilder.h pin only frame/geometry; their remaining
// fields (atomic repEntry 0x28, clump 0x58, renderFrame 0x8C,
// llWorldSectorsInAtomic 0x90; clump inWorldLink 0x40, callback
// 0x50, renderFrame 0x58; frame modelling 0x20) are reached by
// byte offset in RwWorldObj.cpp until the canonical headers
// grow the full layouts. Do not include Animation/RpAnimBlend.h,
// Renderer/RwTexture.h, Renderer/Mirrors.h or
// Renderer/VisibilityPlugins.h next to this header: they carry
// their own minimal RpClump/RpAtomic/RwFrame/RwLLLink/RwRGBA/
// RwCamera/RwSphere/RwError definitions (dedupe at integration;
// RwError/RwCamera/RwObjectHasFrame/RwLinkList below are the
// first complete copies, RwClump.h in flight defines
// RwObjectHasFrame/RwLinkList too and spells the sync callback
// as returning void — the disassembly here checks its return
// value, so it returns RwObjectHasFrame*).
//
// Plugin extensions (sizes/offsets TERAMATI from
// _rpWorldObjRegisterExtensions, pluginId 0x509):
// - RwCamera, 0x30: RpWorldCameraExt below; init/deinit/copy
//   swap camera beginUpdate/endUpdate/object.sync with
//   WorldCameraBeginUpdate/EndUpdate/Sync, chaining the old
//   callbacks saved in the extension.
// - RpAtomic, 0x10: { RpWorld* world; old sync }; sync becomes
//   WorldAtomicSync. Copy is a no-op (returns dst untouched).
// - RpClump, 0x08: RpWorld* only. Deinit is a no-op; copy adds
//   the dst clump to the src clump's world.
// - RpLight, 0x10: { RpWorld* world; old sync }; sync becomes
//   WorldLightSync. Deinit destroys the light ties but does
//   NOT restore the old sync (quirk, unlike camera/atomic).
// Module state: worldObjModule {globalsOffset, numInstances}
// (split .0/.1 in the binary); the globals block at
// RwEngineInstance + globalsOffset holds
// { RwFreeList* tieFreeList; RwFreeList* lightTieFreeList; }.
// Engine fields (TERAMATI offsets, INFERENSI names):
// RwEngineInstance+0x08 currentWorld, +0x10 renderFrame
// (uint16, reset to 1 by WorldObjectOpen), +0x248 malloc,
// +0x250 free, +0x258 realloc, +0x268 freeListAlloc,
// +0x270 freeListFree.
//
// Quirks preserved (TERAMATI, details in RwWorldObj.cpp):
// - _rpTieDestroy with null apAtom/worldSector returns 1
//   without unlinking or freeing (leak kept).
// - WorldCopyCameraExt leaves dst ext world untouched when
//   the src world is null (not zeroed).
// - RpWorldRemoveCamera/Atomic/Light never check the world
//   argument matches; RpWorldRemoveClump decrements the
//   extension world's count but returns the argument world.
// - RwCameraForAllClumpsInFrustum null-checks clump only in
//   the collAtomics list, not in noCollAtomics (deref kept).
// - WorldLightSync on old-sync failure sets error 0x80000016
//   and returns the light; camera/atomic return nullptr.
// - Tie allocation in WorldAtomicSync/WorldLightSync is not
//   null-checked before writing through it.
//
// BELUM TERBUKTI: exact DWARF spellings of the extension
// struct names and callback typedefs (INFERENSI below), the
// RwGlobals field names, and the exact BSP stack array size
// in the sync traversals (0x40 entries used here; the frame
// layout allows at most ~0x40, deeper trees overrun in the
// original too).

using RwBool = int32; // RenderWare boolean

struct RwStream;        // incomplete here
struct RwMatrixTag;     // bamatrix.h, size 0x40 (Maths/Quaternion.h)
struct RwMatrixTolerance; // incomplete here
struct RpMeshHeader;    // incomplete here
struct RwResEntry;      // incomplete here
struct RxPipeline;      // incomplete here

// RwError (baerr.h, size 0x08, DWARF).
struct RwError {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);
VALIDATE_OFFSET(RwError, errorCode, 0x4);

// RwLinkList (batypes.h, size 0x10, DWARF).
struct RwLinkList {
    RwLLLink link; // 0x00
};
VALIDATE_SIZE(RwLinkList, 0x10);
VALIDATE_OFFSET(RwLinkList, link, 0x0);

struct RwObjectHasFrame;
using RwObjectHasFrameSyncFunction =
    RwObjectHasFrame* (*)(RwObjectHasFrame*);

// RwObjectHasFrame (batypehf.h, size 0x28, DWARF). The frame
// pointer is object.parent (+0x08).
struct RwObjectHasFrame {
    RwObject object;                   // 0x00
    RwLLLink lFrame;                   // 0x10
    RwObjectHasFrameSyncFunction sync; // 0x20
};
VALIDATE_SIZE(RwObjectHasFrame, 0x28);
VALIDATE_OFFSET(RwObjectHasFrame, lFrame, 0x10);
VALIDATE_OFFSET(RwObjectHasFrame, sync, 0x20);

// RwModuleInfo (batypes.h, size 0x08, DWARF).
struct RwModuleInfo {
    int32 globalsOffset; // 0x00
    int32 numInstances;  // 0x04
};
VALIDATE_SIZE(RwModuleInfo, 0x8);
VALIDATE_OFFSET(RwModuleInfo, numInstances, 0x4);

// RwFreeList (bamemory.h, size 0x38, DWARF).
struct RwFreeList {
    uint32 entrySize;       // 0x00
    int32 entriesPerBlock;  // 0x04
    uint32 heapSize;        // 0x08
    uint32 alignment;       // 0x0C
    RwLinkList blockList;   // 0x10
    uint32 flags;           // 0x20
    uint32 pad24;           // 0x24
    RwLLLink link;          // 0x28
};
VALIDATE_SIZE(RwFreeList, 0x38);
VALIDATE_OFFSET(RwFreeList, blockList, 0x10);
VALIDATE_OFFSET(RwFreeList, link, 0x28);

// RwBBox (babbox.h, size 0x18, DWARF).
struct RwBBox {
    RwV3d sup; // 0x00
    RwV3d inf; // 0x0C
};
VALIDATE_SIZE(RwBBox, 0x18);
VALIDATE_OFFSET(RwBBox, inf, 0xC);

// RwPlane (baplane.h, size 0x10; name INFERENSI).
struct RwPlane {
    RwV3d normal;   // 0x00
    float distance; // 0x0C
};
VALIDATE_SIZE(RwPlane, 0x10);
VALIDATE_OFFSET(RwPlane, distance, 0xC);

// RwFrustumPlane (bacamera.h, size 0x14, DWARF).
struct RwFrustumPlane {
    RwPlane plane;   // 0x00
    uint8 closestX;  // 0x10
    uint8 closestY;  // 0x11
    uint8 closestZ;  // 0x12
    uint8 pad;       // 0x13
};
VALIDATE_SIZE(RwFrustumPlane, 0x14);
VALIDATE_OFFSET(RwFrustumPlane, closestX, 0x10);
VALIDATE_OFFSET(RwFrustumPlane, closestZ, 0x12);

// RpSector (basector.h, size 0x04, DWARF). type < 0 is a world
// sector; type >= 0 is a plane sector and doubles as the byte
// offset of the split axis inside RwV3d (0/4/8, TERAMATI use).
struct RpSector {
    int32 type; // 0x00
};
VALIDATE_SIZE(RpSector, 0x4);

// RpPlaneSector (basector.h, size 0x20, DWARF).
struct RpPlaneSector {
    int32 type;            // 0x00
    float value;           // 0x04
    RpSector* leftSubTree;  // 0x08
    RpSector* rightSubTree; // 0x10
    float leftValue;       // 0x18
    float rightValue;      // 0x1C
};
VALIDATE_SIZE(RpPlaneSector, 0x20);
VALIDATE_OFFSET(RpPlaneSector, leftSubTree, 0x8);
VALIDATE_OFFSET(RpPlaneSector, rightValue, 0x1C);

// RpMaterialList (bamateri.h, size 0x10, DWARF).
struct RpMaterialList {
    RpMaterial** materials; // 0x00
    int32 numMaterials;     // 0x08
    int32 space;            // 0x0C
};
VALIDATE_SIZE(RpMaterialList, 0x10);
VALIDATE_OFFSET(RpMaterialList, numMaterials, 0x8);

struct RpWorldSector;

// RpWorld (baworld.h:230, size 0xA8, DWARF).
struct RpWorld {
    RwObject object;                // 0x00
    uint32 flags;                   // 0x10
    int32 renderOrder;              // 0x14
    RpMaterialList matList;         // 0x18
    RpSector* rootSector;           // 0x28
    int32 numTexCoordSets;          // 0x30
    int32 numClumpsInWorld;         // 0x34
    RwLLLink* currentClumpLink;     // 0x38
    RwLinkList clumpList;           // 0x40
    RwLinkList lightList;           // 0x50
    RwLinkList directionalLightList; // 0x60
    RwV3d worldOrigin;              // 0x70
    RwBBox boundingBox;             // 0x7C
    uint32 pad94;                   // 0x94
    void* renderCallBack;           // 0x98
    RxPipeline* pipeline;           // 0xA0
};
VALIDATE_SIZE(RpWorld, 0xA8);
VALIDATE_OFFSET(RpWorld, renderOrder, 0x14);
VALIDATE_OFFSET(RpWorld, matList, 0x18);
VALIDATE_OFFSET(RpWorld, rootSector, 0x28);
VALIDATE_OFFSET(RpWorld, numClumpsInWorld, 0x34);
VALIDATE_OFFSET(RpWorld, currentClumpLink, 0x38);
VALIDATE_OFFSET(RpWorld, clumpList, 0x40);
VALIDATE_OFFSET(RpWorld, lightList, 0x50);
VALIDATE_OFFSET(RpWorld, directionalLightList, 0x60);
VALIDATE_OFFSET(RpWorld, boundingBox, 0x7C);
VALIDATE_OFFSET(RpWorld, pipeline, 0xA0);

// RpWorldSector (basector.h:115, size 0xE8, DWARF).
struct RpWorldSector {
    int32 type;                    // 0x00
    void* polygons;                // 0x08
    RwV3d* vertices;               // 0x10
    RwV3d* normals;                // 0x18
    RwTexCoords* texCoords[8];     // 0x20
    RwRGBA* preLitLum;             // 0x60
    RwResEntry* repEntry;          // 0x68
    RwLinkList collAtomicsInWorldSector;   // 0x70
    RwLinkList noCollAtomicsInWorldSector; // 0x80
    RwLinkList lightsInWorldSector;        // 0x90
    RwBBox boundingBox;            // 0xA0
    RwBBox tightBoundingBox;       // 0xB8
    RpMeshHeader* mesh;            // 0xD0
    RxPipeline* pipeline;          // 0xD8
    uint16 matListWindowBase;      // 0xE0
    uint16 numVertices;            // 0xE2
    uint16 numPolygons;            // 0xE4
    uint16 pad;                    // 0xE6
};
VALIDATE_SIZE(RpWorldSector, 0xE8);
VALIDATE_OFFSET(RpWorldSector, texCoords, 0x20);
VALIDATE_OFFSET(RpWorldSector, repEntry, 0x68);
VALIDATE_OFFSET(RpWorldSector, collAtomicsInWorldSector, 0x70);
VALIDATE_OFFSET(RpWorldSector, noCollAtomicsInWorldSector, 0x80);
VALIDATE_OFFSET(RpWorldSector, lightsInWorldSector, 0x90);
VALIDATE_OFFSET(RpWorldSector, boundingBox, 0xA0);
VALIDATE_OFFSET(RpWorldSector, mesh, 0xD0);
VALIDATE_OFFSET(RpWorldSector, numVertices, 0xE2);

// RpTie (baworobj.h, size 0x30, DWARF).
struct RpTie {
    RwLLLink lAtomicInWorldSector; // 0x00
    RpAtomic* apAtom;              // 0x10
    RwLLLink lWorldSectorInAtomic; // 0x18
    RpWorldSector* worldSector;    // 0x28
};
VALIDATE_SIZE(RpTie, 0x30);
VALIDATE_OFFSET(RpTie, apAtom, 0x10);
VALIDATE_OFFSET(RpTie, lWorldSectorInAtomic, 0x18);
VALIDATE_OFFSET(RpTie, worldSector, 0x28);

struct RpLight;

// RpLightTie (baworobj.h, size 0x30, DWARF).
struct RpLightTie {
    RwLLLink lightInWorldSector; // 0x00
    RpLight* light;              // 0x10
    RwLLLink WorldSectorInLight; // 0x18
    RpWorldSector* sect;         // 0x28
};
VALIDATE_SIZE(RpLightTie, 0x30);
VALIDATE_OFFSET(RpLightTie, light, 0x10);
VALIDATE_OFFSET(RpLightTie, WorldSectorInLight, 0x18);
VALIDATE_OFFSET(RpLightTie, sect, 0x28);

// RpLight (balight.h, size 0x68, DWARF). object.object.subType
// sign selects the world list: >= 0 directional/ambient
// (directionalLightList, no sector ties), < 0 point/spot
// (lightList + sector ties) — TERAMATI.
struct RpLight {
    RwObjectHasFrame object;     // 0x00
    float radius;                // 0x28
    float color[4];              // 0x2C (RwRGBAReal)
    float minusCosAngle;         // 0x3C
    RwLinkList WorldSectorsInLight; // 0x40
    RwLLLink inWorld;            // 0x50
    uint16 lightFrame;           // 0x60
    uint8 isMainLight;           // 0x62
    uint8 pad[5];                // 0x63
};
VALIDATE_SIZE(RpLight, 0x68);
VALIDATE_OFFSET(RpLight, radius, 0x28);
VALIDATE_OFFSET(RpLight, minusCosAngle, 0x3C);
VALIDATE_OFFSET(RpLight, WorldSectorsInLight, 0x40);
VALIDATE_OFFSET(RpLight, inWorld, 0x50);
VALIDATE_OFFSET(RpLight, lightFrame, 0x60);

struct RwCamera;
using RwCameraCallBack = RwCamera* (*)(RwCamera*, void*);
using RwCameraBeginUpdateFunction = RwCamera* (*)(RwCamera*);
using RwCameraEndUpdateFunction = RwCamera* (*)(RwCamera*);

// RwCamera (bacamera.h, size 0x1B0, DWARF).
struct RwCamera {
    RwObjectHasFrame object;       // 0x00
    int32 projectionType;          // 0x28
    uint32 pad2C;                  // 0x2C
    RwCameraBeginUpdateFunction beginUpdate; // 0x30
    RwCameraEndUpdateFunction endUpdate;     // 0x38
    uint8 viewMatrix[0x40];        // 0x40 (RwMatrixTag)
    RwRaster* frameBuffer;         // 0x80
    RwRaster* zBuffer;             // 0x88
    float viewWindow[2];           // 0x90 (RwV2d)
    float recipViewWindow[2];      // 0x98
    float viewOffset[2];           // 0xA0
    float nearPlane;               // 0xA8
    float farPlane;                // 0xAC
    float fogPlane;                // 0xB0
    float zScale;                  // 0xB4
    float zShift;                  // 0xB8
    uint16 renderFrame;            // 0xBC
    uint16 pad;                    // 0xBE
    RwFrustumPlane frustumPlanes[6]; // 0xC0
    RwBBox frustumBoundBox;        // 0x138
    RwV3d frustumCorners[8];       // 0x150
};
VALIDATE_SIZE(RwCamera, 0x1B0);
VALIDATE_OFFSET(RwCamera, beginUpdate, 0x30);
VALIDATE_OFFSET(RwCamera, endUpdate, 0x38);
VALIDATE_OFFSET(RwCamera, frameBuffer, 0x80);
VALIDATE_OFFSET(RwCamera, renderFrame, 0xBC);
VALIDATE_OFFSET(RwCamera, frustumPlanes, 0xC0);
VALIDATE_OFFSET(RwCamera, frustumBoundBox, 0x138);
VALIDATE_OFFSET(RwCamera, frustumCorners, 0x150);

// World-object plugin extensions (names INFERENSI, layout
// TERAMATI). Stored at object + extOffset, offsets registered
// by _rpWorldObjRegisterExtensions.
struct RpWorldCameraExt { // size 0x30
    RpWorldSector** sectors; // 0x00
    int32 numSectorsAlloc;   // 0x08
    int32 numSectors;        // 0x0C
    RpWorld* world;          // 0x10
    RwCameraBeginUpdateFunction oldBeginUpdate; // 0x18
    RwCameraEndUpdateFunction oldEndUpdate;     // 0x20
    RwObjectHasFrameSyncFunction oldSync;       // 0x28
};
VALIDATE_SIZE(RpWorldCameraExt, 0x30);
VALIDATE_OFFSET(RpWorldCameraExt, numSectors, 0xC);
VALIDATE_OFFSET(RpWorldCameraExt, world, 0x10);
VALIDATE_OFFSET(RpWorldCameraExt, oldSync, 0x28);

struct RpWorldAtomicExt { // size 0x10
    RpWorld* world;                      // 0x00
    RwObjectHasFrameSyncFunction oldSync; // 0x08
};
VALIDATE_SIZE(RpWorldAtomicExt, 0x10);
VALIDATE_OFFSET(RpWorldAtomicExt, oldSync, 0x8);

struct RpWorldLightExt { // size 0x10
    RpWorld* world;                      // 0x00
    RwObjectHasFrameSyncFunction oldSync; // 0x08
};
VALIDATE_SIZE(RpWorldLightExt, 0x10);
VALIDATE_OFFSET(RpWorldLightExt, oldSync, 0x8);

// Module globals block at RwEngineInstance +
// worldObjModule.globalsOffset (name INFERENSI).
struct RpWorldObjGlobals {
    RwFreeList* tieFreeList;      // 0x00
    RwFreeList* lightTieFreeList; // 0x08
};
VALIDATE_SIZE(RpWorldObjGlobals, 0x10);

using RpWorldSectorCallBack =
    RpWorldSector* (*)(RpWorldSector*, void*);
using RpAtomicCallBack = RpAtomic* (*)(RpAtomic*, void*);
using RpLightCallBack = RpLight* (*)(RpLight*, void*);
using RpClumpCallBack = RpClump* (*)(RpClump*, void*);

// Plain (unmangled) symbol in the target (TERAMATI via nm);
// defined by Renderer/RwTexture.cpp.
extern "C" void* RwEngineInstance; // 0x89A358

// ---- baworobj.cpp API (addresses TERAMATI) ------------------
// The 37 file-static symbols (WorldObjectOpen/Close,
// WorldInit/DeInit/Copy*Ext, read/write/size*Mesh/Native,
// WorldAdd/RemoveClump*, WorldCameraSync/Begin/EndUpdate,
// WorldAtomicSync, WorldLightSync) are declared only in
// RwWorldObj.cpp; they are reached through the plugin
// registrations and the object sync/begin/end slots.
void RpTieSetFreeListCreateParams(int32 blockSize,
                                  int32 numBlocksToPrealloc);
                                                        // 0x2C6E94
void RpLightTieSetFreeListCreateParams(int32 blockSize,
                                       int32 numBlocksToPrealloc);
                                                        // 0x2C6EA8
RwBool _rpLightTieDestroy(RpLightTie* tie);             // 0x2C6EBC
RwBool _rpTieDestroy(RpTie* tie);                       // 0x2C6F1C
RwBool _rpWorldObjRegisterExtensions();                 // 0x2C6F88
RpWorld* RpWorldAddCamera(RpWorld* world,
                          RwCamera* camera);            // 0x2C78F0
RpWorld* RpWorldRemoveCamera(RpWorld* world,
                             RwCamera* camera);         // 0x2C792C
RpWorld* RwCameraGetWorld(const RwCamera* camera);      // 0x2C798C
RpWorld* RpWorldAddAtomic(RpWorld* world,
                          RpAtomic* atomic);            // 0x2C79A0
RpWorld* RpWorldRemoveAtomic(RpWorld* world,
                             RpAtomic* atomic);         // 0x2C79E8
RpWorld* RpAtomicGetWorld(const RpAtomic* atomic);      // 0x2C7AB0
RpAtomic* RpAtomicForAllWorldSectors(
    RpAtomic* atomic, RpWorldSectorCallBack callBack,
    void* data);                                       // 0x2C7AC0
RpWorldSector* RpWorldSectorForAllAtomics(
    RpWorldSector* sector, RpAtomicCallBack callBack,
    void* data);                                       // 0x2C7B20
RpWorldSector* RpWorldSectorForAllCollisionAtomics(
    RpWorldSector* sector, RpAtomicCallBack callBack,
    void* data);                                       // 0x2C7C34
RpWorldSector* RpWorldSectorForAllLights(
    RpWorldSector* sector, RpLightCallBack callBack,
    void* data);                                       // 0x2C7CE0
RpWorld* RpWorldAddClump(RpWorld* world,
                         RpClump* clump);               // 0x2C7DE4
RpWorld* RpWorldRemoveClump(RpWorld* world,
                            RpClump* clump);            // 0x2C7FBC
RwCamera* RwCameraForAllSectorsInFrustum(
    RwCamera* camera, RpWorldSectorCallBack callBack,
    void* data);                                       // 0x2C8284
RpWorld* RpClumpGetWorld(const RpClump* clump);         // 0x2C82F0
RwCamera* RwCameraForAllClumpsInFrustum(RwCamera* camera,
                                        void* data);    // 0x2C8300
RwCamera* RwCameraForAllClumpsNotInFrustum(RwCamera* camera,
                                           int32 count,
                                           void* data); // 0x2C84BC
RpWorld* RpWorldAddLight(RpWorld* world,
                         RpLight* light);               // 0x2C8588
RpWorld* RpWorldRemoveLight(RpWorld* world,
                            RpLight* light);            // 0x2C85F4
RpWorld* RpLightGetWorld(const RpLight* light);         // 0x2C86A8
RpLight* RpLightForAllWorldSectors(
    RpLight* light, RpWorldSectorCallBack callBack,
    void* data);                                       // 0x2C86B8
