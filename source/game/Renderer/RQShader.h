#pragma once

#include "ES2Shader.h" // canonical RQShader definition (reused)

// RQShader::BuildSource — declared RWMBR/SDK/rq/RQShader.h:127,
// defined RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp:593 (DWARF),
// symbol _ZN8RQShader11BuildSourceEjPPKcS2_ at 0x264C4C
// (100 bytes), reimplemented in RQShader.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// This is the only ledger RQShader symbol. Status: reversed,
// NOT yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI): RQShader size 0x08, vptr only at 0x00
// (RQShader.h:98); VALIDATE_SIZE(RQShader, 0x08) lives with
// the reused definition in ES2Shader.h. BuildSource is static
// (no artificial `this` in DWARF, flags arrives in w0).
//
// Behaviour (TERAMATI, line numbers RQES2ShaderBuilder.cpp):
// - pixelSrc.Reset() (:594) and vertexSrc.Reset() (:595),
//   inlined as shaderSrc[0] = 0 only (Reset body :25); the
//   rest of each 8193-byte buffer keeps stale bytes.
// - BuildPixelSource(flags) (:597), then
//   BuildVertexSource(flags) (:598); both external, void.
// - *pixelSource = pixelSrc.shaderSrc (:600),
//   *vertexSource = vertexSrc.shaderSrc (:601) — written only
//   after both builders ran, so passing the same out pointer
//   twice leaves the vertex buffer in it (quirk kept).
// - Always returns true (:603); there is no failure path and
//   neither out pointer is null-checked (quirks kept).
// pixelSrc (0x896198) / vertexSrc (0x89819c) are file-local
// ShaderCreator objects (:37/:38): struct at :17, size 0x2001,
// char shaderSrc[8193] at 0x00 (:18). They are defined in
// RQShader.cpp with internal linkage, as in the original TU.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2Shader.h defines RQShader without BuildSource, and this
//   TU must not duplicate that definition, so the member is
//   defined through the asm-labelled free function below (same
//   pattern as RQMatrixOp.h). When RQShader gets its canonical
//   header, declare BuildSource there and drop this shim; the
//   symbol and body stay the same.
// - EmuShader.cpp declares this symbol as returning void
//   (RQShaderBuildSource); DWARF/disassembly show bool (w0 = 1).
//   ABI-compatible for that caller, but fix the declaration to
//   bool when integrating. tests/test_emu_shader.cpp defines a
//   STRONG void stub of the symbol: linking it together with
//   RQShader.cpp duplicates the symbol, drop that stub then.
// - tests/collision_stubs.cpp weak-stubs the symbol
//   (stub_emu__35); the strong definition here wins.
// - ShaderCreator/pixelSrc/vertexSrc originally live in the
//   RQES2ShaderBuilder.cpp TU together with BuildPixelSource
//   (0x263618) and BuildVertexSource (0x263DBC), both still
//   external/unreversed here. When those are reversed, merge
//   this TU into that one instead of defining the buffers
//   twice.
//
// BELUM TERBUKTI: ShaderCreator's ctor body (:20, no symbol;
// the buffers sit in .bss and BuildSource Resets them before
// every use, so any ctor effect is unobservable here), and
// AppendLine (:28) / how the builders append into shaderSrc.

// External 0x263618 / 0x263DBC (unreversed): append the
// pixel/vertex shader source for `flags` into the file-local
// pixelSrc/vertexSrc buffers (INFERENSI from the names and
// from BuildSource handing out those buffers afterwards).
void BuildPixelSource(uint32 flags);
void BuildVertexSource(uint32 flags);

// 0x264C4C: RQShader::BuildSource(unsigned int,
// const char**, const char**), static, always true.
bool RQShaderBuildSource(uint32 flags, const char** pixelSource,
                         const char** vertexSource)
    asm("_ZN8RQShader11BuildSourceEjPPKcS2_");
