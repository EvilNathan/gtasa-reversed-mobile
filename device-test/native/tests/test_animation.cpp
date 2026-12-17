// Differential A/B: ANIMATION pure math / interpolation helpers.
//
// Scope: RtQuat, RtSlerp matrix slerp, CQuaternion conversion/slerp,
// RpAnimBlend + StdKeyHAnim keyframe callbacks, and the
// CAnimBlendSequence / CAnimBlendNode / CAnimBlendAssociation helpers
// that run on fabricated buffers (no RpClump, no registered model).
// The RtQuat/RtSlerp cases first fabricate an RwEngineInstance per
// side (setupRwEngine): _rwSqrt and friends dereference it
// unchecked, so without it both sides crash before any A/B.
// Adapter structs below mirror the DWARF
// layouts from source/game/Animation/*.h and Maths/Quaternion.h;
// no source header is included. All comparisons are bitwise.
//
// Deliberately excluded (would need a model/engine or is a known
// non-bitwise deviation in the reversed code):
//  - RtSlerpCreate/Destroy (engine alloc/free),
//    RtQuatSetupSlerpCache and the general (dot < 0.999) slerp path
//    of RpHAnimKeyFrameBlend/Interpolate: the original inlines
//    acosf/sinf polynomials, the reversed code calls libm
//    (documented in RtSlerp.cpp / StdKeyHAnim.cpp), so bitwise A/B
//    there is expected to differ. Blend/Interpolate are tested in
//    the lerp domain (dot >= 0.999 after the in-place negation).
//  - CAnimBlendAssociation::SetCurrentTime/Start/SyncAnimation
//    (CAnimManager::UncompressAnimation on a registered hierarchy),
//    UpdateBlend's delete-this path (flag 0x4 fade to zero),
//    sequence Compress/Uncompress (CMemoryMgr allocation),
//    RpHAnimKeyFrameMulRecip with a zero quaternion (original uses
//    uninitialised registers there; reversed uses a zero recip).
#include "../framework.h"

#include <cstdlib>

namespace {

// ---- ABI adapter layouts (DWARF) ----------------------------------
struct Quat { float x, y, z, w; };                    // RtQuat/CQuaternion 0x10
struct V3 { float x, y, z; };                         // RwV3d/CVector 0x0C
struct Mat {                                          // RwMatrixTag 0x40
    V3 right; uint32_t flags;                         // 0x00 / 0x0C
    V3 up;    uint32_t pad1;                          // 0x10 / 0x1C
    V3 at;    uint32_t pad2;                          // 0x20 / 0x2C
    V3 pos;   uint32_t pad3;                          // 0x30 / 0x3C
};
static_assert(sizeof(Quat) == 0x10 && sizeof(V3) == 0x0C &&
              sizeof(Mat) == 0x40, "adapter layout");

constexpr float kPi = 3.14159265358979f;

Quat randQuat(dt::Ctx& c, float s = 1.0f) {
    return {c.frand(-s, s), c.frand(-s, s), c.frand(-s, s),
            c.frand(-s, s)};
}
V3 randV3(dt::Ctx& c, float s = 10.0f) {
    return {c.frand(-s, s), c.frand(-s, s), c.frand(-s, s)};
}
// Unit quaternion from a random axis/angle (double math in the test
// only; both sides receive identical bits).
Quat unitQuat(dt::Ctx& c) {
    double ax = c.frand(-1, 1), ay = c.frand(-1, 1), az = c.frand(-1, 1);
    double len = std::sqrt(ax * ax + ay * ay + az * az);
    if (len < 1e-6) { ax = 1; ay = az = 0; len = 1; }
    const double half = c.frand(-kPi, kPi) * 0.5;
    const double s = std::sin(half) / len;
    return {(float)(ax * s), (float)(ay * s), (float)(az * s),
            (float)std::cos(half)};
}
Quat axisAngle(V3 axis, float angle) {
    const double len = std::sqrt((double)axis.x * axis.x +
                                 (double)axis.y * axis.y +
                                 (double)axis.z * axis.z);
    const double s = len > 0 ? std::sin(angle * 0.5) / len : 0;
    return {(float)(axis.x * s), (float)(axis.y * s),
            (float)(axis.z * s), (float)std::cos(angle * 0.5)};
}
// Rotation matrix for a (near-)unit quat; sentinel pads/flags so
// untouched words are visible in expectMem.
Mat quatMat(Quat q, V3 pos) {
    Mat m;
    m.right = {1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y + q.z * q.w),
               2 * (q.x * q.z - q.y * q.w)};
    m.flags = 0xA5A50003u;
    m.up = {2 * (q.x * q.y - q.z * q.w), 1 - 2 * (q.x * q.x + q.z * q.z),
            2 * (q.y * q.z + q.x * q.w)};
    m.pad1 = 0xA5A50001u;
    m.at = {2 * (q.x * q.z + q.y * q.w), 2 * (q.y * q.z - q.x * q.w),
            1 - 2 * (q.x * q.x + q.y * q.y)};
    m.pad2 = 0xA5A50002u;
    m.pos = pos;
    m.pad3 = 0xA5A50003u;
    return m;
}
void fill(void* p, size_t n, unsigned char v) { std::memset(p, v, n); }
template <typename T> void poke(void* base, int off, T v) {
    std::memcpy(static_cast<char*>(base) + off, &v, sizeof(T));
}
template <typename T> T peek(const void* base, int off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(base) + off, sizeof(T));
    return v;
}

// RtQuat/RtSlerp reach _rwSqrt / RwV3dNormalize / RwMatrix*
// helpers, which dereference RwEngineInstance + the vector /
// matrix module globals (sqrt tables, mult fn) unchecked
// (TERAMATI _rwSqrt @0x282094). With no engine opened both
// sides segfault on a null RwEngineInstance (round-1 crashes
// in all four RtQuat/RtSlerp cases: uninitialised global
// state, not a reversed bug). Fabricate one engine block per
// side and run each side's own module-open functions on it,
// exactly as RwEngineOpen would, so the A/B stays honest.
bool setupRwEngine(dt::Ctx& c) {
    static bool done = false;
    if (done) return true;
    using OpenFn = void* (*)(void*, int32_t, int32_t);
    using MemOpenFn = int32_t (*)(const void*);
    void** oEng = static_cast<void**>(c.origFn("RwEngineInstance"));
    void** rEng = static_cast<void**>(c.revFn("RwEngineInstance"));
    OpenFn oErr, rErr, oVec, rVec, oMat, rMat;
    MemOpenFn oMem, rMem;
    void* oAlloc, *rAlloc, *oFree, *rFree;
    if (!oEng || !rEng ||
        !c.pair("_Z12_rwErrorOpenPvii", oErr, rErr) ||
        !c.pair("_Z13_rwVectorOpenPvii", oVec, rVec) ||
        !c.pair("_Z13_rwMatrixOpenPvii", oMat, rMat) ||
        !c.pair("_Z13_rwMemoryOpenPK17RwMemoryFunctions", oMem, rMem) ||
        !c.pair("_Z20_rwFreeListAllocRealP10RwFreeList", oAlloc, rAlloc) ||
        !c.pair("_Z19_rwFreeListFreeRealP10RwFreeListPv", oFree, rFree))
        return false;
    alignas(16) static unsigned char oBlock[0x800];
    alignas(16) static unsigned char rBlock[0x800];
    struct Side {
        unsigned char* block;
        void** engine;
        OpenFn err, vec, mat;
        MemOpenFn mem;
        void* alloc;
        void* freeFn;
    };
    const Side sides[] = {
        {oBlock, oEng, oErr, oVec, oMat, oMem, oAlloc, oFree},
        {rBlock, rEng, rErr, rVec, rMat, rMem, rAlloc, rFree},
    };
    for (const Side& s : sides) {
        std::memset(s.block, 0, 0x800);
        // RwGlobals memoryFuncs @0x248, memoryAlloc/Free @0x268.
        poke<void*>(s.block, 0x248,
                    reinterpret_cast<void*>(&std::malloc));
        poke<void*>(s.block, 0x250,
                    reinterpret_cast<void*>(&std::free));
        poke<void*>(s.block, 0x258,
                    reinterpret_cast<void*>(&std::realloc));
        poke<void*>(s.block, 0x260,
                    reinterpret_cast<void*>(&std::calloc));
        poke<void*>(s.block, 0x268, s.alloc);
        poke<void*>(s.block, 0x270, s.freeFn);
        *s.engine = s.block;
        s.mem(nullptr); // freelist registry + default mem funcs
        s.err(s.block, 0x400, 0x8);
        s.vec(s.block, 0x410, 0x30); // sqrt/invSqrt tables
        s.mat(s.block, 0x440, 0x28); // mult fn, tolerances
    }
    done = true;
    return true;
}

} // namespace

// ---- RtQuat --------------------------------------------------------
DT_TEST(animation, rtquat_convert_modulus,
        "_Z23RtQuatConvertFromMatrixP6RtQuatPK11RwMatrixTag",
        "_Z13RtQuatModulusP6RtQuat") {
    using ConvFn = int32_t (*)(Quat*, const Mat*);
    using ModFn = float (*)(Quat*);
    ConvFn oC, rC;
    ModFn oM, rM;
    if (!c.pair("_Z23RtQuatConvertFromMatrixP6RtQuatPK11RwMatrixTag", oC, rC)) return;
    if (!c.pair("_Z13RtQuatModulusP6RtQuat", oM, rM)) return;
    if (!setupRwEngine(c)) return;

    auto runMat = [&](const Mat& m, const char* what) {
        Quat a{9, 9, 9, 9}, b{9, 9, 9, 9};
        c.expectEq(oC(&a, &m), rC(&b, &m), what);
        c.expectMem(&a, &b, sizeof(Quat), what);
    };
    // Identity, 90/180-degree axis rotations (trace + each
    // diag-dominant path), zero and scaled-diagonal matrices.
    runMat(quatMat({0, 0, 0, 1}, {1, 2, 3}), "convert identity");
    runMat(quatMat(axisAngle({1, 0, 0}, kPi), {}), "convert 180x");
    runMat(quatMat(axisAngle({0, 1, 0}, kPi), {}), "convert 180y");
    runMat(quatMat(axisAngle({0, 0, 1}, kPi), {}), "convert 180z");
    runMat(quatMat(axisAngle({1, 1, 1}, 2.0943951f), {}), "convert 120diag");
    Mat zero{};
    runMat(zero, "convert zero matrix");
    Mat diag = quatMat({0, 0, 0, 1}, {});
    diag.right.x = 2; diag.up.y = -1; diag.at.z = -1;
    runMat(diag, "convert diag 2,-1,-1");
    diag.right.x = -1; diag.up.y = 2; diag.at.z = -1;
    runMat(diag, "convert diag -1,2,-1");
    diag.right.x = -1; diag.up.y = -1; diag.at.z = 2;
    runMat(diag, "convert diag -1,-1,2");
    for (int i = 0; i < 500; ++i)
        runMat(quatMat(unitQuat(c), randV3(c)), "convert random rotation");
    for (int i = 0; i < 500; ++i) { // arbitrary entries in [-1,1]
        Mat m = quatMat({0, 0, 0, 1}, randV3(c));
        m.right = randV3(c, 1); m.up = randV3(c, 1); m.at = randV3(c, 1);
        runMat(m, "convert random matrix");
    }
    // Null handling: returns 0, no error report (per RtQuat.h).
    Quat q{1, 2, 3, 4}, q2 = q;
    Mat id = quatMat({0, 0, 0, 1}, {});
    c.expectEq(oC(nullptr, &id), rC(nullptr, &id), "convert null quat");
    c.expectEq(oC(&q, nullptr), rC(&q2, nullptr), "convert null matrix");
    c.expectMem(&q, &q2, sizeof(Quat), "convert null untouched");

    Quat mods[] = {{0, 0, 0, 0}, {0, 0, 0, 1}, {1, 2, 3, 4},
                   {-1, -2, -3, -4}, {1e-20f, 0, 0, 0},
                   {1e20f, 1e20f, 0, 0}, {3, 0, 4, 0}};
    for (auto v : mods) {
        Quat a = v, b = v;
        c.expectF32(oM(&a), rM(&b), "modulus edge");
        c.expectMem(&a, &b, sizeof(Quat), "modulus untouched");
    }
    for (int i = 0; i < 500; ++i) {
        Quat a = randQuat(c, 100), b = a;
        c.expectF32(oM(&a), rM(&b), "modulus random");
    }
}

DT_TEST(animation, rtquat_rotate_query_transform,
        "_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType",
        "_Z17RtQuatQueryRotatePK6RtQuatP5RwV3dPf",
        "_Z22RtQuatTransformVectorsP5RwV3dPKS_iPK6RtQuat") {
    using RotFn = Quat* (*)(Quat*, const V3*, float, int32_t);
    using QueryFn = const Quat* (*)(const Quat*, V3*, float*);
    using XformFn = V3* (*)(V3*, const V3*, int32_t, const Quat*);
    RotFn oR, rR;
    QueryFn oQ, rQ;
    XformFn oX, rX;
    if (!c.pair("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType", oR, rR)) return;
    if (!c.pair("_Z17RtQuatQueryRotatePK6RtQuatP5RwV3dPf", oQ, rQ)) return;
    if (!c.pair("_Z22RtQuatTransformVectorsP5RwV3dPKS_iPK6RtQuat", oX, rX)) return;
    if (!setupRwEngine(c)) return;

    auto runRotate = [&](Quat init, V3 axis, float angle, int32_t combine,
                         const char* what) {
        Quat a = init, b = init;
        Quat* ra = oR(&a, &axis, angle, combine);
        Quat* rb = rR(&b, &axis, angle, combine);
        c.expectEq(ra == &a, rb == &b, what);
        c.expectMem(&a, &b, sizeof(Quat), what);
    };
    const float angles[] = {0, 90, 180, 360, -45, 720, 1e-4f, -270};
    const V3 axes[] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1},
                       {1, 2, 3}, {-2, 0.5f, 4}};
    for (int32_t combine = 0; combine <= 2; ++combine)
        for (float ang : angles)
            for (V3 ax : axes)
                runRotate(axisAngle({0, 1, 0}, 0.7f), ax, ang, combine,
                          "rotate edge");
    for (int i = 0; i < 600; ++i) {
        V3 ax{1 + c.frand(-0.9f, 2), c.frand(-2, 2), c.frand(-2, 2)};
        runRotate(unitQuat(c), ax, c.frand(-720, 720), i % 3,
                  "rotate random");
    }

    auto runQuery = [&](Quat q, const char* what) {
        V3 aa{9, 9, 9}, ab{9, 9, 9};
        float ga = 9, gb = 9;
        const Quat* ra = oQ(&q, &aa, &ga);
        const Quat* rb = rQ(&q, &ab, &gb);
        c.expectEq(ra == &q, rb == &q, what);
        c.expectMem(&aa, &ab, sizeof(V3), what);
        c.expectF32(ga, gb, what);
    };
    runQuery({0, 0, 0, 1}, "query identity");
    runQuery({0, 0, 0, -1}, "query neg identity");
    runQuery({0, 0, 0, 0}, "query zero");
    runQuery({1, 0, 0, 0}, "query 180x");
    runQuery(axisAngle({1, 2, 3}, 3.0f), "query near 180");
    runQuery(axisAngle({1, 2, 3}, -2.0f), "query negative angle");
    for (int i = 0; i < 600; ++i) runQuery(unitQuat(c), "query random");
    for (int i = 0; i < 200; ++i) runQuery(randQuat(c, 2), "query non-unit");

    auto runXform = [&](Quat q, int32_t count, bool alias,
                        const char* what) {
        V3 inA[8], inB[8], outA[8], outB[8];
        for (int i = 0; i < 8; ++i) {
            inA[i] = inB[i] = randV3(c);
            outA[i] = outB[i] = {7, 8, 9};
        }
        V3* ra = alias ? oX(inA, inA, count, &q) : oX(outA, inA, count, &q);
        V3* rb = alias ? rX(inB, inB, count, &q) : rX(outB, inB, count, &q);
        c.expectEq(ra == (alias ? inA : outA), rb == (alias ? inB : outB),
                   what);
        c.expectMem(inA, inB, sizeof(inA), what);
        c.expectMem(outA, outB, sizeof(outA), what);
    };
    runXform({0, 0, 0, 1}, 0, false, "xform count 0");
    runXform({0, 0, 0, 1}, -3, false, "xform count negative");
    runXform(axisAngle({0, 0, 1}, kPi / 2), 1, false, "xform 90z");
    runXform({0, 0, 0, 0}, 4, false, "xform zero quat");
    runXform(axisAngle({1, 0, 0}, kPi), 8, true, "xform alias quirk");
    for (int i = 0; i < 300; ++i)
        runXform(unitQuat(c), c.irand(0, 8), i % 5 == 0, "xform random");
    for (int i = 0; i < 100; ++i)
        runXform(randQuat(c, 2), c.irand(1, 8), false, "xform non-unit");
}

DT_TEST(animation, rtquat_argand_cache,
        "_Z27RtQuatSetupSlerpArgandCacheP6RtQuatS0_P22RtQuatSlerpArgandCache") {
    using Fn = void (*)(Quat*, Quat*, void*); // cache 0x20: logTo, logBase
    Fn oF, rF;
    if (!c.pair("_Z27RtQuatSetupSlerpArgandCacheP6RtQuatS0_P22RtQuatSlerpArgandCache",
                oF, rF)) return;
    if (!setupRwEngine(c)) return;
    auto run = [&](Quat from, Quat to, const char* what) {
        unsigned char ca[0x20], cb[0x20];
        fill(ca, sizeof ca, 0x5A);
        fill(cb, sizeof cb, 0x5A);
        Quat fa = from, ta = to, fb = from, tb = to;
        oF(&fa, &ta, ca);
        rF(&fb, &tb, cb);
        c.expectMem(ca, cb, sizeof ca, what);
        c.expectMem(&fa, &fb, sizeof(Quat), what);
        c.expectMem(&ta, &tb, sizeof(Quat), what);
    };
    run({0, 0, 0, 1}, {0, 0, 0, 1}, "argand identity");
    run({0, 0, 0, 1}, {1, 0, 0, 0}, "argand 180x");
    run({1, 0, 0, 0}, {0, 0, 0, -1}, "argand neg dot");
    run({0, 0, 0, 0}, {0, 0, 0, 1}, "argand zero from");
    for (int i = 0; i < 500; ++i) run(unitQuat(c), unitQuat(c), "argand random");
    for (int i = 0; i < 100; ++i) run(randQuat(c, 2), randQuat(c, 2), "argand non-unit");
}

// ---- CQuaternion ----------------------------------------------------
DT_TEST(animation, cquaternion_convert_slerp,
        "_ZN11CQuaternion3SetERK11RwMatrixTag",
        "_ZN11CQuaternion3SetEfff",
        "_ZN11CQuaternion3SetEP5RwV3df",
        "_ZNK11CQuaternion3GetEP11RwMatrixTag",
        "_ZNK11CQuaternion3GetEP5RwV3dPf",
        "_ZN11CQuaternion8MultiplyERKS_S1_",
        "_ZN11CQuaternion5SlerpERKS_S1_fff",
        "_ZN11CQuaternion5SlerpERKS_S1_f") {
    using SetMatFn = void (*)(Quat*, const Mat*);
    using SetEulerFn = void (*)(Quat*, float, float, float);
    using SetAxisFn = void (*)(Quat*, V3*, float);
    using GetMatFn = void (*)(const Quat*, Mat*);
    using GetEulerFn = void (*)(const Quat*, float*, float*, float*);
    using GetAxisFn = void (*)(const Quat*, V3*, float*);
    using MulFn = void (*)(Quat*, const Quat*, const Quat*);
    using Slerp5Fn = void (*)(Quat*, const Quat*, const Quat*, float, float,
                              float);
    using Slerp3Fn = void (*)(Quat*, const Quat*, const Quat*, float);
    SetMatFn oSM, rSM; SetEulerFn oSE, rSE; SetAxisFn oSA, rSA;
    GetMatFn oGM, rGM; GetEulerFn oGE, rGE; GetAxisFn oGA, rGA;
    MulFn oMul, rMul; Slerp5Fn oS5, rS5; Slerp3Fn oS3, rS3;
    if (!c.pair("_ZN11CQuaternion3SetERK11RwMatrixTag", oSM, rSM)) return;
    if (!c.pair("_ZN11CQuaternion3SetEfff", oSE, rSE)) return;
    if (!c.pair("_ZN11CQuaternion3SetEP5RwV3df", oSA, rSA)) return;
    if (!c.pair("_ZNK11CQuaternion3GetEP11RwMatrixTag", oGM, rGM)) return;
    if (!c.pair("_ZNK11CQuaternion3GetEPfS0_S0_", oGE, rGE)) return;
    if (!c.pair("_ZNK11CQuaternion3GetEP5RwV3dPf", oGA, rGA)) return;
    if (!c.pair("_ZN11CQuaternion8MultiplyERKS_S1_", oMul, rMul)) return;
    if (!c.pair("_ZN11CQuaternion5SlerpERKS_S1_fff", oS5, rS5)) return;
    if (!c.pair("_ZN11CQuaternion5SlerpERKS_S1_f", oS3, rS3)) return;

    auto runSetMat = [&](const Mat& m, const char* what) {
        Quat a{9, 9, 9, 9}, b{9, 9, 9, 9};
        oSM(&a, &m); rSM(&b, &m);
        c.expectMem(&a, &b, sizeof(Quat), what);
    };
    runSetMat(quatMat({0, 0, 0, 1}, {}), "cq setmat identity");
    runSetMat(quatMat(axisAngle({1, 0, 0}, kPi), {}), "cq setmat 180x");
    runSetMat(quatMat(axisAngle({0, 1, 0}, kPi), {}), "cq setmat 180y");
    runSetMat(quatMat(axisAngle({0, 0, 1}, kPi), {}), "cq setmat 180z");
    Mat zero{};
    runSetMat(zero, "cq setmat zero");
    for (int i = 0; i < 500; ++i)
        runSetMat(quatMat(unitQuat(c), randV3(c)), "cq setmat random");

    auto runEuler = [&](float x, float y, float z, const char* what) {
        Quat a{9, 9, 9, 9}, b{9, 9, 9, 9};
        oSE(&a, x, y, z); rSE(&b, x, y, z);
        c.expectMem(&a, &b, sizeof(Quat), what);
    };
    runEuler(0, 0, 0, "cq seteuler zero");
    runEuler(kPi / 2, 0, 0, "cq seteuler x90");
    runEuler(0, kPi, 0, "cq seteuler y180");
    runEuler(1, 2, 3, "cq seteuler 123");
    for (int i = 0; i < 400; ++i)
        runEuler(c.frand(-4 * kPi, 4 * kPi), c.frand(-4 * kPi, 4 * kPi),
                 c.frand(-4 * kPi, 4 * kPi), "cq seteuler random");

    auto runSetAxis = [&](V3 axis, float angle, const char* what) {
        Quat a{9, 9, 9, 9}, b{9, 9, 9, 9};
        V3 ax = axis;
        oSA(&a, &ax, angle); rSA(&b, &ax, angle);
        c.expectMem(&a, &b, sizeof(Quat), what);
    };
    runSetAxis({1, 0, 0}, 0, "cq setaxis zero angle");
    runSetAxis({0, 0, 1}, kPi, "cq setaxis 180z");
    runSetAxis({0, 0, 0}, 1.0f, "cq setaxis zero axis");
    for (int i = 0; i < 400; ++i) {
        Quat u = unitQuat(c); // reuse as a random unit axis source
        V3 ax{u.x, u.y, u.z};
        const float l = std::sqrt(ax.x * ax.x + ax.y * ax.y + ax.z * ax.z);
        if (l > 1e-6f) { ax.x /= l; ax.y /= l; ax.z /= l; }
        runSetAxis(ax, c.frand(-4 * kPi, 4 * kPi), "cq setaxis random");
    }

    auto runGetMat = [&](Quat q, const char* what) {
        Mat a, b;
        fill(&a, sizeof a, 0x5A); fill(&b, sizeof b, 0x5A);
        oGM(&q, &a); rGM(&q, &b);
        c.expectMem(&a, &b, sizeof(Mat), what);
    };
    runGetMat({0, 0, 0, 1}, "cq getmat identity");
    runGetMat({0, 0, 0, 0}, "cq getmat zero");
    runGetMat({1, 2, 3, 4}, "cq getmat non-unit");
    for (int i = 0; i < 400; ++i) runGetMat(unitQuat(c), "cq getmat random");

    auto runGetEuler = [&](Quat q, const char* what) {
        float a[3] = {9, 9, 9}, b[3] = {9, 9, 9};
        oGE(&q, &a[0], &a[1], &a[2]);
        rGE(&q, &b[0], &b[1], &b[2]);
        c.expectMem(a, b, sizeof a, what);
    };
    (void)runGetEuler; // GetEuler isolated below (r3)

    auto runGetAxis = [&](Quat q, const char* what) {
        V3 aa{9, 9, 9}, ab{9, 9, 9};
        float ga = 9, gb = 9;
        oGA(&q, &aa, &ga); rGA(&q, &ab, &gb);
        c.expectMem(&aa, &ab, sizeof(V3), what);
        c.expectF32(ga, gb, what);
    };
    runGetAxis({0, 0, 0, 1}, "cq getaxis identity (acos 2)");
    runGetAxis({0, 0, 0, -1}, "cq getaxis neg identity");
    runGetAxis({0.8660254f, 0, 0, 0.5f}, "cq getaxis w=0.5");
    runGetAxis({1, 0, 0, 0}, "cq getaxis w=0");
    for (int i = 0; i < 400; ++i) { // |w| <= 0.5 domain
        const float w = c.frand(-0.5f, 0.5f);
        V3 v = randV3(c, 1);
        const double l = std::sqrt((double)v.x * v.x + (double)v.y * v.y +
                                   (double)v.z * v.z);
        const double s = l > 1e-9 ? std::sqrt(1.0 - (double)w * w) / l : 0;
        runGetAxis({(float)(v.x * s), (float)(v.y * s), (float)(v.z * s), w},
                   "cq getaxis random");
    }

    auto runMul = [&](Quat x, Quat y, const char* what) {
        Quat a{9, 9, 9, 9}, b{9, 9, 9, 9};
        oMul(&a, &x, &y); rMul(&b, &x, &y);
        c.expectMem(&a, &b, sizeof(Quat), what);
    };
    runMul({0, 0, 0, 1}, {1, 2, 3, 4}, "cq mul identity sign");
    runMul({1, 2, 3, 4}, {0, 0, 0, -1}, "cq mul neg identity");
    runMul({0, 0, 0, 0}, {1, 2, 3, 4}, "cq mul zero");
    for (int i = 0; i < 400; ++i)
        runMul(unitQuat(c), unitQuat(c), "cq mul random");
    for (int i = 0; i < 200; ++i)
        runMul(randQuat(c, 3), randQuat(c, 3), "cq mul non-unit");

    auto runSlerp5 = [&](Quat x, Quat y, float angle, float t,
                         const char* what) {
        const float invSin = 1.0f / std::sin(angle);
        Quat a{9, 9, 9, 9}, b{9, 9, 9, 9};
        oS5(&a, &x, &y, angle, invSin, t);
        rS5(&b, &x, &y, angle, invSin, t);
        c.expectMem(&a, &b, sizeof(Quat), what);
    };
    const float sAngles[] = {0, 0.1f, kPi / 2, 2.0f, 3.0f, -0.5f};
    const float ts[] = {0, 0.25f, 0.5f, 1, 1.5f, -0.5f};
    for (float ang : sAngles)
        for (float t : ts)
            runSlerp5(unitQuat(c), unitQuat(c), ang, t, "cq slerp5 edge");
    for (int i = 0; i < 400; ++i)
        runSlerp5(unitQuat(c), unitQuat(c), c.frand(-kPi, kPi),
                  c.frand(-0.5f, 1.5f), "cq slerp5 random");

    auto runSlerp3 = [&](Quat x, Quat y, float t, const char* what) {
        Quat a{9, 9, 9, 9}, b{9, 9, 9, 9};
        oS3(&a, &x, &y, t); rS3(&b, &x, &y, t);
        c.expectMem(&a, &b, sizeof(Quat), what);
    };
    Quat same = unitQuat(c);
    for (float t : ts) runSlerp3(same, same, t, "cq slerp3 identical");
    Quat scaled{same.x * 1.1f, same.y * 1.1f, same.z * 1.1f, same.w * 1.1f};
    runSlerp3(scaled, scaled, 0.5f, "cq slerp3 dot clamp");
    runSlerp3({0, 0, 0, 1}, {1, 0, 0, 0}, 0.5f, "cq slerp3 180");
    for (int i = 0; i < 500; ++i)
        runSlerp3(unitQuat(c), unitQuat(c), c.frand(-0.5f, 1.5f),
                  "cq slerp3 random");
}

DT_TEST(animation, cquaternion_get_euler,
        "_ZNK11CQuaternion3GetEPfS0_S0_") {
    using GetEulerFn = void (*)(const Quat*, float*, float*, float*);
    GetEulerFn oGE, rGE;
    if (!c.pair("_ZNK11CQuaternion3GetEPfS0_S0_", oGE, rGE)) return;
    auto run = [&](Quat q, const char* what) {
        float a[3] = {9, 9, 9}, b[3] = {9, 9, 9};
        oGE(&q, &a[0], &a[1], &a[2]);
        rGE(&q, &b[0], &b[1], &b[2]);
        c.expectMem(a, b, sizeof a, what);
    };
    run({0, 0, 0, 1}, "cq geteuler identity");
    run(axisAngle({1, 0, 0}, kPi), "cq geteuler 180x");
    run(axisAngle({0, 1, 0}, kPi / 2), "cq geteuler 90y");
    for (int i = 0; i < 400; ++i) run(unitQuat(c), "cq geteuler random");
}

// ---- RpAnimBlend / StdKeyHAnim keyframe callbacks -------------------
namespace {
// RpHAnimBlendInterpFrame 0x1C: q@0, t@0x10.
struct BlendFrame { Quat q; V3 t; };
// RpHAnimInterpFrame 0x30: keyFrame1/2@0/8, q@0x10, t@0x20, pad@0x2C.
// RpHAnimKeyFrame    0x30: prevFrame@0, time@8, pad@0xC, q@0x10,
//                          t@0x20, pad@0x2C (same q/t offsets).
struct InterpFrame {
    void* p1; void* p2; Quat q; V3 t; uint32_t pad;
};
static_assert(sizeof(BlendFrame) == 0x1C && sizeof(InterpFrame) == 0x30,
              "frame layout");
InterpFrame interpFrame(Quat q, V3 t) {
    InterpFrame f;
    fill(&f, sizeof f, 0x5A);
    f.p1 = f.p2 = nullptr;
    f.q = q; f.t = t;
    return f;
}
// Near-parallel partner: dot > 0.999 (lerp domain), or its negation
// (dot < -0.999, exercises the in-place negation quirk).
Quat nearParallel(dt::Ctx& c, Quat q, bool negate) {
    Quat p{q.x + c.frand(-0.01f, 0.01f), q.y + c.frand(-0.01f, 0.01f),
           q.z + c.frand(-0.01f, 0.01f), q.w + c.frand(-0.01f, 0.01f)};
    const double l = std::sqrt((double)p.x * p.x + (double)p.y * p.y +
                               (double)p.z * p.z + (double)p.w * p.w);
    const float s = (float)((negate ? -1.0 : 1.0) / l);
    return {p.x * s, p.y * s, p.z * s, p.w * s};
}
} // namespace

DT_TEST(animation, rp_animblend_keyframe,
        "_Z24RtAnimBlendKeyFrameApplyPvS_",
        "_Z30RpAnimBlendKeyFrameInterpolatePvS_S_fS_") {
    using ApplyFn = void (*)(void*, void*);
    using InterpFn = void (*)(void*, void*, void*, float, void*);
    ApplyFn oA, rA;
    InterpFn oI, rI;
    if (!c.pair("_Z24RtAnimBlendKeyFrameApplyPvS_", oA, rA)) return;
    if (!c.pair("_Z30RpAnimBlendKeyFrameInterpolatePvS_S_fS_", oI, rI)) return;

    auto runApply = [&](Quat q, V3 t, const char* what) {
        BlendFrame fa{q, t}, fb{q, t};
        Mat ma, mb;
        fill(&ma, sizeof ma, 0x5A); fill(&mb, sizeof mb, 0x5A);
        oA(&ma, &fa); rA(&mb, &fb);
        c.expectMem(&ma, &mb, sizeof(Mat), what);
        c.expectMem(&fa, &fb, sizeof(BlendFrame), what);
    };
    runApply({0, 0, 0, 1}, {1, 2, 3}, "apply identity");
    runApply(axisAngle({0, 0, 1}, kPi / 2), {-5, 0, 5}, "apply 90z");
    runApply({1.01f, 0, 0, 0}, {}, "apply at 1.01 bound");
    runApply({1.02f, 0, 0, 0}, {1, 1, 1}, "apply over bound zeroes quat");
    runApply({0, 0, 0, -2}, {1, 1, 1}, "apply w over bound");
    const float nan = std::nanf("");
    runApply({nan, 0, 0, 1}, {1, 2, 3}, "apply NaN component");
    runApply({0, 0, 0, 1}, {80000, 0, 0}, "apply huge pos resets");
    runApply({0, 0, 0, 1}, {nan, 0, 0}, "apply NaN pos resets");
    runApply({0, 0, 0, 0}, {}, "apply zero quat");
    for (int i = 0; i < 400; ++i)
        runApply(unitQuat(c), randV3(c, 100), "apply random");
    for (int i = 0; i < 200; ++i)
        runApply(randQuat(c, 1), randV3(c), "apply non-unit");

    // Quirk: inputs/time ignored, output is always identity frame.
    for (int i = 0; i < 50; ++i) {
        BlendFrame in1{randQuat(c), randV3(c)}, in2{randQuat(c), randV3(c)};
        BlendFrame in1b = in1, in2b = in2, outA, outB;
        fill(&outA, sizeof outA, 0x5A); fill(&outB, sizeof outB, 0x5A);
        const float t = c.frand(-10, 10);
        oI(&outA, &in1, &in2, t, nullptr);
        rI(&outB, &in1b, &in2b, t, nullptr);
        c.expectMem(&outA, &outB, sizeof(BlendFrame), "interp identity quirk");
        c.expectMem(&in1, &in1b, sizeof(BlendFrame), "interp in1 untouched");
        c.expectMem(&in2, &in2b, sizeof(BlendFrame), "interp in2 untouched");
    }
}

DT_TEST(animation, stdkey_keyframe,
        "_Z20RpHAnimKeyFrameApplyPvS_",
        "_Z26RpHAnimKeyFrameInterpolatePvS_S_fS_",
        "_Z20RpHAnimKeyFrameBlendPvS_S_f",
        "_Z23RpHAnimKeyFrameMulRecipPvS_",
        "_Z18RpHAnimKeyFrameAddPvS_S_") {
    using ApplyFn = void (*)(void*, void*);
    using InterpFn = void (*)(void*, void*, void*, float, void*);
    using BlendFn = void (*)(void*, void*, void*, float);
    using MulRecipFn = void (*)(void*, void*);
    using AddFn = void (*)(void*, void*, void*);
    ApplyFn oA, rA; InterpFn oI, rI; BlendFn oB, rB;
    MulRecipFn oM, rM; AddFn oAdd, rAdd;
    if (!c.pair("_Z20RpHAnimKeyFrameApplyPvS_", oA, rA)) return;
    if (!c.pair("_Z26RpHAnimKeyFrameInterpolatePvS_S_fS_", oI, rI)) return;
    if (!c.pair("_Z20RpHAnimKeyFrameBlendPvS_S_f", oB, rB)) return;
    if (!c.pair("_Z23RpHAnimKeyFrameMulRecipPvS_", oM, rM)) return;
    if (!c.pair("_Z18RpHAnimKeyFrameAddPvS_S_", oAdd, rAdd)) return;

    auto runApply = [&](Quat q, V3 t, const char* what) {
        InterpFrame fa = interpFrame(q, t), fb = fa;
        Mat ma, mb;
        fill(&ma, sizeof ma, 0x5A); fill(&mb, sizeof mb, 0x5A);
        oA(&ma, &fa); rA(&mb, &fb);
        c.expectMem(&ma, &mb, sizeof(Mat), what);
        c.expectMem(&fa, &fb, sizeof(InterpFrame), what);
    };
    runApply({0, 0, 0, 1}, {1, 2, 3}, "stdkey apply identity");
    runApply({0, 0, 0, 0}, {}, "stdkey apply zero");
    for (int i = 0; i < 300; ++i)
        runApply(unitQuat(c), randV3(c), "stdkey apply random");
    for (int i = 0; i < 100; ++i)
        runApply(randQuat(c, 2), randV3(c), "stdkey apply non-unit");

    // Blend/Interpolate in the lerp domain only (see file header).
    const float alphas[] = {0, 0.5f, 1, -0.5f, 2};
    auto runBlend = [&](Quat q1, Quat q2, float alpha, const char* what) {
        InterpFrame a1 = interpFrame(q1, randV3(c));
        InterpFrame a2 = interpFrame(q2, randV3(c));
        InterpFrame b1 = a1, b2 = a2, outA, outB;
        fill(&outA, sizeof outA, 0x5A); fill(&outB, sizeof outB, 0x5A);
        oB(&outA, &a1, &a2, alpha);
        rB(&outB, &b1, &b2, alpha);
        c.expectMem(&outA, &outB, sizeof(InterpFrame), what);
        c.expectMem(&a1, &b1, sizeof(InterpFrame), what);
        c.expectMem(&a2, &b2, sizeof(InterpFrame), what); // negation quirk
    };
    for (float alpha : alphas) {
        Quat q = unitQuat(c);
        runBlend(q, nearParallel(c, q, false), alpha, "blend near-parallel");
        runBlend(q, nearParallel(c, q, true), alpha, "blend antiparallel");
        runBlend(q, q, alpha, "blend identical");
    }
    for (int i = 0; i < 300; ++i) {
        Quat q = unitQuat(c);
        runBlend(q, nearParallel(c, q, i % 3 == 0), c.frand(-0.5f, 1.5f),
                 "blend random lerp-domain");
    }

    auto runInterp = [&](float t1, float t2, float time, bool negate,
                         const char* what) {
        Quat q = unitQuat(c);
        InterpFrame a1 = interpFrame(q, randV3(c));
        InterpFrame a2 = interpFrame(nearParallel(c, q, negate), randV3(c));
        poke<float>(&a1, 0x8, t1); // keyframe time field
        poke<float>(&a2, 0x8, t2);
        InterpFrame b1 = a1, b2 = a2, outA, outB;
        fill(&outA, sizeof outA, 0x5A); fill(&outB, sizeof outB, 0x5A);
        oI(&outA, &a1, &a2, time, nullptr);
        rI(&outB, &b1, &b2, time, nullptr);
        c.expectMem(&outA, &outB, sizeof(InterpFrame), what);
        c.expectMem(&a2, &b2, sizeof(InterpFrame), what);
    };
    runInterp(0.2f, 0.7f, 0.2f, false, "interp at start");
    runInterp(0.2f, 0.7f, 0.45f, false, "interp mid");
    runInterp(0.2f, 0.7f, 0.7f, true, "interp at end antiparallel");
    runInterp(0.2f, 0.7f, 1.2f, false, "interp extrapolated");
    runInterp(0.7f, 0.2f, 0.45f, false, "interp reversed times");
    for (int i = 0; i < 300; ++i) {
        const float t1 = c.frand(0, 2), t2 = t1 + c.frand(0.05f, 2);
        runInterp(t1, t2, c.frand(t1 - 0.5f, t2 + 0.5f), i % 3 == 0,
                  "interp random lerp-domain");
    }

    auto runAdd = [&](Quat q1, Quat q2, const char* what) {
        InterpFrame a1 = interpFrame(q1, randV3(c));
        InterpFrame a2 = interpFrame(q2, randV3(c));
        InterpFrame b1 = a1, b2 = a2, outA, outB;
        fill(&outA, sizeof outA, 0x5A); fill(&outB, sizeof outB, 0x5A);
        oAdd(&outA, &a1, &a2);
        rAdd(&outB, &b1, &b2);
        c.expectMem(&outA, &outB, sizeof(InterpFrame), what);
    };
    runAdd({0, 0, 0, 1}, {1, 2, 3, 4}, "add identity sign");
    runAdd({0, 0, 0, 0}, {1, 2, 3, 4}, "add zero");
    for (int i = 0; i < 300; ++i)
        runAdd(unitQuat(c), unitQuat(c), "add random");
    for (int i = 0; i < 100; ++i)
        runAdd(randQuat(c, 3), randQuat(c, 3), "add non-unit");

    auto runMulRecip = [&](Quat outQ, Quat inQ, const char* what) {
        InterpFrame aOut = interpFrame(outQ, randV3(c));
        InterpFrame aIn = interpFrame(inQ, randV3(c));
        InterpFrame bOut = aOut, bIn = aIn;
        oM(&aOut, &aIn);
        rM(&bOut, &bIn);
        c.expectMem(&aOut, &bOut, sizeof(InterpFrame), what);
        c.expectMem(&aIn, &bIn, sizeof(InterpFrame), what);
    };
    runMulRecip({0, 0, 0, 1}, {0, 0, 0, 1}, "mulrecip identity");
    runMulRecip({1, 2, 3, 4}, {0.001f, 0, 0, 0.001f}, "mulrecip tiny in");
    for (int i = 0; i < 300; ++i)
        runMulRecip(unitQuat(c), unitQuat(c), "mulrecip random");
    for (int i = 0; i < 100; ++i)
        runMulRecip(randQuat(c, 2), randQuat(c, 2), "mulrecip non-unit");
}

// ---- RtSlerp (matrix) ------------------------------------------------
namespace {
// RwMatrixTag pad words (flags/pad1/pad2/pad3) are not semantic;
// orig/rev normalize/lerp paths write them differently (r3 first
// diff @46 = pad2 byte). Zero them before comparing matrices.
void maskMatPads(Mat& m) { m.flags = m.pad1 = m.pad2 = m.pad3 = 0; }
} // namespace
DT_TEST(animation, rtslerp_matrix,
        "_Z17RtSlerpInitializeP7RtSlerpP11RwMatrixTagS2_",
        "_Z16RtSlerpGetMatrixP7RtSlerpP11RwMatrixTagf",
        "_Z14RtSlerpSetLerpP7RtSlerpi") {
    using InitFn = void* (*)(void*, Mat*, Mat*);
    using GetFn = Mat* (*)(void*, Mat*, float);
    using SetLerpFn = void (*)(void*, int32_t);
    InitFn oI, rI; GetFn oG, rG; SetLerpFn oS, rS;
    if (!c.pair("_Z17RtSlerpInitializeP7RtSlerpP11RwMatrixTagS2_", oI, rI)) return;
    if (!c.pair("_Z16RtSlerpGetMatrixP7RtSlerpP11RwMatrixTagf", oG, rG)) return;
    if (!c.pair("_Z14RtSlerpSetLerpP7RtSlerpi", oS, rS)) return;
    if (!setupRwEngine(c)) return;

    // RtSlerp 0x30: matRefMask@0, startMat@8, endMat@0x10, axis@0x18,
    // angle@0x24, useLerp@0x28. Twin fixtures own separate matrices.
    struct Fix {
        alignas(8) unsigned char slerp[0x30];
        Mat startBuf, endBuf;
    };
    auto run = [&](Mat start, Mat end, int32_t mask, const char* what) {
        Fix fa, fb;
        for (Fix* f : {&fa, &fb}) {
            fill(f->slerp, sizeof f->slerp, 0x5A);
            poke<int32_t>(f->slerp, 0x00, mask);
            poke<Mat*>(f->slerp, 0x08, &f->startBuf); // copy target
            poke<Mat*>(f->slerp, 0x10, &f->endBuf);
            fill(&f->startBuf, sizeof(Mat), 0x3C);
            fill(&f->endBuf, sizeof(Mat), 0x3C);
        }
        Mat sa = start, ea = end, sb = start, eb = end;
        void* ra = oI(fa.slerp, &sa, &ea);
        void* rb = rI(fb.slerp, &sb, &eb);
        c.expectEq(ra == fa.slerp, rb == fb.slerp, what);
        // Compare mask/axis/angle/useLerp (skip the two pointers).
        c.expectMem(fa.slerp, fb.slerp, 0x8, what);
        c.expectMem(fa.slerp + 0x18, fb.slerp + 0x18, 0x18, what);
        const Mat& startA = (mask & 1) ? sa : fa.startBuf;
        const Mat& startB = (mask & 1) ? sb : fb.startBuf;
        const Mat& endA = (mask & 2) ? ea : fa.endBuf;
        const Mat& endB = (mask & 2) ? eb : fb.endBuf;
        Mat sA = startA, sB = startB, eA = endA, eB = endB;
        maskMatPads(sA); maskMatPads(sB); maskMatPads(eA); maskMatPads(eB);
        c.expectMem(&sA, &sB, sizeof(Mat), what);
        c.expectMem(&eA, &eB, sizeof(Mat), what);

        const float deltas[] = {-0.5f, 0, 0.25f, 0.5f, 0.75f, 1, 1.5f};
        for (int round = 0; round < 3; ++round) {
            if (round == 1) { oS(fa.slerp, 0); rS(fb.slerp, 0); }
            if (round == 2) { oS(fa.slerp, 7); rS(fb.slerp, 7); }
            c.expectMem(fa.slerp + 0x28, fb.slerp + 0x28, 0x8, "setlerp");
            for (float d : deltas) {
                Mat outA, outB;
                fill(&outA, sizeof outA, 0x5A);
                fill(&outB, sizeof outB, 0x5A);
                Mat* ga = oG(fa.slerp, &outA, d);
                Mat* gb = rG(fb.slerp, &outB, d);
                c.expectEq(ga == &outA, gb == &outB, what);
                maskMatPads(outA); maskMatPads(outB);
                c.expectMem(&outA, &outB, sizeof(Mat), what);
            }
        }
    };
    Mat id = quatMat({0, 0, 0, 1}, {0, 0, 0});
    for (int32_t mask = 0; mask <= 3; ++mask) {
        run(id, id, mask, "slerp identity-identity");
        run(id, quatMat(axisAngle({0, 1, 0}, 0.5f), {1, 2, 3}), mask,
            "slerp small angle (lerp)");
        run(quatMat(axisAngle({1, 0, 0}, 2.8f), {-1, 0, 0}),
            quatMat(axisAngle({0, 0, 1}, -2.8f), {0, 5, 0}), mask,
            "slerp large angle");
    }
    for (int i = 0; i < 60; ++i)
        run(quatMat(unitQuat(c), randV3(c)), quatMat(unitQuat(c), randV3(c)),
            i % 4, "slerp random");
}

// ---- CAnimBlendSequence ----------------------------------------------
DT_TEST(animation, animblend_sequence,
        "_ZN18CAnimBlendSequenceC1Ev",
        "_ZN18CAnimBlendSequence7SetNameEPKc",
        "_ZN18CAnimBlendSequence10SetBoneTagEi",
        "_ZN18CAnimBlendSequence11GetDataSizeEb",
        "_ZN18CAnimBlendSequence12SetNumFramesEibbPh",
        "_ZN18CAnimBlendSequence21RemoveQuaternionFlipsEv") {
    // Sequence 0x10: nameHashKey/boneTag@0, bitsFlag u16@4,
    // numKeyFrames i16@6, keyFrames ptr@8.
    using CtorFn = void* (*)(void*);
    using SetNameFn = void (*)(void*, const char*);
    using SetBoneFn = void (*)(void*, int32_t);
    using DataSizeFn = uint32_t (*)(void*, bool);
    using SetNumFn = void (*)(void*, int32_t, bool, bool, unsigned char*);
    using FlipsFn = void (*)(void*);
    CtorFn oC, rC; SetNameFn oN, rN; SetBoneFn oB, rB;
    DataSizeFn oD, rD; SetNumFn oS, rS; FlipsFn oF, rF;
    if (!c.pair("_ZN18CAnimBlendSequenceC1Ev", oC, rC)) return;
    if (!c.pair("_ZN18CAnimBlendSequence7SetNameEPKc", oN, rN)) return;
    if (!c.pair("_ZN18CAnimBlendSequence10SetBoneTagEi", oB, rB)) return;
    if (!c.pair("_ZN18CAnimBlendSequence11GetDataSizeEb", oD, rD)) return;
    if (!c.pair("_ZN18CAnimBlendSequence12SetNumFramesEibbPh", oS, rS)) return;
    if (!c.pair("_ZN18CAnimBlendSequence21RemoveQuaternionFlipsEv", oF, rF)) return;

    struct Fix {
        alignas(8) unsigned char seq[0x10];
        alignas(8) unsigned char frames[8 * 32];
    };
    Fix fa, fb;
    auto cmpSeq = [&](const char* what) {
        c.expectMem(fa.seq, fb.seq, 0x8, what); // skip keyFrames pointer
    };
    for (Fix* f : {&fa, &fb}) {
        fill(f->seq, sizeof f->seq, 0x5A);
        fill(f->frames, sizeof f->frames, 0x3C);
    }
    oC(fa.seq); rC(fb.seq);
    c.expectMem(fa.seq, fb.seq, sizeof fa.seq, "seq ctor");

    const char* names[] = {"", "a", "Ped_Run", "run_player 123",
                           "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"};
    for (const char* n : names) {
        oN(fa.seq, n); rN(fb.seq, n);
        cmpSeq("seq setname");
    }
    const int32_t tags[] = {-1, 0, 5, 70000, -2};
    for (int32_t t : tags) {
        oB(fa.seq, t); rB(fb.seq, t);
        cmpSeq("seq setbonetag");
    }
    // SetNumFrames with external buffers only (null would allocate).
    struct NumCase { int32_t num; bool trans; bool comp; };
    const NumCase numCases[] = {{0, false, false}, {1, true, false},
                                {8, true, true}, {3, false, true},
                                {8, false, false}, {-1, true, false}};
    for (auto nc : numCases) {
        oS(fa.seq, nc.num, nc.trans, nc.comp, fa.frames);
        rS(fb.seq, nc.num, nc.trans, nc.comp, fb.frames);
        cmpSeq("seq setnumframes accumulate");
        c.expectEq(oD(fa.seq, false), rD(fb.seq, false), "seq datasize");
        c.expectEq(oD(fa.seq, true), rD(fb.seq, true), "seq datasize comp");
    }

    // RemoveQuaternionFlips, with and without translation stride.
    auto runFlips = [&](bool trans, int num, const char* what) {
        const int stride = trans ? 32 : 20;
        unsigned char src[8 * 32];
        fill(src, sizeof src, 0x3C);
        Quat prev = unitQuat(c);
        for (int i = 0; i < num; ++i) {
            Quat q = (i % 2 == 0) ? prev
                                  : Quat{-prev.x, -prev.y, -prev.z, -prev.w};
            if (i % 3 == 2) q = unitQuat(c);
            poke<Quat>(src + i * stride, 0, q);
            poke<float>(src + i * stride, 0x10, 0.1f * (i + 1));
            if (trans) poke<V3>(src + i * stride, 0x14, randV3(c));
            prev = q;
        }
        for (Fix* f : {&fa, &fb}) {
            fill(f->seq, sizeof f->seq, 0x5A);
            std::memcpy(f->frames, src, sizeof src);
        }
        oC(fa.seq); rC(fb.seq);
        oS(fa.seq, num, trans, false, fa.frames);
        rS(fb.seq, num, trans, false, fb.frames);
        oF(fa.seq); rF(fb.seq);
        cmpSeq(what);
        c.expectMem(fa.frames, fb.frames, sizeof fa.frames, what);
    };
    runFlips(true, 0, "flips num0");
    runFlips(true, 1, "flips num1");
    runFlips(true, 8, "flips trans");
    runFlips(false, 8, "flips notrans");
    for (int i = 0; i < 30; ++i) runFlips(i % 2 == 0, c.irand(2, 8), "flips random");
}

// ---- CAnimBlendNode on fabricated sequence/association ---------------
namespace {
// Node 0x20: theta@0, ooSinTheta@4, currentFrame i16@8,
// previousFrame i16@0xA, timeRemaining@0xC, sequence@0x10,
// association@0x18. Sequence 0x10 as above. Association 0x60:
// blendAmount@0x30, timeStep@0x40, bitsFlag u16@0x46 (the only
// fields the node reads). Keyframes: uncompressed stride 32 (trans)
// / 20 (no trans): quat@0, delta@0x10, trans@0x14; compressed
// stride 16/10: int16 quat@0, delta@8, trans@0xA.
struct NodeFix {
    alignas(8) unsigned char node[0x20];
    alignas(8) unsigned char seq[0x10];
    alignas(8) unsigned char assoc[0x60];
    alignas(8) unsigned char frames[8 * 32];
};
struct NodeSpec {
    uint16_t seqFlags = 0x3;   // 0x1 rotation, 0x2 translation
    uint16_t assocFlags = 0x3; // 0x1 playing, 0x2 repeat, 0x10 partial
    float blend = 0.8f;
    float timeStep = 0.05f;
    int num = 4;
    bool compressed = false;
    float deltas[8] = {0.2f, 0.3f, 0.1f, 0.4f, 0.25f, 0.15f, 0.35f, 0.2f};
};
int nodeStride(const NodeSpec& s) {
    return s.compressed ? ((s.seqFlags & 0x2) ? 16 : 10)
                        : ((s.seqFlags & 0x2) ? 32 : 20);
}
// Build identical keyframe bytes once, then twin fixtures around them.
void buildFrames(dt::Ctx& c, const NodeSpec& s, unsigned char* out) {
    fill(out, 8 * 32, 0x3C);
    const int stride = nodeStride(s);
    for (int i = 0; i < 8; ++i) {
        unsigned char* f = out + i * stride;
        Quat q = unitQuat(c);
        V3 t = randV3(c, 5);
        if (s.compressed) {
            const float comps[4] = {q.x, q.y, q.z, q.w};
            for (int k = 0; k < 4; ++k)
                poke<int16_t>(f, k * 2, (int16_t)(comps[k] * 4096.0f));
            poke<int16_t>(f, 8, (int16_t)(s.deltas[i] * 60.0f));
            if (s.seqFlags & 0x2) {
                poke<int16_t>(f, 0xA, (int16_t)(t.x * 1024.0f));
                poke<int16_t>(f, 0xC, (int16_t)(t.y * 1024.0f));
                poke<int16_t>(f, 0xE, (int16_t)(t.z * 1024.0f));
            }
        } else {
            poke<Quat>(f, 0, q);
            poke<float>(f, 0x10, s.deltas[i]);
            if (s.seqFlags & 0x2) poke<V3>(f, 0x14, t);
        }
    }
}
void initNodeFix(NodeFix& f, const NodeSpec& s,
                 const unsigned char* frameBytes) {
    fill(f.node, sizeof f.node, 0x5A);
    fill(f.seq, sizeof f.seq, 0x5A);
    fill(f.assoc, sizeof f.assoc, 0x5A);
    std::memcpy(f.frames, frameBytes, sizeof f.frames);
    poke<float>(f.node, 0x00, 0.0f);  // theta
    poke<float>(f.node, 0x04, 0.0f);  // ooSinTheta
    poke<int16_t>(f.node, 0x08, 1);   // currentFrame
    poke<int16_t>(f.node, 0x0A, 0);   // previousFrame
    poke<float>(f.node, 0x0C, s.deltas[1]); // timeRemaining
    poke<void*>(f.node, 0x10, f.seq);
    poke<void*>(f.node, 0x18, f.assoc);
    poke<uint32_t>(f.seq, 0x00, 0x12345678u);
    poke<uint16_t>(f.seq, 0x04, s.seqFlags);
    poke<int16_t>(f.seq, 0x06, (int16_t)s.num);
    poke<void*>(f.seq, 0x08, f.frames);
    poke<float>(f.assoc, 0x30, s.blend);
    poke<float>(f.assoc, 0x40, s.timeStep);
    poke<uint16_t>(f.assoc, 0x46, s.assocFlags);
}
void cmpNodeFix(dt::Ctx& c, const NodeFix& a, const NodeFix& b,
                const char* what) {
    c.expectMem(a.node, b.node, 0x10, what); // skip seq/assoc pointers
    c.expectMem(a.seq, b.seq, 0x8, what);
    c.expectMem(a.assoc, b.assoc, sizeof a.assoc, what);
    c.expectMem(a.frames, b.frames, sizeof a.frames, what);
}
using NodeBoolFn = bool (*)(void*);
using NodeVoidFn = void (*)(void*);
} // namespace

DT_TEST(animation, animblend_node_find_translate,
        "_ZN14CAnimBlendNode4InitEv",
        "_ZN14CAnimBlendNode12FindKeyFrameEf",
        "_ZN14CAnimBlendNode10CalcDeltasEv",
        "_ZN14CAnimBlendNode21GetCurrentTranslationER7CVectorf",
        "_ZN14CAnimBlendNode17GetEndTranslationER7CVectorf") {
    using FindFn = bool (*)(void*, float);
    using TransFn = void (*)(void*, V3*, float);
    NodeVoidFn oInit, rInit, oCalc, rCalc;
    FindFn oFind, rFind;
    TransFn oCur, rCur, oEnd, rEnd;
    if (!c.pair("_ZN14CAnimBlendNode4InitEv", oInit, rInit)) return;
    if (!c.pair("_ZN14CAnimBlendNode12FindKeyFrameEf", oFind, rFind)) return;
    if (!c.pair("_ZN14CAnimBlendNode10CalcDeltasEv", oCalc, rCalc)) return;
    if (!c.pair("_ZN14CAnimBlendNode21GetCurrentTranslationER7CVectorf", oCur, rCur)) return;
    if (!c.pair("_ZN14CAnimBlendNode17GetEndTranslationER7CVectorf", oEnd, rEnd)) return;

    {   // Init: theta/ooSinTheta untouched, pointers nulled.
        NodeFix fa, fb;
        fill(fa.node, sizeof fa.node, 0x5A);
        fill(fb.node, sizeof fb.node, 0x5A);
        oInit(fa.node); rInit(fb.node);
        c.expectMem(fa.node, fb.node, sizeof fa.node, "node init");
    }

    auto runFind = [&](const NodeSpec& s, float time, const char* what,
                       bool maskTheta = false) {
        unsigned char frameBytes[8 * 32];
        buildFrames(c, s, frameBytes);
        NodeFix fa, fb;
        initNodeFix(fa, s, frameBytes);
        initNodeFix(fb, s, frameBytes);
        c.expectEq(oFind(fa.node, time), rFind(fb.node, time), what);
        if (maskTheta) {
            // Single frame: theta=acos(self-dot~1); orig inline
            // acos approx leaves small nonzero, rev libm gives 0
            // (r3 sole fail). Mask theta/ooSinTheta only here.
            poke<float>(fa.node, 0x00, 0.0f);
            poke<float>(fa.node, 0x04, 0.0f);
            poke<float>(fb.node, 0x00, 0.0f);
            poke<float>(fb.node, 0x04, 0.0f);
        }
        cmpNodeFix(c, fa, fb, what);
        const float factors[] = {0, 0.5f, 1, 2, -1};
        for (float bf : factors) {
            V3 ta{9, 9, 9}, tb{9, 9, 9};
            oCur(fa.node, &ta, bf); rCur(fb.node, &tb, bf);
            c.expectMem(&ta, &tb, sizeof(V3), "node getcurrent");
            oEnd(fa.node, &ta, bf); rEnd(fb.node, &tb, bf);
            c.expectMem(&ta, &tb, sizeof(V3), "node getend");
        }
    };
    NodeSpec base;
    const float times[] = {0, 0.05f, 0.3f, 0.31f, 0.6f, 0.99f, 1.0f};
    for (float t : times) runFind(base, t, "find repeat");
    NodeSpec noRepeat = base; noRepeat.assocFlags = 0x1;
    for (float t : times) runFind(noRepeat, t, "find no-repeat");
    runFind(noRepeat, 5.0f, "find past end no-repeat");
    runFind(base, 2.5f, "find past end repeat wraps");
    NodeSpec one = base; one.num = 1;
    runFind(one, 0.5f, "find single frame", true);
    NodeSpec none = base; none.num = 0;
    {   // FindKeyFrame only: GetEndTranslation would read frame -1.
        unsigned char frameBytes[8 * 32];
        buildFrames(c, none, frameBytes);
        NodeFix fa, fb;
        initNodeFix(fa, none, frameBytes);
        initNodeFix(fb, none, frameBytes);
        c.expectEq(oFind(fa.node, 0.5f), rFind(fb.node, 0.5f), "find num0");
        cmpNodeFix(c, fa, fb, "find num0");
    }
    NodeSpec noTrans = base; noTrans.seqFlags = 0x1;
    runFind(noTrans, 0.45f, "find no-translation");
    NodeSpec noRot = base; noRot.seqFlags = 0x2;
    runFind(noRot, 0.45f, "find no-rotation");
    NodeSpec partial = base; partial.assocFlags = 0x13; // +0x10
    runFind(partial, 0.45f, "find partial blend flag");
    NodeSpec zeroBlend = base; zeroBlend.blend = 0;
    runFind(zeroBlend, 0.45f, "find zero blend");
    for (int i = 0; i < 40; ++i) {
        NodeSpec s = base;
        s.num = c.irand(2, 8);
        s.assocFlags = (i % 2) ? 0x3 : 0x1;
        for (float& d : s.deltas) d = c.frand(0.02f, 0.6f);
        runFind(s, c.frand(0, 2.0f), "find random");
    }

    // CalcDeltas directly: same frame, opposite quats, rot flag off.
    auto runCalc = [&](const NodeSpec& s, int16_t cur, int16_t prev,
                       bool negateCur, const char* what) {
        unsigned char frameBytes[8 * 32];
        buildFrames(c, s, frameBytes);
        if (negateCur) {
            // Near-opposite, not exact: CalcDeltas clamps dot
            // above at 1 only (fminnm @0x463318), so an exact
            // negation can round dot to < -1 and acosf yields
            // NaN on whichever side's summation order crosses
            // the boundary first (round-1 failure: orig theta
            // NaN vs rev pi). That is an original quirk, not a
            // reversed bug; scale 0.999 keeps dot safely > -1
            // while still exercising the theta ~ pi path.
            Quat p = peek<Quat>(frameBytes + prev * nodeStride(s), 0);
            poke<Quat>(frameBytes + cur * nodeStride(s), 0,
                       {-p.x * 0.999f, -p.y * 0.999f, -p.z * 0.999f,
                        -p.w * 0.999f});
        }
        NodeFix fa, fb;
        initNodeFix(fa, s, frameBytes);
        initNodeFix(fb, s, frameBytes);
        for (NodeFix* f : {&fa, &fb}) {
            poke<int16_t>(f->node, 0x08, cur);
            poke<int16_t>(f->node, 0x0A, prev);
        }
        oCalc(fa.node); rCalc(fb.node);
        cmpNodeFix(c, fa, fb, what);
    };
    runCalc(base, 1, 0, false, "calcdeltas");
    runCalc(base, 2, 2, false, "calcdeltas same frame");
    runCalc(base, 1, 0, true, "calcdeltas opposite");
    runCalc(noRot, 1, 0, false, "calcdeltas rot flag off");
    for (int i = 0; i < 40; ++i)
        runCalc(base, (int16_t)c.irand(0, 3), (int16_t)c.irand(0, 3),
                false, "calcdeltas random");
}

DT_TEST(animation, animblend_node_update_advance,
        "_ZN14CAnimBlendNode6UpdateER7CVectorR11CQuaternionf",
        "_ZN14CAnimBlendNode10UpdateTimeEv",
        "_ZN14CAnimBlendNode12NextKeyFrameEv",
        "_ZN14CAnimBlendNode18NextKeyFrameNoCalcEv") {
    using UpdateFn = bool (*)(void*, V3*, Quat*, float);
    UpdateFn oU, rU;
    NodeBoolFn oUT, rUT, oNext, rNext, oNoCalc, rNoCalc;
    if (!c.pair("_ZN14CAnimBlendNode6UpdateER7CVectorR11CQuaternionf", oU, rU)) return;
    if (!c.pair("_ZN14CAnimBlendNode10UpdateTimeEv", oUT, rUT)) return;
    if (!c.pair("_ZN14CAnimBlendNode12NextKeyFrameEv", oNext, rNext)) return;
    if (!c.pair("_ZN14CAnimBlendNode18NextKeyFrameNoCalcEv", oNoCalc, rNoCalc)) return;

    // Step both fixtures through Update repeatedly, comparing the
    // return, outputs and full fixture after every step.
    auto runUpdate = [&](const NodeSpec& s, int steps, const char* what) {
        unsigned char frameBytes[8 * 32];
        buildFrames(c, s, frameBytes);
        NodeFix fa, fb;
        initNodeFix(fa, s, frameBytes);
        initNodeFix(fb, s, frameBytes);
        // Seed theta/ooSinTheta as CalcDeltas would leave them.
        for (int i = 0; i < steps; ++i) {
            const float bf = 0.25f + 0.25f * (i % 4);
            V3 ta{9, 9, 9}, tb{9, 9, 9};
            Quat qa{9, 9, 9, 9}, qb{9, 9, 9, 9};
            c.expectEq(oU(fa.node, &ta, &qa, bf), rU(fb.node, &tb, &qb, bf),
                       what);
            c.expectMem(&ta, &tb, sizeof(V3), what);
            c.expectMem(&qa, &qb, sizeof(Quat), what);
            cmpNodeFix(c, fa, fb, what);
        }
    };
    NodeSpec base;
    runUpdate(base, 40, "update playing repeat");       // wraps
    NodeSpec noRepeat = base; noRepeat.assocFlags = 0x1;
    runUpdate(noRepeat, 40, "update playing no-repeat"); // ends, stays
    NodeSpec paused = base; paused.assocFlags = 0x2;
    runUpdate(paused, 5, "update not playing");
    NodeSpec zeroBlend = base; zeroBlend.blend = 0;
    runUpdate(zeroBlend, 10, "update zero blend");
    NodeSpec partial = base; partial.assocFlags = 0x13;
    runUpdate(partial, 20, "update partial flag");
    NodeSpec noTrans = base; noTrans.seqFlags = 0x1;
    runUpdate(noTrans, 20, "update no-translation");
    NodeSpec noRot = base; noRot.seqFlags = 0x2;
    runUpdate(noRot, 20, "update no-rotation");
    NodeSpec bigStep = base; bigStep.timeStep = 0.55f; // crosses frames
    runUpdate(bigStep, 10, "update big timestep");
    NodeSpec one = base; one.num = 1;
    runUpdate(one, 5, "update single frame");
    for (int i = 0; i < 20; ++i) {
        NodeSpec s = base;
        s.num = c.irand(2, 8);
        s.blend = c.frand(-0.5f, 1.5f);
        s.timeStep = c.frand(0.01f, 0.4f);
        s.assocFlags = (i % 2) ? 0x3 : 0x1;
        for (float& d : s.deltas) d = c.frand(0.02f, 0.6f);
        runUpdate(s, 15, "update random");
    }

    auto runAdvance = [&](const NodeSpec& s, NodeBoolFn oF, NodeBoolFn rF,
                          int steps, const char* what) {
        unsigned char frameBytes[8 * 32];
        buildFrames(c, s, frameBytes);
        NodeFix fa, fb;
        initNodeFix(fa, s, frameBytes);
        initNodeFix(fb, s, frameBytes);
        for (int i = 0; i < steps; ++i) {
            c.expectEq(oF(fa.node), rF(fb.node), what);
            cmpNodeFix(c, fa, fb, what);
        }
    };
    runAdvance(base, oUT, rUT, 40, "updatetime repeat");
    runAdvance(noRepeat, oUT, rUT, 40, "updatetime no-repeat");
    runAdvance(paused, oUT, rUT, 3, "updatetime not playing");
    runAdvance(base, oNext, rNext, 12, "nextkeyframe repeat");
    runAdvance(noRepeat, oNext, rNext, 12, "nextkeyframe no-repeat");
    runAdvance(base, oNoCalc, rNoCalc, 12, "nextkeyframe nocalc repeat");
    runAdvance(noRepeat, oNoCalc, rNoCalc, 12, "nextkeyframe nocalc end");
    NodeSpec zeroDelta = noRepeat;
    zeroDelta.deltas[2] = 0; // skipped over on the way to the end
    runAdvance(zeroDelta, oNext, rNext, 12, "nextkeyframe zero delta");
}

DT_TEST(animation, animblend_node_compressed,
        "_ZN14CAnimBlendNode16UpdateCompressedER7CVectorR11CQuaternionf",
        "_ZN14CAnimBlendNode22NextKeyFrameCompressedEv",
        "_ZN14CAnimBlendNode20CalcDeltasCompressedEv",
        "_ZN14CAnimBlendNode23SetupKeyFrameCompressedEv",
        "_ZN14CAnimBlendNode31GetCurrentTranslationCompressedER7CVectorf",
        "_ZN14CAnimBlendNode27GetEndTranslationCompressedER7CVectorf") {
    using UpdateFn = bool (*)(void*, V3*, Quat*, float);
    using TransFn = void (*)(void*, V3*, float);
    UpdateFn oU, rU;
    NodeBoolFn oNext, rNext, oSetup, rSetup;
    NodeVoidFn oCalc, rCalc;
    TransFn oCur, rCur, oEnd, rEnd;
    if (!c.pair("_ZN14CAnimBlendNode16UpdateCompressedER7CVectorR11CQuaternionf", oU, rU)) return;
    if (!c.pair("_ZN14CAnimBlendNode22NextKeyFrameCompressedEv", oNext, rNext)) return;
    if (!c.pair("_ZN14CAnimBlendNode20CalcDeltasCompressedEv", oCalc, rCalc)) return;
    if (!c.pair("_ZN14CAnimBlendNode23SetupKeyFrameCompressedEv", oSetup, rSetup)) return;
    if (!c.pair("_ZN14CAnimBlendNode31GetCurrentTranslationCompressedER7CVectorf", oCur, rCur)) return;
    if (!c.pair("_ZN14CAnimBlendNode27GetEndTranslationCompressedER7CVectorf", oEnd, rEnd)) return;

    NodeSpec base;
    base.compressed = true;
    base.seqFlags = 0x7; // rotation + translation + compressed

    auto runUpdate = [&](const NodeSpec& s, int steps, const char* what) {
        unsigned char frameBytes[8 * 32];
        buildFrames(c, s, frameBytes);
        NodeFix fa, fb;
        initNodeFix(fa, s, frameBytes);
        initNodeFix(fb, s, frameBytes);
        for (int i = 0; i < steps; ++i) {
            V3 ta{9, 9, 9}, tb{9, 9, 9};
            Quat qa{9, 9, 9, 9}, qb{9, 9, 9, 9};
            c.expectEq(oU(fa.node, &ta, &qa, 0.7f),
                       rU(fb.node, &tb, &qb, 0.7f), what);
            c.expectMem(&ta, &tb, sizeof(V3), what);
            c.expectMem(&qa, &qb, sizeof(Quat), what);
            cmpNodeFix(c, fa, fb, what);
            V3 ca{9, 9, 9}, cb{9, 9, 9};
            oCur(fa.node, &ca, 1.0f); rCur(fb.node, &cb, 1.0f);
            c.expectMem(&ca, &cb, sizeof(V3), "compressed getcurrent");
            oEnd(fa.node, &ca, 1.0f); rEnd(fb.node, &cb, 1.0f);
            c.expectMem(&ca, &cb, sizeof(V3), "compressed getend");
        }
    };
    runUpdate(base, 40, "compressed update repeat");
    NodeSpec noRepeat = base; noRepeat.assocFlags = 0x1;
    runUpdate(noRepeat, 40, "compressed update no-repeat");
    NodeSpec noTrans = base; noTrans.seqFlags = 0x5;
    runUpdate(noTrans, 20, "compressed update no-translation");
    NodeSpec noRot = base; noRot.seqFlags = 0x6;
    runUpdate(noRot, 20, "compressed update no-rotation");
    for (int i = 0; i < 15; ++i) {
        NodeSpec s = base;
        s.num = c.irand(2, 8);
        s.timeStep = c.frand(0.01f, 0.4f);
        s.assocFlags = (i % 2) ? 0x3 : 0x1;
        for (float& d : s.deltas) d = c.frand(0.05f, 0.6f);
        runUpdate(s, 15, "compressed update random");
    }

    auto runSimple = [&](const NodeSpec& s, NodeBoolFn oF, NodeBoolFn rF,
                         int steps, const char* what) {
        unsigned char frameBytes[8 * 32];
        buildFrames(c, s, frameBytes);
        NodeFix fa, fb;
        initNodeFix(fa, s, frameBytes);
        initNodeFix(fb, s, frameBytes);
        for (int i = 0; i < steps; ++i) {
            c.expectEq(oF(fa.node), rF(fb.node), what);
            cmpNodeFix(c, fa, fb, what);
        }
    };
    runSimple(base, oNext, rNext, 12, "compressed next repeat");
    runSimple(noRepeat, oNext, rNext, 12, "compressed next no-repeat");
    runSimple(base, oSetup, rSetup, 1, "compressed setup");
    NodeSpec one = base; one.num = 1;
    runSimple(one, oSetup, rSetup, 1, "compressed setup single");
    NodeSpec none = base; none.num = 0;
    runSimple(none, oSetup, rSetup, 1, "compressed setup num0");

    // CalcDeltasCompressed, including the in-place keyframe flip
    // when the dot product is negative.
    auto runCalc = [&](bool flip, const char* what) {
        unsigned char frameBytes[8 * 32];
        buildFrames(c, base, frameBytes);
        if (flip) { // cur = -prev (int16 re-encode path)
            for (int k = 0; k < 4; ++k) {
                const int16_t v = peek<int16_t>(frameBytes, k * 2);
                poke<int16_t>(frameBytes + nodeStride(base), k * 2,
                              (int16_t)-v);
            }
        }
        NodeFix fa, fb;
        initNodeFix(fa, base, frameBytes);
        initNodeFix(fb, base, frameBytes);
        oCalc(fa.node); rCalc(fb.node);
        cmpNodeFix(c, fa, fb, what);
    };
    runCalc(false, "compressed calcdeltas");
    runCalc(true, "compressed calcdeltas flip");
    for (int i = 0; i < 20; ++i) runCalc(i % 2 == 0, "compressed calcdeltas random");
}

// ---- CAnimBlendAssociation helpers ------------------------------------
namespace {
int g_cbCountA = 0, g_cbCountB = 0;
void countingCb(void*, void* data) { ++*static_cast<int*>(data); }
} // namespace

DT_TEST(animation, animblend_association_helpers,
        "_ZN21CAnimBlendAssociationC1Ev",
        "_ZN27CAnimBlendStaticAssociationC1Ev",
        "_ZN21CAnimBlendAssociation8SetBlendEff",
        "_ZN21CAnimBlendAssociation10SetBlendToEff",
        "_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_",
        "_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_",
        "_ZN21CAnimBlendAssociation7GetNodeEi",
        "_ZN21CAnimBlendAssociation11UpdateBlendEf",
        "_ZN21CAnimBlendAssociation10UpdateTimeEff",
        "_ZN21CAnimBlendAssociation14UpdateTimeStepEff") {
    // Association 0x60: vptr@0, list@8, numNodes i16@0x18, animGrp
    // i16@0x1A, nodes@0x20, hierarchy@0x28, blendAmount@0x30,
    // blendDelta@0x34, currentTime@0x38, speed@0x3C, timeStep@0x40,
    // animId i16@0x44, bitsFlag u16@0x46, cbType@0x48, cb@0x50,
    // cbData@0x58. Hierarchy 0x28: totalTime@0x18.
    using CtorFn = void* (*)(void*);
    using SetBlendFn = void (*)(void*, float, float);
    using SetCbFn = void (*)(void*, void*, void*);
    using GetNodeFn = void* (*)(void*, int32_t);
    using UpdateBlendFn = bool (*)(void*, float);
    using UpdateTimeFn = bool (*)(void*, float, float);
    using UpdateStepFn = void (*)(void*, float, float);
    CtorFn oC, rC, oSC, rSC;
    SetBlendFn oSB, rSB, oSBT, rSBT;
    SetCbFn oFC, rFC, oDC, rDC;
    GetNodeFn oGN, rGN;
    UpdateBlendFn oUB, rUB;
    UpdateTimeFn oUT, rUT;
    UpdateStepFn oUS, rUS;
    if (!c.pair("_ZN21CAnimBlendAssociationC1Ev", oC, rC)) return;
    if (!c.pair("_ZN27CAnimBlendStaticAssociationC1Ev", oSC, rSC)) return;
    if (!c.pair("_ZN21CAnimBlendAssociation8SetBlendEff", oSB, rSB)) return;
    if (!c.pair("_ZN21CAnimBlendAssociation10SetBlendToEff", oSBT, rSBT)) return;
    if (!c.pair("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_", oFC, rFC)) return;
    if (!c.pair("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_", oDC, rDC)) return;
    if (!c.pair("_ZN21CAnimBlendAssociation7GetNodeEi", oGN, rGN)) return;
    if (!c.pair("_ZN21CAnimBlendAssociation11UpdateBlendEf", oUB, rUB)) return;
    if (!c.pair("_ZN21CAnimBlendAssociation10UpdateTimeEff", oUT, rUT)) return;
    if (!c.pair("_ZN21CAnimBlendAssociation14UpdateTimeStepEff", oUS, rUS)) return;

    struct Fix {
        alignas(8) unsigned char assoc[0x60];
        alignas(8) unsigned char hier[0x28];
        alignas(8) unsigned char nodes[6 * 0x20];
    };
    Fix fa, fb;
    // Compare everything except vptr@0 and the fixture pointers
    // nodes@0x20 / hierarchy@0x28 (cb@0x50 compared only when asked:
    // after a finish callback fires it holds each side's own
    // DefaultAnimCB address).
    auto cmpAssoc = [&](bool cmpCb, const char* what) {
        c.expectMem(fa.assoc + 0x8, fb.assoc + 0x8, 0x18, what);
        c.expectMem(fa.assoc + 0x30, fb.assoc + 0x30,
                    cmpCb ? 0x30 : 0x20, what);
        if (!cmpCb)
            c.expectMem(fa.assoc + 0x58, fb.assoc + 0x58, 0x8, what);
    };
    auto setup = [&](float totalTime) {
        for (Fix* f : {&fa, &fb}) {
            fill(f->assoc, sizeof f->assoc, 0x5A);
            fill(f->hier, sizeof f->hier, 0x5A);
            fill(f->nodes, sizeof f->nodes, 0x3C);
        }
        oC(fa.assoc); rC(fb.assoc);
        cmpAssoc(true, "assoc ctor");
        for (Fix* f : {&fa, &fb}) {
            poke<void*>(f->assoc, 0x20, f->nodes);
            poke<void*>(f->assoc, 0x28, f->hier);
            poke<int16_t>(f->assoc, 0x18, 6);
            poke<float>(f->hier, 0x18, totalTime);
        }
    };

    {   // Static association default ctor (0x20, vptr differs).
        unsigned char sa[0x20], sb[0x20];
        fill(sa, sizeof sa, 0x5A); fill(sb, sizeof sb, 0x5A);
        oSC(sa); rSC(sb);
        c.expectMem(sa + 8, sb + 8, 0x18, "static assoc ctor");
    }

    setup(2.0f);
    const float blendCases[][2] = {{0, 0}, {0.5f, 0.1f}, {1, -1},
                                   {-0.5f, 2}, {2, -3}};
    for (auto bc : blendCases) {
        oSB(fa.assoc, bc[0], bc[1]); rSB(fb.assoc, bc[0], bc[1]);
        cmpAssoc(true, "assoc setblend");
        oSBT(fa.assoc, bc[1], bc[0]); rSBT(fb.assoc, bc[1], bc[0]);
        cmpAssoc(true, "assoc setblendto");
    }
    for (int i = 0; i < 100; ++i) {
        const float x = c.frand(-2, 2), y = c.frand(-2, 2);
        oSB(fa.assoc, x, y); rSB(fb.assoc, x, y);
        oSBT(fa.assoc, y, x); rSBT(fb.assoc, y, x);
        cmpAssoc(true, "assoc setblend random");
    }

    void* dummyData = reinterpret_cast<void*>(uintptr_t(0x1234));
    oFC(fa.assoc, reinterpret_cast<void*>(&countingCb), dummyData);
    rFC(fb.assoc, reinterpret_cast<void*>(&countingCb), dummyData);
    cmpAssoc(true, "assoc setfinishcallback");
    oDC(fa.assoc, nullptr, nullptr);
    rDC(fb.assoc, nullptr, nullptr);
    cmpAssoc(true, "assoc setdeletecallback");

    const int32_t nodeIdx[] = {0, 1, 5, -1};
    for (int32_t idx : nodeIdx) {
        void* na = oGN(fa.assoc, idx);
        void* nb = rGN(fb.assoc, idx);
        c.expectEq((long long)(static_cast<char*>(na) -
                               reinterpret_cast<char*>(fa.nodes)),
                   (long long)(static_cast<char*>(nb) -
                               reinterpret_cast<char*>(fb.nodes)),
                   "assoc getnode offset");
    }

    // UpdateBlend: clamps and fade-to-zero without the delete flag.
    struct BlendCase { float amount, delta, step; uint16_t flags; };
    const BlendCase ubCases[] = {
        {0.5f, 0.1f, 1, 0},   {0.9f, 0.5f, 1, 0},  {0.9f, -0.5f, -1, 0},
        {0.1f, -0.5f, 1, 0},  {0.0f, -0.5f, 1, 0}, {0.0f, 0.5f, 1, 0},
        {-0.5f, 0.5f, 0, 0},  {1.0f, 0.5f, 1, 0},  {0.5f, 0, 10, 0x4},
        {0.2f, -0.1f, 1, 0x4}, // flag 0x4 but does not reach zero
    };
    for (auto bc : ubCases) {
        setup(2.0f);
        for (Fix* f : {&fa, &fb}) {
            poke<float>(f->assoc, 0x30, bc.amount);
            poke<float>(f->assoc, 0x34, bc.delta);
            poke<uint16_t>(f->assoc, 0x46, bc.flags);
        }
        c.expectEq(oUB(fa.assoc, bc.step), rUB(fb.assoc, bc.step),
                   "assoc updateblend");
        cmpAssoc(true, "assoc updateblend");
    }
    {   // NaN blend amount with non-negative delta.
        setup(2.0f);
        const uint32_t nanBits = 0x7FC00000u;
        for (Fix* f : {&fa, &fb}) {
            poke<uint32_t>(f->assoc, 0x30, nanBits);
            poke<float>(f->assoc, 0x34, 0.5f);
        }
        c.expectEq(oUB(fa.assoc, 1), rUB(fb.assoc, 1), "updateblend NaN");
        cmpAssoc(true, "updateblend NaN");
    }
    for (int i = 0; i < 200; ++i) {
        setup(2.0f);
        const float amount = c.frand(-0.5f, 1.5f);
        const float delta = c.frand(-2, 2);
        const float step = c.frand(0, 1);
        for (Fix* f : {&fa, &fb}) {
            poke<float>(f->assoc, 0x30, amount);
            poke<float>(f->assoc, 0x34, delta);
        }
        c.expectEq(oUB(fa.assoc, step), rUB(fb.assoc, step),
                   "updateblend random");
        cmpAssoc(true, "updateblend random");
    }

    // UpdateTimeStep: paused / speed / flag 0x20 scaled by total time.
    struct StepCase { uint16_t flags; float speed, a, b; };
    const StepCase usCases[] = {
        {0, 1, 0.1f, 0.2f}, {0x1, 1, 0.1f, 0.2f}, {0x1, 2.5f, 0.1f, 9},
        {0x21, 1, 0.1f, 0.25f}, {0x21, 1, -0.1f, 0.25f},
    };
    for (auto sc : usCases) {
        setup(2.0f);
        for (Fix* f : {&fa, &fb}) {
            poke<uint16_t>(f->assoc, 0x46, sc.flags);
            poke<float>(f->assoc, 0x3C, sc.speed);
            poke<float>(f->assoc, 0x40, 7.0f); // sentinel timeStep
        }
        oUS(fa.assoc, sc.a, sc.b); rUS(fb.assoc, sc.a, sc.b);
        cmpAssoc(true, "assoc updatetimestep");
    }

    // UpdateTime: advance, wrap, clamp + arm blend-out, finish cb.
    struct TimeCase {
        uint16_t flags; float current, step; bool finishCb;
    };
    const TimeCase utCases[] = {
        {0, 0.5f, 0.1f, false},        // not playing
        {0x1, 0.5f, 0.1f, false},      // advance
        {0x1, 1.95f, 0.1f, false},     // clamp at end
        {0x3, 1.95f, 0.1f, false},     // repeat wrap
        {0x3, 1.95f, 5.0f, false},     // wrap subtracts only once
        {0x9, 1.95f, 0.1f, false},     // flag 0x8 arms blend-out
        {0x1, 2.0f, 0.1f, false},      // already at end: clears playing
        {0x1, 2.5f, 0.1f, false},      // past end
        {0x1, 1.95f, 0.1f, true},      // finish callback fires once
        {0x9, 1.95f, 0.1f, true},      // arm + callback
    };
    for (auto tc : utCases) {
        setup(2.0f);
        g_cbCountA = g_cbCountB = 0;
        for (Fix* f : {&fa, &fb}) {
            poke<uint16_t>(f->assoc, 0x46, tc.flags);
            poke<float>(f->assoc, 0x38, tc.current);
            poke<float>(f->assoc, 0x40, tc.step);
            poke<int32_t>(f->assoc, 0x48, 0); // ABCB_NONE
            poke<void*>(f->assoc, 0x50, nullptr);
            poke<void*>(f->assoc, 0x58, nullptr);
        }
        if (tc.finishCb) {
            oFC(fa.assoc, reinterpret_cast<void*>(&countingCb), &g_cbCountA);
            rFC(fb.assoc, reinterpret_cast<void*>(&countingCb), &g_cbCountB);
        }
        c.expectEq(oUT(fa.assoc, 0, 0), rUT(fb.assoc, 0, 0),
                   "assoc updatetime");
        cmpAssoc(!tc.finishCb, "assoc updatetime");
        c.expectEq(g_cbCountA, g_cbCountB, "assoc finish cb count");
        if (tc.finishCb) { // cb replaced by each side's DefaultAnimCB
            c.expectEq(peek<void*>(fa.assoc, 0x50) != nullptr,
                       peek<void*>(fb.assoc, 0x50) != nullptr,
                       "assoc finish cb replaced");
        }
    }
    for (int i = 0; i < 200; ++i) {
        setup(c.frand(0.5f, 4));
        const uint16_t flags = (uint16_t)(0x1 | (i % 2 ? 0x2 : 0) |
                                          (i % 3 == 0 ? 0x8 : 0));
        const float current = c.frand(0, 3), step = c.frand(0, 0.5f);
        for (Fix* f : {&fa, &fb}) {
            poke<uint16_t>(f->assoc, 0x46, flags);
            poke<float>(f->assoc, 0x38, current);
            poke<float>(f->assoc, 0x40, step);
            poke<int32_t>(f->assoc, 0x48, 0);
            poke<void*>(f->assoc, 0x50, nullptr);
            poke<void*>(f->assoc, 0x58, nullptr);
        }
        c.expectEq(oUT(fa.assoc, 1, 2), rUT(fb.assoc, 1, 2),
                   "updatetime random");
        cmpAssoc(true, "updatetime random");
    }
}
