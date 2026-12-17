#include "Quaternion.h"

#include <cmath>

// Reimplemented from arm64 disassembly of the locked target build
// (SHA-256 in docs/TARGET.md). PLT calls resolved via GOT relocations:
// cosf/sinf/atan2f/acosf. Constants read from .rodata: pi/2 at
// 0x710A20, pi at 0x70C190, 2pi at 0x710AF4 (standard float bits).
// Everything below is TERAMATI (transcribed); quirks are kept as-is.

// 0x538680. Branch selection on trace, then x-, then y-dominant terms.
void CQuaternion::Set(const RwMatrixTag& m) {
    const float trace = m.right.x + m.up.y + m.at.z;
    if (trace >= 0.0f) {
        const float s = std::sqrt(trace + 1.0f);
        w = 0.5f * s;
        const float inv = 0.5f / s;
        x = inv * (m.up.z - m.at.y);
        y = inv * (m.at.x - m.right.z);
        z = inv * (m.right.y - m.up.x);
        return;
    }
    const float tx = m.right.x - m.up.y - m.at.z;
    if (tx >= 0.0f) {
        const float s = std::sqrt(tx + 1.0f);
        x = 0.5f * s;
        const float inv = 0.5f / s;
        y = inv * (m.up.x + m.right.y);
        z = inv * (m.at.x + m.right.z);
        w = inv * (m.up.z - m.at.y);
        return;
    }
    const float ty = m.up.y - m.right.x - m.at.z;
    if (ty >= 0.0f) {
        const float s = std::sqrt(ty + 1.0f);
        y = 0.5f * s;
        const float inv = 0.5f / s;
        w = inv * (m.at.x - m.right.z);
        // Quirk (TERAMATI 0x53880C fsub): up.x - right.y, where the
        // symmetric x/z-dominant branches add. A Get->Set roundtrip
        // through this branch does not recover x; kept as original.
        x = inv * (m.up.x - m.right.y);
        z = inv * (m.at.y + m.up.z);
        return;
    }
    const float s = std::sqrt(-m.right.x - m.up.y + m.at.z + 1.0f);
    z = 0.5f * s;
    const float inv = 0.5f / s;
    w = inv * (m.right.y - m.up.x);
    x = inv * (m.at.x + m.right.z);
    y = inv * (m.at.y + m.up.z);
}

// 0x538830. Euler angles (a, b, c); half-angle sin/cos products.
void CQuaternion::Set(float a, float b, float c) {
    const float ca = std::cos(a * 0.5f), sa = std::sin(a * 0.5f);
    const float cb = std::cos(b * 0.5f), sb = std::sin(b * 0.5f);
    const float cc = std::cos(c * 0.5f), sc = std::sin(c * 0.5f);
    x = sc * ca * cb - cc * sa * sb; // sign fixed by device A/B
    y = cc * cb * sa + sc * ca * sb;
    z = cc * ca * sb - sc * cb * sa; // fnmsub @0x5388D4, A/B y180
    w = cc * ca * cb + sc * sa * sb;
}

// 0x5388F8. Axis is not normalised (original assumes unit axis).
void CQuaternion::Set(RwV3d* axis, float angle) {
    const float s = std::sin(angle * 0.5f);
    x = axis->x * s;
    y = axis->y * s;
    z = axis->z * s;
    w = std::cos(angle * 0.5f);
}

// 0x538960. Writes right/up/at only; flags/pads/pos untouched.
void CQuaternion::Get(RwMatrixTag* m) const {
    const float xx = x * (x + x), xy = x * (y + y), xz = x * (z + z);
    const float yy = y * (y + y), yz = y * (z + z), zz = z * (z + z);
    const float xw = (x + x) * w, yw = (y + y) * w, zw = w * (z + z);
    m->right.x = 1.0f - (yy + zz);
    m->right.y = xy + zw;
    m->right.z = xz - yw;
    m->up.x = xy - zw;
    m->up.y = 1.0f - (xx + zz);
    m->up.z = yz + xw;
    m->at.x = xz + yw;
    m->at.y = yz - xw;
    m->at.z = 1.0f - (xx + yy);
}

// 0x5389E8. Euler angles out, each wrapped into [0, 2pi).
// *c is solved first, then *a, then *b (store order in disassembly).
void CQuaternion::Get(float* a, float* b, float* c) const {
    constexpr float kTwoPi = 6.2831855f;  // bits 0x40C90FDB
    const float rightX = 1.0f - (y * (y + y) + z * (z + z));
    const float rightY = x * (y + y) + w * (z + z);
    const float upX = x * (y + y) - w * (z + z);
    const float upY = 1.0f - (x * (x + x) + z * (z + z));
    const float upZ = y * (z + z) + (x + x) * w;
    const float atY = y * (z + z) - (x + x) * w;
    const float rightZ = x * (z + z) - (y + y) * w;

    float angleC = std::atan2(rightY, upY);
    if (angleC < 0.0f) angleC += kTwoPi;
    *c = angleC;
    // PLT order TERAMATI: sinf(angleC) first, then cosf(angleC).
    const float sinC = std::sin(angleC), cosC = std::cos(angleC);

    float angleA = std::atan2(-atY, rightY * sinC + upY * cosC);
    if (angleA < 0.0f) angleA += kTwoPi;
    *a = angleA;

    // Tail re-decoded instruction by instruction (TERAMATI
    // 0x5389E8): fnmul s2,upZ,sinC; fnmadd s0,rightZ,cosC,s2
    // with FNMADD = -(Sa + Sn*Sm), so the numerator is
    // upZ*sinC - rightZ*cosC (NOT rightZ*cosC + upZ*sinC as
    // the r5 reading had it; r6 b orig 5.79 vs rev 0.56).
    // Denominator fnmsub = rightX*cosC - upX*sinC.
    float angleB = std::atan2(upZ * sinC - rightZ * cosC,
                              rightX * cosC - upX * sinC);
    if (angleB < 0.0f) angleB += kTwoPi;
    *b = angleB;
}

// 0x538B14. Quirk (TERAMATI): angle = acosf(2*w), not 2*acosf(w),
// and the axis is divided by sinf(angle), not sinf(angle/2).
// Transcribed as-is; whether bug or convention is BELUM TERBUKTI.
void CQuaternion::Get(RwV3d* axis, float* angle) const {
    *angle = std::acos(w + w);
    const float inv = 1.0f / std::sin(*angle);
    axis->x = x * inv;
    axis->y = y * inv;
    axis->z = z * inv;
}

// 0x538B80. Original sign convention (see header): w term negated.
void CQuaternion::Multiply(const CQuaternion& a, const CQuaternion& b) {
    // Signs fixed by device A/B 2026-12-17 (was overall sign-flipped).
    // Store order TERAMATI @0x538B80: cross terms are stored first
    // and a/b fields re-read afterwards, so this==a (or b) aliasing
    // corrupts exactly like the original (A/B r2 Multiply alias).
    const float cx = a.y * b.z - a.z * b.y;
    x = cx;
    const float cy = a.z * b.x - b.z * a.x;
    y = cy;
    const float cz = a.x * b.y - b.x * a.y;
    z = cz;
    x = cx + (a.x * b.w + b.x * a.w);
    y = cy + (a.y * b.w + b.y * a.w);
    z = cz + (a.z * b.w + b.z * a.w);
    w = a.w * b.w - ((a.x * b.x + a.y * b.y) + a.z * b.z);
}

// 0x538C44. angle == 0 copies b (not a) — original behaviour.
void CQuaternion::Slerp(const CQuaternion& a, const CQuaternion& b,
                        float angle, float invSinAngle, float t) {
    if (angle == 0.0f) {
        *this = b;
        return;
    }
    constexpr float kHalfPi = 1.5707964f;  // bits 0x3FC90FDB
    constexpr float kPi = 3.1415927f;      // bits 0x40490FDB
    // fmsub @0x538CBC/0x538CD8: sinA = sin(angle - t*angle),
    // sinB = sin(t*angle), negated only in the flipped branch
    // (TERAMATI; A/B round 1 coeffA sign was inverted here).
    float sinA, sinB;
    if (angle > kHalfPi) {
        const float flipped = kPi - angle;
        sinA = std::sin(flipped - t * flipped);
        sinB = -std::sin(flipped * t);
    } else {
        sinA = std::sin(angle - t * angle);
        sinB = std::sin(angle * t);
    }
    const float coeffA = sinA * invSinAngle;
    const float coeffB = sinB * invSinAngle;
    x = coeffA * a.x + coeffB * b.x;
    y = coeffA * a.y + coeffB * b.y;
    z = coeffA * a.z + coeffB * b.z;
    w = coeffA * a.w + coeffB * b.w;
}

// 0x538D5C. Dot clamped above at 1 only (no -1 clamp — quirk kept).
void CQuaternion::Slerp(const CQuaternion& a, const CQuaternion& b, float t) {
    float dot = (a.x * b.x + a.y * b.y) + a.z * b.z + a.w * b.w;
    if (dot > 1.0f) dot = 1.0f;  // fminnm(dot, 1)
    const float angle = std::acos(dot);
    if (angle == 0.0f) {
        *this = b;
        return;
    }
    Slerp(a, b, angle, 1.0f / std::sin(angle), t);
}
