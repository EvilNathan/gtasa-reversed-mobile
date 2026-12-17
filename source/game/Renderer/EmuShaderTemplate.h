#pragma once

#include "EmuShader.h" // canonical EmuShader/RQShader (do not redefine)

// emu_CustomShaderSet / emu_CustomShaderUniform — the only 2
// ledger rows whose source_file_dwarf is exactly
// RWMBR/SDK/gl2toes2/emushader.h (both unmapped; TERAMATI,
// ledger filter). Reimplemented in EmuShaderTemplate.cpp from
// the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11 per docs/TARGET.md).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
//   emu_CustomShaderSet(void*)                        0x24807C, 48 B
//   emu_CustomShaderUniform(void*, uint32, int32, float*)
//                                                     0x2480BC, 28 B
//
// DWARF (TERAMATI): both bodies are declared in
// EmuCustomShader.cpp:28/:41 and inline emushader.h helpers —
// EmuShader::SetCustomShader (emushader.h:25, call line
// EmuCustomShader.cpp:29) in Set, EmuShader::GetShader()
// (emushader.h:45, call line EmuCustomShader.cpp:42) in
// Uniform. Parameter names below are INFERENSI (DWARF carries
// no formal-parameter names for these two); types are the
// mangled ABI (Pv / PvjiPf).
//
// Layout (TERAMATI, EmuShader.h/ES2Shader.h VALIDATE_*):
// EmuShader is 0x20 bytes, its RQShader* member `shader` is at
// +0x00; RQShader is 0x08 (vtable only), vtable slot 2
// (+0x10) is SetVectorConstant(RQShaderVectorConstantID,
// const float*, int32). Globals touched (TERAMATI, symtab +
// GOT relocs): EmuShader::curCustomShader 0x8901C8,
// EmuShader::curSelectedShader 0x891980, curAssignedShader
// 0x891988 (declared in ImplShader.h, defined in
// ImplShader.cpp — not redefined here).
//
// Behaviour / quirks (TERAMATI, disassembly):
// - Set stores the argument to curCustomShader and nulls
//   curAssignedShader unconditionally, in that order; only a
//   non-null argument then overwrites curSelectedShader with
//   shader->shader. Set(nullptr) therefore leaves
//   curSelectedShader stale (quirk kept).
// - Uniform has no null check on either pointer: it loads
//   shader->shader, then tail-calls vtable slot 2
//   (SetVectorConstant) with the middle arguments swapped —
//   (id, data, numVals) — i.e. the float* and int32 change
//   places. The id is forwarded bit-for-bit (uint32 ABI,
//   enum-typed in the callee).
//
// CONFLICTS / DEDUPE for the coordinator:
// - EmuCustomShader.h/.cpp deliberately excluded these two
//   (emushader.h ledger rows between its symbols); this file
//   is their only definition. EmuRenderTarget.cpp carries
//   local asm-labelled declarations of both (same mangling/
//   ABI) and can include this header at integration.
// - tests/collision_stubs.cpp has weak inert stubs for both
//   symbols; the strong definitions here win at link time.
//   tests/test_emu_render_target.cpp defines its own strong
//   fakes (separate test binary, no clash).

void emu_CustomShaderSet(void* shader); // 0x24807C
void emu_CustomShaderUniform(void* shader, uint32 id,
                             int32 numVals,
                             float* data); // 0x2480BC
