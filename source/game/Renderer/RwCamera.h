#pragma once

#include "RwWorldObj.h" // canonical RwCamera / RwFrustumPlane /
                        // RwBBox / RwError / RwFreeList /
                        // RwModuleInfo / RwBool layouts, reused

// RwCamera — original RWMBR/SDK/src/bacamera.cpp (bacamera.h).
// All 22 ledger symbols of that TU (0x26CE3C..0x26E2C0)
// reimplemented in RwCamera.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm/.data of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// RwCamera (size 0x1B0) is NOT redefined here: RwWorldObj.h
// carries the complete layout (object 0x00, projectionType
// 0x28, beginUpdate 0x30, endUpdate 0x38, viewMatrix 0x40,
// frameBuffer 0x80, zBuffer 0x88, viewWindow 0x90,
// recipViewWindow 0x98, viewOffset 0xA0, nearPlane 0xA8,
// farPlane 0xAC, fogPlane 0xB0, zScale 0xB4, zShift 0xB8,
// renderFrame 0xBC, frustumPlanes 0xC0, frustumBoundBox
// 0x138, frustumCorners 0x150). Do not include headers with
// their own minimal RwCamera/RwRGBA/RwSphere definitions
// (Renderer/Mirrors.h, Renderer/RwTexture.h,
// Animation/RpAnimBlend.h, ...) next to this one; dedupe at
// integration.
//
// Module state (TERAMATI): cameraModule {globalsOffset,
// numInstances} (split .0/.1 in the binary); the globals
// block at RwEngineInstance + globalsOffset holds
// { RwFreeList* cameraFreeList; }. cameraTKList is an
// RwPluginRegistry static (sizeOfStruct = origSizeOfStruct =
// 0x1B0, rest zero, TERAMATI from .data, plain symbol);
// _rwCameraFreeList is the 0x38-byte static free-list storage
// handed to RwFreeListCreateAndPreallocateSpace;
// _rwCameraFreeListBlockSize = 4 and
// _rwCameraFreeListPreallocBlocks = 1 (TERAMATI from .data).
// Engine fields (TERAMATI offsets, INFERENSI names):
// RwEngineInstance+0x00 currentCamera, +0x88 beginUpdate
// device fn, +0xD0 endUpdate device fn, +0x128 clear device
// fn (all called as fn(nullptr, camera, 0) except clear,
// which forwards RwCameraClear's own arguments), +0x268
// freeListAlloc, +0x270 freeListFree. The parent frame's LTM
// is at frame+0x60 (RwMatrixTag: right/up/at/pos rows).
//
// Quirks preserved (TERAMATI, details in RwCamera.cpp):
// - RwCameraSetViewWindow writes {1,1} through its const
//   RwV2d* when both components are zero.
// - CameraSync treats every projectionType != 1 as parallel
//   (no validation); RwCameraSetProjection is the only
//   validator (1/2, else RwError 0x80000003 + nullptr).
// - RwCameraCreate zeroes only viewMatrix word +0x0C of the
//   matrix (camera+0x4C); lFrame, renderFrame, frustum
//   planes/corners and the rest of viewMatrix keep free-list
//   garbage. RwCameraClone copies neither viewMatrix nor
//   sync (Create's CameraSync stays).
// - CameraBeginUpdate leaves currentCamera set when the
//   device begin fn fails; CameraEndUpdate leaves it set
//   when the device end fn fails.
// - Perspective frustum corners 2/3 are asymmetric:
//   dir[2] = at + right*vwX - 2*up*vwY and dir[3] =
//   dir[2] + 2*right*vwX (TERAMATI; corners 0/1 are the
//   symmetric pair). Parallel corners are symmetric.
// - Frustum plane closestX/Y/Z pad bytes are never written;
//   plane 1/4/5 closest flags compare against -0.0f, the
//   others against +0.0f (same result except for NaN).
// - _rwCameraOpen ignores its size argument; _rwCameraClose
//   decrements numInstances even if the free list was null.
//
// BELUM TERBUKTI: the enumerator spellings below (values
// TERAMATI, names INFERENSI from RenderWare convention), the
// RwGlobals field names at +0x00/+0x88/+0xD0/+0x128, and the
// exact source form of the inlined zScale/zShift computation
// shared by Create/Clone/SetNear/SetFar/SetProjection.

struct RwPluginRegistry; // batkreg.h, size 0x20 (RwTexture.h)

// RwV2d (batypes.h, size 0x08, DWARF). No canonical complete
// definition exists yet (only forward declarations / local
// copies), so it lives here until dedupe at integration.
struct RwV2d {
    float x; // 0x00
    float y; // 0x04
};
VALIDATE_SIZE(RwV2d, 0x8);
VALIDATE_OFFSET(RwV2d, y, 0x4);

// RwCameraProjection (bacamera.h; values TERAMATI, names
// INFERENSI). Only 1 and 2 pass RwCameraSetProjection.
enum RwCameraProjection : int32 {
    rwNACAMERAPROJECTION = 0,
    rwPERSPECTIVE = 1,
    rwPARALLEL = 2,
};

// RwFrustumTestResult (bacamera.h; values TERAMATI, names
// INFERENSI).
enum RwFrustumTestResult : int32 {
    rwSPHEREOUTSIDE = 0,
    rwSPHEREBOUNDARY = 1,
    rwSPHEREINSIDE = 2,
};

using RwPluginObjectConstructor = void* (*)(void*, int32, int32);
using RwPluginObjectDestructor = void* (*)(void*, int32, int32);
using RwPluginObjectCopy = void* (*)(void*, const void*, int32,
                                     int32);

// Plain (unmangled) symbol in the target (TERAMATI via nm);
// defined in RwCamera.cpp. RwEngineInstance is declared in
// RwWorldObj.h.
extern "C" RwPluginRegistry cameraTKList; // 0x8524E0

// ---- bacamera.cpp API (addresses TERAMATI) ------------------
// The 3 file-static symbols (CameraSync, CameraBeginUpdate,
// CameraEndUpdate) are declared only in RwCamera.cpp; they
// are reached through the object sync / beginUpdate /
// endUpdate slots installed by RwCameraCreate.
void* _rwCameraClose(void* instance, int32 offset,
                     int32 size);                        // 0x26CE3C
void RwCameraSetFreeListCreateParams(
    int32 blockSize, int32 numBlocksToPrealloc);         // 0x26CEA4
void* _rwCameraOpen(void* instance, int32 offset,
                    int32 size);                         // 0x26CEB8
RwCamera* RwCameraEndUpdate(RwCamera* camera);           // 0x26CF48
RwCamera* RwCameraBeginUpdate(RwCamera* camera);         // 0x26CF50
RwCamera* RwCameraSetViewOffset(RwCamera* camera,
                                const RwV2d* offset);    // 0x26CF58
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera,
                                   float nearPlane);     // 0x26CF8C
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera,
                                  float farPlane);       // 0x26D034
RwFrustumTestResult RwCameraFrustumTestSphere(
    const RwCamera* camera, const RwSphere* sphere);     // 0x26D0DC
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* color,
                        int32 clearMode);                // 0x26D1E8
RwCamera* RwCameraShowRaster(RwCamera* camera, void* device,
                             uint32 flags);              // 0x26D220
RwCamera* RwCameraSetProjection(
    RwCamera* camera, RwCameraProjection projection);    // 0x26D24C
RwCamera* RwCameraSetViewWindow(RwCamera* camera,
                                const RwV2d* viewWindow);// 0x26D330
int32 RwCameraRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor constructCB,
                             RwPluginObjectDestructor destructCB,
                             RwPluginObjectCopy copyCB); // 0x26D3A0
int32 RwCameraGetPluginOffset(uint32 pluginID);          // 0x26D3D8
RwBool RwCameraValidatePlugins(const RwCamera* camera);  // 0x26D3F0
RwBool RwCameraDestroy(RwCamera* camera);                // 0x26D3F8
RwCamera* RwCameraCreate();                              // 0x26D454
RwCamera* RwCameraClone(RwCamera* camera);               // 0x26E18C
