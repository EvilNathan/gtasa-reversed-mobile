// RtQuatFree2.cpp — see RtQuatFree2.h. Bodies from the arm64
// disassembly of rtquat.cpp in the locked target. Status:
// reversed, NOT verified on device.

#include "RtQuatFree2.h"

// External (exact original mangling); table approximation,
// not libm (TERAMATI via PLT 0x2286F0 at all three sites).
float _rwSqrt(float value); // 0x282094

// 0x2B6948, rtquat.cpp:146. Store order TERAMATI: x, w, y, z.
RtQuat* QuatFromXDiagDomMatrix(RtQuat* quat,
                               const RwMatrixTag* matrix) {
    const float root = _rwSqrt(
        matrix->right.x - (matrix->up.y + matrix->at.z) + 1.0f);
    const float scale = 0.5f / root;
    quat->x = 0.5f * root;
    quat->w = scale * (matrix->up.z - matrix->at.y);
    quat->y = scale * (matrix->right.y + matrix->up.x);
    quat->z = scale * (matrix->right.z + matrix->at.x);
    return quat;
}

// 0x2B69D8, rtquat.cpp:189. Store order TERAMATI: z, w, x, y.
RtQuat* QuatFromZDiagDomMatrix(RtQuat* quat,
                               const RwMatrixTag* matrix) {
    const float root = _rwSqrt(
        matrix->at.z - (matrix->right.x + matrix->up.y) + 1.0f);
    const float scale = 0.5f / root;
    quat->z = 0.5f * root;
    quat->w = scale * (matrix->right.y - matrix->up.x);
    quat->x = scale * (matrix->at.x + matrix->right.z);
    quat->y = scale * (matrix->at.y + matrix->up.z);
    return quat;
}

// 0x2B6A68, rtquat.cpp:168. Store order TERAMATI: y, w, z, x.
RtQuat* QuatFromYDiagDomMatrix(RtQuat* quat,
                               const RwMatrixTag* matrix) {
    const float root = _rwSqrt(
        matrix->up.y - (matrix->at.z + matrix->right.x) + 1.0f);
    const float scale = 0.5f / root;
    quat->y = 0.5f * root;
    quat->w = scale * (matrix->at.x - matrix->right.z);
    quat->z = scale * (matrix->up.z + matrix->at.y);
    quat->x = scale * (matrix->up.x + matrix->right.y);
    return quat;
}
