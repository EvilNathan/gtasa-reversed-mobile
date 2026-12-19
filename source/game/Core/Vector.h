#pragma once

#include "../../core/Types.h"

class CMatrix;

// CVector — first reversed class (Core/Math).
//
// Layout from DWARF in the target build: three floats, 12 bytes.
// Only four CVector symbols exist in libGTASA.so (the rest is inlined
// in the original too); Normalise/NormaliseAndMag are reimplemented in
// Vector.cpp from the arm64 disassembly at 0x5390C8 / 0x539114.
// Status: reversed, NOT yet verified on device (see ledger).
class CVector {
public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr CVector() = default;
    constexpr CVector(float x_, float y_, float z_)
        : x(x_), y(y_), z(z_) {}

    // Original semantics, including the zero-length quirk: when the
    // squared magnitude is <= 0, x is set to 1.0f and y/z are left
    // untouched (disassembly 0x539108 / 0x539158).
    void Normalise();
    float NormaliseAndMag();

    // Maths/Vector.cpp: *this = matrix * vec (with translation),
    // resp. 3x3 only. Disassembly 0x538F80 / 0x538FFC; vec is read
    // per component, so aliasing *this with vec is NOT safe in the
    // original (x is stored before y/z are computed from vec).
    void FromMultiply(const CMatrix& matrix, const CVector& vec);
    void FromMultiply3X3(const CMatrix& matrix, const CVector& vec);
};

VALIDATE_SIZE(CVector, 0xC);
VALIDATE_OFFSET(CVector, x, 0x0);
VALIDATE_OFFSET(CVector, y, 0x4);
VALIDATE_OFFSET(CVector, z, 0x8);
