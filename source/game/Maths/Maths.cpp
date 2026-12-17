// Maths batch: the remaining Maths/ ledger rows, reimplemented from
// the arm64 disassembly of the locked target (see docs/TARGET.md).
// Status: reversed, NOT yet verified on device.
#include "Maths.h"

#include <cmath>
#include <cstring>

// Original: .bss 0xC318CC, 256 floats, zero until InitMathsTables.
float CMaths::ms_SinTable[256];

// 0x537104. TERAMATI: fills ms_SinTable[i] = sinf(i * step) for
// i in 0..255, step float bits 0x3CC90FDB (= 2*pi/256, dup'd into
// both NEON lanes; pairs (0,1), (2,3), ... from the int pair at
// .rodata 0x754BF8, odd element's sinf called first — order is
// unobservable, sinf is pure). INFERENSI: source was
// sinf(i * (2 * PI / 256)) or equivalent; the exact constant bits
// are what is reproduced here.
void CMaths::InitMathsTables() {
    constexpr float step = 0.02454369328916073f;  // bits 0x3CC90FDB
    for (int i = 0; i < 256; ++i)
        ms_SinTable[i] = std::sin(static_cast<float>(i) * step);
}

// 0x537304. Copies the first 0x40 bytes verbatim (basis, pads and
// translation; two q-register pairs), zeroes m_pRwMat, and — quirk,
// TERAMATI — does NOT touch m_owner at 0x44: whatever it held stays.
CMatrixSerialize& CMatrixSerialize::operator=(const CMatrix& other) {
    std::memcpy(this, &other, 0x40);
    m_pRwMat = 0;
    return *this;
}

// Shared body of both Invert overloads: transpose the 3x3 and set
// t' = -(M^T * t). This is the rigid-body inverse only when the 3x3
// is orthonormal; no determinant/scale handling (TERAMATI).
static void InvertInto(const CMatrix& m, CMatrix& out) {
    out.xx = m.xx; out.yx = m.xy; out.zx = m.xz;
    out.xy = m.yx; out.yy = m.yy; out.zy = m.yz;
    out.xz = m.zx; out.yz = m.zy; out.zz = m.zz;
    // FMA chain in the original's order (fmadd tx, fmadd ty,
    // fnmadd tz -- TERAMATI 0x5380E8..0x538120); plain
    // mul/add rounds 1 ULP off (r8 camera derived @0xA94).
    out.tx = -std::fma(m.tz, m.zx,
                       std::fma(m.ty, m.yx, m.tx * m.xx));
    out.ty = -std::fma(m.tz, m.zy,
                       std::fma(m.ty, m.yy, m.tx * m.xy));
    out.tz = -std::fma(m.tz, m.zz,
                       std::fma(m.ty, m.yz, m.tx * m.xz));
}

// 0x5380B8. Result m_pRwMat = nullptr, m_owner = 0 (TERAMATI).
// Quirk: the original never writes pad1..pad4 of the result (they
// are uninitialised); ours are 0 from the default ctor.
CMatrix Invert(const CMatrix& matrix) {
    CMatrix inv;
    InvertInto(matrix, inv);
    inv.m_pRwMat = nullptr;
    inv.m_owner = 0;
    return inv;
}

// 0x538150. Quirk: out's pads, m_pRwMat and m_owner are left
// untouched, and aliasing out with matrix is unsafe in the original
// (out translation is zeroed/overwritten before all reads finish);
// the same holds here.
CMatrix& Invert(const CMatrix& matrix, CMatrix& out) {
    InvertInto(matrix, out);
    return out;
}

// 0x538EC4. Standard right-handed cross product, x computed as
// a.y*b.z - a.z*b.y etc. (fnmsub = product - stored product).
CVector CrossProduct(const CVector& a, const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y,
                   a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}

// 0x538EF0. Row-wise M * v (no translation), summed as
// (xy*vy + xx*vx) + xz*vz per component in the original.
CVector Multiply3x3(const CMatrix& matrix, const CVector& vec) {
    return CVector(matrix.xx * vec.x + matrix.xy * vec.y + matrix.xz * vec.z,
                   matrix.yx * vec.x + matrix.yy * vec.y + matrix.yz * vec.z,
                   matrix.zx * vec.x + matrix.zy * vec.y + matrix.zz * vec.z);
}

// 0x538F38. Row-vector v^T * M: result.x uses the xx/yx/zx column.
CVector Multiply3x3(const CVector& vec, const CMatrix& matrix) {
    return CVector(matrix.xx * vec.x + matrix.yx * vec.y + matrix.zx * vec.z,
                   matrix.xy * vec.x + matrix.yy * vec.y + matrix.zy * vec.z,
                   matrix.xz * vec.x + matrix.yz * vec.y + matrix.zz * vec.z);
}

// 0x53906C. Multiply3x3(matrix, vec) with translation added last.
CVector operator*(const CMatrix& matrix, const CVector& vec) {
    CVector result = Multiply3x3(matrix, vec);
    result.x += matrix.tx;
    result.y += matrix.ty;
    result.z += matrix.tz;
    return result;
}

// Normalise with the original's exact form: 1/sqrtf(y*y + x*x + z*z)
// (fmadd chain order TERAMATI in DecompressIntoFullMatrix), no
// zero-length guard — zero input gives inf/NaN, unlike
// CVector::Normalise. Quirk preserved.
static CVector NormaliseRaw(const CVector& v) {
    const float inv = 1.0f / std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
    return CVector(v.x * inv, v.y * inv, v.z * inv);
}

// 0x538494. Right/up columns = int8 / 127.0f (constant at 0x70C0D0),
// at = normalise(cross(right, up)), then right is rebuilt as
// normalise(cross(up, at)) and up as cross(at, right) (not
// renormalised — it is already unit if the others are). The
// original also calls CrossProduct(right, up) and stores it before
// recomputing the same value inline; net effect identical.
// out's pads, m_pRwMat and m_owner are untouched (TERAMATI).
void CCompressedMatrixNotAligned::DecompressIntoFullMatrix(CMatrix& out) {
    out.xx = Matrix_xx / 127.0f;
    out.yx = Matrix_yx / 127.0f;
    out.zx = Matrix_zx / 127.0f;
    out.xy = Matrix_xy / 127.0f;
    out.yy = Matrix_yy / 127.0f;
    out.zy = Matrix_zy / 127.0f;

    const CVector right(out.xx, out.yx, out.zx);
    const CVector up(out.xy, out.yy, out.zy);
    const CVector at = NormaliseRaw(CrossProduct(right, up));
    const CVector newRight = NormaliseRaw(CrossProduct(up, at));
    const CVector newUp = CrossProduct(at, newRight);

    out.xx = newRight.x; out.yx = newRight.y; out.zx = newRight.z;
    out.xy = newUp.x;    out.yy = newUp.y;    out.zy = newUp.z;
    out.xz = at.x;       out.yz = at.y;       out.zz = at.z;
    out.tx = CoorX;
    out.ty = CoorY;
    out.tz = CoorZ;
}

// 0x5385FC. int8 = trunc(component * 127.0f), low byte stored
// (fcvtzs + strb): no clamping, so |component| > 1 wraps, and the
// at column + pads are dropped entirely. Position copied verbatim.
void CCompressedMatrixNotAligned::CompressFromFullMatrix(CMatrix& matrix) {
    Matrix_xx = static_cast<int8>(static_cast<int32>(matrix.xx * 127.0f));
    Matrix_yx = static_cast<int8>(static_cast<int32>(matrix.yx * 127.0f));
    Matrix_zx = static_cast<int8>(static_cast<int32>(matrix.zx * 127.0f));
    Matrix_xy = static_cast<int8>(static_cast<int32>(matrix.xy * 127.0f));
    Matrix_yy = static_cast<int8>(static_cast<int32>(matrix.yy * 127.0f));
    Matrix_zy = static_cast<int8>(static_cast<int32>(matrix.zy * 127.0f));
    CoorX = matrix.tx;
    CoorY = matrix.ty;
    CoorZ = matrix.tz;
}
