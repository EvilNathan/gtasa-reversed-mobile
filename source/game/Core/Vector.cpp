#include "Vector.h"

#include <cmath>

// Reimplemented from arm64 disassembly of the locked target build:
//   CVector::Normalise       0x5390C8 (76 bytes)
//   CVector::NormaliseAndMag 0x539114 (84 bytes)
// The original computes magSq = y*y + x*x + z*z (fmadd order), compares
// against 0.0f, and on the <= 0 path stores 1.0f into x only.

void CVector::Normalise() {
    const float magSq = y * y + x * x + z * z;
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
    const float magSq = y * y + x * x + z * z;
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
