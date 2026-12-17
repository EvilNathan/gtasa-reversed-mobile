#pragma once

#include "RtQuat.h" // RtQuat / RwMatrixTag (canonical)

// RtQuatFree2 — the 3 file-static helpers of
// RWMBR/SDK/tool/quat/rtquat.cpp left in the ledger
// (0x2B6948..0x2B6AF8), reimplemented in RtQuatFree2.cpp from
// the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs arm64 copy before starting).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts are canonical in RtQuat.h (RtQuat 0x10 x/y/z/w,
// RwMatrixTag rows right/up/at at 0x00/0x10/0x20); not
// duplicated here. VALIDATE_* for them live in RtQuat.h.
//
// Behaviour (TERAMATI): each helper assumes its diagonal is
// dominant, computes root = _rwSqrt(diag - (other two diag
// summed first) + 1.0f), stores 0.5f*root in the dominant
// component, scale = 0.5f/root, then w and the remaining two
// components from the off-diagonal differences/sums (exact
// order in the .cpp). No null checks. DWARF return type is
// RtQuat* and x0 is reset to quat before ret (TERAMATI) —
// RtQuat.cpp's anonymous-namespace copies spell void and
// mangle _ZN12_GLOBAL__N_1..., so they do not match the
// ledger _ZL... names; integration: delete those copies and
// call these (asm label keeps the _ZL mangling with global
// binding, same pattern as FileLoaderFree).
//
// BELUM TERBUKTI: original parameter names (quat/matrix
// INFERENSI from RtQuatConvertFromMatrix).

RtQuat* QuatFromXDiagDomMatrix(RtQuat* quat,
                               const RwMatrixTag* matrix)
    asm("_ZL22QuatFromXDiagDomMatrixP6RtQuatPK11RwMatrixTag"); // 0x2B6948, rtquat.cpp:146
RtQuat* QuatFromZDiagDomMatrix(RtQuat* quat,
                               const RwMatrixTag* matrix)
    asm("_ZL22QuatFromZDiagDomMatrixP6RtQuatPK11RwMatrixTag"); // 0x2B69D8, rtquat.cpp:189
RtQuat* QuatFromYDiagDomMatrix(RtQuat* quat,
                               const RwMatrixTag* matrix)
    asm("_ZL22QuatFromYDiagDomMatrixP6RtQuatPK11RwMatrixTag"); // 0x2B6A68, rtquat.cpp:168
