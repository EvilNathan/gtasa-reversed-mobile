#pragma once

#include "EmuShader.h" // EmuShader layout/ctor/dtor, RQMatrix

// EmuCustomShader — original
// RWMBR/SDK/gl2toes2/EmuCustomShader.cpp (DWARF). All 7
// ledger game symbols of that TU (0x248000..0x248200) are
// reimplemented in EmuCustomShader.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - emu_CustomShaderSet (0x24807C) and
//   emu_CustomShaderUniform (0x2480BC) sit between these
//   symbols in .text but are emushader.h ledger rows, NOT
//   part of this TU, and stay external here.
// - EmuRenderTarget.cpp, Core/WaterLevel.cpp,
//   CustomBuildingDNPipeline.cpp and EffectPipesMBR.cpp
//   carry local declarations of some of these functions
//   (same mangling/ABI); they can include this header at
//   integration. None of them includes it today.
// - EmuShader (size 0x20, VALIDATE_* in EmuShader.h) and
//   RQMatrix (size 0x44, dirty at 0x40, VALIDATE_* in
//   ES2Shader.h) are reused, not redefined. The globals
//   curShaderStateFlags / waterVars / colorInterp and
//   RQMatrix::Identity are external, declared in the .cpp
//   only (waterVars is float[4] at 0x852124, colorInterp
//   float at 0x8901D0, curShaderStateFlags uint32 at
//   0x8944A8 — nm sizes TERAMATI).
// - tests/collision_stubs.cpp has weak inert stubs for
//   some of these symbols; the strong definitions here win
//   at link time.
//
// Quirks preserved (TERAMATI, see EmuCustomShader.cpp):
// emu_CustomShaderCreate does not select the new shader
// (curCustomShader untouched); emu_SetWaterTime rewrites
// waterVars[1]/[2] with constants and leaves [3] alone;
// emu_SetSecondVertexColor(0, balance) clears its flag bit
// but leaves colorInterp at the old balance; the disabled
// path of emu_SetTextureMatrixEnabled ignores the matrix
// pointer entirely (nullptr is fine), while the enabled
// path dereferences it after resetting the current texture
// matrix to RQMatrix::Identity and overwriting only six
// floats (arr[0], [1], [4], [5], [8], [9]) from
// matrix[0], [1], [4], [5], [12], [13].

// Return type GLvoid* in DWARF; parameter names INFERENSI
// from the EmuShader ctor and callers.
void* emu_CustomShaderCreate(const char* pixelSource,
                             const char* vertexSource); // 0x248000, :18
void emu_CustomShaderDelete(void* shader);              // 0x248044, :24
void* emu_GetCustomShader();                            // 0x2480AC, :37
void emu_SetWater(uint8 on);                            // 0x2480D8, :50
void emu_SetWaterTime(float time);                      // 0x2480FC, :58
void emu_SetSecondVertexColor(uint8 enable,
                              float balance);           // 0x248120, :69
void emu_SetTextureMatrixEnabled(float* matrix,
                                 uint8 enabled);        // 0x248158, :79
