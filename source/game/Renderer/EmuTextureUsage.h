#pragma once

#include "RQTexture.h" // canonical RQTexture layout/vtable

// EmuTextureUsage — original RWMBR/SDK/gl2toes2/
// EmuTextureUsage.cpp. All 6 ledger game symbols of that TU
// (0x24FED8..0x24FFDC) are reimplemented in
// EmuTextureUsage.cpp from the arm64 disassembly/DWARF of
// the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. Parameter names are
// INFERENSI (DWARF children not read); types, decl lines
// and global addresses/types are TERAMATI.
//
// No struct is defined by this TU, so there is no
// VALIDATE_SIZE/VALIDATE_OFFSET to pin; the layout fact
// is the .data adjacency of the three TU globals below
// (bool, bool, pad 2, float at 0x8521A8..0x8521B0).
//
// CONFLICTS / DEDUPE for the coordinator:
// - RwRenderState.cpp declares emu_TexturingSetEnhancedDetail
//   and emu_TextureSetDetailTexture locally with identical
//   signatures/mangling; it can include this header instead.
// - EmuShader.cpp declares detailTilingFactor as an external
//   (asm-labelled); the definition lives here, its original
//   TU. tests/collision_stubs.cpp has weak inert stubs for
//   curShaderStateFlags and detailTilingFactor; the strong
//   definitions (here / in the test) win at link time.
// - curShaderStateFlags (0x8944A8, ImplState.cpp) is an
//   unreversed external, declared in the .cpp only, as in
//   EmuLighting.cpp / ImplEnvMap.cpp.
// - The getters return GLboolean in DWARF; spelled uint8
//   here (GLboolean is uint8, ArrayState.h:40) to avoid
//   pulling ArrayState.h into this header. Mangling does
//   not encode the return type either way.
//
// Quirks preserved (TERAMATI, see EmuTextureUsage.cpp):
// emu_TexturingSetTrilinear treats any nonzero byte as
// true, but emu_TexturingSet4444Conversion only accepts
// exactly 1 (2..255 store false); clearing the detail
// texture leaves detailTilingFactor untouched; the
// curShaderStateFlags detail bit is stored before the
// Select/SetWrap virtual calls, so they observe it set.

// TU globals (DWARF EmuTextureUsage.cpp:12..14; initial
// values TERAMATI from the .data image).
extern bool emu_TrilinearEnabled; // :12, 0x8521A8, = true
extern bool emu_4444Conversion;   // :13, 0x8521A9, = true
extern float detailTilingFactor;  // :14, 0x8521AC, = 8.0f

// :16, 0x24FED8. emu_TrilinearEnabled = (enable != 0).
void emu_TexturingSetTrilinear(uint8 enable);
// :21, 0x24FEF0. Sets/clears curShaderStateFlags bit
// 0x800 by (enable != 0); other bits untouched.
void emu_TexturingSetEnhancedDetail(uint8 enable);
// :29, 0x24FF14. (curShaderStateFlags >> 11) & 1.
uint8 emu_TexturingGetEnhancedDetail();
// :37, 0x24FF28. tex is an RQTexture* passed as void*
// (TERAMATI vtable slots +0x30 Select / +0x18 SetWrap and
// the RwRenderState.cpp caller passing RasterExt tex).
// Non-null: curShaderStateFlags |= 0x10000, then
// Select(1), SetWrap(WM_Repeat, WM_Repeat), and
// detailTilingFactor = (float)tiling / 10.0f (unsigned
// conversion). Null: curShaderStateFlags &= ~0x10000 only.
void emu_TextureSetDetailTexture(void* tex, uint32 tiling);
// :51, 0x24FFB0. emu_4444Conversion = (enable == 1).
void emu_TexturingSet4444Conversion(uint8 enable);
// :55, 0x24FFCC. Returns emu_4444Conversion as a byte.
uint8 emu_TexturingGet4444Conversion();
