// RwMatrix.cpp — see RwMatrix.h. Bodies from the arm64
// disassembly of RWMBR/SDK/src/plcore/bamatrix.cpp in the
// locked target (0x27DBA0..0x27F2C0). Status: reversed,
// NOT verified.

#include "RwMatrix.h"

#include <cmath>
#include <cstring>

// File-static forward declarations (moved from RwMatrix.h;
// definitions below in this TU).
static void MatrixMultiply(RwMatrixTag* dst,
                           const RwMatrixTag* src1,
                           const RwMatrixTag* src2); // 0x27DBD4
static void MatrixInvertGeneric(RwMatrixTag* dst,
                                const RwMatrixTag* src); // 0x27E8FC

// --- externals (not yet reversed; exact original mangling) ---
extern "C" void* RwEngineInstance; // 0x89A358

struct RwError { // baerr.h, size 0x08
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);

float _rwInvSqrt(float value);                  // 0x281EF4
float RwV3dLength(const RwV3d* vector);         // 0x282104
int32 _rwerror(int32 code, ...);                // 0x27D308
void RwErrorSet(RwError* error);                // 0x27D274
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList); // 0x27F4A8
void RwFreeListDestroy(RwFreeList* freeList);          // 0x27F4AC

// --- module state (TERAMATI addresses/initial values) ---
namespace {
struct RwModuleInfo { // split into .0/.1 in the binary
    int32 globalsOffset; // 0x89A870
    int32 numInstances;  // 0x89A874
};
struct MatrixGlobals { // at RwEngineInstance + globalsOffset
    RwFreeList* matrixFreeList;     // 0x00
    int32 optimizations;            // 0x08
    int32 pad0C;                    // 0x0C
    RwMatrixMultFn multFn;          // 0x10
    RwMatrixTolerance tolerances;   // 0x18
};
VALIDATE_SIZE(MatrixGlobals, 0x28);
VALIDATE_OFFSET(MatrixGlobals, optimizations, 0x8);
VALIDATE_OFFSET(MatrixGlobals, multFn, 0x10);
VALIDATE_OFFSET(MatrixGlobals, tolerances, 0x18);
} // namespace
static RwModuleInfo matrixModule;
alignas(8) static unsigned char _rwMatrixFreeList[0x38];
static int32 _rwMatrixFreeListBlockSize = 256;
static int32 _rwMatrixFreeListPreallocBlocks = 1;
static const RwMatrixTolerance defaultTolerances = {0.01f, 0.01f,
                                                    0.01f};

static char* Engine() {
    return static_cast<char*>(RwEngineInstance);
}
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(Engine() + offset);
}
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);
static MatrixGlobals* ModuleGlobals() {
    return reinterpret_cast<MatrixGlobals*>(
        Engine() + matrixModule.globalsOffset);
}

static RwMatrixTag* InvalidCombineType() {
    RwError error;
    error.pluginID = 0;
    error.errorCode =
        _rwerror(static_cast<int32>(0x80000003u),
                 "Invalid combination type");
    RwErrorSet(&error);
    return nullptr;
}

// Identity 3x3 + zero pos; flags/pads handled by callers
// (TERAMATI pad quirks differ per caller, see RwMatrix.h).
static void SetIdentity(RwMatrixTag* matrix) {
    matrix->right = {1.0f, 0.0f, 0.0f};
    matrix->up = {0.0f, 1.0f, 0.0f};
    matrix->at = {0.0f, 0.0f, 1.0f};
    matrix->pos = {0.0f, 0.0f, 0.0f};
}

// 0x27DBA0
RwBool _rwMatrixSetMultFn(RwMatrixMultFn multFn) {
    ModuleGlobals()->multFn = multFn ? multFn : &MatrixMultiply;
    return 1;
}

// 0x27DBD4
static void MatrixMultiply(RwMatrixTag* dst,
                           const RwMatrixTag* src1,
                           const RwMatrixTag* src2) {
    dst->right.x = src1->right.y * src2->up.x +
                   src1->right.x * src2->right.x +
                   src1->right.z * src2->at.x;
    dst->right.y = src1->right.y * src2->up.y +
                   src1->right.x * src2->right.y +
                   src1->right.z * src2->at.y;
    dst->right.z = src1->right.y * src2->up.z +
                   src1->right.x * src2->right.z +
                   src1->right.z * src2->at.z;
    dst->up.x = src1->up.y * src2->up.x +
                src1->up.x * src2->right.x +
                src1->up.z * src2->at.x;
    dst->up.y = src1->up.y * src2->up.y +
                src1->up.x * src2->right.y +
                src1->up.z * src2->at.y;
    dst->up.z = src1->up.y * src2->up.z +
                src1->up.x * src2->right.z +
                src1->up.z * src2->at.z;
    dst->at.x = src1->at.y * src2->up.x +
                src1->at.x * src2->right.x +
                src1->at.z * src2->at.x;
    dst->at.y = src1->at.y * src2->up.y +
                src1->at.x * src2->right.y +
                src1->at.z * src2->at.y;
    dst->at.z = src1->at.y * src2->up.z +
                src1->at.x * src2->right.z +
                src1->at.z * src2->at.z;
    dst->pos.x = src1->pos.y * src2->up.x +
                 src1->pos.x * src2->right.x +
                 src1->pos.z * src2->at.x + src2->pos.x;
    dst->pos.y = src1->pos.y * src2->up.y +
                 src1->pos.x * src2->right.y +
                 src1->pos.z * src2->at.y + src2->pos.y;
    dst->pos.z = src1->pos.y * src2->up.z +
                 src1->pos.x * src2->right.z +
                 src1->pos.z * src2->at.z + src2->pos.z;
}

// 0x27DDA0
RwBool _rwMatrixSetOptimizations(int32 optimizations) {
    ModuleGlobals()->optimizations = optimizations;
    return 1;
}

// 0x27DDC8
float _rwMatrixDeterminant(const RwMatrixTag* matrix) {
    const float c00 = matrix->up.y * matrix->at.z -
                      matrix->up.z * matrix->at.y;
    const float c01 = matrix->up.z * matrix->at.x -
                      matrix->up.x * matrix->at.z;
    const float c02 = matrix->up.x * matrix->at.y -
                      matrix->up.y * matrix->at.x;
    return matrix->right.x * c00 + matrix->right.y * c01 +
           matrix->right.z * c02;
}

static float Dot(const RwV3d& a, const RwV3d& b) {
    return a.y * b.y + a.x * b.x + a.z * b.z;
}

// 0x27DE08
float _rwMatrixOrthogonalError(const RwMatrixTag* matrix) {
    const float rightUp = Dot(matrix->right, matrix->up);
    const float rightAt = Dot(matrix->right, matrix->at);
    const float upAt = Dot(matrix->up, matrix->at);
    return rightUp * rightUp +
           (upAt * upAt + rightAt * rightAt);
}

// 0x27DE54
float _rwMatrixNormalError(const RwMatrixTag* matrix) {
    const float right = Dot(matrix->right, matrix->right) - 1.0f;
    const float up = Dot(matrix->up, matrix->up) - 1.0f;
    const float at = Dot(matrix->at, matrix->at) - 1.0f;
    return right * right + (at * at + up * up);
}

// 0x27DEB0
float _rwMatrixIdentityError(const RwMatrixTag* matrix) {
    const float rx = matrix->right.x - 1.0f;
    const float uy = matrix->up.y - 1.0f;
    const float az = matrix->at.z - 1.0f;
    float error = rx * rx + matrix->right.y * matrix->right.y +
                  matrix->right.z * matrix->right.z;
    error += matrix->up.x * matrix->up.x + uy * uy +
             matrix->up.z * matrix->up.z;
    error += matrix->at.x * matrix->at.x +
             matrix->at.y * matrix->at.y + az * az;
    error += matrix->pos.x * matrix->pos.x +
             matrix->pos.y * matrix->pos.y +
             matrix->pos.z * matrix->pos.z;
    return error;
}

// 0x27DF20
void* _rwMatrixClose(void* instance, int32 /*offset*/,
                     int32 /*size*/) {
    if (ModuleGlobals()->matrixFreeList) {
        RwFreeListDestroy(ModuleGlobals()->matrixFreeList);
        ModuleGlobals()->matrixFreeList = nullptr;
    }
    matrixModule.numInstances--;
    return instance;
}

// 0x27DF88
void RwMatrixSetFreeListCreateParams(int32 blockSize,
                                     int32 numBlocksToPrealloc) {
    _rwMatrixFreeListBlockSize = blockSize;
    _rwMatrixFreeListPreallocBlocks = numBlocksToPrealloc;
}

// 0x27DF9C
void* _rwMatrixOpen(void* instance, int32 offset, int32 /*size*/) {
    matrixModule.globalsOffset = offset;
    ModuleGlobals()->matrixFreeList =
        RwFreeListCreateAndPreallocateSpace(
            0x40, _rwMatrixFreeListBlockSize, 4,
            _rwMatrixFreeListPreallocBlocks,
            reinterpret_cast<RwFreeList*>(_rwMatrixFreeList));
    if (!ModuleGlobals()->matrixFreeList)
        return nullptr;
    ModuleGlobals()->optimizations = 0x20000;
    ModuleGlobals()->multFn = &MatrixMultiply;
    ModuleGlobals()->tolerances = defaultTolerances;
    matrixModule.numInstances++;
    return instance;
}

// 0x27E064
RwBool RwEngineSetMatrixTolerances(
    const RwMatrixTolerance* tolerances) {
    ModuleGlobals()->tolerances = *tolerances;
    return 1;
}

// 0x27E094
RwBool RwEngineGetMatrixTolerances(
    RwMatrixTolerance* tolerances) {
    *tolerances = ModuleGlobals()->tolerances;
    return 1;
}

// 0x27E0C8
RwMatrixTag* RwMatrixOptimize(
    RwMatrixTag* matrix, const RwMatrixTolerance* tolerances) {
    if (!tolerances)
        tolerances = &ModuleGlobals()->tolerances;
    const float normalError = _rwMatrixNormalError(matrix);
    const float orthogonalError =
        _rwMatrixOrthogonalError(matrix);
    bool identity = false;
    if (tolerances->normal >= normalError &&
        tolerances->orthogonal >= orthogonalError)
        identity = tolerances->identity >=
                   _rwMatrixIdentityError(matrix);
    uint32 flags = matrix->flags;
    flags = tolerances->normal >= normalError
                ? flags | 0x1u
                : flags & ~0x1u;
    flags = tolerances->orthogonal >= orthogonalError
                ? flags | 0x2u
                : flags & ~0x2u;
    flags = identity ? flags | 0x20000u : flags & ~0x20000u;
    matrix->flags = flags;
    return matrix;
}

// 0x27E218
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    matrix->flags &= ~0x20003u;
    return matrix;
}

// 0x27E230
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* dst,
                              const RwMatrixTag* src1,
                              const RwMatrixTag* src2) {
    const uint32 flags = src1->flags & src2->flags;
    ModuleGlobals()->multFn(dst, src1, src2);
    dst->flags = flags;
    return dst;
}

static RwV3d Cross(const RwV3d& a, const RwV3d& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}
static float Normalize(RwV3d& vector) {
    const float invLength = _rwInvSqrt(Dot(vector, vector));
    vector.x *= invLength;
    vector.y *= invLength;
    vector.z *= invLength;
    return invLength;
}

// 0x27E280
RwMatrixTag* RwMatrixOrthoNormalize(RwMatrixTag* matrixOut,
                                    const RwMatrixTag* matrixIn) {
    RwV3d right = matrixIn->right;
    RwV3d up = matrixIn->up;
    RwV3d at = matrixIn->at;
    const RwV3d pos = matrixIn->pos;
    const float invRight = Normalize(right);
    const float invUp = Normalize(up);
    const float invAt = Normalize(at);

    RwV3d* a;
    RwV3d* b;
    RwV3d* c;
    if (invRight <= 0.0f) {
        a = &up;
        b = &at;
        c = &right;
    } else if (invUp <= 0.0f) {
        a = &at;
        b = &right;
        c = &up;
    } else if (invAt <= 0.0f) {
        a = &right;
        b = &up;
        c = &at;
    } else {
        // Keep the pair with the smallest |dot| as a/b and
        // rebuild c from their cross product (TERAMATI order).
        const float upAt = std::fabs(Dot(up, at));
        const float rightAt = std::fabs(Dot(right, at));
        const float rightUp = std::fabs(Dot(right, up));
        if (upAt >= rightAt) {
            if (rightAt < rightUp) {
                a = &at;
                b = &right;
                c = &up;
            } else {
                a = &right;
                b = &up;
                c = &at;
            }
        } else if (upAt < rightUp) {
            a = &up;
            b = &at;
            c = &right;
        } else {
            a = &right;
            b = &up;
            c = &at;
        }
    }
    *c = Cross(*a, *b);
    Normalize(*c);
    *b = Cross(*c, *a);
    Normalize(*b);

    matrixOut->right = right;
    matrixOut->up = up;
    matrixOut->at = at;
    matrixOut->pos = pos;
    matrixOut->flags = (matrixOut->flags & ~0x20003u) | 0x3u;
    return matrixOut;
}

// 0x27E574
RwMatrixTag* RwMatrixRotateOneMinusCosineSine(
    RwMatrixTag* matrix, const RwV3d* axis,
    float oneMinusCosine, float sine, RwOpCombineType combineOp) {
    const float ax = axis->x, ay = axis->y, az = axis->z;
    // Zero-init: whole struct is memcpy'd out; original pads read
    // 0 in A/B (rtslerp_matrix), uninitialised here leaked stack.
    RwMatrixTag rotation{};
    rotation.right = {
        1.0f - (1.0f - ax * ax) * oneMinusCosine,
        ax * ay * oneMinusCosine + az * sine,
        ax * az * oneMinusCosine - ay * sine};
    rotation.up = {ax * ay * oneMinusCosine - az * sine,
                   1.0f - (1.0f - ay * ay) * oneMinusCosine,
                   ay * az * oneMinusCosine + ax * sine};
    rotation.at = {ax * az * oneMinusCosine + ay * sine,
                   ay * az * oneMinusCosine - ax * sine,
                   1.0f - (1.0f - az * az) * oneMinusCosine};
    rotation.flags = 0x3;
    rotation.pos = {0.0f, 0.0f, 0.0f};

    switch (combineOp) {
    case rwCOMBINEREPLACE:
        std::memcpy(matrix, &rotation, sizeof(*matrix));
        return matrix;
    case rwCOMBINEPRECONCAT:
    case rwCOMBINEPOSTCONCAT: {
        RwMatrixTag result{}; // pads: see rotation above
        const uint32 flags = matrix->flags & 0x3u;
        if (combineOp == rwCOMBINEPRECONCAT)
            ModuleGlobals()->multFn(&result, &rotation, matrix);
        else
            ModuleGlobals()->multFn(&result, matrix, &rotation);
        result.flags = flags;
        std::memcpy(matrix, &result, sizeof(*matrix));
        return matrix;
    }
    default:
        return InvalidCombineType();
    }
}

// 0x27E710
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix,
                            const RwV3d* axis, float angle,
                            RwOpCombineType combineOp) {
    const float radians = angle * 0.01745329238474369f;
    RwV3d normalized = *axis;
    Normalize(normalized);
    const float sine = std::sin(radians);
    const float oneMinusCosine = 1.0f - std::cos(radians);
    RwMatrixRotateOneMinusCosineSine(matrix, &normalized,
                                     oneMinusCosine, sine,
                                     combineOp);
    return matrix; // even when the combine failed (TERAMATI)
}

// 0x27E8FC
static void MatrixInvertGeneric(RwMatrixTag* dst,
                                const RwMatrixTag* src) {
    // Adjugate rows, written before the rest of src is read
    // (out == in corrupts, TERAMATI).
    dst->right.x = src->up.y * src->at.z - src->up.z * src->at.y;
    dst->right.y = src->right.z * src->at.y -
                   src->right.y * src->at.z;
    dst->right.z = src->right.y * src->up.z -
                   src->right.z * src->up.y;
    const float determinant = src->right.x * dst->right.x +
                              src->up.x * dst->right.y +
                              src->at.x * dst->right.z;
    uint32 determinantBits;
    std::memcpy(&determinantBits, &determinant, sizeof(float));
    const float invDeterminant =
        determinantBits != 0 ? 1.0f / determinant : 1.0f;

    dst->right.x *= invDeterminant;
    dst->right.y *= invDeterminant;
    dst->right.z *= invDeterminant;
    dst->up.x = -invDeterminant *
                (src->up.x * src->at.z - src->up.z * src->at.x);
    dst->up.y = invDeterminant *
                (src->right.x * src->at.z -
                 src->right.z * src->at.x);
    dst->up.z = -invDeterminant *
                (src->right.x * src->up.z -
                 src->right.z * src->up.x);
    dst->at.x = invDeterminant *
                (src->up.x * src->at.y - src->up.y * src->at.x);
    dst->at.y = -invDeterminant *
                (src->right.x * src->at.y -
                 src->right.y * src->at.x);
    dst->at.z = invDeterminant *
                (src->right.x * src->up.y -
                 src->right.y * src->up.x);
    dst->pos.x = -(src->pos.x * dst->right.x +
                   src->pos.y * dst->up.x +
                   src->pos.z * dst->at.x);
    dst->pos.y = -(src->pos.x * dst->right.y +
                   src->pos.y * dst->up.y +
                   src->pos.z * dst->at.y);
    dst->pos.z = -(src->pos.x * dst->right.z +
                   src->pos.y * dst->up.z +
                   src->pos.z * dst->at.z);
    dst->flags = 0;
}

// 0x27E7C8
RwMatrixTag* RwMatrixInvert(RwMatrixTag* matrixOut,
                            const RwMatrixTag* matrixIn) {
    if ((matrixIn->flags & ModuleGlobals()->optimizations) &
        0x20000u) {
        std::memcpy(matrixOut, matrixIn, sizeof(*matrixOut));
    } else if ((~matrixIn->flags & 0x3u) == 0) {
        matrixOut->right = {matrixIn->right.x, matrixIn->up.x,
                            matrixIn->at.x};
        matrixOut->up = {matrixIn->right.y, matrixIn->up.y,
                         matrixIn->at.y};
        matrixOut->at = {matrixIn->right.z, matrixIn->up.z,
                         matrixIn->at.z};
        matrixOut->pos = {-Dot(matrixIn->pos, matrixIn->right),
                          -Dot(matrixIn->pos, matrixIn->up),
                          -Dot(matrixIn->pos, matrixIn->at)};
        matrixOut->flags = 0x3;
    } else {
        MatrixInvertGeneric(matrixOut, matrixIn);
    }
    return matrixOut;
}

// 0x27EA9C
RwMatrixTag* RwMatrixScale(RwMatrixTag* matrix,
                           const RwV3d* scale,
                           RwOpCombineType combineOp) {
    switch (combineOp) {
    case rwCOMBINEREPLACE:
        SetIdentity(matrix);
        matrix->right.x = scale->x;
        matrix->up.y = scale->y;
        matrix->at.z = scale->z;
        matrix->flags |= 0x20003u;
        // pad1/pad2/pad3 untouched (TERAMATI: the stp at 0x0C/0x08
        // writes flags+up.x / right.z+flags, never pad1 at 0x1C)
        break;
    case rwCOMBINEPRECONCAT:
        matrix->right.x *= scale->x;
        matrix->right.y *= scale->x;
        matrix->right.z *= scale->x;
        matrix->up.x *= scale->y;
        matrix->up.y *= scale->y;
        matrix->up.z *= scale->y;
        matrix->at.x *= scale->z;
        matrix->at.y *= scale->z;
        matrix->at.z *= scale->z;
        break;
    case rwCOMBINEPOSTCONCAT:
        matrix->right.x *= scale->x;
        matrix->right.y *= scale->y;
        matrix->right.z *= scale->z;
        matrix->up.x *= scale->x;
        matrix->up.y *= scale->y;
        matrix->up.z *= scale->z;
        matrix->at.x *= scale->x;
        matrix->at.y *= scale->y;
        matrix->at.z *= scale->z;
        matrix->pos.x *= scale->x;
        matrix->pos.y *= scale->y;
        matrix->pos.z *= scale->z;
        break;
    default:
        return InvalidCombineType();
    }
    matrix->flags &= ~0x20003u;
    return matrix;
}

// 0x27EC8C
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix,
                               const RwV3d* translation,
                               RwOpCombineType combineOp) {
    switch (combineOp) {
    case rwCOMBINEREPLACE:
        SetIdentity(matrix);
        matrix->pos = *translation;
        matrix->flags |= 0x20003u;
        // pad1/pad2/pad3 untouched (TERAMATI: the stp at 0x0C/0x08
        // writes flags+up.x / right.z+flags, never pad1 at 0x1C)
        break;
    case rwCOMBINEPRECONCAT:
        matrix->pos.x += translation->y * matrix->up.x +
                         translation->x * matrix->right.x +
                         translation->z * matrix->at.x;
        matrix->pos.y += translation->y * matrix->up.y +
                         translation->x * matrix->right.y +
                         translation->z * matrix->at.y;
        matrix->pos.z += translation->y * matrix->up.z +
                         translation->x * matrix->right.z +
                         translation->z * matrix->at.z;
        break;
    case rwCOMBINEPOSTCONCAT:
        matrix->pos.x += translation->x;
        matrix->pos.y += translation->y;
        matrix->pos.z += translation->z;
        break;
    default:
        return InvalidCombineType();
    }
    matrix->flags &= ~0x20000u;
    return matrix;
}

// 0x27EDE0
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combineOp) {
    switch (combineOp) {
    case rwCOMBINEREPLACE:
        std::memcpy(matrix, transform, sizeof(*matrix));
        return matrix;
    case rwCOMBINEPRECONCAT:
    case rwCOMBINEPOSTCONCAT: {
        RwMatrixTag result{}; // pads: see rotation above
        const uint32 flags = matrix->flags & transform->flags;
        if (combineOp == rwCOMBINEPRECONCAT)
            ModuleGlobals()->multFn(&result, transform, matrix);
        else
            ModuleGlobals()->multFn(&result, matrix, transform);
        result.flags = flags;
        std::memcpy(matrix, &result, sizeof(*matrix));
        return matrix;
    }
    default:
        return InvalidCombineType();
    }
}

// 0x27EF00
RwMatrixTag* RwMatrixQueryRotate(const RwMatrixTag* matrix,
                                 RwV3d* axis, float* angle,
                                 RwV3d* centre) {
    RwV3d axisVector = {matrix->up.z - matrix->at.y,
                        matrix->at.x - matrix->right.z,
                        matrix->right.y - matrix->up.x};
    const float length = RwV3dLength(&axisVector);
    if (length > 0.0f) {
        const float invLength = 1.0f / length;
        axis->x = invLength * axisVector.x;
        axis->y = invLength * axisVector.y;
        axis->z = invLength * axisVector.z;
    } else {
        *axis = {0.0f, 0.0f, 0.0f};
    }
    const float traceMinusOne = matrix->right.x + matrix->up.y +
                                matrix->at.z - 1.0f;
    *angle = std::atan2(length, traceMinusOne) *
             57.2957763671875f;

    if (traceMinusOne <= 0.0f && length <= 0.01f) {
        // Near 180 degrees: rebuild the axis from the largest
        // diagonal entry (TERAMATI branch order).
        RwV3d rebuilt;
        if (matrix->right.x > matrix->up.y &&
            matrix->right.x > matrix->at.z) {
            rebuilt = {2.0f * (1.0f + matrix->right.x),
                       matrix->right.y + matrix->up.x,
                       matrix->right.z + matrix->at.x};
        } else if (matrix->up.y > matrix->at.z) {
            rebuilt = {matrix->up.x + matrix->right.y,
                       2.0f * (1.0f + matrix->up.y),
                       matrix->up.z + matrix->at.y};
        } else {
            rebuilt = {matrix->at.x + matrix->right.z,
                       matrix->at.y + matrix->up.z,
                       2.0f * (1.0f + matrix->at.z)};
        }
        const float invLength = _rwInvSqrt(Dot(rebuilt, rebuilt));
        axis->x = rebuilt.x * invLength;
        axis->y = rebuilt.y * invLength;
        axis->z = rebuilt.z * invLength;
    }

    RwMatrixTag identityMinus;
    SetIdentity(&identityMinus);
    identityMinus.right.x -= matrix->right.x;
    identityMinus.right.y -= matrix->right.y;
    identityMinus.right.z -= matrix->right.z;
    identityMinus.up.x -= matrix->up.x;
    identityMinus.up.y -= matrix->up.y;
    identityMinus.up.z -= matrix->up.z;
    identityMinus.at.x -= matrix->at.x;
    identityMinus.at.y -= matrix->at.y;
    identityMinus.at.z -= matrix->at.z;
    identityMinus.flags = 0x1;
    RwMatrixTag inverse;
    inverse.flags = 0x1;
    MatrixInvertGeneric(&inverse, &identityMinus);
    *centre = inverse.pos;
    centre->x += inverse.right.x * matrix->pos.x +
                 inverse.up.x * matrix->pos.y +
                 inverse.at.x * matrix->pos.z;
    centre->y += inverse.right.y * matrix->pos.x +
                 inverse.up.y * matrix->pos.y +
                 inverse.at.y * matrix->pos.z;
    centre->z += inverse.right.z * matrix->pos.x +
                 inverse.up.z * matrix->pos.y +
                 inverse.at.z * matrix->pos.z;
    return const_cast<RwMatrixTag*>(matrix);
}

// 0x27F220
RwBool RwMatrixDestroy(RwMatrixTag* matrix) {
    EngineFn<FreeListFreeFn>(0x270)(ModuleGlobals()->matrixFreeList,
                                    matrix);
    return 1;
}

// 0x27F260
RwMatrixTag* RwMatrixCreate() {
    RwMatrixTag* matrix = static_cast<RwMatrixTag*>(
        EngineFn<FreeListAllocFn>(0x268)(
            ModuleGlobals()->matrixFreeList));
    if (matrix) {
        SetIdentity(matrix);
        matrix->flags = 0x20003;
    }
    return matrix;
}
