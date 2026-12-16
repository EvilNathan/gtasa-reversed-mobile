// RtQuat.cpp — see RtQuat.h. Bodies from the arm64 disassembly
// of RWMBR/SDK/tool/quat/rtquat.cpp in the locked target
// (0x2B6854..0x2B7060). Status: reversed, NOT verified.

#include "RtQuat.h"

#include <cmath>

// --- externals (exact original mangling) ---
struct RwError { // baerr.h, size 0x08
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);

float _rwSqrt(float value);                    // 0x282094
float RwV3dNormalize(RwV3d* out, const RwV3d* in); // 0x281F68
int32 _rwerror(int32 code, ...);               // 0x27D308
void RwErrorSet(RwError* error);               // 0x27D274

namespace {

// _rwerror(0x80000016) + RwErrorSet({0, code}); the null
// argument report shared by Rotate / QueryRotate.
void ReportNullArg() {
    RwError error;
    error.pluginID = 0;
    error.errorCode =
        _rwerror(static_cast<int32>(0x80000016u));
    RwErrorSet(&error);
}

// Hamilton product a (x) b, w last (TERAMATI combine paths).
RtQuat Multiply(const RtQuat& a, const RtQuat& b) {
    RtQuat result;
    result.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
    result.y = a.w * b.y + a.y * b.w + a.z * b.x - a.x * b.z;
    result.z = a.w * b.z + a.z * b.w + a.x * b.y - a.y * b.x;
    result.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return result;
}

// 0x2B6948 (file-static in the target).
void QuatFromXDiagDomMatrix(RtQuat* quat,
                            const RwMatrixTag* matrix) {
    const float root = _rwSqrt(
        matrix->right.x - (matrix->up.y + matrix->at.z) + 1.0f);
    const float scale = 0.5f / root;
    quat->x = 0.5f * root;
    quat->w = scale * (matrix->up.z - matrix->at.y);
    quat->y = scale * (matrix->right.y + matrix->up.x);
    quat->z = scale * (matrix->right.z + matrix->at.x);
}

// 0x2B69D8 (file-static in the target).
void QuatFromZDiagDomMatrix(RtQuat* quat,
                            const RwMatrixTag* matrix) {
    const float root = _rwSqrt(
        matrix->at.z - (matrix->right.x + matrix->up.y) + 1.0f);
    const float scale = 0.5f / root;
    quat->z = 0.5f * root;
    quat->w = scale * (matrix->right.y - matrix->up.x);
    quat->x = scale * (matrix->at.x + matrix->right.z);
    quat->y = scale * (matrix->at.y + matrix->up.z);
}

// 0x2B6A68 (file-static in the target).
void QuatFromYDiagDomMatrix(RtQuat* quat,
                            const RwMatrixTag* matrix) {
    const float root = _rwSqrt(
        matrix->up.y - (matrix->at.z + matrix->right.x) + 1.0f);
    const float scale = 0.5f / root;
    quat->y = 0.5f * root;
    quat->w = scale * (matrix->at.x - matrix->right.z);
    quat->z = scale * (matrix->up.z + matrix->at.y);
    quat->x = scale * (matrix->up.x + matrix->right.y);
}

} // namespace

// 0x2B6854
RwBool RtQuatConvertFromMatrix(RtQuat* quat,
                               const RwMatrixTag* matrix) {
    const RwBool ok = (quat != nullptr && matrix != nullptr);
    if (!ok) {
        return ok;
    }
    const float trace =
        matrix->right.x + matrix->up.y + matrix->at.z;
    if (trace > 0.0f) {
        const float root = _rwSqrt(trace + 1.0f);
        const float scale = 0.5f / root;
        quat->w = 0.5f * root;
        quat->x = scale * (matrix->up.z - matrix->at.y);
        quat->y = scale * (matrix->at.x - matrix->right.z);
        quat->z = scale * (matrix->right.y - matrix->up.x);
    } else if (matrix->right.x > matrix->up.y &&
               matrix->right.x > matrix->at.z) {
        QuatFromXDiagDomMatrix(quat, matrix);
    } else if (matrix->up.y > matrix->at.z) {
        // Reached when m11 >= m00 (tie goes to Y, TERAMATI
        // csel order) or m22 >= m00 > m11; m11 > m22 then
        // separates Y from Z exactly as the original does.
        QuatFromYDiagDomMatrix(quat, matrix);
    } else {
        QuatFromZDiagDomMatrix(quat, matrix);
    }
    return ok;
}

// 0x2B6AF8
RtQuat* RtQuatRotate(RtQuat* quat, const RwV3d* axis, float angle,
                     RwOpCombineType combineOp) {
    if (quat == nullptr || axis == nullptr) {
        ReportNullArg();
        return nullptr;
    }
    if (combineOp != rwCOMBINEREPLACE &&
        combineOp != rwCOMBINEPRECONCAT &&
        combineOp != rwCOMBINEPOSTCONCAT) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(
            static_cast<int32>(0x80000003u),
            "Invalid combination type");
        RwErrorSet(&error);
        return nullptr;
    }
    const float half = angle * 0.008726646f; // pi/360, degrees
    const float sinHalf = sinf(half);
    RtQuat temp;
    temp.w = cosf(half);
    RwV3dNormalize(reinterpret_cast<RwV3d*>(&temp), axis);
    temp.x *= sinHalf;
    temp.y *= sinHalf;
    temp.z *= sinHalf;
    if (combineOp == rwCOMBINEREPLACE) {
        *quat = temp;
    } else if (combineOp == rwCOMBINEPRECONCAT) {
        *quat = Multiply(*quat, temp);
    } else {
        *quat = Multiply(temp, *quat);
    }
    return quat;
}

// 0x2B6D20
const RtQuat* RtQuatQueryRotate(const RtQuat* quat, RwV3d* axis,
                                float* angle) {
    if (quat == nullptr || axis == nullptr || angle == nullptr) {
        ReportNullArg();
        return nullptr;
    }
    const float sinHalf = _rwSqrt(quat->y * quat->y +
                                  quat->x * quat->x +
                                  quat->z * quat->z);
    const float invSinHalf = sinHalf > 0.0f ? 1.0f / sinHalf
                                            : 0.0f;
    float half = atan2f(sinHalf, quat->w);
    float scale = invSinHalf;
    if (half > 1.57079637f) { // pi/2
        scale = -invSinHalf;
        half = 3.14159274f - half; // pi - half
    }
    axis->x = scale * quat->x;
    axis->y = scale * quat->y;
    axis->z = scale * quat->z;
    *angle = half * 114.59155f; // 2*180/pi, degrees
    return quat;
}

// 0x2B6E3C
RwV3d* RtQuatTransformVectors(RwV3d* out, const RwV3d* in,
                              int32 count, const RtQuat* quat) {
    // Quat dereferenced before the count test (TERAMATI).
    const float x = quat->x;
    const float y = quat->y;
    const float z = quat->z;
    const float w = quat->w;
    const float coeff = w * w - (y * y + x * x + z * z);
    for (int32 i = 0; i < count; ++i) {
        const float vx = in[i].x;
        const float vy = in[i].y;
        const float vz = in[i].z;
        const float twoDot =
            2.0f * y * vy + 2.0f * x * vx + 2.0f * z * vz;
        out[i].x = 2.0f * w * (y * vz - z * vy) + twoDot * x;
        out[i].y = 2.0f * w * (z * vx - x * vz) + twoDot * y;
        out[i].z = 2.0f * w * (x * vy - y * vx) + twoDot * z;
        // Original re-reads `in` here, after the stores above:
        // out == in is corrupted by design (quirk, TERAMATI).
        out[i].x += coeff * in[i].x;
        out[i].y += coeff * in[i].y;
        out[i].z += coeff * in[i].z;
    }
    return out;
}

// 0x2B7044
float RtQuatModulus(RtQuat* quat) {
    return _rwSqrt(quat->y * quat->y + quat->x * quat->x +
                   quat->z * quat->z + quat->w * quat->w);
}
