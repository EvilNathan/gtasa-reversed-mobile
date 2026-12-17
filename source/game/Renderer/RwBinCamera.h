#pragma once

#include "RwCamera.h" // canonical RwCamera / RwV2d / RwError /
                      // RwBool / RwCameraProjection layouts and
                      // cameraTKList, reused as-is; RwStream /
                      // RwPluginRegistry stay forward-declared

// RwBinCamera — original RWMBR/SDK/src/babincam.cpp
// (babincam.h). All 6 ledger symbols of that TU
// (0x26B4AC..0x26B888) reimplemented in RwBinCamera.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly/nm/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF babincam.h:45-54): rwStreamCamera
// size 0x20 below. RwCamera fields touched (RwWorldObj.h):
// projectionType 0x28, viewWindow 0x90, viewOffset 0xA0,
// nearPlane 0xA8, farPlane 0xAC, fogPlane 0xB0. cameraTKList
// is the plain global at 0x8524E0 owned by bacamera.cpp
// (declared in RwCamera.h). Do not include RwClump.h /
// RwTexture.h next to this header: they redefine
// RwObjectHasFrame/RwLinkList/RwCamera (dedupe at
// integration), which is why the plugin callback aliases are
// spelled here (same types as RwClump.h/RwTkReg.h; alias
// redeclaration is benign).
//
// Stream format (TERAMATI): outer chunk type 5, then a type-1
// struct chunk of 0x20 bytes holding one rwStreamCamera, then
// the plugin data chunks. Chunk headers carry version
// 0x36003 / build 0xFFFF; StreamRead accepts the struct chunk
// version v iff ((v - 0x34000) >> 2) <= 0x800 unsigned, else
// RwError{0, _rwerror(0x80000004)}. Stream size is plugin size
// + 0x38 (0x20 struct + two 0xC headers).
//
// Quirks preserved (TERAMATI): StreamRead reads the chunk's
// declared length into a zeroed 0x20 stack struct (a short
// chunk leaves the tail zero; a length over 0x20 overruns the
// stack struct in the original too), reads plugin chunks
// BEFORE applying any field, and leaks the created camera
// when the plugin read fails (no destroy); the setters'
// return values are all ignored, including a rejected
// projection. ChunkInfoRead always reads exactly 0x20 bytes,
// zeroes *info before the read (a short read leaves it
// zeroed), sets *bytes = length + 0xC and skips length - 0x20
// (unsigned wrap when length < 0x20), ignoring the skip
// result; it does no version check (nullptr version out).
//
// Integration conflicts (do not edit those files from here):
// - RwClump.cpp locally redeclares RwCameraStreamGetSize /
//   RwCameraStreamWrite / RwCameraStreamRead with identical
//   signatures; dedupe at integration.
// - tests/collision_stubs.cpp weak-stubs three functions
//   here; the strong definitions in RwBinCamera.cpp win.

using RwPluginDataChunkReadCallBack =
    RwStream* (*)(RwStream*, int32, void*, int32, int32);
using RwPluginDataChunkWriteCallBack =
    RwStream* (*)(RwStream*, int32, const void*, int32, int32);
using RwPluginDataChunkGetSizeCallBack =
    int32 (*)(const void*, int32, int32);
using RwPluginDataChunkAlwaysCallBack = int32 (*)(void*, int32, int32);

// Per-camera stream record (babincam.h:48, size 0x20, DWARF).
struct rwStreamCamera {
    RwV2d viewWindow;  // 0x00
    RwV2d viewOffset;  // 0x08
    float nearPlane;   // 0x10
    float farPlane;    // 0x14
    float fogPlane;    // 0x18
    uint32 projection; // 0x1C
};
VALIDATE_SIZE(rwStreamCamera, 0x20);
VALIDATE_OFFSET(rwStreamCamera, viewOffset, 0x8);
VALIDATE_OFFSET(rwStreamCamera, nearPlane, 0x10);
VALIDATE_OFFSET(rwStreamCamera, farPlane, 0x14);
VALIDATE_OFFSET(rwStreamCamera, fogPlane, 0x18);
VALIDATE_OFFSET(rwStreamCamera, projection, 0x1C);

// --- babincam.cpp ----------------------------------------------------
// Tail calls into the plugin registry on cameraTKList.
RwBool RwCameraRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB); // 0x26B4AC
RwBool RwCameraSetStreamAlwaysCallBack(
    uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB); // 0x26B4DC
int32 RwCameraStreamGetSize(const RwCamera* camera); // 0x26B4FC
// Type-5 chunk as described above; nullptr on any failed
// write, the camera itself on success.
const RwCamera* RwCameraStreamWrite(const RwCamera* camera,
                                    RwStream* stream); // 0x26B524
// Reads the type-1 struct chunk, creates the camera
// (RwCameraCreate), reads plugin chunks, then applies the
// fields through the RwCamera setters (fogPlane stored
// directly); nullptr on failure (see quirks).
RwCamera* RwCameraStreamRead(RwStream* stream); // 0x26B668
// Reads one rwStreamCamera without creating a camera;
// *bytes receives the struct chunk length + 0xC and any
// extra chunk bytes are skipped. nullptr on failure.
rwStreamCamera* RwCameraChunkInfoRead(RwStream* stream,
                                      rwStreamCamera* info,
                                      int32* bytes); // 0x26B7BC
