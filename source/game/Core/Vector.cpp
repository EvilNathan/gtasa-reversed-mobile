#include "Vector.h"

#include <cmath>

#include "../Maths/Matrix.h"

// Reimplemented from arm64 disassembly of the locked target build:
//   CVector::Normalise       0x5390C8 (76 bytes)
//   CVector::NormaliseAndMag 0x539114 (84 bytes)
// The original computes magSq = y*y + x*x + z*z (fmadd order), compares
// against 0.0f, and on the <= 0 path stores 1.0f into x only.

void CVector::Normalise() {
    const float magSq = std::fma(z, z, std::fma(x, x, y * y));
    if (magSq <= 0.0f) {
        x = 1.0f;
        return;
    }
    const float invMag = 1.0f / std::sqrt(magSq);
    x *= invMag;
    y *= invMag;
    z *= invMag;
}

float CVector::NormaliseAndMag() {
    const float magSq = std::fma(z, z, std::fma(x, x, y * y));
    if (magSq <= 0.0f) {
        x = 1.0f;
        return 1.0f;
    }
    const float invMag = 1.0f / std::sqrt(magSq);
    x *= invMag;
    y *= invMag;
    z *= invMag;
    return 1.0f / invMag;
}

// 0x538F80. x' = tx + xx*vx + xy*vy + xz*vz, etc. (fmadd order).
void CVector::FromMultiply(const CMatrix& m, const CVector& v) {
    x = m.tx + m.xx * v.x + m.xy * v.y + m.xz * v.z;
    y = m.ty + m.yx * v.x + m.yy * v.y + m.yz * v.z;
    z = m.tz + m.zx * v.x + m.zy * v.y + m.zz * v.z;
}

// 0x538FFC. Same without translation (xy*vy grouped first).
void CVector::FromMultiply3X3(const CMatrix& m, const CVector& v) {
    x = m.xy * v.y + m.xx * v.x + m.xz * v.z;
    y = m.yy * v.y + m.yx * v.x + m.yz * v.z;
    z = m.zy * v.y + m.zx * v.x + m.zz * v.z;
}
