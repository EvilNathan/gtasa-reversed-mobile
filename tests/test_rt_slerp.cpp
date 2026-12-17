// Host tests for RtSlerp (rtslerp.cpp). No device, no game
// process. Externals are recording fakes with the original
// mangled names; _rwSqrt is faked with libm sqrtf (the target
// uses a table approximation, so tolerances are loose).
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Animation/RtSlerp.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- fakes --------------------------------------------------------
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

static bool g_allocFail = false;
static int64 g_allocSize = 0;
static void* g_freedPtr = nullptr;
static int g_createCalls = 0;
static int g_destroyCalls = 0;
static RwMatrixTag* g_destroyed[4] = {};
static int32 g_errorCalls = 0;
static int32 g_lastErrorCode = 0;
static int32 g_lastErrorArg = 0;
static int32 g_setPluginID = -1;
static int32 g_setErrorCode = 0;

static void* FakeAlloc(int64 size) {
    g_allocSize = size;
    return g_allocFail ? nullptr : std::malloc(size);
}
static RwBool FakeFree(void* ptr) {
    g_freedPtr = ptr;
    std::free(ptr);
    return 1;
}

// Engine block with alloc/free at +0x248/+0x250.
alignas(8) static uint8 g_engineBlock[0x260];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engineBlock;
static void InitEngine() {
    using AllocFn = void* (*)(int64);
    using FreeFn = RwBool (*)(void*);
    *reinterpret_cast<AllocFn*>(g_engineBlock + 0x248) = &FakeAlloc;
    *reinterpret_cast<FreeFn*>(g_engineBlock + 0x250) = &FakeFree;
}

struct RwError {
    int32 pluginID;
    int32 errorCode;
};
int32 _rwerror(int32 code, ...) {
    ++g_errorCalls;
    g_lastErrorCode = code;
    va_list ap;
    va_start(ap, code);
    g_lastErrorArg = va_arg(ap, int32);
    va_end(ap);
    return code + 7; // distinct: must be what RwErrorSet sees
}
void RwErrorSet(RwError* error) {
    g_setPluginID = error->pluginID;
    g_setErrorCode = error->errorCode;
}

float _rwSqrt(float value) { return std::sqrt(value); }

float RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    const float length =
        std::sqrt(in->x * in->x + in->y * in->y + in->z * in->z);
    const float inv = length > 0.0f ? 1.0f / length : 0.0f;
    out->x = in->x * inv;
    out->y = in->y * inv;
    out->z = in->z * inv;
    return length;
}

RwMatrixTag* RwMatrixCreate() {
    ++g_createCalls;
    auto* matrix = static_cast<RwMatrixTag*>(
        std::calloc(1, sizeof(RwMatrixTag)));
    matrix->right.x = 1.0f;
    matrix->up.y = 1.0f;
    matrix->at.z = 1.0f;
    return matrix;
}
RwBool RwMatrixDestroy(RwMatrixTag* matrix) {
    if (g_destroyCalls < 4) {
        g_destroyed[g_destroyCalls] = matrix;
    }
    ++g_destroyCalls;
    std::free(matrix);
    return 1;
}

static RwMatrixTag g_invertScratchSeen;
static const RwMatrixTag* g_invertIn = nullptr;
static const RwMatrixTag* g_transformIn = nullptr;
static RwOpCombineType g_transformCombine = rwCOMBINEREPLACE;
static float g_queryAngle = 0.0f;
static RwV3d g_queryAxis{0.0f, 0.0f, 1.0f};
static int g_rotateCalls = 0;
static RwV3d g_rotateAxis;
static float g_rotateAngle = 0.0f;
static RwOpCombineType g_rotateCombine = rwCOMBINEREPLACE;
static RwV3d g_rotatePosSeen;

RwMatrixTag* RwMatrixInvert(RwMatrixTag* matrixOut,
                            const RwMatrixTag* matrixIn) {
    g_invertScratchSeen = *matrixOut;
    g_invertIn = matrixIn;
    *matrixOut = *matrixIn;
    return matrixOut;
}
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combineOp) {
    g_transformIn = transform;
    g_transformCombine = combineOp;
    return matrix;
}
RwMatrixTag* RwMatrixQueryRotate(const RwMatrixTag* matrix,
                                 RwV3d* axis, float* angle,
                                 RwV3d* centre) {
    (void)matrix;
    *axis = g_queryAxis;
    *angle = g_queryAngle;
    *centre = {9.0f, 9.0f, 9.0f};
    return const_cast<RwMatrixTag*>(matrix);
}
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix, const RwV3d* axis,
                            float angle, RwOpCombineType combineOp) {
    ++g_rotateCalls;
    g_rotateAxis = *axis;
    g_rotateAngle = angle;
    g_rotateCombine = combineOp;
    g_rotatePosSeen = matrix->pos;
    return matrix;
}

// ---- helpers ------------------------------------------------------
static RwMatrixTag Matrix(RwV3d right, RwV3d up, RwV3d at,
                          RwV3d pos, uint32 flags = 0) {
    RwMatrixTag m{};
    m.right = right;
    m.up = up;
    m.at = at;
    m.pos = pos;
    m.flags = flags;
    m.pad1 = 0x11111111u;
    m.pad2 = 0x22222222u;
    m.pad3 = 0x33333333u;
    return m;
}

int main() {
    InitEngine();

    // Create mask 0: both matrices owned/created, size 0x30.
    {
        g_createCalls = 0;
        RtSlerp* slerp = RtSlerpCreate(0);
        CHECK(slerp != nullptr);
        CHECK(g_allocSize == 0x30);
        CHECK(slerp->matRefMask == 0);
        CHECK(slerp->startMat != nullptr);
        CHECK(slerp->endMat != nullptr);
        CHECK(slerp->startMat != slerp->endMat);
        CHECK(g_createCalls == 2);
        g_destroyCalls = 0;
        g_freedPtr = nullptr;
        RtSlerpDestroy(slerp);
        CHECK(g_destroyCalls == 2);
        CHECK(g_freedPtr == slerp);
    }
    // Create mask 3: references, pointers null, no creates;
    // Destroy frees neither matrix.
    {
        g_createCalls = 0;
        RtSlerp* slerp = RtSlerpCreate(3);
        CHECK(slerp->startMat == nullptr);
        CHECK(slerp->endMat == nullptr);
        CHECK(g_createCalls == 0);
        g_destroyCalls = 0;
        RtSlerpDestroy(slerp);
        CHECK(g_destroyCalls == 0);
        CHECK(g_freedPtr == slerp);
    }
    // Create mask 1: only endMat created/destroyed.
    {
        g_createCalls = 0;
        RtSlerp* slerp = RtSlerpCreate(1);
        CHECK(slerp->startMat == nullptr);
        CHECK(slerp->endMat != nullptr);
        CHECK(g_createCalls == 1);
        RwMatrixTag* end = slerp->endMat;
        g_destroyCalls = 0;
        RtSlerpDestroy(slerp);
        CHECK(g_destroyCalls == 1);
        CHECK(g_destroyed[0] == end);
    }
    // Create alloc failure: error 0x80000013 with size arg.
    {
        g_allocFail = true;
        g_errorCalls = 0;
        CHECK(RtSlerpCreate(0) == nullptr);
        CHECK(g_errorCalls == 1);
        CHECK(g_lastErrorCode == static_cast<int32>(0x80000013u));
        CHECK(g_lastErrorArg == 0x30);
        CHECK(g_setPluginID == 0);
        CHECK(g_setErrorCode ==
              static_cast<int32>(0x80000013u) + 7);
        g_allocFail = false;
    }

    // Initialize with reference bits: pointers stored, scratch
    // identity (flags all-ones) inverted then transformed
    // POSTCONCAT, axis/angle from QueryRotate, angle < 2 lerp.
    {
        RtSlerp* slerp = RtSlerpCreate(3);
        RwMatrixTag start = Matrix({1, 0, 0}, {0, 1, 0}, {0, 0, 1},
                                   {1, 2, 3});
        RwMatrixTag end = Matrix({0, 1, 0}, {-1, 0, 0}, {0, 0, 1},
                                 {4, 5, 6});
        g_queryAngle = 1.5f;
        g_queryAxis = {0.0f, 1.0f, 0.0f};
        CHECK(RtSlerpInitialize(slerp, &start, &end) == slerp);
        CHECK(slerp->startMat == &start);
        CHECK(slerp->endMat == &end);
        CHECK(g_invertIn == &start);
        CHECK(g_transformIn == &end);
        CHECK(g_transformCombine == rwCOMBINEPOSTCONCAT);
        CHECK_F(g_invertScratchSeen.right.x, 1.0f);
        CHECK_F(g_invertScratchSeen.up.y, 1.0f);
        CHECK_F(g_invertScratchSeen.at.z, 1.0f);
        CHECK_F(g_invertScratchSeen.pos.x, 0.0f);
        CHECK(g_invertScratchSeen.flags == 0xFFFFFFFFu);
        CHECK_F(slerp->axis.y, 1.0f);
        CHECK_F(slerp->angle, 1.5f);
        CHECK(slerp->useLerp == 1);
        RtSlerpDestroy(slerp);
    }
    // Initialize with owned bits: matrices copied; angle == 2
    // is not < 2, so useLerp = 0.
    {
        RtSlerp* slerp = RtSlerpCreate(0);
        RwMatrixTag start = Matrix({2, 0, 0}, {0, 2, 0}, {0, 0, 2},
                                   {1, 0, 0}, 0x55u);
        RwMatrixTag end = Matrix({0, 2, 0}, {-2, 0, 0}, {0, 0, 2},
                                 {0, 1, 0}, 0x66u);
        g_queryAngle = 2.0f;
        RtSlerpInitialize(slerp, &start, &end);
        CHECK(slerp->startMat != &start);
        CHECK_F(slerp->startMat->right.x, 2.0f);
        CHECK(slerp->startMat->flags == 0x55u);
        CHECK_F(slerp->endMat->pos.y, 1.0f);
        CHECK(slerp->useLerp == 0);
        RtSlerpDestroy(slerp);
    }

    // GetMatrix endpoints: full copy incl. flags/pads, alias
    // copy skipped, returns result.
    {
        RwMatrixTag start = Matrix({1, 0, 0}, {0, 1, 0}, {0, 0, 1},
                                   {1, 2, 3}, 0xAAu);
        RwMatrixTag end = Matrix({0, 1, 0}, {-1, 0, 0}, {0, 0, 1},
                                 {4, 5, 6}, 0xBBu);
        RtSlerp slerp{};
        slerp.matRefMask = 3;
        slerp.startMat = &start;
        slerp.endMat = &end;
        RwMatrixTag result{};
        CHECK(RtSlerpGetMatrix(&slerp, &result, 0.0f) == &result);
        CHECK_F(result.pos.x, 1.0f);
        CHECK(result.flags == 0xAAu);
        CHECK(result.pad3 == 0x33333333u);
        RtSlerpGetMatrix(&slerp, &result, -0.5f);
        CHECK_F(result.pos.z, 3.0f);
        RtSlerpGetMatrix(&slerp, &result, 1.0f);
        CHECK_F(result.pos.x, 4.0f);
        CHECK(result.flags == 0xBBu);
        RtSlerpGetMatrix(&slerp, &result, 2.0f);
        CHECK_F(result.right.y, 1.0f);
        // Aliased result is left as-is at the endpoints.
        CHECK(RtSlerpGetMatrix(&slerp, &start, 0.0f) == &start);
        CHECK_F(start.pos.x, 1.0f);
    }
    // GetMatrix lerp middle: vectors lerped then right/up/at
    // normalised, pos lerped raw, result flags/pads untouched.
    {
        RwMatrixTag start = Matrix({2, 0, 0}, {0, 2, 0}, {0, 0, 2},
                                   {0, 0, 0}, 0xAAu);
        RwMatrixTag end = Matrix({0, 2, 0}, {-2, 0, 0}, {0, 0, 2},
                                 {2, 4, 6}, 0xBBu);
        RtSlerp slerp{};
        slerp.startMat = &start;
        slerp.endMat = &end;
        slerp.useLerp = 1;
        RwMatrixTag result = Matrix({9, 9, 9}, {9, 9, 9}, {9, 9, 9},
                                    {9, 9, 9}, 0xCCu);
        RtSlerpGetMatrix(&slerp, &result, 0.5f);
        // right (1,1,0) normalised, up (-1,1,0) normalised.
        CHECK_F(result.right.x, 0.70710678f);
        CHECK_F(result.right.y, 0.70710678f);
        CHECK_F(result.up.x, -0.70710678f);
        CHECK_F(result.up.y, 0.70710678f);
        CHECK_F(result.at.z, 1.0f);
        CHECK_F(result.pos.x, 1.0f);
        CHECK_F(result.pos.y, 2.0f);
        CHECK_F(result.pos.z, 3.0f);
        CHECK(result.flags == 0xCCu);
        CHECK(result.pad1 == 0x11111111u);
    }
    // GetMatrix slerp middle: start copied (flags kept), pos
    // zeroed for the rotate, angle scaled, pos lerped after.
    {
        RwMatrixTag start = Matrix({1, 0, 0}, {0, 1, 0}, {0, 0, 1},
                                   {0, 0, 0}, 0xAAu);
        RwMatrixTag end = Matrix({0, 1, 0}, {-1, 0, 0}, {0, 0, 1},
                                 {2, 4, 6}, 0xBBu);
        RtSlerp slerp{};
        slerp.startMat = &start;
        slerp.endMat = &end;
        slerp.axis = {0.0f, 0.0f, 1.0f};
        slerp.angle = 90.0f;
        slerp.useLerp = 0;
        RwMatrixTag result{};
        g_rotateCalls = 0;
        RtSlerpGetMatrix(&slerp, &result, 0.5f);
        CHECK(g_rotateCalls == 1);
        CHECK_F(g_rotateAxis.z, 1.0f);
        CHECK_F(g_rotateAngle, 45.0f);
        CHECK(g_rotateCombine == rwCOMBINEPOSTCONCAT);
        CHECK_F(g_rotatePosSeen.x, 0.0f);
        CHECK_F(g_rotatePosSeen.y, 0.0f);
        CHECK(result.flags == 0xAAu);
        CHECK_F(result.pos.x, 1.0f);
        CHECK_F(result.pos.y, 2.0f);
        CHECK_F(result.pos.z, 3.0f);
    }
    // SetLerp stores verbatim.
    {
        RtSlerp slerp{};
        RtSlerpSetLerp(&slerp, 7);
        CHECK(slerp.useLerp == 7);
        RtSlerpSetLerp(&slerp, -3);
        CHECK(slerp.useLerp == -3);
    }

    // SetupSlerpCache identity: omega 0, nearly zero, unscaled.
    {
        RtQuat from{0, 0, 0, 1};
        RtQuat to{0, 0, 0, 1};
        RtQuatSlerpCache cache{};
        RtQuatSetupSlerpCache(&from, &to, &cache);
        CHECK_F(cache.omega, 0.0f);
        CHECK(cache.nearlyZeroOm == 1);
        CHECK_F(cache.raFrom.w, 1.0f);
        CHECK_F(cache.raTo.w, 1.0f);
    }
    // 90 deg about Z: omega pi/4, both scaled by 1/sin(omega).
    {
        RtQuat from{0, 0, 0, 1};
        RtQuat to{0, 0, 0.70710678f, 0.70710678f};
        RtQuatSlerpCache cache{};
        RtQuatSetupSlerpCache(&from, &to, &cache);
        CHECK_F(cache.omega, 0.78539816f);
        CHECK(cache.nearlyZeroOm == 0);
        CHECK_F(cache.raFrom.w, 1.41421356f);
        CHECK_F(cache.raTo.z, 1.0f);
        CHECK_F(cache.raTo.w, 1.0f);
    }
    // Negative dot: raTo negated, same omega as above.
    {
        RtQuat from{0, 0, 0, 1};
        RtQuat to{0, 0, -0.70710678f, -0.70710678f};
        RtQuatSlerpCache cache{};
        RtQuatSetupSlerpCache(&from, &to, &cache);
        CHECK_F(cache.omega, 0.78539816f);
        CHECK_F(cache.raTo.z, 1.0f);
        CHECK_F(cache.raTo.w, 1.0f);
    }
    // Nearly-zero threshold and dot clamp above 1.
    {
        RtQuat from{0, 0, 0, 1};
        RtQuat to{0, 0, 0.003f, 0.9999955f};
        RtQuatSlerpCache cache{};
        RtQuatSetupSlerpCache(&from, &to, &cache);
        CHECK(cache.nearlyZeroOm == 1);
        CHECK_F(cache.raTo.z, 0.003f); // unscaled
        RtQuat big{0, 0, 0, 2};
        RtQuatSetupSlerpCache(&big, &big, &cache);
        CHECK_F(cache.omega, 0.0f);
        CHECK(cache.nearlyZeroOm == 1);
        CHECK_F(cache.raFrom.w, 2.0f);
    }

    // Argand identity -> 90 deg Z: logTo = logBase = (0,0,pi/4,0).
    {
        RtQuat from{0, 0, 0, 1};
        RtQuat to{0, 0, 0.70710678f, 0.70710678f};
        RtQuatSlerpArgandCache cache{};
        RtQuatSetupSlerpArgandCache(&from, &to, &cache);
        CHECK_F(cache.logTo.z, 0.78539816f);
        CHECK_F(cache.logTo.w, 0.0f);
        CHECK_F(cache.logBase.z, 0.78539816f);
        CHECK_F(cache.logBase.w, 0.0f);
    }
    // Argand 90 deg Z -> identity: logBase = -log(from).
    {
        RtQuat from{0, 0, 0.70710678f, 0.70710678f};
        RtQuat to{0, 0, 0, 1};
        RtQuatSlerpArgandCache cache{};
        RtQuatSetupSlerpArgandCache(&from, &to, &cache);
        CHECK_F(cache.logTo.z, 0.0f);
        CHECK_F(cache.logBase.z, -0.78539816f);
    }
    // Argand negative dot negates the local raTo copy only.
    {
        RtQuat from{0, 0, 0, 1};
        RtQuat to{0, 0, -0.70710678f, -0.70710678f};
        RtQuatSlerpArgandCache cache{};
        RtQuatSetupSlerpArgandCache(&from, &to, &cache);
        CHECK_F(cache.logTo.z, 0.78539816f);
        CHECK_F(to.z, -0.70710678f); // input untouched
    }
    // Argand identity/identity and the |imag| == 0 factor quirk
    // (w = -1 logs to zero, not pi).
    {
        RtQuat from{0, 0, 0, -1};
        RtQuat to{0, 0, 0, 1};
        RtQuatSlerpArgandCache cache{};
        RtQuatSetupSlerpArgandCache(&from, &to, &cache);
        CHECK_F(cache.logTo.x, 0.0f);
        CHECK_F(cache.logBase.x, 0.0f);
        CHECK_F(cache.logBase.z, 0.0f);
        CHECK_F(cache.logBase.w, 0.0f);
    }

    if (failures == 0) {
        std::printf("test_rt_slerp: all checks passed\n");
        return 0;
    }
    std::printf("test_rt_slerp: %d failures\n", failures);
    return 1;
}
