#pragma once

#include "ES2Shader.h" // canonical RQMatrix (size 0x44, dirty 0x40)

// RQMathFree -- the 2 ledger symbols of original
// RWMBR/SDK/rq/RQMath.cpp, reimplemented in RQMathFree.cpp
// from the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF via ES2Shader.h): RQMatrix size
// 0x44, arr[16] float at 0x00..0x3F (f11 0x00, f44 0x3C),
// dirty bool at 0x40, pad 0x41..0x43. VALIDATE_SIZE and
// VALIDATE_OFFSET(dirty) live with the reused definition;
// arr/f44 offsets pinned again below.
//
// Behaviour (TERAMATI, both 32 bytes, identical shape):
// memcmp(&a, &b, 0x40) via PLT 0x22C6E0 (memcmp@LIBC),
// then cset eq / cset ne. So ONLY the 16 floats compare,
// bitwise: dirty and pad are ignored (quirk), -0.0 != +0.0,
// and NaN equals a bit-identical NaN (quirks vs float ==).
// != is NOT defined via == in the binary; it repeats the
// memcmp (observable result is the exact complement).
// DWARF decl lines: operator== RQMath.cpp:12,
// operator!= RQMath.cpp:17. Exact source spelling of the
// 0x40 length (sizeof(arr) vs literal) BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files here):
// - ES2Shader.h declares operator!= as external/unreversed
//   and RQMatrixOp.h declares operator== as external; both
//   declarations are compatible, this TU now defines them.
//   Update those comments at integration.
// - tests/test_es2_shader.cpp strong-stubs operator!=
//   (same memcmp body) and tests/test_rq_matrix_op.cpp
//   weak-stubs operator==; tests/collision_stubs.cpp has
//   weak asm stubs for both. Weak ones lose to these strong
//   definitions; the strong test_es2_shader stub must be
//   weakened/removed when this TU joins that link.

VALIDATE_OFFSET(RQMatrix, arr, 0x00);
VALIDATE_OFFSET(RQMatrix, f44, 0x3C);

// 0x268F9C: memcmp(&a, &b, 0x40) == 0.
bool operator==(const RQMatrix& a, const RQMatrix& b);
// 0x268FBC: memcmp(&a, &b, 0x40) != 0. (Also declared in
// ES2Shader.h; redeclaration is identical.)
bool operator!=(const RQMatrix& a, const RQMatrix& b);
