// RwVector.cpp — see RwVector.h. Bodies from the arm64
// disassembly of RWMBR/SDK/src/plcore/bavector.cpp in the
// locked target (0x28196C..0x2826E4). Status: reversed,
// NOT verified.

#include "RwVector.h"

#include <cmath>
#include <cstring>

// --- externals (not yet reversed; exact original mangling) ---
extern "C" void* RwEngineInstance; // 0x89A358

struct RwError { // baerr.h, size 0x08 (completed here; the
                 // canonical copy is in RwTexture.h)
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);
VALIDATE_OFFSET(RwError, errorCode, 0x4);

int32 _rwerror(int32 code, ...);   // 0x27D308
void RwErrorSet(RwError* error);   // 0x27D274

// --- module state (TERAMATI addresses/layout) ---
namespace {
struct RwModuleInfo { // split into .0/.1 in the binary
    int32 globalsOffset; // 0x89A970
    int32 numInstances;  // 0x89A974
};
struct VectorGlobals { // at RwEngineInstance + globalsOffset
    uint32* sqrtTable;    // 0x00
    uint32* invSqrtTable; // 0x08
    RwV3dMultFn multPointFn;     // 0x10
    RwV3dMultsFn multPointsFn;   // 0x18
    RwV3dMultFn multVectorFn;    // 0x20
    RwV3dMultsFn multVectorsFn;  // 0x28
};
VALIDATE_SIZE(VectorGlobals, 0x30);
VALIDATE_OFFSET(VectorGlobals, invSqrtTable, 0x8);
VALIDATE_OFFSET(VectorGlobals, multPointFn, 0x10);
VALIDATE_OFFSET(VectorGlobals, multPointsFn, 0x18);
VALIDATE_OFFSET(VectorGlobals, multVectorFn, 0x20);
VALIDATE_OFFSET(VectorGlobals, multVectorsFn, 0x28);
} // namespace
static RwModuleInfo vectorModule;

static char* Engine() {
    return static_cast<char*>(RwEngineInstance);
}
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(Engine() + offset);
}
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* mem);
static VectorGlobals* ModuleGlobals() {
    return reinterpret_cast<VectorGlobals*>(
        Engine() + vectorModule.globalsOffset);
}

// File-static defaults (mangled _ZL..., TERAMATI).
static RwV3d* VectorMultPoint(RwV3d* out, const RwV3d* in,
                              const RwMatrixTag* matrix);
static RwV3d* VectorMultPoints(RwV3d* out, const RwV3d* in,
                               int32 count,
                               const RwMatrixTag* matrix);
static RwV3d* VectorMultVector(RwV3d* out, const RwV3d* in,
                               const RwMatrixTag* matrix);
static RwV3d* VectorMultVectors(RwV3d* out, const RwV3d* in,
                                int32 count,
                                const RwMatrixTag* matrix);

static uint32 Bits(float value) {
    uint32 bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}
static float FromBits(uint32 bits) {
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

// Table approximations (TERAMATI, see RwVector.h). The
// original inlines these into every caller below.
static float SqrtApprox(float value) {
    const uint32 bits = Bits(value);
    if (bits == 0)
        return 0.0f;
    const uint32 t = bits + 0x800u;
    const uint32 entry =
        ModuleGlobals()->sqrtTable[((t & 0xFFF000u) >> 10) / 4];
    return FromBits(((t >> 1) & 0x3FC00000u) + entry);
}
static float InvSqrtApprox(float value) {
    const uint32 bits = Bits(value);
    if (bits == 0)
        return 0.0f;
    const uint32 t = bits + 0x800u;
    const uint32 entry =
        ModuleGlobals()->invSqrtTable[((t & 0xFFF000u) >> 10) / 4];
    return FromBits((0x3FC00000u & ~(t >> 1)) + entry);
}

static void ReportError(int32 code) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code);
    RwErrorSet(&error);
}

// 0x28196C
RwBool _rwVectorSetMultFn(RwV3dMultFn multPointFn,
                          RwV3dMultsFn multPointsFn,
                          RwV3dMultFn multVectorFn,
                          RwV3dMultsFn multVectorsFn) {
    VectorGlobals* globals = ModuleGlobals();
    globals->multPointFn =
        multPointFn ? multPointFn : &VectorMultPoint;
    globals->multPointsFn =
        multPointsFn ? multPointsFn : &VectorMultPoints;
    globals->multVectorFn =
        multVectorFn ? multVectorFn : &VectorMultVector;
    globals->multVectorsFn =
        multVectorsFn ? multVectorsFn : &VectorMultVectors;
    return 1;
}

// Point transform: 3x3 rows plus pos. in is fully loaded
// before any store, so out == in is safe (TERAMATI).
// 0x2819F4
static RwV3d* VectorMultPoint(RwV3d* out, const RwV3d* in,
                              const RwMatrixTag* matrix) {
    const float x = in->x, y = in->y, z = in->z;
    out->x = y * matrix->up.x + x * matrix->right.x +
             z * matrix->at.x + matrix->pos.x;
    out->y = y * matrix->up.y + x * matrix->right.y +
             z * matrix->at.y + matrix->pos.y;
    out->z = y * matrix->up.z + x * matrix->right.z +
             z * matrix->at.z + matrix->pos.z;
    return out;
}

// 0x281A60
static RwV3d* VectorMultPoints(RwV3d* out, const RwV3d* in,
                               int32 count,
                               const RwMatrixTag* matrix) {
    for (int32 i = 0; i < count; i++)
        VectorMultPoint(&out[i], &in[i], matrix);
    return out;
}

// Vector transform: 3x3 rows, no pos (TERAMATI).
// 0x281C48
static RwV3d* VectorMultVector(RwV3d* out, const RwV3d* in,
                               const RwMatrixTag* matrix) {
    const float x = in->x, y = in->y, z = in->z;
    out->x = y * matrix->up.x + x * matrix->right.x +
             z * matrix->at.x;
    out->y = y * matrix->up.y + x * matrix->right.y +
             z * matrix->at.y;
    out->z = y * matrix->up.z + x * matrix->right.z +
             z * matrix->at.z;
    return out;
}

// 0x281CA0
static RwV3d* VectorMultVectors(RwV3d* out, const RwV3d* in,
                                int32 count,
                                const RwMatrixTag* matrix) {
    for (int32 i = 0; i < count; i++)
        VectorMultVector(&out[i], &in[i], matrix);
    return out;
}

// Squared length, original accumulation order y, x, z
// (TERAMATI fmadd chain).
static float LengthSquared(const RwV3d* vector) {
    return vector->y * vector->y + vector->x * vector->x +
           vector->z * vector->z;
}
static float LengthSquared(const RwV2d* vector) {
    return vector->y * vector->y + vector->x * vector->x;
}

// 0x281E50. Returns the inverse length; no error report,
// a zero squared length scales the output to zero.
float _rwV3dNormalize(RwV3d* out, const RwV3d* in) {
    const float invLength = InvSqrtApprox(LengthSquared(in));
    out->x = invLength * in->x;
    out->y = invLength * in->y;
    out->z = invLength * in->z;
    return invLength;
}

// 0x281EF4
float _rwInvSqrt(float value) {
    return InvSqrtApprox(value);
}

// 0x281F68. Returns the approximate length; the scaled
// vector is written before the zero/NaN error is reported.
float RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    const float lengthSquared = LengthSquared(in);
    const float length = SqrtApprox(lengthSquared);
    const float invLength = InvSqrtApprox(lengthSquared);
    out->x = invLength * in->x;
    out->y = invLength * in->y;
    out->z = invLength * in->z;
    if (!(length > 0.0f))
        ReportError(0x19);
    return length;
}

// 0x282094
float _rwSqrt(float value) {
    return SqrtApprox(value);
}

// 0x282104
float RwV3dLength(const RwV3d* vector) {
    return SqrtApprox(LengthSquared(vector));
}

// 0x282188
float RwV2dLength(const RwV2d* vector) {
    return SqrtApprox(LengthSquared(vector));
}

// 0x282204. Same contract as RwV3dNormalize.
float RwV2dNormalize(RwV2d* out, const RwV2d* in) {
    const float lengthSquared = LengthSquared(in);
    const float length = SqrtApprox(lengthSquared);
    const float invLength = InvSqrtApprox(lengthSquared);
    out->x = invLength * in->x;
    out->y = invLength * in->y;
    if (!(length > 0.0f))
        ReportError(0x19);
    return length;
}

// The wrappers ignore the installed function's return
// value and return out (TERAMATI).
// 0x28231C
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in,
                           const RwMatrixTag* matrix) {
    ModuleGlobals()->multPointFn(out, in, matrix);
    return out;
}

// 0x28235C
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 count,
                            const RwMatrixTag* matrix) {
    ModuleGlobals()->multPointsFn(out, in, count, matrix);
    return out;
}

// 0x28239C
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in,
                            const RwMatrixTag* matrix) {
    ModuleGlobals()->multVectorFn(out, in, matrix);
    return out;
}

// 0x2823DC
RwV3d* RwV3dTransformVectors(RwV3d* out, const RwV3d* in,
                             int32 count,
                             const RwMatrixTag* matrix) {
    ModuleGlobals()->multVectorsFn(out, in, count, matrix);
    return out;
}

// 0x28241C
void* _rwVectorClose(void* instance, int32 /*offset*/,
                     int32 /*size*/) {
    VectorGlobals* globals = ModuleGlobals();
    if (globals->invSqrtTable) {
        EngineFn<FreeFn>(0x250)(globals->invSqrtTable);
        globals->invSqrtTable = nullptr;
    }
    if (globals->sqrtTable) {
        EngineFn<FreeFn>(0x250)(globals->sqrtTable);
        globals->sqrtTable = nullptr;
    }
    vectorModule.numInstances--;
    return instance;
}

// Table fill (TERAMATI): upper half first (input bits from
// 0x3F800000, step 0x1000), then lower half (input bits
// from 0x40000000); each entry is the computed float's bits
// plus a per-half bias. sqrt biases are 0xE0400000 /
// 0xE0000000, invSqrt biases the reverse.
static void FillTable(uint32* table, bool inverse,
                      uint32 upperBias, uint32 lowerBias) {
    uint32 inputBits = 0x3F800000u;
    for (int32 i = 2048; i < 4096; i++) {
        const float root = std::sqrt(FromBits(inputBits));
        const float value = inverse ? 1.0f / root : root;
        table[i] = Bits(value) + upperBias;
        inputBits += 0x1000u;
    }
    for (int32 i = 0; i < 2048; i++) {
        const float root = std::sqrt(FromBits(inputBits));
        const float value = inverse ? 1.0f / root : root;
        table[i] = Bits(value) + lowerBias;
        inputBits += 0x1000u;
    }
}

static void* OpenFailed() {
    RwError error;
    error.pluginID = 0;
    error.errorCode =
        _rwerror(static_cast<int32>(0x80000013u), 0x4000);
    RwErrorSet(&error);
    return nullptr;
}

// 0x2824B0
void* _rwVectorOpen(void* instance, int32 offset,
                    int32 /*size*/) {
    vectorModule.globalsOffset = offset;
    _rwVectorSetMultFn(nullptr, nullptr, nullptr, nullptr);

    uint32* sqrtTable = static_cast<uint32*>(
        EngineFn<MallocFn>(0x248)(0x4000));
    if (!sqrtTable)
        return OpenFailed();
    FillTable(sqrtTable, false, 0xE0400000u, 0xE0000000u);
    ModuleGlobals()->sqrtTable = sqrtTable;

    uint32* invSqrtTable = static_cast<uint32*>(
        EngineFn<MallocFn>(0x248)(0x4000));
    if (!invSqrtTable)
        return OpenFailed();
    FillTable(invSqrtTable, true, 0xE0000000u, 0xE0400000u);
    ModuleGlobals()->invSqrtTable = invSqrtTable;

    vectorModule.numInstances++;
    return instance;
}
