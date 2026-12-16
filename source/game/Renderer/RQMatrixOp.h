#pragma once

#include "ES2Shader.h" // canonical RQMatrix definition (reused)

// RQMatrix::operator*= — original RWMBR/SDK/rq/RQMatrix.h:78
// (DWARF line info), weak symbol _ZN8RQMatrixmLERKS_ at
// 0x24E184 (488 bytes), reimplemented in RQMatrixOp.cpp from
// the arm64 disassembly of the locked target (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF + ES2Shader.h): RQMatrix size 0x44,
// arr[16] float at 0x00 in column-major f<row><col> order
// (f11 0x00, f21 0x04, f31 0x08, f41 0x0C, f12 0x10, ...,
// f14 0x30, f44 0x3C), dirty bool at 0x40, pad 0x41..0x43.
// VALIDATE_SIZE/VALIDATE_OFFSET(dirty) live with the reused
// definition in ES2Shader.h; the f-member offsets are pinned
// again below.
//
// Behaviour (TERAMATI):
// - If *this == RQMatrix::Identity (external operator==
//   0x268F9C = memcmp(this, &Identity, 0x40) == 0, so dirty
//   and pad are NOT compared and -0.0/NaN compare bitwise),
//   only the 16 floats of the right-hand side are copied
//   (0x40 bytes; the rhs dirty/pad are not), then dirty = true.
// - Otherwise the full product *this = *this * other is
//   computed (all inputs loaded before any store, so a *= a
//   is safe) via the inlined Set(...) at RQMatrix.h:85/115,
//   which also sets dirty = true. There is NO right-hand-side
//   identity shortcut (quirk): a *= Identity still multiplies.
// - Returns *this. dirty is set true on both paths (the
//   binary stores it twice on the multiply path: once inside
//   the inlined Set, once on the common tail — observable
//   behaviour is a single dirty = true).
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2Shader.h defines RQMatrix without operator*=, Set or
//   the Identity static, and this TU must not duplicate that
//   definition, so the member is defined through the
//   asm-labelled free function below (same pattern as
//   SaveScreenDtor.h). When RQMatrix gets its canonical
//   header, declare operator*= / Set / Identity there and
//   drop this shim; the symbol and body stay the same.
// - operator== (0x268F9C) and RQMatrix::Identity (0x85249C,
//   identity arr, dirty = true, pad zero — TERAMATI from the
//   .data bytes) are external here, not defined in this TU.
//
// BELUM TERBUKTI: the exact source spelling of the identity
// copy at RQMatrix.h:80 (assignment vs memcpy vs field copy;
// only the 0x40-byte float copy is observable), and whether
// the summation order in the .cpp is the source order or a
// fast-math reassociation of it.

VALIDATE_OFFSET(RQMatrix, f11, 0x00);
VALIDATE_OFFSET(RQMatrix, f21, 0x04);
VALIDATE_OFFSET(RQMatrix, f12, 0x10);
VALIDATE_OFFSET(RQMatrix, f44, 0x3C);

// External 0x268F9C: memcmp(&a, &b, 0x40) == 0 (TERAMATI).
bool operator==(const RQMatrix& a, const RQMatrix& b);

// External 0x85249C: RQMatrix::Identity (RQMatrix.h:142).
extern RQMatrix RQMatrix_Identity asm("_ZN8RQMatrix8IdentityE");

// 0x24E184: RQMatrix::operator*=(const RQMatrix&).
RQMatrix& RQMatrixOpMulAssign(RQMatrix* self, const RQMatrix& other)
    asm("_ZN8RQMatrixmLERKS_");
