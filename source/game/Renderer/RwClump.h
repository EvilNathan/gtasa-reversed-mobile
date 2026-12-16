#pragma once

#include "../Peds/ClothesBuilder.h" // canonical (minimal) RpClump /
                                    // RpAtomic / RpGeometry / RwFrame /
                                    // RwObject / RwLLLink / RwSphere /
                                    // RwV3d layouts, reused as-is

// RwClump — original RWMBR/SDK/world/baclump.cpp (baclump.h).
// All 67 ledger symbols of that TU (0x2B9A3C..0x2BC29C)
// reimplemented in RwClump.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI, DWARF): RpClump size 0x60 (object 0x00,
// atomicList 0x10, lightList 0x20, cameraList 0x30,
// inWorldLink 0x40, callback 0x50, renderFrame 0x58, pad 0x5A);
// RpAtomic size 0xA8 (object RwObjectHasFrame 0x00, repEntry
// 0x28, geometry 0x30, boundingSphere 0x38,
// worldBoundingSphere 0x48, clump 0x58, inClumpLink 0x60,
// renderCallBack 0x70, interpolator 0x78, renderFrame 0x8C,
// pad 0x8E, llWorldSectorsInAtomic 0x90, pipeline 0xA0).
// ClothesBuilder.h pins only RpClump::object, RpAtomic::frame
// (object.parent, 0x08) and RpAtomic::geometry; the remaining
// fields are reached by byte offset in RwClump.cpp (same
// pattern as RwTexture.cpp) until the canonical headers grow
// the full layouts. Do not include Animation/RpAnimBlend.h or
// Renderer/RwTexture.h next to this header: they carry their
// own minimal RpClump/RpAtomic/RwFrame/RwLLLink/RwRGBA
// definitions (dedupe at integration).
//
// The light/camera clump extension (registered size 0x18,
// pluginId 0x10, TERAMATI) lives at object + extOffset:
// { RpClump* clump; RwLLLink inClumpLink; }. The list node in
// RpClump::lightList/cameraList is &ext.inClumpLink, so the
// owner is node - extOffset - 8. Several loops additionally
// stop when that owner is nullptr (counting/destroying the
// null entry first) — a quirk preserved verbatim.
//
// Module state (TERAMATI): clumpModule {globalsOffset,
// numInstances} (split .0/.1 in the binary); the globals block
// at RwEngineInstance + globalsOffset holds
// { RwFreeList* atomicFreeList; RwFreeList* clumpFreeList; }.
// atomicTKList/clumpTKList are RwPluginRegistry statics
// (sizeOfStruct = origSizeOfStruct = 0xA8 / 0x60, rest zero,
// TERAMATI from .data). Engine function pointers (TERAMATI
// offsets, INFERENSI names): +0x248 malloc, +0x250 free,
// +0x268 freeListAlloc, +0x270 freeListFree. The default
// atomic pipeline is *(RxPipeline**)(RwEngineInstance +
// _rxPipelineGlobalsOffset + 0x50) (TERAMATI).
//
// BELUM TERBUKTI: exact source spellings of the inlined
// create/destroy/add helpers, the RwGlobals field names at
// +0x248..+0x270, and whether the uninitialized
// frameIndex/geometryIndex stack slots in
// ClumpAtomicStreamWrite (when the frame/geometry list is
// empty) are source-level uninitialized or compiler artefacts;
// the observable behaviour (slots only written conditionally)
// is preserved.

using RwBool = int32; // RenderWare boolean

struct RwStream;         // incomplete here
struct RpLight;          // balight.h, size 0x68 (DWARF)
struct RwCamera;         // bacamera.h, size 0x1B0 (DWARF)
struct RxPipeline;       // size 0x48; pluginId 0x40,
                         // pluginData 0x44 (DWARF, offset-reached)
struct RwResEntry;       // incomplete here
struct RwMatrixTag;      // bamatrix.h, size 0x40 (Maths/Quaternion.h)
struct RwPluginRegistry; // batkreg.h, size 0x20 (Renderer/RwTexture.h)
struct RwError;          // baerr.h, size 0x08 (Renderer/RwTexture.h)
struct RwFreeList;       // bamemory.h, size 0x38 (Renderer/RpMatFx.h)

// RwLinkList (batypes.h, size 0x10, DWARF).
struct RwLinkList {
    RwLLLink link; // 0x00
};
VALIDATE_SIZE(RwLinkList, 0x10);
VALIDATE_OFFSET(RwLinkList, link, 0x0);

struct RwObjectHasFrame;
using RwObjectHasFrameSyncFunction =
    RwObjectHasFrame* (*)(RwObjectHasFrame*);

// RwObjectHasFrame (batypehf.h, size 0x28, DWARF).
struct RwObjectHasFrame {
    RwObject object;                    // 0x00
    RwLLLink lFrame;                    // 0x10
    RwObjectHasFrameSyncFunction sync;  // 0x20
};
VALIDATE_SIZE(RwObjectHasFrame, 0x28);
VALIDATE_OFFSET(RwObjectHasFrame, lFrame, 0x10);
VALIDATE_OFFSET(RwObjectHasFrame, sync, 0x20);

// RpInterpolator (baclump.h, size 0x14, DWARF).
struct RpInterpolator {
    int32 flags;            // 0x00
    int16 startMorphTarget; // 0x04
    int16 endMorphTarget;   // 0x06
    float time;             // 0x08
    float recipTime;        // 0x0C
    float position;         // 0x10
};
VALIDATE_SIZE(RpInterpolator, 0x14);
VALIDATE_OFFSET(RpInterpolator, startMorphTarget, 0x4);
VALIDATE_OFFSET(RpInterpolator, time, 0x8);
VALIDATE_OFFSET(RpInterpolator, position, 0x10);

// RpClumpChunkInfo (baclump.h, size 0x0C, DWARF).
struct RpClumpChunkInfo {
    int32 numAtomics; // 0x00
    int32 numLights;  // 0x04
    int32 numCameras; // 0x08
};
VALIDATE_SIZE(RpClumpChunkInfo, 0xC);
VALIDATE_OFFSET(RpClumpChunkInfo, numCameras, 0x8);

// rpGeometryList (baclump.cpp, size 0x10, DWARF).
struct rpGeometryList {
    RpGeometry** geometries; // 0x00
    int32 numGeoms;          // 0x08
    uint32 pad0C;            // 0x0C
};
VALIDATE_SIZE(rpGeometryList, 0x10);
VALIDATE_OFFSET(rpGeometryList, numGeoms, 0x8);

// rwFrameList (babinfrm.h, size 0x10, DWARF).
struct rwFrameList {
    RwFrame** frames; // 0x00
    int32 numFrames;  // 0x08
    uint32 pad0C;     // 0x0C
};
VALIDATE_SIZE(rwFrameList, 0x10);
VALIDATE_OFFSET(rwFrameList, numFrames, 0x8);

using RpAtomicCallBackRender = RpAtomic* (*)(RpAtomic*);
using RpClumpCallBack = RpClump* (*)(RpClump*, void*);
using RpAtomicCallBack = RpAtomic* (*)(RpAtomic*, void*);
using RpLightCallBack = RpLight* (*)(RpLight*, void*);
using RwCameraCallBack = RwCamera* (*)(RwCamera*, void*);
using RwPluginObjectConstructor = void* (*)(void*, int32, int32);
using RwPluginObjectDestructor = void* (*)(void*, int32, int32);
using RwPluginObjectCopy = void* (*)(void*, const void*, int32, int32);
using RwPluginDataChunkReadCallBack =
    RwStream* (*)(RwStream*, int32, void*, int32, int32);
using RwPluginDataChunkWriteCallBack =
    RwStream* (*)(RwStream*, int32, const void*, int32, int32);
using RwPluginDataChunkGetSizeCallBack =
    int32 (*)(const void*, int32, int32);
using RwPluginDataChunkAlwaysCallBack = int32 (*)(void*, int32, int32);
using RwPluginDataChunkRightsCallBack =
    int32 (*)(void*, int32, int32, uint32);

// --- baclump.cpp -----------------------------------------------------
RwStream* _rpReadAtomicRights(RwStream* stream, int32 length,
                              void* atomic, int32 offset,
                              int32 size);              // 0x2B9A3C
RwStream* _rpWriteAtomicRights(RwStream* stream, int32 length,
                               const void* atomic, int32 offset,
                               int32 size);             // 0x2B9A98
int32 _rpSizeAtomicRights(const void* atomic, int32 offset,
                          int32 size);                  // 0x2B9AE8
RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic); // 0x2B9B08
void _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic); // 0x2B9B60
RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic); // 0x2B9C80
void* _rpClumpClose(void* instance, int32 offset,
                    int32 size);                        // 0x2B9D68
static void ClumpTidyDestroyClump(void* clump, void* data);  // 0x2B9E28
static void ClumpTidyDestroyAtomic(void* atomic, void* data); // 0x2B9E2C
void RpAtomicSetFreeListCreateParams(int32 blockSize,
                                     int32 numBlocksToPrealloc);
                                                        // 0x2B9E30
void RpClumpSetFreeListCreateParams(int32 blockSize,
                                    int32 numBlocksToPrealloc);
                                                        // 0x2B9E44
void* _rpClumpOpen(void* instance, int32 offset,
                   int32 size);                         // 0x2B9E58
RwBool _rpClumpRegisterExtensions();                    // 0x2B9F50
static void* ClumpInitCameraExt(void* object, int32 offset,
                                int32 size);            // 0x2B9FC8
static void* ClumpDeInitCameraExt(void* object, int32 offset,
                                  int32 size);          // 0x2B9FE0
static void* ClumpInitLightExt(void* object, int32 offset,
                               int32 size);             // 0x2B9FE4
static void* ClumpDeInitLightExt(void* object, int32 offset,
                                 int32 size);           // 0x2B9FFC
int32 RpClumpGetNumAtomics(RpClump* clump);             // 0x2BA000
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomicCallBack callBack,
                              void* data);              // 0x2BA020
int32 RpClumpGetNumLights(RpClump* clump);              // 0x2BA080
RpClump* RpClumpForAllLights(RpClump* clump,
                             RpLightCallBack callBack,
                             void* data);               // 0x2BA0BC
int32 RpClumpGetNumCameras(RpClump* clump);             // 0x2BA124
RpClump* RpClumpForAllCameras(RpClump* clump,
                              RwCameraCallBack callBack,
                              void* data);              // 0x2BA160
RpClump* RpClumpCreateSpace(const RwV3d* position,
                            float radius);              // 0x2BA1C8
RpAtomic* RpAtomicCreate();                             // 0x2BA3EC
RpClump* RpClumpCreate();                               // 0x2BA4AC
RwBool RpAtomicDestroy(RpAtomic* atomic);               // 0x2BA534
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic,
                           RwFrame* frame);             // 0x2BA5C8
RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic,
                              RpGeometry* geometry,
                              uint32 flags);            // 0x2BA5F8
RpClump* RpClumpAddAtomic(RpClump* clump,
                          RpAtomic* atomic);            // 0x2BA680
RpClump* RpClumpRender(RpClump* clump);                 // 0x2BA6A4
static RwObjectHasFrame* AtomicSync(RwObjectHasFrame* object);
                                                        // 0x2BA710
RpClump* RpLightGetClump(const RpLight* light);         // 0x2BA74C
RpClump* RwCameraGetClump(const RwCamera* camera);      // 0x2BA75C
RpAtomic* RpAtomicClone(RpAtomic* atomic);              // 0x2BA76C
RpClump* RpClumpClone(RpClump* clump);                  // 0x2BA92C
RwBool RpClumpDestroy(RpClump* clump);                  // 0x2BAAB0
RpClump* RpClumpSetCallBack(RpClump* clump,
                            RpClumpCallBack callBack);  // 0x2BAC60
static RpClump* ClumpCallBack(RpClump* clump, void* data); // 0x2BAC78
RpClumpCallBack RpClumpGetCallBack(const RpClump* clump); // 0x2BAC7C
RpClump* RpClumpRemoveAtomic(RpClump* clump,
                             RpAtomic* atomic);         // 0x2BAC94
RpClump* RpClumpAddLight(RpClump* clump, RpLight* light); // 0x2BACAC
RpClump* RpClumpRemoveLight(RpClump* clump,
                            RpLight* light);            // 0x2BACE0
RpClump* RpClumpAddCamera(RpClump* clump,
                          RwCamera* camera);            // 0x2BAD08
RpClump* RpClumpRemoveCamera(RpClump* clump,
                             RwCamera* camera);         // 0x2BAD3C
int32 RpAtomicStreamGetSize(RpAtomic* atomic);          // 0x2BAD64
int32 RpClumpStreamGetSize(RpClump* clump);             // 0x2BADA4
static rpGeometryList* GeometryListInitialize(
    rpGeometryList* geometryList, RpClump* clump);      // 0x2BAF5C
RpAtomic* RpAtomicStreamWrite(RpAtomic* atomic,
                              RwStream* stream);        // 0x2BB090
static RpAtomic* ClumpAtomicStreamWrite(RpAtomic* atomic,
                                        void* data);    // 0x2BB0C4
RpClump* RpClumpStreamWrite(RpClump* clump,
                            RwStream* stream);          // 0x2BB23C
RpAtomic* RpAtomicStreamRead(RwStream* stream);         // 0x2BB6BC
static RpAtomic* ClumpAtomicStreamRead(
    RwStream* stream, rwFrameList* frameList,
    rpGeometryList* geometryList);                      // 0x2BB6E8
RpClump* RpClumpStreamRead(RwStream* stream);           // 0x2BBA10
RpClumpChunkInfo* _rpClumpChunkInfoRead(
    RwStream* stream, RpClumpChunkInfo* clumpChunkInfo,
    int32* bytesRead);                                  // 0x2BC018
int32 RpAtomicRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor constructCB,
                             RwPluginObjectDestructor destructCB,
                             RwPluginObjectCopy copyCB); // 0x2BC0B8
int32 RpClumpRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor constructCB,
                            RwPluginObjectDestructor destructCB,
                            RwPluginObjectCopy copyCB);  // 0x2BC0F0
RwBool RpAtomicRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);        // 0x2BC128
RwBool RpAtomicSetStreamAlwaysCallBack(
    uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB);          // 0x2BC158
RwBool RpAtomicSetStreamRightsCallBack(
    uint32 pluginID,
    RwPluginDataChunkRightsCallBack rightsCB);          // 0x2BC178
RwBool RpClumpRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);        // 0x2BC198
RwBool RpClumpSetStreamAlwaysCallBack(
    uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB);          // 0x2BC1C8
int32 RpAtomicGetPluginOffset(uint32 pluginID);         // 0x2BC1E8
int32 RpClumpGetPluginOffset(uint32 pluginID);          // 0x2BC200
RwBool RpAtomicValidatePlugins(const RpAtomic* atomic); // 0x2BC218
RwBool RpClumpValidatePlugins(const RpClump* clump);     // 0x2BC220
RwBool RpAtomicInstance(RpAtomic* atomic);              // 0x2BC228
