#include "General.h"

#include <cmath>

// Reimplemented from arm64 disassembly of the locked target build
// (SHA-256 in docs/TARGET.md). PLT call resolved via GOT relocation:
// atanf. Constants read from .rodata (standard float bits):
//   0.0001f    0x7134D4  bits 0x38D1B717
//   pi/2       0x710A20  bits 0x3FC90FDB
//   -pi/2      0x73AB58  bits 0xBFC90FDB
//   3pi/2      0x7502A0  bits 0x4096CBE4
//   pi         0x70C190  bits 0x40490FDB
//   -pi        0x710AEC  bits 0xC0490FDB
//   2pi        0x710AF4  bits 0x40C90FDB
//   -2pi       0x710AF0  bits 0xC0C90FDB
//   pi/8       0x73AB5C  bits 0x3EC90FDB
//   rad->deg   0x713DC4  bits 0x42652EE0 (57.295776f)
//   180/-180   0x70C0DC / 0x710AF8, 360/-360 0x7338C8 / 0x741564
// No global state is read or written. Everything below is TERAMATI
// (transcribed, branch structure kept literal so float rounding
// matches); quirks are kept as-is.

namespace {
constexpr float kHalfPi = 1.5707964f;    // 0x3FC90FDB
constexpr float kPi = 3.1415927f;        // 0x40490FDB
constexpr float kTwoPi = 6.2831855f;     // 0x40C90FDB

// Quadrant body duplicated verbatim in the original at 0x4D6CE4,
// 0x4D6D7C and 0x4D6FD0 (only the inputs / tail differ). dy == 0 is
// replaced by 0.0001f before the divide, so a zero delta yields
// -pi, not 0 (quirk kept). Result in [-pi, pi].
float AngleBetweenDelta(float dx, float dy) {
    const float dySafe = (dy == 0.0f) ? 0.0001f : dy;
    const float a = std::atan(dx / dySafe);
    if (dx > 0.0f) {
        if (dySafe > 0.0f)
            return (kHalfPi - a) + kHalfPi;   // pi - a
        return kHalfPi - (a + kHalfPi);       // -a
    }
    if (dySafe > 0.0f)
        return -kHalfPi - (a + kHalfPi);      // -pi - a
    return (kHalfPi - a) + -kHalfPi;          // -a
}
}  // namespace

// 0x4D6CE4. Degrees.
float CGeneral::GetAngleBetweenPoints(float x1, float y1,
                                      float x2, float y2) {
    return AngleBetweenDelta(x2 - x1, y2 - y1) * 57.295776f;
}

// 0x4D6D7C. Radians; identical body without the degree multiply.
float CGeneral::GetRadianAngleBetweenPoints(float x1, float y1,
                                            float x2, float y2) {
    return AngleBetweenDelta(x2 - x1, y2 - y1);
}

// 0x4D6E08. Wraps into [-180, 180) by repeated +-360 (no clamp, so
// huge inputs loop; NaN passes through unchanged).
float CGeneral::LimitAngle(float angle) {
    while (angle >= 180.0f)
        angle += -360.0f;
    while (angle < -180.0f)
        angle += 360.0f;
    return angle;
}

// 0x4D6E54. Quirk (TERAMATI): input is first clamped to [-25, 25]
// (fmaxnm/fminnm, so NaN becomes -25 and then wraps up to ~0.13),
// then wrapped into [-pi, pi) by repeated -+2pi.
float CGeneral::LimitRadianAngle(float angle) {
    angle = std::fmax(angle, -25.0f);
    angle = std::fmin(angle, 25.0f);
    while (angle >= kPi)
        angle += -kTwoPi;
    while (angle < -kPi)
        angle += kTwoPi;
    return angle;
}

// 0x4D6EB0. atan2-style quadrant logic on atanf of the smaller /
// larger component ratio; result in [0, 2pi]. No lookup table.
// Quirks (TERAMATI): (0,0) returns 0, but (positive, 0) returns
// exactly 2pi, not 0.
float CGeneral::GetATanOfXY(float x, float y) {
    if (x == 0.0f && y == 0.0f)
        return 0.0f;
    constexpr float kThreeHalfPi = 4.712389f;  // 0x4096CBE4
    if (std::fabs(x) >= std::fabs(y)) {
        if (y > 0.0f) {
            if (x > 0.0f)
                return std::atan(y / x);
            return kPi - std::atan(y / -x);
        }
        if (x > 0.0f)
            return kTwoPi - std::atan(-y / x);
        return std::atan(y / x) + kPi;
    }
    if (y > 0.0f) {
        if (x > 0.0f)
            return kHalfPi - std::atan(x / y);
        return std::atan(-x / y) + kHalfPi;
    }
    if (x > 0.0f)
        return std::atan(x / -y) + kThreeHalfPi;
    return kThreeHalfPi - std::atan(x / y);
}

// 0x4D6FD0. 8-way node heading 0..7 (fcvtms = floor of
// angle/(2pi)*8 after a pi/8 offset). Input vector is negated
// first; (0,0) yields 4 via the dy==0 -> 0.0001f quirk above.
uint16 CGeneral::GetNodeHeadingFromVector(float x, float y) {
    constexpr float kPiOver8 = 0.3926991f;  // 0x3EC90FDB
    float angle = AngleBetweenDelta(0.0f - x, 0.0f - y);
    if (angle < 0.0f)
        angle += kTwoPi;
    angle = (kTwoPi - angle) + kPiOver8;
    if (!(angle < kTwoPi))
        angle += -kTwoPi;
    return static_cast<uint16>(std::floor(angle / kTwoPi * 8.0f));
}

// 0x4D70A8. disc = b*b - 4*a*c (fmadd); false when disc < 0 (NaN
// disc also returns false: original branches on b.ge). Roots are
// ((-b) - sqrt) * 0.5 / a into out1 and (sqrt - b) * 0.5 / a into
// out2; a == 0 divides by zero as in the original.
bool CGeneral::SolveQuadratic(float a, float b, float c,
                              float& out1, float& out2) {
    const float disc = b * b + (-4.0f * a) * c;
    if (!(disc >= 0.0f))
        return false;
    const float root = std::sqrt(disc);
    out2 = (root - b) * 0.5f / a;
    out1 = (-b - root) * 0.5f / a;
    return true;
}
