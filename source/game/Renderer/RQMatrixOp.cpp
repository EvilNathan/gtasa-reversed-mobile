// RQMatrix::operator*= — from arm64 disassembly at 0x24E184
// (488 bytes) of the locked target (see RQMatrixOp.h).
// Status: reversed, NOT verified on device.
//
// TERAMATI shape: call operator==(*this, Identity); on equal,
// copy other.arr[0..15] (four 16-byte q copies, dirty/pad of
// other untouched) and branch to the common dirty = true /
// return *this tail. On not equal, compute all 16 products
// into registers first (so a *= a works), store them through
// the inlined Set(...) (RQMatrix.h:119-123, dirty = true),
// then fall through the same dirty = true tail.
//
// Product (TERAMATI from the fmul/fmadd chains): with the
// column-major f<row><col> naming, out = *this * other, i.e.
// out.arr[col*4+row] =
//     sum_k arr[k*4+row] * other.arr[col*4+k].
// Each chain starts with the k=1 term as a plain fmul, then
// fmadds k=0, k=2, k=3; the expression below keeps that
// order so FMA contraction rounds the same way (whether the
// original source was written in this order or reassociated
// by fast-math is BELUM TERBUKTI).

#include "RQMatrixOp.h"

// Weak, matching the original W symbol (inline in the
// original header, RQMatrix.h:78).
__attribute__((weak)) RQMatrix& RQMatrixOpMulAssign(
    RQMatrix* self, const RQMatrix& other) {
    if (*self == RQMatrix_Identity) {
        for (int i = 0; i < 16; i++)
            self->arr[i] = other.arr[i];
    } else {
        float out[16];
        for (int col = 0; col < 4; col++) {
            const float* b = &other.arr[col * 4];
            for (int row = 0; row < 4; row++) {
                out[col * 4 + row] =
                    b[1] * self->arr[4 + row] +
                    b[0] * self->arr[row] +
                    b[2] * self->arr[8 + row] +
                    b[3] * self->arr[12 + row];
            }
        }
        for (int i = 0; i < 16; i++)
            self->arr[i] = out[i];
    }
    self->dirty = true;
    return *self;
}
