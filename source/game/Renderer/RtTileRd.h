#pragma once

#include "RwCamera.h" // canonical RwCamera / RwRaster / RwFrame /
                      // RwV2d layouts + RwCameraCreate/Destroy,
                      // SetNear/FarClipPlane, SetProjection,
                      // SetViewWindow, SetViewOffset (reused)

// RtTileRd — original RWMBR/SDK/tool/tilerd/rttilerd.cpp.
// Both ledger symbols of that TU reimplemented in RtTileRd.cpp
// from the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...; DWARF decl lines 752 and
// 800, no parameter/local entries). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (disassembly/nm/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// RtTileRender renders a width x height image as a grid of
// tileWidth x tileHeight tiles through a cloned tile camera
// (sub-rasters of the source frame/z buffers, a fresh frame
// carrying the parent LTM), calling renderCB per tile and
// archiveCB with the tile image. When archiveCB is
// RtTileDefaultArchive and data is non-null, data is a
// filename: a Sun-raster-style file (32-byte big-endian header,
// magic 0x59A66A95, depth 24, type 1, mapType 1, mapLength 0,
// length = roundUp(width*3, 2) * height; TERAMATI bytes, field
// names INFERENSI) is opened and each tile row is archived as
// BGR bytes into a width*tileHeight*3 band buffer that
// RtTileDefaultArchive flushes (and zeroes) after the last
// column. Any other archiveCB receives data untouched.
//
// Quirks preserved (TERAMATI, details in RtTileRd.cpp):
// - Validation order: width<tileWidth, any of the four sizes
//   <1, camera null, height<tileHeight, then either dimension
//   not an exact multiple of its tile size all return nullptr
//   before allocating anything.
// - RwCameraCreate's result is dereferenced unchecked; the
//   source frameBuffer must be at least tile-sized or only the
//   tile camera is destroyed. If the frame sub-raster cannot
//   be created, a z sub-raster is still created (and destroyed)
//   before failing (dead work in the original).
// - The tile view window is shrunk to the image aspect; tiles
//   whose remaining view window is <= 0 on either axis are
//   archived but NOT rendered (stale image contents), while
//   NaN view windows do render (the skip tests are <=).
// - View offset is only adjusted for rwPERSPECTIVE (1).
// - renderCB must return the tile camera exactly, archiveCB
//   must return non-null, else everything is torn down and
//   nullptr returned. RwImageSetFromRaster runs before every
//   archiveCB call, rendered or not.
// - Default archive: the band buffer is malloc'd through the
//   engine table (+0x248) and memset without a null check;
//   if the stream cannot be opened the archive still runs
//   against a null buffer/stream. The header length pads rows
//   to even bytes but the flushed bands do not, so odd widths
//   write fewer bytes than the header promises. Aspect crop
//   copies the boundary pixel/row before stopping (checks are
//   > after the copy). Alpha is dropped, channels swapped to
//   BGR. The archive struct's bufferSize field is left
//   uninitialised by the original when the stream fails; it is
//   zero here (documented deviation, same pattern as other
//   TUs).
//
// BELUM TERBUKTI: parameter/field/enum spellings (values and
// offsets TERAMATI, names INFERENSI from RenderWare
// convention); the exact source form of the view-window math.
//
// Integration conflicts (do not edit those files from here):
// RwImage/RwRect/RwStreamType/RwStreamAccessType below are
// canonical-layout copies because RwTexture.h/RwRaster.h/
// RwStreamFree.h cannot be included next to RwCamera.h
// (RwRaster/RwRGBA redefinitions); dedupe at integration. The
// externals declared here match the strong definitions in
// their own TUs; tests/collision_stubs.cpp weak stubs lose.

struct RwStream;          // bastream.h
struct RwMatrixTag;       // bamatrix.h, size 0x40
struct RwMatrixTolerance; // bamatrix.h

// RwImage (baimage.h, size 0x28, DWARF layout; canonical copy
// in RwTexture.h).
struct RwImage {
    int32 flags;     // 0x00
    int32 width;     // 0x04
    int32 height;    // 0x08
    int32 depth;     // 0x0C
    int32 stride;    // 0x10
    uint8 pad14[4];
    uint8* cpPixels; // 0x18
    void* palette;   // 0x20 (RwRGBA*)
};
VALIDATE_SIZE(RwImage, 0x28);
VALIDATE_OFFSET(RwImage, stride, 0x10);
VALIDATE_OFFSET(RwImage, cpPixels, 0x18);

// RwRect (batypes.h, size 0x10, DWARF layout; canonical copy
// in RwRaster.h).
struct RwRect {
    int32 x; // 0x00
    int32 y; // 0x04
    int32 w; // 0x08
    int32 h; // 0x0C
};
VALIDATE_SIZE(RwRect, 0x10);
VALIDATE_OFFSET(RwRect, w, 0x8);

// bastream.h enums (values TERAMATI at the call site, names
// INFERENSI; canonical copies in RwStreamFree.h).
enum RwStreamType : int32 {
    rwNASTREAM = 0,
    rwSTREAMFILE = 1,
    rwSTREAMFILENAME = 2,
    rwSTREAMMEMORY = 3,
    rwSTREAMCUSTOM = 4,
};
enum RwStreamAccessType : int32 {
    rwNASTREAMACCESS = 0,
    rwSTREAMREAD = 1,
    rwSTREAMWRITE = 2,
    rwSTREAMAPPEND = 3,
};

// Archive state RtTileRender builds on its stack and passes to
// RtTileDefaultArchive as the void* data (size 0x48, offsets
// TERAMATI; type/field names INFERENSI).
struct RtTileArchiveData {
    int32 aspectCrop;   // 0x00, always 1 from RtTileRender
    uint8 pad04[4];
    void* data;         // 0x08, caller's data (filename)
    RwStream* stream;   // 0x10
    int32 width;        // 0x18
    int32 height;       // 0x1C
    int32 tileWidth;    // 0x20
    int32 tileHeight;   // 0x24
    int32 tilesX;       // 0x28
    int32 tilesY;       // 0x2C
    int32 bufferSize;   // 0x30, width*tileHeight*3
    int32 aspectWidth;  // 0x34
    int32 aspectHeight; // 0x38
    uint8 pad3C[4];
    uint8* buffer;      // 0x40
};
VALIDATE_SIZE(RtTileArchiveData, 0x48);
VALIDATE_OFFSET(RtTileArchiveData, stream, 0x10);
VALIDATE_OFFSET(RtTileArchiveData, width, 0x18);
VALIDATE_OFFSET(RtTileArchiveData, tileWidth, 0x20);
VALIDATE_OFFSET(RtTileArchiveData, tilesX, 0x28);
VALIDATE_OFFSET(RtTileArchiveData, bufferSize, 0x30);
VALIDATE_OFFSET(RtTileArchiveData, buffer, 0x40);

using RtTileRenderCallBack = RwCamera* (*)(RwCamera* camera,
                                           int32 x, int32 y,
                                           void* data);
using RtTileArchiveCallBack = RwImage* (*)(RwImage* image,
                                           int32 x, int32 y,
                                           void* data);

// ---- rttilerd.cpp API (addresses TERAMATI) -------------------
RwCamera* RtTileRender(RwCamera* camera, int32 width,
                       int32 height, int32 tileWidth,
                       int32 tileHeight,
                       RtTileRenderCallBack renderCB,
                       RtTileArchiveCallBack archiveCB,
                       void* data);                 // 0x2B7990
RwImage* RtTileDefaultArchive(RwImage* image, int32 x,
                              int32 y, void* data); // 0x2B7FFC

// ---- externals used by RtTileRd.cpp (TERAMATI calls) ---------
RwRaster* RwRasterCreate(int32 width, int32 height,
                         int32 depth, int32 flags); // 0x272E34
RwRaster* RwRasterSubRaster(RwRaster* raster,
                            RwRaster* parent,
                            RwRect* rect);          // 0x272DA4
int32 RwRasterDestroy(RwRaster* raster);            // 0x272B24
RwImage* RwImageCreate(int32 width, int32 height,
                       int32 depth);                // 0x2709D8
RwImage* RwImageAllocatePixels(RwImage* image);     // 0x270B1C
int32 RwImageDestroy(RwImage* image);               // 0x270A50
RwImage* RwImageSetFromRaster(RwImage* image,
                              RwRaster* raster);    // 0x272568
RwFrame* RwFrameCreate();                           // 0x26F9E0
int32 RwFrameDestroy(RwFrame* frame);               // 0x26FD08
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);         // 0x26FE10
RwFrame* RwFrameUpdateObjects(RwFrame* frame);      // 0x26F7B4
RwMatrixTag* RwMatrixOptimize(
    RwMatrixTag* matrix,
    const RwMatrixTolerance* tolerance);            // 0x27E0C8
void _rwObjectHasFrameSetFrame(void* object,
                               RwFrame* frame);     // 0x275CF0
RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType accessType,
                       const void* data);           // 0x280E44
RwStream* RwStreamWrite(RwStream* stream,
                        const void* buffer,
                        uint32 length);             // 0x280A84
int32 RwStreamClose(RwStream* stream, void* data);  // 0x280D24
