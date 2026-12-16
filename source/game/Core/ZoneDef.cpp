// CZoneDef definitions — reimplemented from the arm64 disassembly at
// 0x6F3D40..0x6F3F28 of the locked target build (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.

#include "ZoneDef.h"

namespace {

// Squared length in wrapping int32, exactly as the original mul/madd:
// Vec == (-32768, -32768) wraps to INT32_MIN (quirk, TERAMATI), which
// then makes IsPointWithin reject every point on that edge test.
float Len2(int16 a, int16 b) {
    const uint32 bits = static_cast<uint32>(static_cast<int32>(a)) *
                            static_cast<uint32>(static_cast<int32>(a)) +
                        static_cast<uint32>(static_cast<int32>(b)) *
                            static_cast<uint32>(static_cast<int32>(b));
    return static_cast<float>(static_cast<int32>(bits));
}

} // namespace

CVector CZoneDef::FindCenter() { // 0x6F3D40
    // Corner + Vec1/2 + Vec2/2; z is the int16 sum halved. All exact
    // in float (int16 inputs, 0.5 steps), so no rounding quirk.
    return CVector(CornerX + Vec1X * 0.5f + Vec2X * 0.5f,
                   CornerY + Vec1Y * 0.5f + Vec2Y * 0.5f,
                   (MinZ + MaxZ) * 0.5f);
}

void CZoneDef::FindBoundingBox(CVector* min, CVector* max) { // 0x6F3DB4
    // Integer arithmetic: each edge contributes only its negative part
    // to min and only its positive part to max (and/bic sign tricks).
    // Store order min.x, max.x, min.y, max.y, min.z, max.z (TERAMATI),
    // so min == max leaves the max values. No null check (quirk).
    // z is copied as-is: MinZ > MaxZ is NOT reordered (quirk).
    min->x = static_cast<float>(CornerX + (Vec1X < 0 ? Vec1X : 0) +
                                (Vec2X < 0 ? Vec2X : 0));
    max->x = static_cast<float>(CornerX + (Vec1X > 0 ? Vec1X : 0) +
                                (Vec2X > 0 ? Vec2X : 0));
    min->y = static_cast<float>(CornerY + (Vec1Y < 0 ? Vec1Y : 0) +
                                (Vec2Y < 0 ? Vec2Y : 0));
    max->y = static_cast<float>(CornerY + (Vec1Y > 0 ? Vec1Y : 0) +
                                (Vec2Y > 0 ? Vec2Y : 0));
    min->z = static_cast<float>(MinZ);
    max->z = static_cast<float>(MaxZ);
}

bool CZoneDef::IsPointWithin(CVector pos) { // 0x6F3E68
    // z bounds strict; NaN z fails (b.le/b.ge on unordered, TERAMATI).
    if (!(pos.z > MinZ) || !(pos.z < MaxZ))
        return false;
    const float dx = pos.x - CornerX;
    const float dy = pos.y - CornerY;
    // Fused dot (fmadd): dx*VecX + dy*VecY with single rounding.
    // Edge tests inclusive; NaN dot fails the >= 0 test (b.lt is true
    // for unordered, TERAMATI) — unlike a plain dot < 0 || dot > len2
    // formulation, which would let NaN through.
    const float dot1 = __builtin_fmaf(dx, Vec1X, dy * Vec1Y);
    if (!(dot1 >= 0.0f) || dot1 > Len2(Vec1X, Vec1Y))
        return false;
    const float dot2 = __builtin_fmaf(dx, Vec2X, dy * Vec2Y);
    if (!(dot2 >= 0.0f) || dot2 > Len2(Vec2X, Vec2Y))
        return false;
    return true;
}
