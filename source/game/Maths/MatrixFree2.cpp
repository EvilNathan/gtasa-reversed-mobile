#include "MatrixFree2.h"

// Reversed from libGTASA.so arm64 (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device.
//
// Shared quirks (TERAMATI, both operators): the result's
// m_pRwMat = nullptr and m_owner = 0 are written FIRST, before
// any input read; only the 12 basis/translation floats are
// computed — pad1..pad4 of the inputs are never read and of
// the result never written (uninitialised in the original;
// ours are 0 from CMatrix's default member initialisers, cf.
// Invert in Maths.cpp), and the inputs' m_pRwMat/m_owner are
// ignored entirely.

// 0x5382B0 (280 bytes). Composition: (a * b) applied to a
// vector equals a applied after b, i.e. result basis columns
// are a's rows dotted with b's columns and result translation
// is a.tx/ty/tz plus a's 3x3 times b's translation. Term order
// below is the disassembly's fmadd order (middle term first:
// a.xy*b.yx + a.xx*b.xx + a.xz*b.zx), kept for float rounding.
CMatrix operator*(const CMatrix& a, const CMatrix& b) {
    CMatrix r;
    r.m_pRwMat = nullptr;
    r.m_owner = 0;
    r.xx = a.xy * b.yx + a.xx * b.xx + a.xz * b.zx;
    r.yx = a.yy * b.yx + a.yx * b.xx + a.yz * b.zx;
    r.zx = a.zy * b.yx + a.zx * b.xx + a.zz * b.zx;
    r.xy = a.xy * b.yy + a.xx * b.xy + a.xz * b.zy;
    r.yy = a.yy * b.yy + a.yx * b.xy + a.yz * b.zy;
    r.zy = a.zy * b.yy + a.zx * b.xy + a.zz * b.zy;
    r.xz = a.xy * b.yz + a.xx * b.xz + a.xz * b.zz;
    r.yz = a.yy * b.yz + a.yx * b.xz + a.yz * b.zz;
    r.zz = a.zy * b.yz + a.zx * b.xz + a.zz * b.zz;
    r.tx = a.tx + (a.xy * b.ty + a.xx * b.tx + a.xz * b.tz);
    r.ty = a.ty + (a.yy * b.ty + a.yx * b.tx + a.yz * b.tz);
    r.tz = a.tz + (a.zy * b.ty + a.zx * b.tx + a.zz * b.tz);
    return r;
}

// 0x5383C8 (204 bytes). Element-wise sum of the 12 floats
// (unlike operator+= it does not modify either input, and
// unlike a 0x40-byte block add the pads are not summed).
CMatrix operator+(const CMatrix& a, const CMatrix& b) {
    CMatrix r;
    r.m_pRwMat = nullptr;
    r.m_owner = 0;
    r.xx = a.xx + b.xx; r.yx = a.yx + b.yx; r.zx = a.zx + b.zx;
    r.xy = a.xy + b.xy; r.yy = a.yy + b.yy; r.zy = a.zy + b.zy;
    r.xz = a.xz + b.xz; r.yz = a.yz + b.yz; r.zz = a.zz + b.zz;
    r.tx = a.tx + b.tx; r.ty = a.ty + b.ty; r.tz = a.tz + b.tz;
    return r;
}
