#pragma once

#include "RwImRaster.h"  // RwImage / RwRaster / RwBool +
                         // RwImageFindRasterFormat /
                         // RwRasterSetFromImage (canonical)
#include "RwImmediate.h" // RwRenderState / RwOpenGLVertex /
                         // RwPrimitiveType (fwd) /
                         // RwRenderStateGet/Set /
                         // RwIm2DGetNearScreenZ /
                         // RwIm2DRenderPrimitive (canonical)
#include "RwResample.h"  // RwImageResample (canonical)

// RwCameraValidate — original RWMBR/SDK/src/bacamval.cpp.
// All 3 ledger symbols of that TU (0x26E2C0..0x26E708) are
// reimplemented in RwCameraValidate.cpp from the arm64
// disassembly / DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// nm of the binary read) unless marked INFERENSI /
// BELUM TERBUKTI. Hash caveat (TERAMATI): the libGTASA.so on
// disk in samptest hashes ab39a4ce...3355 (49,783,136 bytes),
// NOT the locked 12527bfd...c6af11 (49,784,160 bytes); all 3
// symbols sit at exactly the ledger addresses/sizes there and
// the DWARF decl file is bacamval.cpp, so the bodies read are
// the ledger bodies, but byte-identity against the locked
// build is BELUM TERBUKTI until it is restored and re-checked.
//
// This TU is the RenderWare logo overlay: a file-static
// LogoRaster (0x89A350, DWARF bacamval.cpp:44) built once
// from the file-static LogoData (0x852508, RwUInt8[32768] =
// 128x64x4, DWARF :48), drawn as a small alpha-blended quad
// in the bottom-left of the camera frame buffer on every
// _rwCameraValRender. LogoData's 32 KiB of pixel bytes are
// NOT reproduced here (game asset / raw binary dump; see
// AGENTS.md) — the array keeps its exact size/layout but is
// zero-filled, so the quad renders transparent until the
// coordinator decides how the asset bytes are supplied.
// That is the one deliberate deviation; all logic, call
// order and quirks below are as observed.
//
// Layouts reused, not redefined: RwImage (size 0x28; width
// 0x04, height 0x08, depth 0x0C, stride 0x10, cpPixels 0x18),
// RwRaster (size 0x48; width 0x18, height 0x1C) and
// RwOpenGLVertex (size 0x1C; x/y/z/rhw 0x00..0x0C, colour
// 0x10, s/t 0x14/0x18) from the canonical headers above
// (VALIDATE_* there, re-pinned below for the fields used).
// RwCamera is only forward-declared here (via BaIntoGl.h):
// its complete layout lives in RwWorldObj.h, which cannot be
// included next to RwTexture.h (RwRaster/RwTexture/RwRGBA
// redefinitions, TERAMATI), so the .cpp reaches the three
// fields used by byte offset — frameBuffer +0x80,
// viewWindow +0x90/+0x94, nearPlane +0xA8 (DWARF layout in
// RwWorldObj.h, size 0x1B0) — dedupe at integration.
//
// Quirks preserved (TERAMATI, details in the .cpp):
// - _rwCameraValOpen ignores the RwImageFindRasterFormat
//   result; on failure width/height/depth/flags are read
//   uninitialised in the original (zeroes stand in here).
//   It also never null-checks the first RwImageCreate.
// - On a size mismatch with depth 8 the logo is first copied
//   to a 32bpp image (RwImageCopy) and resampled from there;
//   any other depth resamples straight from the source.
//   If allocating the resample destination fails, the source
//   is destroyed, the destination is leaked (never
//   destroyed) and nullptr flows into RwImageGammaCorrect,
//   RwRasterSetFromImage and RwImageDestroy.
// - _rwCameraValRender saves 9 render states but restores
//   only 8: rwRENDERSTATETEXTUREADDRESS (2) is set to WRAP
//   and left changed. Restored integer states are
//   sign-extended into the void* slot except cull mode (20),
//   which is zero-extended.
// - Vertex 3's t coordinate is never written in the original
//   (stack garbage); s is 1, t is left uninitialised here.
// - Logo size: width = trunc(frameBufferWidth * 0.1f),
//   height = trunc(ratio * width) with
//   ratio = (viewWindow.x * fbHeight) /
//           (2 * fbWidth * viewWindow.y), clamped to
//   fbHeight - 48 tall (width recomputed) when taller.
//   Guards run only after RwRasterGetOffset: width/height
//   < 1, xOffset < -15 or fbHeight - height + yOffset < 25
//   draw nothing. Quad origin is (xOffset + 16,
//   fbHeight - height + yOffset - 24).
//
// BELUM TERBUKTI: the LogoData pixel contents (above), the
// original local variable names (DWARF carries none for
// these optimised bodies), and float->int conversion for
// out-of-range/NaN inputs (arm64 fcvtzs saturates/zeroes;
// the plain C++ cast here is UB there, as in sibling TUs).

VALIDATE_OFFSET(RwImage, width, 0x4);
VALIDATE_OFFSET(RwImage, height, 0x8);
VALIDATE_OFFSET(RwImage, depth, 0xC);
VALIDATE_OFFSET(RwImage, stride, 0x10);
VALIDATE_OFFSET(RwImage, cpPixels, 0x18);
VALIDATE_OFFSET(RwRaster, width, 0x18);
VALIDATE_OFFSET(RwRaster, height, 0x1C);
VALIDATE_OFFSET(RwOpenGLVertex, rhw, 0xC);
VALIDATE_OFFSET(RwOpenGLVertex, s, 0x14);
VALIDATE_OFFSET(RwOpenGLVertex, t, 0x18);

// ---- bacamval.cpp API (addresses + decl lines TERAMATI) ----
// No-op when LogoRaster already exists. Else builds it from
// the 128x64x32 LogoData image (stride forced to 512,
// cpPixels pointed at LogoData), resampling to the raster
// format size (type 4) when that differs, gamma-correcting,
// creating the raster and setting it from the image; the
// image is destroyed on every path that reaches the end.
// decl :2783
void _rwCameraValOpen(); // 0x26E2C0
// Destroys LogoRaster and nulls it; no-op when already null.
// decl :2885
void _rwCameraValClose(); // 0x26E42C
// Draws LogoRaster as a 4-vertex triangle fan (primtype 5)
// with z-test/z-write/vertex-alpha off, src-alpha /
// inv-src-alpha blending, linear filtering, cull none and
// texture-address wrap; restores the saved states except
// texture address. No null checks (camera, frameBuffer or
// LogoRaster). decl :2899
void _rwCameraValRender(RwCamera* camera); // 0x26E458
