#pragma once

#include "../../core/Types.h"
#include "../Core/Osw.h"  // RwMemoryFunctions (canonical, DWARF layout)
#include "RwTexture.h"    // RwPluginRegistry / RwError / RwFreeList (fwd) /
                          // RwBool / plugin typedefs / RwEngineInstance

// RwDevice / engine free functions — original in
// RWMBR/SDK/src/badevice.cpp. All 25 ledger symbols of that TU
// (0x26E708..0x26F4E8) are reimplemented in RwDevice.cpp from the
// arm64 disassembly + DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting). Status:
// reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// RwMemoryFunctions is reused from Core/Osw.h and RwPluginRegistry /
// RwError / RwBool / the plugin typedefs / RwEngineInstance from
// Renderer/RwTexture.h (same DWARF layouts); do not redefine them.
// Integration conflicts (do not edit those files from here):
// - Core/Skeleton.cpp declares RwEngineStop/Close/Term returning
//   void and RwEngineOpenParams locally; the real return type is
//   RwBool (DWARF) and the struct is defined below. Mangling is
//   unaffected, but the declarations should be replaced by an
//   include of this header at integration.
// - Core/Osw.cpp defines its own local RwGlobals (stringFuncs /
//   memoryFuncs only); the full layout below supersedes it.
// - RwTexture.cpp defines RwEngineInstance (extern "C" void*);
//   RwDevice.cpp only declares it, via RwTexture.h. In the target
//   it is a plain (unmangled) RwGlobals* at 0x89A358 (TERAMATI).
// - tests/collision_stubs.cpp may weak-stub functions here; the
//   strong definitions in RwDevice.cpp win.
//
// Engine state: RwEngineInstance points at an RwGlobals block
// (0x288 bytes). Before RwEngineOpen allocates a heap copy it
// points at the file-static staticGlobals (0x89A368, 0x288 bytes,
// TERAMATI); RwEngineClose / a failed RwEngineOpen memcpy the heap
// block back into staticGlobals and repoint RwEngineInstance at it.
// engineTKList (0x85A608, file-static) is the RwPluginRegistry for
// the RwGlobals block itself: {648, 648, 0, 0, nullptr, nullptr}
// (TERAMATI .data). engineInstancesOpened (0x89A360, file-static)
// counts successful RwEngineOpen calls minus RwEngineClose calls.
//
// Device system requests go through dOpenDevice.fpSystem
// (RwGlobals +0x20) with a numeric request code (TERAMATI values;
// the RwDeviceSystemRequest enumerator names are BELUM TERBUKTI and
// deliberately not invented here). _rwDeviceSystemRequest is the
// fallback handler a device can install as fpSystem: it forwards
// to device->fpSystem and, on failure, answers requests 13..18
// itself (see RwDevice.cpp).

struct RwMetrics; // badevice.h, incomplete here (only pointed to)

// RwSystemFunc (badevice.h): fpSystem signature TERAMATI from
// every call site in this TU.
using RwSystemFunc = RwBool (*)(int32 request, void* out, void* in,
                                int32 numIn);
// RwMemoryAllocFn / RwMemoryFreeFn (balibtyp.h): signatures
// TERAMATI from MallocWrapper/FreeWrapper and the _rwFreeList*Real
// pair installed by RwEngineInit.
using RwMemoryAllocFn = void* (*)(RwFreeList* freeList);
using RwMemoryFreeFn = RwFreeList* (*)(RwFreeList* freeList, void* entry);

// RwDevice (plcore/badevice.h:231, size 0x68, DWARF members
// TERAMATI). Only gammaCorrection and fpSystem are touched by this
// TU; the render-function pointer signatures are BELUM TERBUKTI
// and kept as void* rather than invented.
struct RwDevice {
    float gammaCorrection;          // 0x00 RwReal
    uint8 pad04[4];
    RwSystemFunc fpSystem;          // 0x08
    float zBufferNear;              // 0x10 RwReal
    float zBufferFar;               // 0x14 RwReal
    void* fpRenderStateSet;         // 0x18
    void* fpRenderStateGet;         // 0x20
    void* fpIm2DRenderLine;         // 0x28
    void* fpIm2DRenderTriangle;     // 0x30
    void* fpIm2DRenderPrimitive;    // 0x38
    void* fpIm2DRenderIndexedPrimitive; // 0x40
    void* fpIm3DRenderLine;         // 0x48
    void* fpIm3DRenderTriangle;     // 0x50
    void* fpIm3DRenderPrimitive;    // 0x58
    void* fpIm3DRenderIndexedPrimitive; // 0x60
};
VALIDATE_SIZE(RwDevice, 0x68);
VALIDATE_OFFSET(RwDevice, gammaCorrection, 0x00);
VALIDATE_OFFSET(RwDevice, fpSystem, 0x08);
VALIDATE_OFFSET(RwDevice, zBufferNear, 0x10);
VALIDATE_OFFSET(RwDevice, fpRenderStateSet, 0x18);
VALIDATE_OFFSET(RwDevice, fpIm3DRenderIndexedPrimitive, 0x60);

// RwGlobals (plcore/balibtyp.h:78, size 0x288, DWARF members
// TERAMATI). dirtyFrameList (0x168, RwLinkList), fileFuncs (0x178,
// RwFileFunctions) and stringFuncs (0x1D0, RwStringFunctions) are
// not touched by this TU except the stringFuncs strcpy slot at
// +0x1E0, reached by byte offset in the .cpp; they stay padding
// here until a canonical header defines them. engineStatus is
// RwEngineStatus (values TERAMATI: 0 uninitialised, 1 initialised,
// 2 open, 3 started; enumerator names BELUM TERBUKTI).
struct RwGlobals {
    void* curCamera;                // 0x000
    void* curWorld;                 // 0x008
    uint16 renderFrame;             // 0x010
    uint16 lightFrame;              // 0x012
    uint16 pad[2];                  // 0x014
    RwDevice dOpenDevice;           // 0x018
    void* stdFunc[29];              // 0x080 RwStandardFunc[29]
    uint8 pad168[0x248 - 0x168];    // dirtyFrameList/fileFuncs/stringFuncs
    RwMemoryFunctions memoryFuncs;  // 0x248
    RwMemoryAllocFn memoryAlloc;    // 0x268
    RwMemoryFreeFn memoryFree;      // 0x270
    RwMetrics* metrics;             // 0x278
    int32 engineStatus;             // 0x280 RwEngineStatus
    uint32 resArenaInitSize;        // 0x284
};
VALIDATE_SIZE(RwGlobals, 0x288);
VALIDATE_OFFSET(RwGlobals, dOpenDevice, 0x18);
VALIDATE_OFFSET(RwGlobals, stdFunc, 0x80);
VALIDATE_OFFSET(RwGlobals, memoryFuncs, 0x248);
VALIDATE_OFFSET(RwGlobals, memoryAlloc, 0x268);
VALIDATE_OFFSET(RwGlobals, memoryFree, 0x270);
VALIDATE_OFFSET(RwGlobals, metrics, 0x278);
VALIDATE_OFFSET(RwGlobals, engineStatus, 0x280);
VALIDATE_OFFSET(RwGlobals, resArenaInitSize, 0x284);

// RwEngineOpenParams (plcore/badevice.h:162, size 0x08, DWARF).
struct RwEngineOpenParams {
    void* displayID; // 0x00
};
VALIDATE_SIZE(RwEngineOpenParams, 0x8);
VALIDATE_OFFSET(RwEngineOpenParams, displayID, 0x0);

// RwSubSystemInfo (plcore/badevice.h:296, size 0x50, DWARF).
struct RwSubSystemInfo {
    char name[80]; // 0x00
};
VALIDATE_SIZE(RwSubSystemInfo, 0x50);
VALIDATE_OFFSET(RwSubSystemInfo, name, 0x0);

// RwVideoMode (plcore/badevice.h:340, size 0x10, DWARF). flags is
// RwVideoModeFlag (enumerator values BELUM TERBUKTI, not touched
// by this TU).
struct RwVideoMode {
    int32 width;  // 0x00
    int32 height; // 0x04
    int32 depth;  // 0x08
    int32 flags;  // 0x0C RwVideoModeFlag
};
VALIDATE_SIZE(RwVideoMode, 0x10);
VALIDATE_OFFSET(RwVideoMode, height, 0x4);
VALIDATE_OFFSET(RwVideoMode, flags, 0xC);

// ---- badevice.cpp API (addresses TERAMATI) -----------------------
// Forwards to device->fpSystem; on failure answers requests
// 13..18 itself: 13 *out=1, 14 numIn==0 strcpy(out, "Only
// rendering sub system") (via RwEngineInstance stringFuncs+0x10,
// no null check — quirk), 15 *out=0, 16 numIn==0, 17/18 plain
// success. Anything else sets error {0, _rwerror(0x18, request)}
// and returns 0. out is dereferenced unchecked for 13/14/15.
RwBool _rwDeviceSystemRequest(RwDevice* device, int32 request,
                              void* out, void* in,
                              int32 numIn);              // 0x26E708
int32 _rwGetNumEngineInstances();                        // 0x26E800
uint32 RwEngineGetVersion();                             // 0x26E80C, 0x03060003
int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor ctor,
                             RwPluginObjectDestructor dtor); // 0x26E818
int32 RwEngineGetPluginOffset(uint32 pluginID);          // 0x26E84C
// Request 13; failure returns 1 with no error set (quirk).
int32 RwEngineGetNumSubSystems();                        // 0x26E864
// Request 14; failure with index 0 fills "Only rendering sub
// system" and succeeds, other indices set the error, return null.
RwSubSystemInfo* RwEngineGetSubSystemInfo(RwSubSystemInfo* info,
                                          int32 index);  // 0x26E8BC
// Request 15; failure returns 0 with no error set (quirk).
int32 RwEngineGetCurrentSubSystem();                     // 0x26E958
// Request 16; failure with index 0 still returns 1 (quirk).
RwBool RwEngineSetSubSystem(int32 index);                // 0x26E9A4
// Request 5; failure sets the error and returns -1.
int32 RwEngineGetNumVideoModes();                        // 0x26EA1C
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* mode,
                                      int32 index);      // 0x26EA88, req 6
int32 RwEngineGetCurrentVideoMode();                     // 0x26EAF8, req 10
RwBool RwEngineSetVideoMode(int32 index);                // 0x26EB64, req 7
int32 RwEngineGetTextureMemorySize();                    // 0x26EBD0, req 12
int32 RwEngineGetMaxTextureSize();                       // 0x26EC3C, req 19
RwBool RwEngineSetFocus(int32 focus);                    // 0x26ECA8, req 8
RwMetrics* RwEngineGetMetrics();                         // 0x26ED14
// Request 18 (result ignored), plugin deinit, request 3; success
// sets engineStatus=2 and returns the request result as-is.
RwBool RwEngineStop();                                   // 0x26ED28
// Request 2, plugin init, RwImageSetGamma(dOpenDevice.
// gammaCorrection), request 17 (result ignored), engineStatus=3.
RwBool RwEngineStart();                                  // 0x26EDC8
// Request 1; success copies the heap RwGlobals back into
// staticGlobals, frees the heap block, decrements the instance
// count and sets engineStatus=1.
RwBool RwEngineClose();                                  // 0x26EEB0
// engineStatus must be 1. Requests 4 (dOpenDevice/memoryFuncs)
// and 11 (stdFunc, 29) may fail without aborting the open
// (quirk); request 0 (params) failure rolls back to staticGlobals.
RwBool RwEngineOpen(RwEngineOpenParams* params);         // 0x26EF70
// Only terminates when no engine instance is open; then closes
// plugin registry, file system and memory (not string — quirk)
// and zeroes engineStatus.
RwBool RwEngineTerm();                                   // 0x26F150
// initFlags bit 0 selects MallocWrapper/FreeWrapper over the
// _rwFreeList*Real pair. Registers the 13 core modules on
// engineTKList; any negative plugin offset (or a failed
// _rwDeviceRegisterPlugin) unwinds in reverse. A failed
// _rwStringOpen returns 0 with no cleanup at all (quirk).
RwBool RwEngineInit(const RwMemoryFunctions* memoryFunctions,
                    uint32 initFlags,
                    uint32 resArenaInitSize);            // 0x26F19C

// ---- file statics (internal linkage, TERAMATI; declared and
// defined static in RwDevice.cpp, installed by RwEngineInit) ----
// MallocWrapper 0x26F498: memoryFuncs.rwmalloc(freeList->entrySize).
// FreeWrapper 0x26F4B0: memoryFuncs.rwfree(entry), returns freeList.
