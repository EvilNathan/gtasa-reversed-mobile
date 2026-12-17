#pragma once

#include "../../core/Types.h"

// EmuRenderState — original RWMBR/SDK/gl2toes2/
// EmuRenderState.cpp. All 4 ledger game symbols of that TU
// (0x24E374..0x24E9B4) are reimplemented in
// EmuRenderState.cpp from the arm64 disassembly/DWARF of
// the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. Parameter names and
// the GL cap/pname names in comments are INFERENSI
// (conventional GL; DWARF parameter children not read);
// types, decl lines and addresses are TERAMATI.
//
// No struct is defined by this TU, so there is no
// VALIDATE_SIZE/VALIDATE_OFFSET to pin. The layouts it
// touches are canonical elsewhere: RenderQueue
// (RenderQueue.h, included by the .cpp), EmuLight
// (EmuLighting.h: active 0x00, dirty 0x01) and RQMatrix
// (ES2Shader.h via EmuMatrices.h: arr[16] at 0x00).
//
// CONFLICTS / DEDUPE for the coordinator:
// - BaSpriteGl.cpp declares emu_glEnable/emu_glDisable/
//   emu_glGetFloatv locally and CustomBuildingPipeline.cpp,
//   CustomBuildingDNPipeline.cpp and
//   CustomCarEnvMapPipeline.cpp declare emu_glDisable
//   locally, all with identical signatures/mangling; they
//   can include this header instead.
// - GetLight (EmuLighting.h) and GetCurrentObject/View/
//   ProjectionMatrix (EmuMatrices.h) are declared external
//   in the .cpp only (asm-labelled, byte/float pointers):
//   those headers pull in ES2Shader.h, whose minimal
//   RenderQueue declaration conflicts with the canonical
//   RenderQueue.h used here. Same for the globals
//   curShaderStateFlags (0x8944A8) / curEmulatorStateFlags
//   (0x8944AC, ImplState.cpp) and emu_InternalBlendEnabled
//   (0x891178, ImplInternal.cpp), also declared external
//   in EmuShader.cpp. tests/collision_stubs.cpp may carry
//   weak inert stubs for some of these symbols; the strong
//   definitions here / in the test win at link time.
// - emu_glIsEnabled returns GLboolean in DWARF; spelled
//   uint8 here (GLboolean is uint8, ArrayState.h:40) to
//   avoid pulling ArrayState.h into this header. Mangling
//   does not encode the return type either way.
//
// Quirks preserved (TERAMATI, see EmuRenderState.cpp):
// unknown caps/pnames are silently ignored (IsEnabled
// returns 0), including GL_TEXTURE_2D (0xDE1) in
// emu_glIsEnabled even though Enable/Disable handle it;
// GL_DEPTH_TEST (0xB71) queues rqEnableDepthRead
// unconditionally, while GL_BLEND (0xBE2) queues
// rqEnableBlend only on an actual emu_InternalBlendEnabled
// transition; disabling a light or GL_LIGHTING still sets
// curEmulatorStateFlags bit 28 (the dirty bit) instead of
// clearing it; a light whose active byte is not exactly 1
// is marked dirty on enable, and IsEnabled returns the
// raw active/blend bytes unnormalised; GL_TEXTURE_MATRIX
// (0xBA8) copies the VIEW matrix, not the texture matrix.

// EmuRenderState.cpp:16, 0x24E374 (size 644).
void emu_glEnable(uint32 cap);
// EmuRenderState.cpp:55, 0x24E5F8 (size 664).
void emu_glDisable(uint32 cap);
// EmuRenderState.cpp:94, 0x24E890 (size 188).
uint8 emu_glIsEnabled(uint32 cap);
// EmuRenderState.cpp:120, 0x24E94C (size 104). Copies 16
// floats for 0xBA6/0xBA7/0xBA8; params untouched otherwise.
void emu_glGetFloatv(uint32 pname, float* params);
