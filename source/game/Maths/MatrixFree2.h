#pragma once

#include "Matrix.h" // CMatrix (canonical layout/VALIDATEs)

// MatrixFree2 — the 2 remaining ledger free operators of
// original Maths/Matrix.h (DWARF decl Maths/Matrix.cpp:889 /
// :910), reimplemented in MatrixFree2.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - Physical.h / Interior.cpp / Occluder.cpp / Bike.cpp /
//   Bmx.cpp / Plane.h / PedIK.cpp declare operator* locally
//   and Record.cpp declares operator+ locally; they can
//   include this header instead. Existing test stubs for
//   these operators (test_occluder, test_physical,
//   test_interior, test_vehicle_recording) collide if this
//   TU is linked there — note test_vehicle_recording's stub
//   adds all 16 floats incl. pads, which the original does
//   NOT (see .cpp).

CMatrix operator*(const CMatrix& a, const CMatrix& b); // 0x5382B0
CMatrix operator+(const CMatrix& a, const CMatrix& b); // 0x5383C8
