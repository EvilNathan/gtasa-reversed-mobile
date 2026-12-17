#pragma once

#include "../../core/Types.h"

// ImplSkinning -- original RWMBR/SDK/gl2toes2/ImplSkinning.cpp.
// All 5 ledger game symbols of that TU (0x2549B4..0x254A48) are
// reimplemented in ImplSkinning.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The TU is the skin-matrix staging buffer for the shader path:
// emu_SkinSetMatrices copies up to (unchecked!) 128 bone matrices
// of 12 floats (3 vec4 rows, INFERENSI from the 0x30 stride and
// the vector count below) into skin_map and marks it dirty;
// EmuShader.cpp reads it back through the InternalSkin getters
// and uploads GetVectorCount() vec4s. GLfloat/GLint are
// float/int32 here (DWARF types; mangling Pf/i).
//
// CONFLICTS / DEDUPE for the coordinator (all same mangling and
// ABI, so every TU still links against the definitions here; the
// local declarations can be dropped for this header at
// integration):
// - EmuShader.cpp declares emu_InternalSkinMatricesDirty /
//   emu_InternalSkinGetVectorCount / emu_InternalSkinGetMatrices
//   locally in namespace emuext (asm-labelled).
// - SkinMBR.cpp declares emu_SkinSetMatrices locally.
// - tests/test_skin_mbr.cpp defines a strong emu_SkinSetMatrices
//   fake and tests/test_emu_shader.cpp strong asm-labelled fakes
//   for the three InternalSkin getters; they will
//   duplicate-symbol once ImplSkinning.cpp joins the library and
//   must become weak or be removed.
// - tests/collision_stubs.cpp has weak inert stubs for the three
//   InternalSkin getters; the strong definitions here win.
//
// Quirks preserved (TERAMATI, see ImplSkinning.cpp):
// emu_SkinSetMatrices never clamps numMatrices to the 128-matrix
// buffer (a larger count overruns skin_map into skin_num /
// skin_dirty and beyond; a negative count becomes a huge memcpy
// size), and even a zero count stores skin_num = 0 and sets
// skin_dirty. emu_InternalSkinGetVectorCount wraps in int32.

// TU globals (names/types/decl lines/addresses TERAMATI via
// DWARF + nm; all .bss, so zero-initialised. Adjacency pins the
// layout: skin_map 0x892CA0..0x8944A0, then skin_num, then
// skin_dirty).
extern float skin_map[128][12]; // ImplSkinning.cpp:19, 0x892CA0
extern int32 skin_num;          // ImplSkinning.cpp:20, 0x8944A0
extern bool skin_dirty;         // ImplSkinning.cpp:21, 0x8944A4

// :23, 0x2549B4.
bool emu_InternalSkinMatricesDirty();
// :27, 0x2549C4.
void emu_InternalSkinClearDirty();
// :31, 0x2549D4. Returns &skin_map[0][0].
float* emu_InternalSkinGetMatrices();
// :35, 0x2549E0. skin_num * 3 (vec4 rows per matrix).
int32 emu_InternalSkinGetVectorCount();
// :39, 0x2549F4. memcpy(skin_map, matrices, numMatrices * 0x30)
// with no clamp (quirk kept), then skin_num = numMatrices and
// skin_dirty = true. Parameter names DWARF TERAMATI.
void emu_SkinSetMatrices(float* matrices, int32 numMatrices);
