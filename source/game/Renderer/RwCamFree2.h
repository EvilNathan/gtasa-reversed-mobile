#pragma once

#include "RwCamera.h"      // canonical RwCamera (RwWorldObj.h) /
                           // RwV2d / RwCameraSetViewWindow /
                           // RwCameraDestroy
#include "RwFrame.h"       // RwFrameDestroy
#include "../Core/Skeleton.h" // canonical RsGlobalType / RsGlobal

// RwCamFree2 — original RwStuff/RwCam.cpp:7/:146 (DWARF decl
// lines), both ledger symbols of that TU (0x6F7F84/0x6F80C0)
// reimplemented from the arm64 disassembly of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified on the
// merged_jni_libs arm64 copy before starting). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Parameter names INFERENSI (call
// sites pass 0.7f / 1.3333334f, tan-half-fov and aspect).
//
// RwRect/RwVideoMode are declared here because their canonical
// homes (RwRaster.h/RwDevice.h) pull RwTexture.h, which
// redefines RwRaster/RwRGBA/RwLLLink/RwError against
// ClothesBuilder.h/RwWorldObj.h; layouts are the same DWARF
// ones, dedupe at integration. Same for the three externals
// below (RwRasterDestroy in RwRaster.h, the engine getters in
// RwDevice.h, _rwObjectHasFrameSetFrame in RwTypeHf.h, whose
// RwObjectHasFrame also clashes with RwWorldObj.h).
//
// CameraSize quirks (TERAMATI): null camera returns before any
// call. The video mode is always queried, even with a rect.
// frameBuffer is dereferenced unchecked; zBuffer only when the
// size actually changes (then both rasters get rect w/h, zBuffer
// written first). A null rect means: mode.flags&1 -> video-mode
// w/h, else the frameBuffer's current w/h (so no resize). The
// view window is {tan/aspect, tan} when flags&1, otherwise the
// longer rect side keeps tan and the shorter scales by the
// rect ratio (w>h: y = h*tan/w; w<=h: x = w*tan/h; equal sides
// take the second branch). Finally RsGlobal.maximumWidth/Height
// are overwritten with rect w/h. Return values of the RW calls
// are ignored.
//
// CameraDestroy quirks (TERAMATI): null camera is a no-op.
// Frame (object.parent) is detached via
// _rwObjectHasFrameSetFrame(camera, nullptr) then destroyed.
// frameBuffer then zBuffer: each non-null raster's parent is
// read before RwRasterDestroy(raster), and a non-null parent
// different from the raster itself is destroyed too (sub-raster
// cleanup); a self-parent is not double-destroyed. Ends with a
// tail call to RwCameraDestroy(camera); camera fields are not
// nulled.

// RwRect (plcore/batypes.h:429, size 0x10, DWARF members).
struct RwRect {
    int32 x; // 0x00
    int32 y; // 0x04
    int32 w; // 0x08
    int32 h; // 0x0C
};
VALIDATE_SIZE(RwRect, 0x10);
VALIDATE_OFFSET(RwRect, w, 0x8);
VALIDATE_OFFSET(RwRect, h, 0xC);

// RwVideoMode (badevice.h, size 0x10, DWARF members).
struct RwVideoMode {
    int32 width;  // 0x00
    int32 height; // 0x04
    int32 depth;  // 0x08
    int32 flags;  // 0x0C, bit 0 tested by CameraSize
};
VALIDATE_SIZE(RwVideoMode, 0x10);
VALIDATE_OFFSET(RwVideoMode, height, 0x4);
VALIDATE_OFFSET(RwVideoMode, flags, 0xC);

RwBool RwRasterDestroy(RwRaster* raster);            // 0x272B24
int32 RwEngineGetCurrentVideoMode();                 // 0x26EAF8
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* mode,
                                      int32 modeIndex); // 0x26EA88
void _rwObjectHasFrameSetFrame(void* object,
                               RwFrame* frame);      // 0x275CF0

void CameraSize(RwCamera* camera, RwRect* rect, float tanHalfFov,
                float aspect);    // 0x6F7F84, RwCam.cpp:7
void CameraDestroy(RwCamera* camera); // 0x6F80C0, RwCam.cpp:146
