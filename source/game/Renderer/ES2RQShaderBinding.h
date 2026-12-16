#pragma once

#include "ES2Shader.h" // canonical ES2RQShaderBinding (reused)

// ES2RQShaderBinding::Setup — original
// RWMBR/SDK/rq/es2/RQES2Shader.cpp (ledger), symbol
// _ZN18ES2RQShaderBinding5SetupEjPKc at 0x26151C (44 bytes),
// reimplemented in ES2RQShaderBinding.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF + ES2Shader.h): size 0x08,
// uniformID int32 (GLint) at 0x00, isDirty bool at 0x04,
// pad 0x05..0x07 uninitialised. Inline ctor (no symbol):
// uniformID = -2, isDirty = true. The definition lives in
// ES2Shader.h and is reused here, not duplicated; offsets are
// pinned again below.
//
// Behaviour (TERAMATI, whole 44-byte body): Setup(program,
// name) is exactly uniformID = glGetUniformLocation(program,
// name) — arguments forwarded verbatim (w1 -> w0, x2 -> x1,
// PLT slot GOT 0x8403B0 = glGetUniformLocation), the int32
// result stored verbatim at +0x00, then ret. Quirks kept:
// - isDirty is NOT touched (not set true, not cleared), and
//   the pad bytes are not written either.
// - No null/empty check on name, no program validation, and
//   a -1 (not found) result is stored as-is; the -2 ctor
//   sentinel is simply overwritten.
// - Void return; nothing else is read or written.
//
// CONFLICT for the coordinator: ES2Shader.h's comment calls
// Setup "External 0x26151C"; with this TU it is now defined
// here. ES2Shader.cpp does not call Setup (its Build inlines
// the bare uniformID store), so no duplicate symbol arises;
// update that comment at integration. Derived
// ES2VectorBinding/ES2MatrixBinding inherit Setup unchanged
// (INFERENSI from the class layout; no separate symbols).

VALIDATE_SIZE(ES2RQShaderBinding, 0x08);
VALIDATE_OFFSET(ES2RQShaderBinding, uniformID, 0x00);
VALIDATE_OFFSET(ES2RQShaderBinding, isDirty, 0x04);
