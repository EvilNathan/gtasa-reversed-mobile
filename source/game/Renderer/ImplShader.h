#pragma once

#include "EmuShader.h" // EmuShader, ShaderCloset (canonical)

// ImplShader — original RWMBR/SDK/gl2toes2/ImplShader.cpp.
// The 5 remaining ledger free functions of that TU
// (0x252D20, 0x253F54..0x2547F8) are reimplemented in
// ImplShader.cpp from the arm64 disassembly/DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...). The
// EmuShader class itself (same TU) is already reversed in
// EmuShader.h/.cpp. Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator (same symbols and
// ABI, so every TU still links against the definitions
// here; local declarations can be dropped for this header):
// - tests/test_emu_shader.cpp defines curAssignedShader /
//   ShaderClosetInitialized strong; they duplicate the
//   definitions in ImplShader.cpp once it joins the
//   library and must be removed there.
// - EmuShader.cpp declares both globals (and
//   InitShaderCache) locally in namespace emuext
//   (asm-labelled); AssignShader also inlines the
//   InitializeShaderCloset body instead of calling it.
// - tests/collision_stubs.cpp has weak inert stubs for
//   both globals; the strong definitions here win.
// - EmuShader::ShaderCloset is defined in EmuShader.cpp,
//   not redefined here. RenderQueue.h (full class) must
//   not be included together with EmuShader.h ->
//   ES2Shader.h (minimal RenderQueue); ImplShader.cpp
//   reaches the queue by offset, as EmuShader.cpp does.
//
// Quirks preserved (TERAMATI, see ImplShader.cpp):
// InitializeShaderCloset memsets the whole closet without
// deleting its shaders (they leak) and does not touch
// curCustomShader/curSelectedShader; emu_ShaderGetCurSource
// writes "N/A" to both buffers when nothing is assigned
// and strcpy's without any bounds check otherwise;
// emu_ShaderListGetList mallocs count*4 (malloc(0) when
// empty), never null-checks, and lists flags in bucket
// order; emu_ShaderListCompile skips flags already in the
// closet entirely (no Select, no draw), draws a 3-vertex
// triangle strip per newly compiled shader under three
// blend states, and restores blend asymmetrically (a
// blend-func queue command is emitted when blend was on,
// only a disable when it was off and got turned on);
// emu_ShutdownShaders deletes every closet shader
// (ownsShader ignored by the dtor) and nulls the buckets
// but leaves curAssignedShader and ShaderClosetInitialized
// untouched, so both can dangle / stay set afterwards.

// TU globals (names/types/decl lines TERAMATI via DWARF;
// addresses TERAMATI from symtab; .bss, zero-initialised).
extern EmuShader* curAssignedShader; // ImplShader.cpp:27, 0x891988
extern bool ShaderClosetInitialized; // :29, 0x891990

static_assert(sizeof(EmuShader::ShaderCloset) == 0x800,
              "ShaderCloset size");
static_assert(sizeof(curAssignedShader) == 8,
              "curAssignedShader size");
static_assert(sizeof(ShaderClosetInitialized) == 1,
              "ShaderClosetInitialized size");

void InitializeShaderCloset(); // 0x252D20 (:31)
// :553. pSource/vSource are caller buffers, unbounded.
void emu_ShaderGetCurSource(char* pSource, char* vSource);
// :568. Returns a malloc'd flag array; *outCount = length.
uint32* emu_ShaderListGetList(uint32* outCount);
// :599. Compiles every flag in buffer[0..count) that is
// not already in the closet.
void emu_ShaderListCompile(uint32* buffer, uint32 count);
void emu_ShutdownShaders(); // 0x254798 (:669)
