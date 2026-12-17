#pragma once

#include "RwMatrix.h" // RwMatrixTag (0x40) / RwBool / RwMatrixCreate
                      // (canonical)

// BaUtilGl — original RWMBR/SDK/driver/mbr/bautilgl.cpp.
// All 6 ledger symbols of that TU (0x242D7C..0x242F2C) are
// reimplemented in BaUtilGl.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the target build)
// unless marked INFERENSI / BELUM TERBUKTI. Note: the local
// samptest copy examined hashes ab39a4ce...3355 (49,783,136
// bytes vs locked 49,784,160); all 6 symbols sit at exactly
// the ledger addresses/sizes there, so the bodies read are
// the ledger bodies (TERAMATI), but the hash mismatch itself
// is BELUM TERBUKTI explained — coordinator to confirm.
//
// Layouts: RwMatrixTag from Maths/Quaternion.h via RwMatrix.h
// (right 0x00, flags 0x0C, up 0x10, pad1 0x1C, at 0x20,
// pad2 0x2C, pos 0x30, pad3 0x3C; size 0x40, VALIDATE_*
// there). The GL matrix exchanged with emu_glMultMatrixf /
// _rwOpenGLMatrixToRwMatrix is a plain float[16] in the same
// slot order (w column at 3/7/11/15), TERAMATI from both
// copy loops.
//
// Quirks preserved (TERAMATI, details in BaUtilGl.cpp):
// - Both GetMax* functions return a hardcoded constant
//   (2048 / 8); each has a 1-byte function-local static
//   (maxTextureSize 0x8901C0 / maxLights 0x8901C4) whose bit 0
//   is set on first call and never otherwise read — no GL
//   query happens (INFERENSI: a cached-query body optimised
//   down to the constant).
// - ApplyRwMatrix ignores flags/pad1/pad2/pad3 and forces the
//   w column to (0,0,0,1); MatrixToRwMatrix drops the input
//   w column and zeroes flags/pad1/pad2/pad3 of the fresh
//   RwMatrixCreate() result (no null check on either side).
// - DescribeMipLevel returns 1 without writing anything when
//   any out pointer is null (provided the level exists);
//   DetermineMaxMipLevel relies on exactly that (DWARF:
//   DescribeMipLevel inlined at bautilgl.cpp:198).
// - Shifts are arithmetic and the shift count is masked to
//   5 bits by the arm64 asr, so level >= 32 wraps instead of
//   being UB; negative widths/heights shift sign-extended
//   and a negative shifted dimension is kept, not clamped
//   to 1 (only an exact 0 becomes 1). DetermineMaxMipLevel
//   on a negative width|height never terminates, as in the
//   original.
//
// BELUM TERBUKTI: parameter names (DWARF carries none for
// these optimised bodies; names follow the BaIntoGl.cpp call
// site, INFERENSI) and the hash note above.

// ---- bautilgl.cpp API (addresses TERAMATI) -----------------
// Always 2048. :35
int32 _rwOpenGLGetMaxSupportedTextureSize(); // 0x242D7C
// Always 8. :59 (decl line; body :60)
int32 _rwOpenGLGetMaxSupportedHardwareLights(); // 0x242D98
// float m[16] = {right,0, up,0, at,0, pos,1};
// emu_glMultMatrixf(m). :84
void _rwOpenGLApplyRwMatrix(RwMatrixTag* matrix); // 0x242DB4
// RwMatrixTag* out = RwMatrixCreate(); copy the 12 xyz
// floats of the float[16] at glMatrix, zero flags/pads.
// :117
RwMatrixTag* _rwOpenGLMatrixToRwMatrix(void* glMatrix); // 0x242E38
// 0 if ((width|height) >> level) == 0 (no writes); else 1,
// writing max(shifted,1)-style dims (0 -> 1, negatives kept)
// and *outStride = *outWidth * bytesPerPixel, unless any
// out pointer is null (then 1, no writes). :158
RwBool _rwOpenGLDescribeMipLevel(int32 level, int32 width,
                                 int32 height,
                                 int32 bytesPerPixel,
                                 int32* outWidth,
                                 int32* outHeight,
                                 int32* outStride); // 0x242EB8
// First level with ((width|height) >> level) == 0, i.e.
// one past the largest valid mip level; 0 for (0,0),
// 1 for (1,1), 9 for (256,1). :188
int32 _rwOpenGLDetermineMaxMipLevel(int32 width,
                                    int32 height); // 0x242F14
