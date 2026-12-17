#pragma once

#include "../../core/Types.h"

#include <cstring>

// RQES2ShaderBuilderFree — the 2 unreversed ledger symbols
// of RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp:
// BuildPixelSource (0x263618, 1956 bytes) and
// BuildVertexSource (0x263DBC, 3728 bytes). The third
// symbol of the file, RQShader::BuildSource (0x264C4C),
// already lives in RQShader.cpp. Reimplemented in
// RQES2ShaderBuilderFree.cpp from the arm64 disassembly of
// the locked target (SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// ShaderCreator (RQES2ShaderBuilder.cpp:17, DWARF): the
// file-local source accumulator. Reset (:24) and
// AppendLine (:28, linkage _ZN13ShaderCreator10AppendLine
// EPKc) have no out-of-line symbol in the target; every
// call is inlined, hence inline here. AppendLine is NOT
// variadic: each call site first snprintf's into a
// 512-byte stack buffer (truncating at 511 chars) and
// AppendLine only strcat's that buffer onto shaderSrc,
// unchecked (quirks kept: no newline is added, and
// shaderSrc itself is never bounds-checked).
struct ShaderCreator {
    char shaderSrc[8193]; // 0x0000 (:18)
    // :25, inlined: only the first byte is cleared.
    void Reset() { shaderSrc[0] = 0; }
    // :28, inlined at every call site (TERAMATI).
    void AppendLine(const char* line) {
        std::strcat(shaderSrc, line);
    }
};
VALIDATE_SIZE(ShaderCreator, 0x2001);
VALIDATE_OFFSET(ShaderCreator, shaderSrc, 0x00);

// :37/:38 file-local buffers (_ZL8pixelSrc 0x896198,
// _ZL9vertexSrc 0x89819c, .bss, DWARF). Defined in
// RQES2ShaderBuilderFree.cpp; declared with their asm
// labels (external linkage here only so the test and the
// future merge below can reach them — the originals are
// static).
extern ShaderCreator pixelSrc asm("_ZL8pixelSrc");
extern ShaderCreator vertexSrc asm("_ZL9vertexSrc");

// CONFLICTS / DEDUPE for the coordinator:
// - RQShader.cpp defines its OWN static pixelSrc/vertexSrc
//   and declares BuildPixelSource/BuildVertexSource
//   extern; RQShader.h already flags the merge. When
//   integrating, drop the copies + declarations there and
//   include this header, or BuildSource will reset/hand
//   out different buffers than these builders append to.
//   (Linking both TUs today does not duplicate symbols:
//   RQShader.cpp's buffers are internal-linkage locals.)
// - tests/collision_stubs.cpp weak-stubs both symbols
//   (stub_wap_rqshader__0/__1); the strong definitions
//   here win.
//
// Both builders append to their buffer WITHOUT resetting
// it first (BuildSource Resets; calling a builder twice
// appends twice: quirk kept) and read the flag word by
// raw bit tests (no named enum in DWARF for these two
// functions; masks below are the disassembly immediates).
// Externals (TERAMATI via .rela.plt/.rela.dyn):
// OS_SystemChip (0x32154C), GetMobileEffectSetting
// (0x70AD80), RQCaps bool[16] (0x896130, bytes 8/13/14
// read here), RQMaxBones int (0x896140).

// 0x263618, RQES2ShaderBuilder.cpp:50. Appends the ES2
// fragment shader for `flags` to pixelSrc. OS_SystemChip
// is called first and only compared against 13 in the
// alpha-test block (bit 0). Notable quirks: the env-map
// varying is Out_Tex1 when bit 6 is set, else Out_Refl
// (bits 24/6 header pair); detail/water colour work is
// gated on the colour bits (0x12) as well as bit 16;
// RQCaps[8] is re-read after the specular line before
// the fog line; the bit-9 alpha-test line order flips
// with chip == 13 && bit 5.
void BuildPixelSource(uint32 flags);

// 0x263DBC, RQES2ShaderBuilder.cpp:189 (DWARF). Appends the ES2 vertex shader
// for `flags` to vertexSrc. Notable quirks:
// GetMobileEffectSetting is called before its mask check
// at both sites (bits 1+13 header, lighting block), so
// it runs even when the mask then rejects the line; no
// WorldNormal line is emitted when bit 1 is clear and
// the env mask (0x01000040) is empty; the texcoord
// expression is snprintf'd through a 256-byte buffer as
// the format string itself; the colour name is a
// 12-byte strcpy of "GlobalColor"/"InterpColor".
void BuildVertexSource(uint32 flags);
