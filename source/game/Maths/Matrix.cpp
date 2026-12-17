#include "Matrix.h"

#include <cmath>
#include <cstring>

// Reimplemented from arm64 disassembly of the locked target build
// (SHA-256 in docs/TARGET.md), 0x536C7C..0x5382A8. PLT calls
// resolved via GOT relocations: sinf, cosf, atan2f, RwMatrixUpdate,
// RwMatrixDestroy. No globals are read or written except the Euler
// tables/epsilon in .rodata (0x754BE4..0x754BEF, transcribed below).
// Everything is TERAMATI (transcribed); quirks are kept as-is.

namespace {

// The 12 basis/translation floats, skipping pad/flags slots at
// 0x0C/0x1C/0x2C/0x3C — the exact copy every RW-facing function does.
void CopyFromRw(CMatrix& dst, const RwMatrixTag& src) {
    dst.xx = src.right.x; dst.yx = src.right.y; dst.zx = src.right.z;
    dst.xy = src.up.x;    dst.yy = src.up.y;    dst.zy = src.up.z;
    dst.xz = src.at.x;    dst.yz = src.at.y;    dst.zz = src.at.z;
    dst.tx = src.pos.x;   dst.ty = src.pos.y;   dst.tz = src.pos.z;
}

void CopyToRw(RwMatrixTag& dst, const CMatrix& src) {
    dst.right.x = src.xx; dst.right.y = src.yx; dst.right.z = src.zx;
    dst.up.x = src.xy;    dst.up.y = src.yy;    dst.up.z = src.zy;
    dst.at.x = src.xz;    dst.at.y = src.yz;    dst.at.z = src.zz;
    dst.pos.x = src.tx;   dst.pos.y = src.ty;   dst.pos.z = src.tz;
}

// 0x40-byte float block copy, pads included (copy ctor, operator=,
// CopyOnlyMatrix all move exactly these bytes).
void CopyBlock(CMatrix& dst, const void* src) {
    std::memcpy(&dst.xx, src, 0x40);
}

void DestroyOwned(CMatrix& m) {
    if (m.m_pRwMat && m.m_owner) RwMatrixDestroy(m.m_pRwMat);
}

void SetIdentity3x3(CMatrix& m) {
    m.xx = 1.0f; m.yx = 0.0f; m.zx = 0.0f;
    m.xy = 0.0f; m.yy = 1.0f; m.zy = 0.0f;
    m.xz = 0.0f; m.yz = 0.0f; m.zz = 1.0f;
}

}  // namespace

// 0x537194 (C1/C2). m_pRwMat/m_owner are NOT copied from the source.
CMatrix::CMatrix(const CMatrix& other) { CopyBlock(*this, &other.xx); }

// 0x53724C (C1/C2). Same, from the serialize block.
CMatrix::CMatrix(const CMatrixSerialize& other) {
    CopyBlock(*this, &other.xx);
}

// 0x53731C (C1/C2). No null check on matrix; pads untouched.
CMatrix::CMatrix(RwMatrixTag* matrix, bool owner)
    : m_pRwMat(matrix), m_owner(owner ? 1u : 0u) {
    CopyFromRw(*this, *matrix);
}

// 0x537438 (D1/D2). Owner flag is tested before the pointer.
CMatrix::~CMatrix() {
    if (m_owner && m_pRwMat) RwMatrixDestroy(m_pRwMat);
}

// 0x5371B0. Copies the 0x40 block, then pushes it into the attached
// RW matrix (if any) and calls RwMatrixUpdate. m_owner and the
// source's m_pRwMat are untouched.
CMatrix& CMatrix::operator=(const CMatrix& other) {
    CopyBlock(*this, &other.xx);
    if (m_pRwMat) {
        CopyToRw(*m_pRwMat, *this);
        RwMatrixUpdate(m_pRwMat);
    }
    return *this;
}

// 0x537268. Identical to operator=(CMatrix) but from serialize block.
CMatrix& CMatrix::operator=(const CMatrixSerialize& other) {
    CopyBlock(*this, &other.xx);
    if (m_pRwMat) {
        CopyToRw(*m_pRwMat, *this);
        RwMatrixUpdate(m_pRwMat);
    }
    return *this;
}

// 0x53738C. Destroys the previously owned RW matrix, adopts the new
// one and pulls its values in. No null check on the new matrix.
void CMatrix::Attach(RwMatrixTag* matrix, bool owner) {
    DestroyOwned(*this);
    m_pRwMat = matrix;
    m_owner = owner ? 1u : 0u;
    CopyFromRw(*this, *matrix);
}

// 0x5374B8. Like Attach, but pushes this matrix out to RW instead
// of pulling, and tolerates a null new matrix (just detaches).
void CMatrix::AttachRW(RwMatrixTag* matrix, bool owner) {
    DestroyOwned(*this);
    m_pRwMat = matrix;
    m_owner = owner ? 1u : 0u;
    if (!matrix) return;
    CopyToRw(*matrix, *this);
    RwMatrixUpdate(matrix);
}

// 0x5375F0. Quirk: m_owner is left set after detaching.
void CMatrix::Detach() {
    DestroyOwned(*this);
    m_pRwMat = nullptr;
}

// 0x537450. Pull from attached RW matrix; crashes if none attached
// (original dereferences m_pRwMat unchecked — kept).
void CMatrix::Update() { CopyFromRw(*this, *m_pRwMat); }

// 0x53757C. Push to attached RW matrix, if any.
void CMatrix::UpdateRW() const {
    if (!m_pRwMat) return;
    CopyToRw(*m_pRwMat, *this);
    RwMatrixUpdate(m_pRwMat);
}

// 0x537624. Pull from the given RW matrix (does not attach it).
void CMatrix::UpdateMatrix(RwMatrixTag* matrix) {
    CopyFromRw(*this, *matrix);
}

// 0x537688. Push to the given RW matrix + RwMatrixUpdate.
void CMatrix::UpdateRwMatrix(RwMatrixTag* matrix) const {
    CopyToRw(*matrix, *this);
    RwMatrixUpdate(matrix);
}

// 0x538248. Same push as UpdateRwMatrix, returns the RW matrix.
RwMatrixTag* CMatrix::CopyToRwMatrix(RwMatrixTag* matrix) const {
    CopyToRw(*matrix, *this);
    RwMatrixUpdate(matrix);
    return matrix;
}

// 0x5376F0. 0x40 block only; m_pRwMat/m_owner untouched, no RW push.
void CMatrix::CopyOnlyMatrix(const CMatrix& other) {
    CopyBlock(*this, &other.xx);
}

// 0x537714. Element-wise add of the 12 floats; pads untouched, and
// no push to the attached RW matrix (unlike operator=).
CMatrix& CMatrix::operator+=(const CMatrix& o) {
    xx += o.xx; yx += o.yx; zx += o.zx;
    xy += o.xy; yy += o.yy; zy += o.zy;
    xz += o.xz; yz += o.yz; zz += o.zz;
    tx += o.tx; ty += o.ty; tz += o.tz;
    return *this;
}

// 0x5377C8.
void CMatrix::SetUnity() {
    SetIdentity3x3(*this);
    tx = ty = tz = 0.0f;
}

// 0x5377F4.
void CMatrix::ResetOrientation() { SetIdentity3x3(*this); }

// 0x537818.
void CMatrix::SetScale(float scale) { SetScale(scale, scale, scale); }

// 0x537840.
void CMatrix::SetScale(float x, float y, float z) {
    xx = x;    yx = 0.0f; zx = 0.0f;
    xy = 0.0f; yy = y;    zy = 0.0f;
    xz = 0.0f; yz = 0.0f; zz = z;
    tx = ty = tz = 0.0f;
}

// 0x537868.
void CMatrix::SetTranslate(float x, float y, float z) {
    SetIdentity3x3(*this);
    tx = x; ty = y; tz = z;
}

// 0x537894.
void CMatrix::SetTranslateOnly(float x, float y, float z) {
    tx = x; ty = y; tz = z;
}

// 0x5378A0. Note the sign pattern: yy=zz=cos, zy=sin, yz=-sin.
void CMatrix::SetRotateXOnly(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    xx = 1.0f; yx = 0.0f; zx = 0.0f;
    xy = 0.0f; yy = c;    zy = s;
    xz = 0.0f; yz = -s;   zz = c;
}

// 0x5378F8. xx=zz=cos, xz=sin, zx=-sin.
void CMatrix::SetRotateYOnly(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    xx = c;    yx = 0.0f; zx = -s;
    xy = 0.0f; yy = 1.0f; zy = 0.0f;
    xz = s;    yz = 0.0f; zz = c;
}

// 0x537958. xx=yy=cos, yx=sin, xy=-sin.
void CMatrix::SetRotateZOnly(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    xx = c;    yx = s;    zx = 0.0f;
    xy = -s;   yy = c;    zy = 0.0f;
    xz = 0.0f; yz = 0.0f; zz = 1.0f;
}

// 0x5379B0 / 0x537A10 / 0x537A78: the Only variants plus t := 0
// (inlined that way in the original, transcribed as calls).
void CMatrix::SetRotateX(float angle) {
    SetRotateXOnly(angle);
    tx = ty = tz = 0.0f;
}
void CMatrix::SetRotateY(float angle) {
    SetRotateYOnly(angle);
    tx = ty = tz = 0.0f;
}
void CMatrix::SetRotateZ(float angle) {
    SetRotateZOnly(angle);
    tx = ty = tz = 0.0f;
}

// 0x537AD8.
void CMatrix::SetRotate(float x, float y, float z) {
    const float cx = std::cos(x), sx = std::sin(x);
    const float cy = std::cos(y), sy = std::sin(y);
    const float cz = std::cos(z), sz = std::sin(z);
    xx = cy * cz - sy * sx * sz; // sign fixed by device A/B 2026-12-17
    yx = sy * sx * cz + cy * sz;
    zx = -cx * sy;
    xy = -cx * sz;
    yy = cx * cz;
    zy = sx;
    xz = cy * sx * sz + sy * cz;
    yz = sy * sz - cy * sx * cz; // sign from disassembly 0x537B7C fnmsub
    zz = cx * cy;
    tx = ty = tz = 0.0f;
}

// 0x537BB0. Identical formulas to CQuaternion::Get(RwMatrixTag*)
// (inlined in the original); translation untouched.
void CMatrix::SetRotate(const CQuaternion& quat) {
    RwMatrixTag rw{};
    quat.Get(&rw);
    xx = rw.right.x; yx = rw.right.y; zx = rw.right.z;
    xy = rw.up.x;    yy = rw.up.y;    zy = rw.up.z;
    xz = rw.at.x;    yz = rw.at.y;    zz = rw.at.z;
}

// 0x537C38. Device A/B 2026-12-17 disproved the earlier "RotateX(0)
// is not identity" transcription: signs below match the original.
void CMatrix::RotateX(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    const float pairs[4][2] = {{yx, zx}, {yy, zy}, {yz, zz}, {ty, tz}};
    float out[4][2];
    for (int i = 0; i < 4; ++i) {
        out[i][0] = c * pairs[i][0] - s * pairs[i][1]; // sign fixed by device A/B
        out[i][1] = s * pairs[i][0] + c * pairs[i][1];
    }
    yx = out[0][0]; zx = out[0][1];
    yy = out[1][0]; zy = out[1][1];
    yz = out[2][0]; zz = out[2][1];
    ty = out[3][0]; tz = out[3][1];
}

// 0x537CD0. (x,z) pairs: x' = sin*z + cos*x, z' = sin*x - cos*z.
void CMatrix::RotateY(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    const float pairs[4][2] = {{xx, zx}, {xy, zy}, {xz, zz}, {tx, tz}};
    float out[4][2];
    for (int i = 0; i < 4; ++i) {
        out[i][0] = s * pairs[i][1] + c * pairs[i][0];
        out[i][1] = c * pairs[i][1] - s * pairs[i][0]; // sign fixed by device A/B
    }
    xx = out[0][0]; zx = out[0][1];
    xy = out[1][0]; zy = out[1][1];
    xz = out[2][0]; zz = out[2][1];
    tx = out[3][0]; tz = out[3][1];
}

// 0x537D88. (x,y) pairs: x' = sin*y - cos*x, y' = sin*x + cos*y.
void CMatrix::RotateZ(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    const float pairs[4][2] = {{xx, yx}, {xy, yy}, {xz, yz}, {tx, ty}};
    float out[4][2];
    for (int i = 0; i < 4; ++i) {
        out[i][0] = c * pairs[i][0] - s * pairs[i][1]; // sign fixed by device A/B
        out[i][1] = s * pairs[i][0] + c * pairs[i][1];
    }
    xx = out[0][0]; yx = out[0][1];
    xy = out[1][0]; yy = out[1][1];
    xz = out[2][0]; yz = out[2][1];
    tx = out[3][0]; ty = out[3][1];
}

// 0x537E20. Applies a coefficient matrix to each column (including
// translation). The coefficient rows are exactly the SetRotate(x,y,z)
// basis rows (TERAMATI 0x537E98..0x537F38: r01=-cx*sz, r12=sy*sz-cy*sx*cz,
// r20=-cx*sy, r21=sx); Rotate(0,0,0) is identity.
void CMatrix::Rotate(float x, float y, float z) {
    const float cx = std::cos(x), sx = std::sin(x);
    const float cy = std::cos(y), sy = std::sin(y);
    const float cz = std::cos(z), sz = std::sin(z);
    // Row coefficients, in the original's arithmetic grouping.
    const float r00 = cy * cz - sy * sx * sz;
    const float r01 = -cx * sz;
    const float r02 = cy * sx * sz + sy * cz;
    const float r10 = sy * sx * cz + cy * sz;
    const float r11 = cx * cz;
    const float r12 = sy * sz - cy * sx * cz;
    const float r20 = -cx * sy;
    const float r21 = sx;
    const float r22 = cx * cy;
    const float cols[4][3] = {{xx, yx, zx}, {xy, yy, zy},
                              {xz, yz, zz}, {tx, ty, tz}};
    float out[4][3];
    for (int i = 0; i < 4; ++i) {
        out[i][0] = r00 * cols[i][0] + r01 * cols[i][1] + r02 * cols[i][2];
        out[i][1] = r10 * cols[i][0] + r11 * cols[i][1] + r12 * cols[i][2];
        out[i][2] = r20 * cols[i][0] + r21 * cols[i][1] + r22 * cols[i][2];
    }
    xx = out[0][0]; yx = out[0][1]; zx = out[0][2];
    xy = out[1][0]; yy = out[1][1]; zy = out[1][2];
    xz = out[2][0]; yz = out[2][1]; zz = out[2][2];
    tx = out[3][0]; ty = out[3][1]; tz = out[3][2];
}

// 0x537FA8. at := normalize(cross(right, up)); right :=
// normalize(cross(up, at)); up := cross(at, right) (not normalised).
// Cross orders TERAMATI 0x537FBC..0x53804C (fnmsub signs); the earlier
// reversed orders only flipped the at column in the output.
// No zero-length guard: 1/sqrt(0) propagates as in the original.
void CMatrix::Reorthogonalise() {
    float ax = yx * zy - zx * yy;
    float ay = zx * xy - xx * zy;
    float az = xx * yy - yx * xy;
    const float invA = 1.0f / std::sqrt(ax * ax + ay * ay + az * az);
    ax *= invA; ay *= invA; az *= invA;

    float rx = yy * az - zy * ay;
    float ry = zy * ax - xy * az;
    float rz = xy * ay - yy * ax;
    const float invR = 1.0f / std::sqrt(rx * rx + ry * ry + rz * rz);
    rx *= invR; ry *= invR; rz *= invR;

    const float ux = ay * rz - az * ry;
    const float uy = az * rx - ax * rz;
    const float uz = ax * ry - ay * rx;

    xx = rx; yx = ry; zx = rz;
    xy = ux; yy = uy; zy = uz;
    xz = ax; yz = ay; zz = az;
}

// 0x538060. Despite the name, the argument becomes the at column
// (xz,yz,zz); right := cross(up_old, arg), up := cross(arg, right).
// Cross orders TERAMATI 0x538070..0x5380A0; the earlier reversed
// orders only flipped the right column in the output.
// Nothing is normalised.
void CMatrix::ForceUpVector(CVector up) {
    const float rx = up.z * yy - up.y * zy;
    const float ry = up.x * zy - up.z * xy;
    const float rz = up.y * xy - up.x * yy;
    const float ux = up.y * rz - up.z * ry;
    const float uy = up.z * rx - up.x * rz;
    const float uz = up.x * ry - up.y * rx;
    xx = rx; yx = ry; zx = rz;
    xy = ux; yy = uy; zy = uz;
    xz = up.x; yz = up.y; zz = up.z;
}

// 0x5380B4. Empty in the original (single ret).
void CMatrix::CheckIntegrity() {}

// --- EulerAng.cpp -------------------------------------------------
// Shoemake-style Euler conversion. Tables from .rodata 0x754BE8:
// next = {0,1,2,0} and the same shifted by one at 0x754BED.
// Epsilon at 0x754BE4: float bits 0x36000000 = 2^-19.

namespace {
const int kNext[5] = {0, 1, 2, 0, 1};  // indexed up to i+parity+1 = 4
constexpr float kEpsilon = 1.9073486328125e-06f;  // 2^-19
}  // namespace

// 0x536C7C.
void CMatrix::ConvertToEulerAngles(float& a, float& b, float& c,
                                   int order) {
    // Local 3x3, m[row][col] with rows = basis columns of *this.
    const float m[3][3] = {{xx, yx, zx}, {xy, yy, zy}, {xz, yz, zz}};
    const int i = kNext[(order >> 3) & 3];
    const int parity = (order >> 2) & 1;
    const int j = kNext[i + (parity ^ 1) + 1];
    const int k = kNext[i + parity + 1];

    if (!(order & 2)) {  // no axis repeat
        const float cy = std::sqrt(m[k][i] * m[k][i] + m[i][i] * m[i][i]);
        if (cy > kEpsilon) {
            a = std::atan2(m[j][k], m[j][j]);
            b = std::atan2(-m[j][i], cy);
            c = std::atan2(m[k][i], m[i][i]);
        } else {
            a = std::atan2(-m[k][j], m[k][k]);
            b = std::atan2(-m[j][i], cy);
            c = 0.0f;
        }
    } else {  // axis repeat
        const float sy = std::sqrt(m[i][j] * m[i][j] + m[i][k] * m[i][k]);
        if (sy > kEpsilon) {
            a = std::atan2(m[i][k], m[i][j]);
            b = std::atan2(sy, m[i][i]);
            c = std::atan2(m[k][i], -m[j][i]);
        } else {
            a = std::atan2(-m[k][j], m[k][k]);
            b = std::atan2(sy, m[i][i]);
            c = 0.0f;
        }
    }
    if (parity) {
        a = -a; b = -b; c = -c;
    }
    if (order & 1) {
        const float tmp = a;
        a = c;
        c = tmp;
    }
}

// 0x536EE8. Writes only the 3x3; translation/pads untouched.
void CMatrix::ConvertFromEulerAngles(float a, float b, float c,
                                     int order) {
    const int i = kNext[(order >> 3) & 3];
    const int parity = (order >> 2) & 1;
    const int j = kNext[i + parity + 1];
    const int k = kNext[i + (parity ^ 1) + 1];

    float ang1 = (order & 1) ? c : a;
    float ang2 = b;
    float ang3 = (order & 1) ? a : c;
    if (parity) {
        ang1 = -ang1; ang2 = -ang2; ang3 = -ang3;
    }
    const float ci = std::cos(ang1), si = std::sin(ang1);
    const float cj = std::cos(ang2), sj = std::sin(ang2);
    const float ck = std::cos(ang3), sk = std::sin(ang3);
    const float cc = ci * ck, cs = ci * sk;
    const float sc = si * ck, ss = si * sk;

    // Entry signs TERAMATI 0x536FC8..0x537084 (fnmsub/fnmadd/fmsub);
    // they differ from canonical Shoemake in m[i][j], m[j][k] (no
    // repeat) and m[j][j], m[j][k], m[k][k] (repeat) — kept as-is.
    float m[3][3];
    if (!(order & 2)) {  // no axis repeat
        m[i][i] = cj * ck;
        m[i][j] = sj * sc - cs;
        m[i][k] = sj * cc + ss;
        m[j][i] = cj * sk;
        m[j][j] = sj * ss + cc;
        m[j][k] = sj * cs - sc;
        m[k][i] = -sj;
        m[k][j] = cj * si;
        m[k][k] = cj * ci;
    } else {  // axis repeat
        m[i][i] = cj;
        m[i][j] = si * sj;
        m[i][k] = ci * sj;
        m[j][i] = sj * sk;
        m[j][j] = cc - ss * cj;
        m[j][k] = -(sc + cs * cj);
        m[k][i] = -ck * sj;
        m[k][j] = cj * sc + cs;
        m[k][k] = cj * cc - ss;
    }
    xx = m[0][0]; yx = m[0][1]; zx = m[0][2];
    xy = m[1][0]; yy = m[1][1]; zy = m[1][2];
    xz = m[2][0]; yz = m[2][1]; zz = m[2][2];
}
