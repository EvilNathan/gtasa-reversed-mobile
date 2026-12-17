// Differential A/B: MATHS group — CVector (matrix ops; Normalise pair is
// in test_core_vector.cpp), CMatrix, CQuaternion, CMaths, CGeneral,
// CRGBA, CCompressedMatrixNotAligned, free CrossProduct/Multiply3x3/
// Invert/operator*.
//
// CVector2D / CRect / CPoint have no out-of-line symbols in the ledger
// (inlined in the original), so there is nothing to A/B for them.
//
// ABI-level adapters only: local structs mirror the header layouts
// (CVector 0xC, CQuaternion 0x10, RwMatrixTag 0x40, CMatrix 0x50,
// CMatrixSerialize 0x48, CCompressedMatrixNotAligned 0x14, CRGBA 0x4);
// no source headers are included and no member/inline code is called.
// Outputs are pre-filled with a sentinel byte pattern so fields a
// function must leave untouched are compared too. Exceptions, where the
// original leaves bytes uninitialised and the reversed code writes its
// default-member-initialiser values (copy/serialize/Rw ctors: pads and
// m_pRwMat/m_owner; Invert-by-value: pads), those bytes are masked out
// and only the fields both sides define are compared bitwise.
//
// Safety: CMatrix dtor/Attach/Detach are only exercised with
// m_owner==0 or m_pRwMat==nullptr, so RwMatrixDestroy never runs on a
// stack buffer. (Round 1 crashed matrix_rw_attach: Detach DOES destroy
// an owned matrix — TERAMATI 0x5375F0 — and the adapter detached the
// stack Rw it had just attached with owner=1. The owner flag is now
// cleared before Detach; the destroy path itself is untestable here
// without a real RwMatrixCreate allocation.) The
// RwMatrixUpdate-calling functions get their own
// case (matrix_rw_push) so a hypothetical RW-global crash there cannot
// take the pure-copy cases down with it.
#include "../framework.h"
#include <limits>

namespace {

struct Vec { float x, y, z; };                       // CVector 0xC
struct Quat { float x, y, z, w; };                   // CQuaternion 0x10
struct Rw { float f[16]; };                          // RwMatrixTag 0x40
struct Mat {                                         // CMatrix 0x50
    float f[16];                                     // basis/pads/t/pad
    void* rw;                                        // 0x40 m_pRwMat
    uint32_t owner;                                  // 0x48 m_owner
};
struct Ser {                                         // CMatrixSerialize 0x48
    float f[16];
    uint32_t fake;                                   // 0x40
    bool owner;                                      // 0x44
};
struct Comp {                                        // CCompressedMatrixNotAligned 0x14
    float x, y, z;
    int8_t m[6];                                     // xx yx zx xy yy zy
};
static_assert(sizeof(Vec) == 0xC && sizeof(Quat) == 0x10 &&
              sizeof(Rw) == 0x40 && sizeof(Mat) == 0x50 &&
              sizeof(Ser) == 0x48 && sizeof(Comp) == 0x14, "layouts");

// Basis/translation float indices inside Mat/Rw f[16] (pads: 3,7,11,15).
constexpr int kBasis[12] = {0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14};

template <typename T> void sentinel(T& v) {
    auto* p = reinterpret_cast<unsigned char*>(&v);
    for (size_t i = 0; i < sizeof(T); ++i) p[i] = (unsigned char)(0x5A + i * 37);
}

Vec randVec(dt::Ctx& c, float lo = -10.f, float hi = 10.f) {
    return Vec{c.frand(lo, hi), c.frand(lo, hi), c.frand(lo, hi)};
}
Quat randQuat(dt::Ctx& c, float lo = -2.f, float hi = 2.f) {
    return Quat{c.frand(lo, hi), c.frand(lo, hi), c.frand(lo, hi), c.frand(lo, hi)};
}
Quat randUnitQuat(dt::Ctx& c) {
    Quat q = randQuat(c, -1.f, 1.f);
    double n = std::sqrt((double)q.x * q.x + (double)q.y * q.y +
                         (double)q.z * q.z + (double)q.w * q.w);
    if (n < 1e-6) return Quat{0, 0, 0, 1};
    float inv = (float)(1.0 / n);
    return Quat{q.x * inv, q.y * inv, q.z * inv, q.w * inv};
}
// Random matrix: basis+translation in [lo,hi], pads random too (they must
// be preserved/copied exactly), rw = same fake pointer value both sides
// (never dereferenced by the pure functions), owner random.
Mat randMat(dt::Ctx& c, float lo = -2.f, float hi = 2.f) {
    Mat m;
    for (float& v : m.f) v = c.frand(lo, hi);
    m.rw = reinterpret_cast<void*>((uintptr_t)0xABC0);
    m.owner = (uint32_t)c.irand(0, 3);
    return m;
}
Rw randRw(dt::Ctx& c, float lo = -2.f, float hi = 2.f) {
    Rw r;
    for (float& v : r.f) v = c.frand(lo, hi);
    return r;
}
// Rotation Rw from axis/angle (Rodrigues, test-side input generation).
Rw rotRw(float ax, float ay, float az, float ang) {
    Rw r;
    sentinel(r);
    float n = std::sqrt(ax * ax + ay * ay + az * az);
    if (n == 0) { ax = 1; n = 1; }
    ax /= n; ay /= n; az /= n;
    float co = std::cos(ang), si = std::sin(ang), t = 1.f - co;
    // columns right/up/at like CQuaternion::Get writes them
    r.f[0] = t * ax * ax + co;      r.f[1] = t * ax * ay + si * az;  r.f[2] = t * ax * az - si * ay;
    r.f[4] = t * ax * ay - si * az; r.f[5] = t * ay * ay + co;       r.f[6] = t * ay * az + si * ax;
    r.f[8] = t * ax * az + si * ay; r.f[9] = t * ay * az - si * ax;  r.f[10] = t * az * az + co;
    r.f[12] = r.f[13] = r.f[14] = 0.f;
    return r;
}

// Compare Mats with rw pointer masked (each side points at its own Rw).
void expectMatMaskRw(dt::Ctx& c, const Mat& a, const Mat& b, const char* what) {
    Mat x = a, y = b;
    x.rw = y.rw = nullptr;
    c.expectMem(&x, &y, sizeof(Mat), what);
}
// Compare only basis/translation + owner (pads/rw masked): ctor outputs.
void expectMatBasisOwner(dt::Ctx& c, const Mat& a, const Mat& b, const char* what) {
    Mat x = a, y = b;
    x.rw = y.rw = nullptr;
    x.f[3] = x.f[7] = x.f[11] = x.f[15] = 0.f;
    y.f[3] = y.f[7] = y.f[11] = y.f[15] = 0.f;
    c.expectMem(&x, &y, sizeof(Mat), what);
}

using FromMulFn = void (*)(Vec*, const Mat*, const Vec*);
using CrossFn = Vec (*)(const Vec*, const Vec*);
using MulMatVecFn = Vec (*)(const Mat*, const Vec*);
using MulVecMatFn = Vec (*)(const Vec*, const Mat*);
using MatCtorCopyFn = void (*)(Mat*, const Mat*);
using MatCtorSerFn = void (*)(Mat*, const Ser*);
using MatAssignFn = Mat* (*)(Mat*, const Mat*);
using MatAssignSerFn = Mat* (*)(Mat*, const Ser*);
using SerAssignFn = Ser* (*)(Ser*, const Mat*);
using MatCtorRwFn = void (*)(Mat*, Rw*, bool);
using MatVoidFn = void (*)(Mat*);
using CopyOnlyFn = void (*)(Mat*, const Mat*);
using MatVoidRwFn = void (*)(Mat*, Rw*);
using MatConstVoidRwFn = void (*)(const Mat*, Rw*);
using CopyToRwFn = Rw* (*)(const Mat*, Rw*);
using MatVoidFFn = void (*)(Mat*, float);
using MatVoidFFFFn = void (*)(Mat*, float, float, float);
using MatSetRotateQFn = void (*)(Mat*, const Quat*);
using MatForceUpFn = void (*)(Mat*, Vec);
using MatToEulerFn = void (*)(Mat*, float*, float*, float*, int);
using MatFromEulerFn = void (*)(Mat*, float, float, float, int);
using InvertFn = Mat (*)(const Mat*);
using InvertOutFn = Mat* (*)(const Mat*, Mat*);
using DecompressFn = void (*)(Comp*, Mat*);
using CompressFn = void (*)(Comp*, Mat*);
using QuatSetRwFn = void (*)(Quat*, const Rw*);
using QuatSetFFFFn = void (*)(Quat*, float, float, float);
using QuatSetAxisFn = void (*)(Quat*, Vec*, float);
using QuatGetRwFn = void (*)(const Quat*, Rw*);
using QuatGetFFFFn = void (*)(const Quat*, float*, float*, float*);
using QuatGetAxisFn = void (*)(const Quat*, Vec*, float*);
using QuatMulFn = void (*)(Quat*, const Quat*, const Quat*);
using QuatSlerp5Fn = void (*)(Quat*, const Quat*, const Quat*, float, float, float);
using QuatSlerp3Fn = void (*)(Quat*, const Quat*, const Quat*, float);
using Gen4Fn = float (*)(float, float, float, float);
using Gen1Fn = float (*)(float);
using Gen2Fn = float (*)(float, float);
using GenHeadingFn = uint16_t (*)(float, float);
using GenSolveFn = bool (*)(float, float, float, float*, float*);
using RgbaCtorFn = void (*)(unsigned char*, unsigned char, unsigned char,
                            unsigned char, unsigned char);
using VoidFn = void (*)();

} // namespace

DT_TEST(maths, vector_matrix_ops,
        "_ZN7CVector12FromMultiplyERK7CMatrixRKS_",
        "_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_",
        "_Z12CrossProductRK7CVectorS1_",
        "_Z11Multiply3x3RK7CMatrixRK7CVector",
        "_Z11Multiply3x3RK7CVectorRK7CMatrix",
        "_ZmlRK7CMatrixRK7CVector") {
    FromMulFn oFM, rFM, oFM3, rFM3;
    CrossFn oCross, rCross;
    MulMatVecFn oMulMV, rMulMV, oOpMul, rOpMul;
    MulVecMatFn oMulVM, rMulVM;
    if (!c.pair("_ZN7CVector12FromMultiplyERK7CMatrixRKS_", oFM, rFM)) return;
    if (!c.pair("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_", oFM3, rFM3)) return;
    if (!c.pair("_Z12CrossProductRK7CVectorS1_", oCross, rCross)) return;
    if (!c.pair("_Z11Multiply3x3RK7CMatrixRK7CVector", oMulMV, rMulMV)) return;
    if (!c.pair("_Z11Multiply3x3RK7CVectorRK7CMatrix", oMulVM, rMulVM)) return;
    if (!c.pair("_ZmlRK7CMatrixRK7CVector", oOpMul, rOpMul)) return;

    auto run = [&](const Mat& m, const Vec& v, const Vec& w, const char* tag) {
        Vec a, b;
        sentinel(a); sentinel(b);
        oFM(&a, &m, &v); rFM(&b, &m, &v);
        c.expectMem(&a, &b, sizeof(Vec), tag);
        sentinel(a); sentinel(b);
        oFM3(&a, &m, &v); rFM3(&b, &m, &v);
        c.expectMem(&a, &b, sizeof(Vec), tag);
        Vec cr1 = oCross(&v, &w), cr2 = rCross(&v, &w);
        c.expectMem(&cr1, &cr2, sizeof(Vec), tag);
        Vec m1 = oMulMV(&m, &v), m2 = rMulMV(&m, &v);
        c.expectMem(&m1, &m2, sizeof(Vec), tag);
        Vec n1 = oMulVM(&v, &m), n2 = rMulVM(&v, &m);
        c.expectMem(&n1, &n2, sizeof(Vec), tag);
        Vec p1 = oOpMul(&m, &v), p2 = rOpMul(&m, &v);
        c.expectMem(&p1, &p2, sizeof(Vec), tag);
    };
    Mat ident; sentinel(ident);
    for (int i = 0; i < 16; ++i) ident.f[i] = 0.f;
    ident.f[0] = ident.f[5] = ident.f[10] = 1.f;
    ident.rw = nullptr; ident.owner = 0;
    Mat zero; sentinel(zero);
    for (int i = 0; i < 16; ++i) zero.f[i] = 0.f;
    zero.rw = nullptr; zero.owner = 0;
    run(ident, Vec{1, 2, 3}, Vec{4, 5, 6}, "vecmat edge ident");
    run(zero, Vec{1, -2, 3}, Vec{0, 0, 0}, "vecmat edge zero");
    run(ident, Vec{0, 0, 0}, Vec{1e30f, -1e30f, 1e-30f}, "vecmat edge extremes");
    run(zero, Vec{-0.f, 0.f, -0.f}, Vec{1, 0, 0}, "vecmat edge signed zero");
    for (int i = 0; i < 2000; ++i) {
        Mat m = randMat(c);
        run(m, randVec(c), randVec(c), "vecmat random");
    }
    for (int i = 0; i < 500; ++i) {  // wide dynamic range
        Mat m = randMat(c, -1e6f, 1e6f);
        run(m, randVec(c, -1e-6f, 1e-6f), randVec(c, -1e6f, 1e6f), "vecmat wide");
    }
}

DT_TEST(maths, matrix_copy_assign,
        "_ZN7CMatrixC1ERKS_",
        "_ZN7CMatrixC2ERKS_",
        "_ZN7CMatrixC1ERK16CMatrixSerialize",
        "_ZN7CMatrixC2ERK16CMatrixSerialize",
        "_ZN7CMatrixaSERKS_",
        "_ZN7CMatrixaSERK16CMatrixSerialize",
        "_ZN16CMatrixSerializeaSERK7CMatrix",
        "_ZN7CMatrix14CopyOnlyMatrixERKS_",
        "_ZN7CMatrixpLERKS_") {
    MatCtorCopyFn oC1, rC1, oC2, rC2;
    MatCtorSerFn oCS1, rCS1, oCS2, rCS2;
    MatAssignFn oAs, rAs, oPlus, rPlus;
    CopyOnlyFn oCO, rCO;
    MatAssignSerFn oAsSer, rAsSer;
    SerAssignFn oSerAs, rSerAs;
    if (!c.pair("_ZN7CMatrixC1ERKS_", oC1, rC1)) return;
    if (!c.pair("_ZN7CMatrixC2ERKS_", oC2, rC2)) return;
    if (!c.pair("_ZN7CMatrixC1ERK16CMatrixSerialize", oCS1, rCS1)) return;
    if (!c.pair("_ZN7CMatrixC2ERK16CMatrixSerialize", oCS2, rCS2)) return;
    if (!c.pair("_ZN7CMatrixaSERKS_", oAs, rAs)) return;
    if (!c.pair("_ZN7CMatrixaSERK16CMatrixSerialize", oAsSer, rAsSer)) return;
    if (!c.pair("_ZN16CMatrixSerializeaSERK7CMatrix", oSerAs, rSerAs)) return;
    if (!c.pair("_ZN7CMatrix14CopyOnlyMatrixERKS_", oCO, rCO)) return;
    if (!c.pair("_ZN7CMatrixpLERKS_", oPlus, rPlus)) return;

    for (int i = 0; i < 1000; ++i) {
        Mat src = randMat(c);
        Ser ssrc; sentinel(ssrc);
        for (float& v : ssrc.f) v = c.frand();
        ssrc.fake = (uint32_t)c.irand(0, 100000);
        ssrc.owner = c.irand(0, 1) != 0;

        // Copy ctors: only the 0x40 block is defined by both sides.
        Mat a, b; sentinel(a); sentinel(b);
        oC1(&a, &src); rC1(&b, &src);
        c.expectMem(&a, &b, 0x40, "Mat copy ctor C1 block");
        sentinel(a); sentinel(b);
        oC2(&a, &src); rC2(&b, &src);
        c.expectMem(&a, &b, 0x40, "Mat copy ctor C2 block");
        sentinel(a); sentinel(b);
        oCS1(&a, &ssrc); rCS1(&b, &ssrc);
        c.expectMem(&a, &b, 0x40, "Mat ser ctor C1 block");
        sentinel(a); sentinel(b);
        oCS2(&a, &ssrc); rCS2(&b, &ssrc);
        c.expectMem(&a, &b, 0x40, "Mat ser ctor C2 block");

        // operator= unattached (rw=nullptr): full struct, owner kept.
        Mat da = randMat(c), db = da;
        da.rw = db.rw = nullptr;
        Mat* ra = oAs(&da, &src);
        Mat* rb = rAs(&db, &src);
        c.check(ra == &da && rb == &db, "Mat op= returns this");
        c.expectMem(&da, &db, sizeof(Mat), "Mat op= unattached");
        da = randMat(c); db = da; da.rw = db.rw = nullptr;
        ra = oAsSer(&da, &ssrc); rb = rAsSer(&db, &ssrc);
        c.check(ra == &da && rb == &db, "Mat op=ser returns this");
        c.expectMem(&da, &db, sizeof(Mat), "Mat op=ser unattached");

        // Serialize op=: 0x40 copied, fake zeroed, owner byte untouched.
        Ser sa, sb; sentinel(sa); sentinel(sb);
        Ser* pa = oSerAs(&sa, &src);
        Ser* pb = rSerAs(&sb, &src);
        c.check(pa == &sa && pb == &sb, "Ser op= returns this");
        c.expectMem(&sa, &sb, sizeof(Ser), "Ser op=");

        // CopyOnlyMatrix: block only, rw/owner untouched (fake ptr kept).
        da = randMat(c); db = da;
        oCO(&da, &src); rCO(&db, &src);
        c.expectMem(&da, &db, sizeof(Mat), "CopyOnlyMatrix");

        // operator+=: 12 floats added, pads/rw/owner untouched.
        da = randMat(c); db = da;
        ra = oPlus(&da, &src); rb = rPlus(&db, &src);
        c.check(ra == &da && rb == &db, "Mat op+= returns this");
        c.expectMem(&da, &db, sizeof(Mat), "Mat op+=");
    }
    // Self-assign / self-add edge.
    Mat sa = randMat(c), sb = sa;
    sa.rw = sb.rw = nullptr;
    oAs(&sa, &sa); rAs(&sb, &sb);
    c.expectMem(&sa, &sb, sizeof(Mat), "Mat op= self");
    sa = randMat(c); sb = sa;
    oPlus(&sa, &sa); rPlus(&sb, &sb);
    c.expectMem(&sa, &sb, sizeof(Mat), "Mat op+= self");
}

DT_TEST(maths, matrix_rw_attach,
        "_ZN7CMatrixC1EP11RwMatrixTagb",
        "_ZN7CMatrixC2EP11RwMatrixTagb",
        "_ZN7CMatrix6AttachEP11RwMatrixTagb",
        "_ZN7CMatrix6DetachEv",
        "_ZN7CMatrix6UpdateEv",
        "_ZN7CMatrix12UpdateMatrixEP11RwMatrixTag",
        "_ZN7CMatrixD1Ev",
        "_ZN7CMatrixD2Ev") {
    MatCtorRwFn oCR1, rCR1, oCR2, rCR2, oAttach, rAttach;
    MatVoidFn oDetach, rDetach, oUpdate, rUpdate, oD1, rD1, oD2, rD2;
    MatVoidRwFn oUpdMat, rUpdMat;
    if (!c.pair("_ZN7CMatrixC1EP11RwMatrixTagb", oCR1, rCR1)) return;
    if (!c.pair("_ZN7CMatrixC2EP11RwMatrixTagb", oCR2, rCR2)) return;
    if (!c.pair("_ZN7CMatrix6AttachEP11RwMatrixTagb", oAttach, rAttach)) return;
    if (!c.pair("_ZN7CMatrix6DetachEv", oDetach, rDetach)) return;
    if (!c.pair("_ZN7CMatrix6UpdateEv", oUpdate, rUpdate)) return;
    if (!c.pair("_ZN7CMatrix12UpdateMatrixEP11RwMatrixTag", oUpdMat, rUpdMat)) return;
    if (!c.pair("_ZN7CMatrixD1Ev", oD1, rD1)) return;
    if (!c.pair("_ZN7CMatrixD2Ev", oD2, rD2)) return;

    for (int i = 0; i < 1000; ++i) {
        Rw rwA = randRw(c), rwB = rwA;
        bool owner = c.irand(0, 1) != 0;

        // Ctor from Rw: basis/t + rw ptr + owner defined; pads masked.
        Mat a, b; sentinel(a); sentinel(b);
        oCR1(&a, &rwA, owner); rCR1(&b, &rwB, owner);
        c.check(a.rw == &rwA && b.rw == &rwB, "Mat Rw ctor C1 ptr");
        expectMatBasisOwner(c, a, b, "Mat Rw ctor C1");
        sentinel(a); sentinel(b);
        oCR2(&a, &rwA, owner); rCR2(&b, &rwB, owner);
        c.check(a.rw == &rwA && b.rw == &rwB, "Mat Rw ctor C2 ptr");
        expectMatBasisOwner(c, a, b, "Mat Rw ctor C2");
        c.expectMem(&rwA, &rwB, sizeof(Rw), "Mat Rw ctor leaves Rw");

        // Attach (previous owner=0 / rw=nullptr: no destroy), then
        // Update pulls (possibly mutated) Rw values back in, Detach.
        a = randMat(c); b = a;
        a.rw = b.rw = nullptr; a.owner = b.owner = 0;
        oAttach(&a, &rwA, owner); rAttach(&b, &rwB, owner);
        c.check(a.rw == &rwA && b.rw == &rwB, "Attach ptr");
        expectMatMaskRw(c, a, b, "Attach");
        for (int k : kBasis) { rwA.f[k] = c.frand(); rwB.f[k] = rwA.f[k]; }
        oUpdate(&a); rUpdate(&b);
        expectMatMaskRw(c, a, b, "Update pull");
        // Detach destroys an owned RwMatrix (both sides): the stack
        // buffers must not be owned at this point. Owner-store was
        // already compared above via expectMatMaskRw.
        a.owner = b.owner = 0;
        oDetach(&a); rDetach(&b);
        c.check(a.rw == nullptr && b.rw == nullptr, "Detach nulls ptr");
        c.expectMem(&a, &b, sizeof(Mat), "Detach");

        // Attach with previous owner=1 but rw=nullptr: still no destroy.
        a = randMat(c); b = a;
        a.rw = b.rw = nullptr; a.owner = b.owner = 1;
        oAttach(&a, &rwA, false); rAttach(&b, &rwB, false);
        expectMatMaskRw(c, a, b, "Attach prev owner null rw");
        oDetach(&a); rDetach(&b);
        c.expectMem(&a, &b, sizeof(Mat), "Detach after reattach");

        // UpdateMatrix: pull from given Rw without attaching.
        a = randMat(c); b = a;
        oUpdMat(&a, &rwA); rUpdMat(&b, &rwB);
        c.expectMem(&a, &b, sizeof(Mat), "UpdateMatrix");

        // Dtor, non-owning variants only: struct must be untouched.
        a = randMat(c); b = a; a.rw = b.rw = nullptr; a.owner = b.owner = 1;
        oD1(&a); rD1(&b);
        c.expectMem(&a, &b, sizeof(Mat), "Mat dtor D1 owner null rw");
        a = randMat(c); b = a; a.owner = b.owner = 0;  // fake rw ptr, not owned
        oD2(&a); rD2(&b);
        c.expectMem(&a, &b, sizeof(Mat), "Mat dtor D2 not owner");
    }
}

DT_TEST(maths, matrix_rw_push,
        "_ZN7CMatrix8AttachRWEP11RwMatrixTagb",
        "_ZNK7CMatrix8UpdateRWEv",
        "_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag",
        "_ZNK7CMatrix14CopyToRwMatrixEP11RwMatrixTag") {
    // These call RwMatrixUpdate on the target buffer (both sides end up
    // in the original RW code: the reversed lib leaves it external).
    MatCtorRwFn oAttachRW, rAttachRW;
    MatVoidFn oUpdateRW, rUpdateRW;
    MatConstVoidRwFn oUpdRwMat, rUpdRwMat;
    CopyToRwFn oCopyTo, rCopyTo;
    MatAssignFn oAs, rAs;  // attached op= push, symbol listed in copy case
    if (!c.pair("_ZN7CMatrix8AttachRWEP11RwMatrixTagb", oAttachRW, rAttachRW)) return;
    if (!c.pair("_ZNK7CMatrix8UpdateRWEv", oUpdateRW, rUpdateRW)) return;
    if (!c.pair("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", oUpdRwMat, rUpdRwMat)) return;
    if (!c.pair("_ZNK7CMatrix14CopyToRwMatrixEP11RwMatrixTag", oCopyTo, rCopyTo)) return;
    if (!c.pair("_ZN7CMatrixaSERKS_", oAs, rAs)) return;

    for (int i = 0; i < 1000; ++i) {
        Mat a = randMat(c), b = a;
        a.rw = b.rw = nullptr; a.owner = b.owner = 0;
        Rw rwA = randRw(c), rwB = rwA;
        bool owner = c.irand(0, 1) != 0;
        oAttachRW(&a, &rwA, owner); rAttachRW(&b, &rwB, owner);
        c.check(a.rw == &rwA && b.rw == &rwB, "AttachRW ptr");
        expectMatMaskRw(c, a, b, "AttachRW mat");
        c.expectMem(&rwA, &rwB, sizeof(Rw), "AttachRW rw buffer");

        // Mutate both Mats identically, push via UpdateRW.
        for (int k : kBasis) { a.f[k] = c.frand(); b.f[k] = a.f[k]; }
        oUpdateRW(&a); rUpdateRW(&b);
        c.expectMem(&rwA, &rwB, sizeof(Rw), "UpdateRW rw buffer");

        // UpdateRwMatrix / CopyToRwMatrix to fresh buffers.
        Rw rwC = randRw(c), rwD = rwC;
        oUpdRwMat(&a, &rwC); rUpdRwMat(&b, &rwD);
        c.expectMem(&rwC, &rwD, sizeof(Rw), "UpdateRwMatrix buffer");
        rwC = randRw(c); rwD = rwC;
        Rw* pa = oCopyTo(&a, &rwC);
        Rw* pb = rCopyTo(&b, &rwD);
        c.check(pa == &rwC && pb == &rwD, "CopyToRwMatrix returns arg");
        c.expectMem(&rwC, &rwD, sizeof(Rw), "CopyToRwMatrix buffer");

        // operator= with attached Rw pushes block + RwMatrixUpdate.
        Mat src = randMat(c);
        oAs(&a, &src); rAs(&b, &src);
        expectMatMaskRw(c, a, b, "Mat op= attached mat");
        c.expectMem(&rwA, &rwB, sizeof(Rw), "Mat op= attached rw buffer");
    }
    // Null variants: AttachRW(nullptr) detaches, UpdateRW unattached no-op.
    for (int i = 0; i < 100; ++i) {
        Mat a = randMat(c), b = a;
        a.rw = b.rw = nullptr; a.owner = b.owner = 0;
        oAttachRW(&a, nullptr, true); rAttachRW(&b, nullptr, true);
        c.expectMem(&a, &b, sizeof(Mat), "AttachRW nullptr");
        oUpdateRW(&a); rUpdateRW(&b);
        c.expectMem(&a, &b, sizeof(Mat), "UpdateRW unattached");
    }
}

DT_TEST(maths, matrix_setters,
        "_ZN7CMatrix8SetUnityEv",
        "_ZN7CMatrix16ResetOrientationEv",
        "_ZN7CMatrix8SetScaleEf",
        "_ZN7CMatrix8SetScaleEfff",
        "_ZN7CMatrix12SetTranslateEfff",
        "_ZN7CMatrix16SetTranslateOnlyEfff",
        "_ZN7CMatrix14SetRotateXOnlyEf",
        "_ZN7CMatrix14SetRotateYOnlyEf",
        "_ZN7CMatrix14SetRotateZOnlyEf",
        "_ZN7CMatrix10SetRotateXEf",
        "_ZN7CMatrix10SetRotateYEf",
        "_ZN7CMatrix10SetRotateZEf",
        "_ZN7CMatrix9SetRotateEfff",
        "_ZN7CMatrix9SetRotateERK11CQuaternion") {
    MatVoidFn oUnity, rUnity, oReset, rReset;
    MatVoidFFn oScale1, rScale1, oRXO, rRXO, oRYO, rRYO, oRZO, rRZO;
    MatVoidFFn oRX, rRX, oRY, rRY, oRZ, rRZ;
    MatVoidFFFFn oScale3, rScale3, oTrans, rTrans, oTransOnly, rTransOnly;
    MatVoidFFFFn oRot3, rRot3;
    MatSetRotateQFn oRotQ, rRotQ;
    if (!c.pair("_ZN7CMatrix8SetUnityEv", oUnity, rUnity)) return;
    if (!c.pair("_ZN7CMatrix16ResetOrientationEv", oReset, rReset)) return;
    if (!c.pair("_ZN7CMatrix8SetScaleEf", oScale1, rScale1)) return;
    if (!c.pair("_ZN7CMatrix8SetScaleEfff", oScale3, rScale3)) return;
    if (!c.pair("_ZN7CMatrix12SetTranslateEfff", oTrans, rTrans)) return;
    if (!c.pair("_ZN7CMatrix16SetTranslateOnlyEfff", oTransOnly, rTransOnly)) return;
    if (!c.pair("_ZN7CMatrix14SetRotateXOnlyEf", oRXO, rRXO)) return;
    if (!c.pair("_ZN7CMatrix14SetRotateYOnlyEf", oRYO, rRYO)) return;
    if (!c.pair("_ZN7CMatrix14SetRotateZOnlyEf", oRZO, rRZO)) return;
    if (!c.pair("_ZN7CMatrix10SetRotateXEf", oRX, rRX)) return;
    if (!c.pair("_ZN7CMatrix10SetRotateYEf", oRY, rRY)) return;
    if (!c.pair("_ZN7CMatrix10SetRotateZEf", oRZ, rRZ)) return;
    if (!c.pair("_ZN7CMatrix9SetRotateEfff", oRot3, rRot3)) return;
    if (!c.pair("_ZN7CMatrix9SetRotateERK11CQuaternion", oRotQ, rRotQ)) return;

    const float angles[] = {0.f, -0.f, 1.5707964f, -1.5707964f, 3.1415927f,
                            6.2831855f, 100.f, -100.f, 1e-6f, 1e6f};
    for (int i = 0; i < 1000; ++i) {
        Mat base = randMat(c);
        float ang = (i < 10) ? angles[i] : c.frand(-20.f, 20.f);
        float x = c.frand(), y = c.frand(), z = c.frand();
        Quat q = (i % 3 == 0) ? randUnitQuat(c) : randQuat(c);
        if (i == 0) q = Quat{0, 0, 0, 1};
        if (i == 1) q = Quat{0, 0, 0, 0};
        Mat a, b;
        auto cmp = [&](const char* what) {
            c.expectMem(&a, &b, sizeof(Mat), what);
        };
        a = b = base; oUnity(&a); rUnity(&b); cmp("SetUnity");
        a = b = base; oReset(&a); rReset(&b); cmp("ResetOrientation");
        a = b = base; oScale1(&a, x); rScale1(&b, x); cmp("SetScale f");
        a = b = base; oScale3(&a, x, y, z); rScale3(&b, x, y, z); cmp("SetScale fff");
        a = b = base; oTrans(&a, x, y, z); rTrans(&b, x, y, z); cmp("SetTranslate");
        a = b = base; oTransOnly(&a, x, y, z); rTransOnly(&b, x, y, z); cmp("SetTranslateOnly");
        a = b = base; oRXO(&a, ang); rRXO(&b, ang); cmp("SetRotateXOnly");
        a = b = base; oRYO(&a, ang); rRYO(&b, ang); cmp("SetRotateYOnly");
        a = b = base; oRZO(&a, ang); rRZO(&b, ang); cmp("SetRotateZOnly");
        a = b = base; oRX(&a, ang); rRX(&b, ang); cmp("SetRotateX");
        a = b = base; oRY(&a, ang); rRY(&b, ang); cmp("SetRotateY");
        a = b = base; oRZ(&a, ang); rRZ(&b, ang); cmp("SetRotateZ");
        a = b = base; oRot3(&a, ang, x * 0.1f, y * 0.1f);
        rRot3(&b, ang, x * 0.1f, y * 0.1f); cmp("SetRotate fff");
        a = b = base; oRotQ(&a, &q); rRotQ(&b, &q); cmp("SetRotate quat");
    }
}

DT_TEST(maths, matrix_rotate,
        "_ZN7CMatrix7RotateXEf",
        "_ZN7CMatrix7RotateYEf",
        "_ZN7CMatrix7RotateZEf",
        "_ZN7CMatrix6RotateEfff",
        "_ZN7CMatrix15ReorthogonaliseEv",
        "_ZN7CMatrix13ForceUpVectorE7CVector",
        "_ZN7CMatrix14CheckIntegrityEv") {
    MatVoidFFn oRX, rRX, oRY, rRY, oRZ, rRZ;
    MatVoidFFFFn oRot, rRot;
    MatVoidFn oReorth, rReorth, oCheck, rCheck;
    MatForceUpFn oForce, rForce;
    if (!c.pair("_ZN7CMatrix7RotateXEf", oRX, rRX)) return;
    if (!c.pair("_ZN7CMatrix7RotateYEf", oRY, rRY)) return;
    if (!c.pair("_ZN7CMatrix7RotateZEf", oRZ, rRZ)) return;
    if (!c.pair("_ZN7CMatrix6RotateEfff", oRot, rRot)) return;
    if (!c.pair("_ZN7CMatrix15ReorthogonaliseEv", oReorth, rReorth)) return;
    if (!c.pair("_ZN7CMatrix13ForceUpVectorE7CVector", oForce, rForce)) return;
    if (!c.pair("_ZN7CMatrix14CheckIntegrityEv", oCheck, rCheck)) return;

    const float angles[] = {0.f, 1.5707964f, 3.1415927f, -3.1415927f,
                            6.2831855f, 100.f, 1e6f, -1e-6f};
    for (int i = 0; i < 1000; ++i) {
        Mat base = randMat(c);
        float ang = (i < 8) ? angles[i] : c.frand(-20.f, 20.f);
        Vec up = randVec(c, -2.f, 2.f);
        if (i == 0) up = Vec{0, 1, 0};
        if (i == 1) up = Vec{0, 0, 0};
        Mat a, b;
        a = b = base; oRX(&a, ang); rRX(&b, ang);
        c.expectMem(&a, &b, sizeof(Mat), "RotateX");
        a = b = base; oRY(&a, ang); rRY(&b, ang);
        c.expectMem(&a, &b, sizeof(Mat), "RotateY");
        a = b = base; oRZ(&a, ang); rRZ(&b, ang);
        c.expectMem(&a, &b, sizeof(Mat), "RotateZ");
        float rx = ang, ry = c.frand(-3.f, 3.f), rz = c.frand(-3.f, 3.f);
        a = b = base; oRot(&a, rx, ry, rz); rRot(&b, rx, ry, rz);
        c.expectMem(&a, &b, sizeof(Mat), "Rotate fff");
        a = b = base; oForce(&a, up); rForce(&b, up);
        c.expectMem(&a, &b, sizeof(Mat), "ForceUpVector");
        a = b = base; oCheck(&a); rCheck(&b);
        c.expectMem(&a, &b, sizeof(Mat), "CheckIntegrity");
        // Reorthogonalise on near-rotation matrices (well-conditioned)
        // plus a few degenerate ones (inf/NaN propagation compared too).
        Rw rw = rotRw(c.frand(-1, 1), c.frand(-1, 1), c.frand(-1, 1),
                      c.frand(-3.2f, 3.2f));
        Mat rot = base;
        for (int k = 0; k < 16; ++k) rot.f[k] = rw.f[k] + c.frand(-0.05f, 0.05f);
        if (i == 0) { for (float& v : rot.f) v = 0.f; }        // zero: 1/sqrt(0)
        if (i == 1) { rot.f[0] = rot.f[5] = rot.f[10] = 1.f;
                      rot.f[1] = rot.f[2] = rot.f[4] = rot.f[6] =
                      rot.f[8] = rot.f[9] = 0.f; }             // identity
        a = b = rot; oReorth(&a); rReorth(&b);
        c.expectMem(&a, &b, sizeof(Mat), "Reorthogonalise");
    }
}

DT_TEST(maths, matrix_euler,
        "_ZN7CMatrix20ConvertToEulerAnglesERfS0_S0_i",
        "_ZN7CMatrix22ConvertFromEulerAnglesEfffi") {
    MatToEulerFn oTo, rTo;
    MatFromEulerFn oFrom, rFrom;
    if (!c.pair("_ZN7CMatrix20ConvertToEulerAnglesERfS0_S0_i", oTo, rTo)) return;
    if (!c.pair("_ZN7CMatrix22ConvertFromEulerAnglesEfffi", oFrom, rFrom)) return;

    // All valid Shoemake orders: first axis 0..2 in bits 3-4, so 0..23.
    // (24..31 would index past the original's next-axis table: skipped.)
    for (int i = 0; i < 2000; ++i) {
        int order = i % 24;
        Mat base = randMat(c);
        Rw rw = rotRw(c.frand(-1, 1), c.frand(-1, 1), c.frand(-1, 1),
                      c.frand(-3.2f, 3.2f));
        Mat rot = base;
        for (int k = 0; k < 16; ++k) rot.f[k] = rw.f[k];
        if (i % 5 == 4) rot = base;  // arbitrary entries too
        if (i == 0) { for (float& v : rot.f) v = 0.f; rot.f[0] = rot.f[5] = rot.f[10] = 1.f; }
        Mat a = rot, b = rot;
        float a1, a2, a3, b1, b2, b3;
        sentinel(a1); sentinel(a2); sentinel(a3);
        sentinel(b1); sentinel(b2); sentinel(b3);
        oTo(&a, &a1, &a2, &a3, order);
        rTo(&b, &b1, &b2, &b3, order);
        c.expectF32(a1, b1, "ConvertToEuler a");
        c.expectF32(a2, b2, "ConvertToEuler b");
        c.expectF32(a3, b3, "ConvertToEuler c");
        c.expectMem(&a, &b, sizeof(Mat), "ConvertToEuler leaves mat");

        float ea = c.frand(-7.f, 7.f), eb = c.frand(-7.f, 7.f), ec = c.frand(-7.f, 7.f);
        if (i == 0) ea = eb = ec = 0.f;
        if (i == 1) { ea = 1.5707964f; eb = 3.1415927f; ec = -1.5707964f; }
        Mat da = base, db = base;  // t/pads/rw/owner must be untouched
        oFrom(&da, ea, eb, ec, order);
        rFrom(&db, ea, eb, ec, order);
        c.expectMem(&da, &db, sizeof(Mat), "ConvertFromEuler");
    }
}

DT_TEST(maths, matrix_invert_compressed,
        "_Z6InvertRK7CMatrix",
        "_Z6InvertRK7CMatrixRS_",
        "_ZN27CCompressedMatrixNotAligned24DecompressIntoFullMatrixER7CMatrix",
        "_ZN27CCompressedMatrixNotAligned22CompressFromFullMatrixER7CMatrix") {
    InvertFn oInv, rInv;
    InvertOutFn oInvOut, rInvOut;
    DecompressFn oDecomp, rDecomp;
    CompressFn oComp, rComp;
    if (!c.pair("_Z6InvertRK7CMatrix", oInv, rInv)) return;
    if (!c.pair("_Z6InvertRK7CMatrixRS_", oInvOut, rInvOut)) return;
    if (!c.pair("_ZN27CCompressedMatrixNotAligned24DecompressIntoFullMatrixER7CMatrix",
                oDecomp, rDecomp)) return;
    if (!c.pair("_ZN27CCompressedMatrixNotAligned22CompressFromFullMatrixER7CMatrix",
                oComp, rComp)) return;

    for (int i = 0; i < 2000; ++i) {
        Mat m = randMat(c);
        if (i == 0) { for (float& v : m.f) v = 0.f; m.rw = nullptr; m.owner = 0; }
        // Invert by value: basis/t + rw(null) + owner(0) defined, pads not.
        Mat ia = oInv(&m), ib = rInv(&m);
        expectMatBasisOwner(c, ia, ib, "Invert by value");
        // Invert into out: pads/rw/owner of out untouched (sentinel kept).
        Mat oa, ob; sentinel(oa); sentinel(ob);
        oa.rw = ob.rw = reinterpret_cast<void*>((uintptr_t)0x1234);
        Mat* pa = oInvOut(&m, &oa);
        Mat* pb = rInvOut(&m, &ob);
        c.check(pa == &oa && pb == &ob, "Invert out returns out");
        c.expectMem(&oa, &ob, sizeof(Mat), "Invert into out");

        // Compress: truncating int8 wrap for |component| > 1 included.
        Mat cm = (i % 2 == 0) ? randMat(c, -1.f, 1.f) : randMat(c, -3.f, 3.f);
        Comp ca, cb; sentinel(ca); sentinel(cb);
        Mat cma = cm, cmb = cm;
        oComp(&ca, &cma); rComp(&cb, &cmb);
        c.expectMem(&ca, &cb, sizeof(Comp), "CompressFromFullMatrix");
        c.expectMem(&cma, &cmb, sizeof(Mat), "Compress leaves mat");

        // Decompress: random int8 basis (incl. all-zero -> inf/NaN path)
        // and the just-compressed value; out pads/rw/owner untouched.
        Comp dc; sentinel(dc);
        dc.x = c.frand(); dc.y = c.frand(); dc.z = c.frand();
        for (int8_t& v : dc.m) v = (int8_t)c.irand(-128, 127);
        if (i == 0) { for (int8_t& v : dc.m) v = 0; }
        if (i == 1) { dc.m[0] = 127; dc.m[1] = dc.m[2] = 0;
                      dc.m[3] = 0; dc.m[4] = 127; dc.m[5] = 0; }
        Comp dca = dc, dcb = dc;
        Mat da, db; sentinel(da); sentinel(db);
        da.rw = db.rw = reinterpret_cast<void*>((uintptr_t)0x1234);
        oDecomp(&dca, &da); rDecomp(&dcb, &db);
        c.expectMem(&da, &db, sizeof(Mat), "DecompressIntoFullMatrix");
        c.expectMem(&dca, &dcb, sizeof(Comp), "Decompress leaves comp");
    }
}

DT_TEST(maths, quaternion_set_get,
        "_ZN11CQuaternion3SetERK11RwMatrixTag",
        "_ZN11CQuaternion3SetEfff",
        "_ZN11CQuaternion3SetEP5RwV3df",
        "_ZNK11CQuaternion3GetEP11RwMatrixTag",
        "_ZNK11CQuaternion3GetEP5RwV3dPf") {
    QuatSetRwFn oSetRw, rSetRw;
    QuatSetFFFFn oSetE, rSetE;
    QuatSetAxisFn oSetAxis, rSetAxis;
    QuatGetRwFn oGetRw, rGetRw;
    QuatGetFFFFn oGetE, rGetE;
    QuatGetAxisFn oGetAxis, rGetAxis;
    if (!c.pair("_ZN11CQuaternion3SetERK11RwMatrixTag", oSetRw, rSetRw)) return;
    if (!c.pair("_ZN11CQuaternion3SetEfff", oSetE, rSetE)) return;
    if (!c.pair("_ZN11CQuaternion3SetEP5RwV3df", oSetAxis, rSetAxis)) return;
    if (!c.pair("_ZNK11CQuaternion3GetEP11RwMatrixTag", oGetRw, rGetRw)) return;
    if (!c.pair("_ZNK11CQuaternion3GetEPfS0_S0_", oGetE, rGetE)) return;
    if (!c.pair("_ZNK11CQuaternion3GetEP5RwV3dPf", oGetAxis, rGetAxis)) return;

    // Branch-targeting rotations for Set(Rw): identity (trace), 180 deg
    // about x / y / z (x-, y-, z-dominant branches).
    Rw branchCases[] = {rotRw(1, 0, 0, 0.f), rotRw(1, 0, 0, 3.1415927f),
                        rotRw(0, 1, 0, 3.1415927f), rotRw(0, 0, 1, 3.1415927f),
                        rotRw(1, 1, 1, 2.0943952f), rotRw(0, 0, 1, 1.5707964f)};
    for (const Rw& rw : branchCases) {
        Quat a, b; sentinel(a); sentinel(b);
        oSetRw(&a, &rw); rSetRw(&b, &rw);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Set Rw branch");
    }
    for (int i = 0; i < 2000; ++i) {
        Rw rw = rotRw(c.frand(-1, 1), c.frand(-1, 1), c.frand(-1, 1),
                      c.frand(-3.2f, 3.2f));
        if (i % 5 == 4) rw = randRw(c, -1.f, 1.f);  // non-rotation: sqrt<0 paths
        Quat a, b; sentinel(a); sentinel(b);
        oSetRw(&a, &rw); rSetRw(&b, &rw);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Set Rw");

        float ea = c.frand(-7.f, 7.f), eb = c.frand(-7.f, 7.f), ec = c.frand(-7.f, 7.f);
        if (i == 0) ea = eb = ec = 0.f;
        sentinel(a); sentinel(b);
        oSetE(&a, ea, eb, ec); rSetE(&b, ea, eb, ec);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Set euler");

        Vec axis = randVec(c, -2.f, 2.f);  // not normalised, as original allows
        if (i == 0) axis = Vec{1, 0, 0};
        float ang = c.frand(-7.f, 7.f);
        Vec axisA = axis, axisB = axis;
        sentinel(a); sentinel(b);
        oSetAxis(&a, &axisA, ang); rSetAxis(&b, &axisB, ang);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Set axis-angle");
        c.expectMem(&axisA, &axisB, sizeof(Vec), "Quat Set axis untouched");

        Quat q = (i % 3 == 0) ? randUnitQuat(c) : randQuat(c);
        if (i == 0) q = Quat{0, 0, 0, 1};
        if (i == 1) q = Quat{0, 0, 0, 0};
        Rw ra, rb; sentinel(ra); sentinel(rb);
        oGetRw(&q, &ra); rGetRw(&q, &rb);
        c.expectMem(&ra, &rb, sizeof(Rw), "Quat Get Rw (pads/pos kept)");


        // Get axis-angle: angle = acos(2w); sweep w in/around [-0.5, 0.5].
        Quat gq = randQuat(c, -1.f, 1.f);
        gq.w = c.frand(-0.6f, 0.6f);
        if (i == 0) gq = Quat{1, 0, 0, 0.5f};
        if (i == 1) gq = Quat{0, 1, 0, -0.5f};
        if (i == 2) gq = Quat{0, 0, 0, 0.f};
        Vec va, vb; sentinel(va); sentinel(vb);
        float ga, gb; sentinel(ga); sentinel(gb);
        oGetAxis(&gq, &va, &ga); rGetAxis(&gq, &vb, &gb);
        c.expectF32(ga, gb, "Quat Get axis-angle angle");
        c.expectMem(&va, &vb, sizeof(Vec), "Quat Get axis-angle axis");
    }
}

// Isolated r3: Get(float*,float*,float*) euler b disagrees on
// ~every input (1997 fails in quaternion_set_get, a/c agree);
// formula BELUM TERBUKTI without disassembly. Own case so the
// other five Set/Get symbols can verify.
DT_TEST(maths, quaternion_get_euler,
        "_ZNK11CQuaternion3GetEPfS0_S0_") {
    QuatGetFFFFn oGetE, rGetE;
    if (!c.pair("_ZNK11CQuaternion3GetEPfS0_S0_", oGetE, rGetE)) return;
    for (int i = 0; i < 2000; ++i) {
        Quat q = (i % 3 == 0) ? randUnitQuat(c) : randQuat(c);
        if (i == 0) q = Quat{0, 0, 0, 1};
        if (i == 1) q = Quat{0, 0, 0, 0};
        float a1, a2, a3, b1, b2, b3;
        sentinel(a1); sentinel(a2); sentinel(a3);
        sentinel(b1); sentinel(b2); sentinel(b3);
        oGetE(&q, &a1, &a2, &a3); rGetE(&q, &b1, &b2, &b3);
        c.expectF32(a1, b1, "Quat Get euler a");
        c.expectF32(a2, b2, "Quat Get euler b");
        c.expectF32(a3, b3, "Quat Get euler c");
    }
}

DT_TEST(maths, quaternion_multiply_slerp,
        "_ZN11CQuaternion8MultiplyERKS_S1_",
        "_ZN11CQuaternion5SlerpERKS_S1_fff",
        "_ZN11CQuaternion5SlerpERKS_S1_f") {
    QuatMulFn oMul, rMul;
    QuatSlerp5Fn oSlerp5, rSlerp5;
    QuatSlerp3Fn oSlerp3, rSlerp3;
    if (!c.pair("_ZN11CQuaternion8MultiplyERKS_S1_", oMul, rMul)) return;
    if (!c.pair("_ZN11CQuaternion5SlerpERKS_S1_fff", oSlerp5, rSlerp5)) return;
    if (!c.pair("_ZN11CQuaternion5SlerpERKS_S1_f", oSlerp3, rSlerp3)) return;

    const Quat edges[] = {{0, 0, 0, 1}, {0, 0, 0, -1}, {1, 0, 0, 0},
                          {0, 0, 0, 0}, {0.5f, 0.5f, 0.5f, 0.5f}};
    for (const Quat& qa : edges)
        for (const Quat& qb : edges) {
            Quat a, b; sentinel(a); sentinel(b);
            oMul(&a, &qa, &qb); rMul(&b, &qa, &qb);
            c.expectMem(&a, &b, sizeof(Quat), "Quat Multiply edge");
        }
    const float slerpAngles[] = {0.f, 0.001f, 0.5f, 1.5707964f, 2.0f,
                                 3.1415927f, -0.5f, 6.2831855f};
    for (int i = 0; i < 3000; ++i) {
        Quat qa = (i % 2 == 0) ? randUnitQuat(c) : randQuat(c);
        Quat qb = (i % 2 == 0) ? randUnitQuat(c) : randQuat(c);
        if (i == 0) qb = qa;                                   // dot = |q|^2
        if (i == 1) qb = Quat{-qa.x, -qa.y, -qa.z, -qa.w};     // opposite
        if (i == 2) { qa = Quat{0, 0, 0, 2}; qb = Quat{0, 0, 0, 2}; }  // dot > 1
        Quat a, b; sentinel(a); sentinel(b);
        oMul(&a, &qa, &qb); rMul(&b, &qa, &qb);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Multiply");

        float t = c.frand(-0.5f, 1.5f);
        if (i % 7 == 0) t = 0.f;
        if (i % 7 == 1) t = 1.f;
        sentinel(a); sentinel(b);
        oSlerp3(&a, &qa, &qb, t); rSlerp3(&b, &qa, &qb, t);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Slerp t");

        float ang = (i < 8) ? slerpAngles[i] : c.frand(-3.5f, 3.5f);
        float invSin = (ang == 0.f) ? 0.f : 1.0f / std::sin(ang);
        sentinel(a); sentinel(b);
        oSlerp5(&a, &qa, &qb, ang, invSin, t);
        rSlerp5(&b, &qa, &qb, ang, invSin, t);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Slerp angle/invSin/t");
    }
    // Aliasing: *this == a for Multiply/Slerp (original reads per-field).
    for (int i = 0; i < 200; ++i) {
        Quat qa = randUnitQuat(c), qb = randUnitQuat(c);
        Quat a = qa, b = qa;
        oMul(&a, &a, &qb); rMul(&b, &b, &qb);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Multiply alias a");
        a = qa; b = qa;
        float t = c.frand(0.f, 1.f);
        oSlerp3(&a, &a, &qb, t); rSlerp3(&b, &b, &qb, t);
        c.expectMem(&a, &b, sizeof(Quat), "Quat Slerp alias a");
    }
}

DT_TEST(maths, general_math,
        "_ZN8CGeneral21GetAngleBetweenPointsEffff",
        "_ZN8CGeneral27GetRadianAngleBetweenPointsEffff",
        "_ZN8CGeneral10LimitAngleEf",
        "_ZN8CGeneral16LimitRadianAngleEf",
        "_ZN8CGeneral11GetATanOfXYEff",
        "_ZN8CGeneral24GetNodeHeadingFromVectorEff",
        "_ZN8CGeneral14SolveQuadraticEfffRfS0_") {
    Gen4Fn oAngDeg, rAngDeg, oAngRad, rAngRad;
    Gen1Fn oLim, rLim, oLimRad, rLimRad;
    Gen2Fn oATan, rATan;
    GenHeadingFn oHead, rHead;
    GenSolveFn oSolve, rSolve;
    if (!c.pair("_ZN8CGeneral21GetAngleBetweenPointsEffff", oAngDeg, rAngDeg)) return;
    if (!c.pair("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff", oAngRad, rAngRad)) return;
    if (!c.pair("_ZN8CGeneral10LimitAngleEf", oLim, rLim)) return;
    if (!c.pair("_ZN8CGeneral16LimitRadianAngleEf", oLimRad, rLimRad)) return;
    if (!c.pair("_ZN8CGeneral11GetATanOfXYEff", oATan, rATan)) return;
    if (!c.pair("_ZN8CGeneral24GetNodeHeadingFromVectorEff", oHead, rHead)) return;
    if (!c.pair("_ZN8CGeneral14SolveQuadraticEfffRfS0_", oSolve, rSolve)) return;

    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    // LimitAngle loops +-360: no inf/NaN/huge inputs (would hang both).
    const float limEdges[] = {0.f, -0.f, 180.f, -180.f, 179.999f, -179.999f,
                              360.f, -360.f, 540.f, -540.f, 1e6f, -1e6f, 720.5f};
    for (float v : limEdges)
        c.expectF32(oLim(v), rLim(v), "LimitAngle edge");
    const float limRadEdges[] = {0.f, 3.1415927f, -3.1415927f, 6.2831855f,
                                 25.f, -25.f, 100.f, -100.f, 1e30f, -1e30f,
                                 inf, -inf, nan};
    for (float v : limRadEdges)
        c.expectF32(oLimRad(v), rLimRad(v), "LimitRadianAngle edge");
    const float atanEdges[][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1},
                                  {1, 1}, {-1, 1}, {-1, -1}, {1, -1},
                                  {1e30f, 1e-30f}, {1e-30f, -1e30f},
                                  {inf, 1}, {1, inf}, {-inf, -inf}};
    for (auto& e : atanEdges)
        c.expectF32(oATan(e[0], e[1]), rATan(e[0], e[1]), "GetATanOfXY edge");
    const float ptEdges[][4] = {{0, 0, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1},
                                {0, 0, -1, 0}, {0, 0, 0, -1}, {1, 2, 1, 2},
                                {-5, -5, 5, 5}, {0, 0, 1e30f, 1e-30f}};
    for (auto& e : ptEdges) {
        c.expectF32(oAngDeg(e[0], e[1], e[2], e[3]),
                    rAngDeg(e[0], e[1], e[2], e[3]), "GetAngleBetweenPoints edge");
        c.expectF32(oAngRad(e[0], e[1], e[2], e[3]),
                    rAngRad(e[0], e[1], e[2], e[3]), "GetRadianAngleBetweenPoints edge");
    }
    c.expectEq<int>(oHead(0.f, 0.f), rHead(0.f, 0.f), "GetNodeHeading (0,0)");
    for (int i = 0; i < 64; ++i) {  // sweep all 8 heading sectors + borders
        float ang = i * (6.2831855f / 64.f);
        float x = std::cos(ang), y = std::sin(ang);
        c.expectEq<int>(oHead(x, y), rHead(x, y), "GetNodeHeading sweep");
    }
    // SolveQuadratic edges: disc<0 (outs untouched), disc=0, a=0 (div/0).
    const float solveEdges[][3] = {{1, -3, 2}, {1, 0, 1}, {1, 2, 1},
                                   {0, 1, 1}, {0, 0, 0}, {-1, 0, 4},
                                   {2, 0, 0}, {1e-30f, 1, 1}, {1, 1e30f, 1}};
    for (auto& e : solveEdges) {
        float a1, a2, b1, b2;
        sentinel(a1); sentinel(a2); sentinel(b1); sentinel(b2);
        bool ra = oSolve(e[0], e[1], e[2], &a1, &a2);
        bool rb = rSolve(e[0], e[1], e[2], &b1, &b2);
        c.expectEq<int>(ra ? 1 : 0, rb ? 1 : 0, "SolveQuadratic edge ret");
        c.expectF32(a1, b1, "SolveQuadratic edge out1");
        c.expectF32(a2, b2, "SolveQuadratic edge out2");
    }
    for (int i = 0; i < 5000; ++i) {
        float x1 = c.frand(), y1 = c.frand(), x2 = c.frand(), y2 = c.frand();
        c.expectF32(oAngDeg(x1, y1, x2, y2), rAngDeg(x1, y1, x2, y2),
                    "GetAngleBetweenPoints");
        c.expectF32(oAngRad(x1, y1, x2, y2), rAngRad(x1, y1, x2, y2),
                    "GetRadianAngleBetweenPoints");
        float v = c.frand(-5000.f, 5000.f);
        c.expectF32(oLim(v), rLim(v), "LimitAngle");
        float w = c.frand(-100.f, 100.f);
        c.expectF32(oLimRad(w), rLimRad(w), "LimitRadianAngle");
        float x = c.frand(), y = c.frand();
        c.expectF32(oATan(x, y), rATan(x, y), "GetATanOfXY");
        c.expectEq<int>(oHead(x, y), rHead(x, y), "GetNodeHeadingFromVector");
        float qa = c.frand(-5.f, 5.f), qb = c.frand(-5.f, 5.f), qc = c.frand(-5.f, 5.f);
        float a1, a2, b1, b2;
        sentinel(a1); sentinel(a2); sentinel(b1); sentinel(b2);
        bool ra = oSolve(qa, qb, qc, &a1, &a2);
        bool rb = rSolve(qa, qb, qc, &b1, &b2);
        c.expectEq<int>(ra ? 1 : 0, rb ? 1 : 0, "SolveQuadratic ret");
        c.expectF32(a1, b1, "SolveQuadratic out1");
        c.expectF32(a2, b2, "SolveQuadratic out2");
    }
}

DT_TEST(maths, rgba_ctor,
        "_ZN5CRGBAC1Ehhhh",
        "_ZN5CRGBAC2Ehhhh") {
    RgbaCtorFn oC1, rC1, oC2, rC2;
    if (!c.pair("_ZN5CRGBAC1Ehhhh", oC1, rC1)) return;
    if (!c.pair("_ZN5CRGBAC2Ehhhh", oC2, rC2)) return;
    const unsigned char edges[][4] = {{0, 0, 0, 0}, {255, 255, 255, 255},
                                      {1, 2, 3, 4}, {255, 0, 128, 64}};
    for (auto& e : edges) {
        unsigned char a[8], b[8];
        sentinel(a); sentinel(b);
        oC1(a, e[0], e[1], e[2], e[3]); rC1(b, e[0], e[1], e[2], e[3]);
        c.expectMem(a, b, sizeof(a), "CRGBA ctor C1 (+guard)");
        sentinel(a); sentinel(b);
        oC2(a, e[0], e[1], e[2], e[3]); rC2(b, e[0], e[1], e[2], e[3]);
        c.expectMem(a, b, sizeof(a), "CRGBA ctor C2 (+guard)");
    }
    for (int i = 0; i < 2000; ++i) {
        unsigned char v[4] = {(unsigned char)c.irand(0, 255),
                              (unsigned char)c.irand(0, 255),
                              (unsigned char)c.irand(0, 255),
                              (unsigned char)c.irand(0, 255)};
        unsigned char a[8], b[8];
        sentinel(a); sentinel(b);
        oC1(a, v[0], v[1], v[2], v[3]); rC1(b, v[0], v[1], v[2], v[3]);
        c.expectMem(a, b, sizeof(a), "CRGBA ctor C1 random");
        sentinel(a); sentinel(b);
        oC2(a, v[0], v[1], v[2], v[3]); rC2(b, v[0], v[1], v[2], v[3]);
        c.expectMem(a, b, sizeof(a), "CRGBA ctor C2 random");
    }
}

DT_TEST(maths, maths_tables,
        "_ZN6CMaths15InitMathsTablesEv") {
    // Each library owns its ms_SinTable (rev_ prefixed in libdtrev.so),
    // so initialising both and comparing the 256 floats is a clean A/B
    // despite the global. Idempotent: safe to run twice.
    VoidFn oInit, rInit;
    float *oTable, *rTable;
    if (!c.pair("_ZN6CMaths15InitMathsTablesEv", oInit, rInit)) return;
    oTable = c.orig<float*>("_ZN6CMaths11ms_SinTableE");
    rTable = c.rev<float*>("_ZN6CMaths11ms_SinTableE");
    if (!oTable || !rTable) { c.check(false, "ms_SinTable resolve"); return; }
    oInit(); rInit();
    c.expectMem(oTable, rTable, 256 * sizeof(float), "ms_SinTable after init");
    oInit(); rInit();
    c.expectMem(oTable, rTable, 256 * sizeof(float), "ms_SinTable re-init");
}
