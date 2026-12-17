#pragma once

#include "../../core/Types.h"

// RQES2DebugFree — the 2 free functions of the original
// RWMBR/SDK/rq/es2/RQES2Debug.cpp (0x2610C8..0x261154),
// reimplemented in RQES2DebugFree.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly/relocations)
// unless marked INFERENSI / BELUM TERBUKTI. Parameter names
// are INFERENSI (no DWARF parameter DIEs); types and decl
// lines are TERAMATI.
//
// No struct or TU global is defined by this TU, so there is
// no VALIDATE_SIZE/VALIDATE_OFFSET to pin; the only layout
// fact is the two function sizes (108 + 32 bytes, ledger).
//
// CONFLICTS / DEDUPE for the coordinator: no other TU in
// the repo declares these functions yet (checked by grep);
// consumers can include this header instead of declaring
// them locally. OS_DebugBreak (0x31B438, ANDDebug.cpp,
// unreversed) is reached by asm label in the .cpp.
//
// Quirks preserved (TERAMATI): GL_STACK_OVERFLOW (0x503),
// GL_STACK_UNDERFLOW (0x504) and
// GL_INVALID_FRAMEBUFFER_OPERATION (0x506) all fall through
// to "UNKNOWN"; RQ_CheckError never calls
// GetGLErrorString, logs nothing, and ignores all three of
// its arguments — on any GL error it only calls
// OS_DebugBreak() and then traps (brk #1) if that returns.

// 0x2610C8, size 108, RQES2Debug.cpp:13, returns
// const char* (DWARF type). Switch on the GL error code:
// 0 -> "GL_NO_ERROR", 0x500 -> "GL_INVALID_ENUM",
// 0x501 -> "GL_INVALID_VALUE",
// 0x502 -> "GL_INVALID_OPERATION",
// 0x505 -> "GL_OUT_OF_MEMORY", everything else (including
// 0x503/0x504, jump-table entries pointing at the default)
// -> "UNKNOWN". String literals are the original .rodata
// strings (0x710B9C, 0x70ED2D, 0x70ED3D, 0x70ED4E,
// 0x70ED88, 0x739440).
const char* GetGLErrorString(uint32 error);

// 0x261134, size 32, RQES2Debug.cpp:27. Calls glGetError()
// (PLT import, line 28); if the result is non-zero it calls
// OS_DebugBreak() (line 32) and then traps (brk #1,
// line 33). Returns normally only when glGetError() == 0.
// All three arguments are unused (quirk kept).
void RQ_CheckError(const char* file, const char* function,
                   int32 line);
