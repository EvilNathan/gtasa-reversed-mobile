#pragma once

#include "../../core/Types.h"

// EmuDebug — original RWMBR/SDK/gl2toes2/EmuDebug.cpp.
// All 5 ledger game symbols of that TU (0x248200..0x248260)
// are reimplemented in EmuDebug.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI (DWARF children not read);
// types, decl lines and global addresses/types are
// TERAMATI. The DWARF type is GLboolean = unsigned char
// (stubbedgl.h:12), spelled uint8 here (GLboolean is uint8,
// ArrayState.h:40) to avoid pulling ArrayState.h into this
// header, as in EmuTextureUsage.h; that matches the `h` in
// every mangled name either way.
//
// No struct is defined by this TU, so there is no
// VALIDATE_SIZE/VALIDATE_OFFSET to pin; the layout fact
// is the .data adjacency of the five TU globals below
// (five GLboolean bytes at 0x852134..0x852138, followed by the
// unrelated GlobalColorDirty at 0x852139).
static_assert(sizeof(uint8) == 1, "GLboolean must be 1 byte");

// CONFLICTS / DEDUPE for the coordinator:
// - No other TU in the repo declares these functions or
//   globals yet (checked by grep); consumers can include
//   this header instead of declaring them locally.
// - EmuShader::RecompileShaders (0x253D1C, EmuShader.cpp,
//   already reversed) is called through the canonical
//   EmuShader.h, included by the .cpp only.
//
// Quirks preserved (TERAMATI, see EmuDebug.cpp): the raw
// byte is stored as-is, never normalised to 0/1;
// emu_DebugDrawCallsEnabled and
// emu_DebugDrawWhenBlendEnabled do NOT recompile shaders
// while the other three always do (even for an unchanged
// value); emu_DebugDrawWhenBlendEnabled forces
// debug_DrawCalls = 1 unconditionally, even when disabling
// blend drawing.

// TU globals (DWARF EmuDebug.cpp:14..18; initial values
// TERAMATI from the .data image: 01 01 01 01 01).
extern uint8 debug_DrawCalls;    // :14, 0x852134, = 1
extern uint8 debug_Lighting;     // :15, 0x852135, = 1
extern uint8 debug_Texturing;    // :16, 0x852136, = 1
extern uint8 debug_AlphaTest;    // :17, 0x852137, = 1
extern uint8 debug_BlendDrawing; // :18, 0x852138, = 1

// :20, 0x248200. debug_DrawCalls = enable (raw byte).
// No shader recompile.
void emu_DebugDrawCallsEnabled(uint8 enable);
// :24, 0x248210. debug_Lighting = enable (raw byte), then
// EmuShader::RecompileShaders() (tail call via PLT).
void emu_DebugLightingEnabled(uint8 enable);
// :30, 0x248220. debug_Texturing = enable (raw byte), then
// EmuShader::RecompileShaders().
void emu_DebugTexturingEnabled(uint8 enable);
// :36, 0x248230. debug_AlphaTest = enable (raw byte), then
// EmuShader::RecompileShaders().
void emu_DebugAlphaTestEnabled(uint8 enable);
// :42, 0x248240. debug_BlendDrawing = enable (raw byte),
// then debug_DrawCalls = 1 unconditionally. No recompile.
void emu_DebugDrawWhenBlendEnabled(uint8 enable);
