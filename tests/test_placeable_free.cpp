// Host tests for the Core/Placeable.cpp free functions
// (PlaceableFree, reversed, not device-verified). Weak
// out-of-line stubs for the already-reversed externals
// (CMatrix::CopyToRwMatrix, RwMatrixUpdate,
// RwV3dTransformPoint/Vector, ~CMatrix); storage defined here
// for gMatrixList and CGame::m_pWorkingMatrix1. No
// libc/libm/std:: stubs: sprintf/cosf/sinf are the real ones.

#undef NDEBUG
#include "../source/game/Core/PlaceableFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
static const float kPi = 3.14159265358979f;

// ---- external storage (data symbols, defined here) ----
CMatrixLinkList gMatrixList;
RwMatrixTag* stubWorkingMatrix asm("_ZN5CGame17m_pWorkingMatrix1E") =
    nullptr;

// ---- weak stubs: reversed externals ----
static std::vector<std::string> log_;
static RwMatrixTag fakeRw{};

__attribute__((weak)) CMatrix::~CMatrix() {}

// The reversed counting walks (Placeable.cpp), stubbed weak so
// this test does not link Placeable.cpp; counting itself is
// covered by test_placeable.cpp.
static int32 CountList(const CMatrixLink& first,
                       const CMatrixLink& last) {
    int32 num = 0;
    for (const CMatrixLink* link = first.m_pNext; link != &last;
         link = link->m_pNext)
        ++num;
    return num;
}
__attribute__((weak)) void CMatrixLink::Insert(CMatrixLink* link) {
    link->m_pNext = m_pNext;
    m_pNext->m_pPrev = link;
    link->m_pPrev = this;
    m_pNext = link;
}
__attribute__((weak)) int32 CMatrixLinkList::GetNumFree() {
    return CountList(m_firstFreeLink, m_lastFreeLink);
}
__attribute__((weak)) int32 CMatrixLinkList::GetNumUsed1() {
    return CountList(m_firstLink1, m_lastLink1);
}
__attribute__((weak)) int32 CMatrixLinkList::GetNumUsed2() {
    return CountList(m_firstLink2, m_lastLink2);
}

__attribute__((weak)) RwMatrixTag* CMatrix::CopyToRwMatrix(
    RwMatrixTag* matrix) const {
    log_.push_back(matrix == &fakeRw ? "CopyToRwMatrix(fake)"
                                     : "CopyToRwMatrix(?)");
    // Record the source translation so tests can prove which
    // CMatrix was staged.
    matrix->pos = RwV3d{tx, ty, tz};
    return matrix;
}

__attribute__((weak)) RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    log_.push_back(matrix == &fakeRw ? "RwMatrixUpdate(fake)"
                                     : "RwMatrixUpdate(?)");
    return matrix;
}

// Declared here with the canonical signatures (Renderer/
// RwVector.h); mangling matches the reversed definitions.
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in,
                           const RwMatrixTag* matrix);
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in,
                            const RwMatrixTag* matrix);

__attribute__((weak)) RwV3d* RwV3dTransformPoint(
    RwV3d* out, const RwV3d* in, const RwMatrixTag* matrix) {
    log_.push_back(matrix == &fakeRw ? "TransformPointRW(fake)"
                                     : "TransformPointRW(?)");
    out->x = in->x + matrix->pos.x;
    out->y = in->y + matrix->pos.y;
    out->z = in->z + matrix->pos.z;
    return out;
}

__attribute__((weak)) RwV3d* RwV3dTransformVector(
    RwV3d* out, const RwV3d* in, const RwMatrixTag* matrix) {
    log_.push_back(matrix == &fakeRw ? "TransformVectorRW(fake)"
                                     : "TransformVectorRW(?)");
    out->x = in->x * 2.0f;
    out->y = in->y * 2.0f;
    out->z = in->z * 2.0f;
    return out;
}

static bool LogEq(std::vector<std::string> want) {
    if (log_ == want)
        return true;
    std::printf("log mismatch:\n got:");
    for (auto& s : log_)
        std::printf(" %s", s.c_str());
    std::printf("\n want:");
    for (auto& s : want)
        std::printf(" %s", s.c_str());
    std::printf("\n");
    return false;
}

int main() {
    // PrintNumMatrices: empty pool, then 2 free / 1 used1 /
    // 3 used2 wired by hand through the sentinel lists.
    {
        gMatrixList.m_firstLink1.m_pNext = &gMatrixList.m_lastLink1;
        gMatrixList.m_lastLink1.m_pPrev = &gMatrixList.m_firstLink1;
        gMatrixList.m_firstLink2.m_pNext = &gMatrixList.m_lastLink2;
        gMatrixList.m_lastLink2.m_pPrev = &gMatrixList.m_firstLink2;
        gMatrixList.m_firstFreeLink.m_pNext =
            &gMatrixList.m_lastFreeLink;
        gMatrixList.m_lastFreeLink.m_pPrev =
            &gMatrixList.m_firstFreeLink;
        char buf[64];
        PrintNumMatrices(buf);
        CHECK(std::strcmp(buf, "Free 0, Used 0, Used2 0") == 0);

        CMatrixLink links[6];
        gMatrixList.m_firstFreeLink.Insert(&links[0]);
        gMatrixList.m_firstFreeLink.Insert(&links[1]);
        gMatrixList.m_firstLink1.Insert(&links[2]);
        gMatrixList.m_firstLink2.Insert(&links[3]);
        gMatrixList.m_firstLink2.Insert(&links[4]);
        gMatrixList.m_firstLink2.Insert(&links[5]);
        PrintNumMatrices(buf);
        CHECK(std::strcmp(buf, "Free 2, Used 1, Used2 3") == 0);
    }

    // Simple transform, heading 0: point gains translation,
    // vector does not; z point adds, vector passes through.
    {
        CSimpleTransform t;
        t.m_translate = CVector(10, 20, 30);
        t.m_heading = 0;
        RwV3d in{1, 2, 3};
        RwV3d p = TransformPoint(t, in);
        CHECK(p.x == 11 && p.y == 22 && p.z == 33);
        RwV3d v = TransformVector(t, in);
        CHECK(v.x == 1 && v.y == 2 && v.z == 3);
        RwV3d out{};
        TransformPoint(out, t, in);
        CHECK(out.x == 11 && out.y == 22 && out.z == 33);
        TransformVector(out, t, in);
        CHECK(out.x == 1 && out.y == 2 && out.z == 3);
    }

    // Heading +90 degrees: (1,0) -> (0,1), (0,1) -> (-1,0).
    {
        CSimpleTransform t;
        t.m_translate = CVector(0, 0, 5);
        t.m_heading = kPi / 2;
        RwV3d p = TransformPoint(t, RwV3d{1, 0, 7});
        CHECK(Near(p.x, 0) && Near(p.y, 1) && p.z == 12);
        RwV3d v = TransformVector(t, RwV3d{0, 1, 7});
        CHECK(Near(v.x, -1) && Near(v.y, 0) && v.z == 7);
    }

    // Aliasing quirk (out == in): y is computed from the NEW x.
    // Heading 90deg, in=(1,2): x' = -2, then y' = s*x' + c*y
    // = -2 (not +1 as the non-aliased form gives).
    {
        CSimpleTransform t;
        t.m_translate = CVector(0, 0, 0);
        t.m_heading = kPi / 2;
        RwV3d a{1, 2, 3};
        TransformVector(a, t, a);
        CHECK(Near(a.x, -2) && Near(a.y, -2) && a.z == 3);
        RwV3d b{1, 2, 3};
        TransformPoint(b, t, b);
        CHECK(Near(b.x, -2) && Near(b.y, -2) && b.z == 3);
        // Non-aliased reference for contrast.
        RwV3d r = TransformVector(t, RwV3d{1, 2, 3});
        CHECK(Near(r.x, -2) && Near(r.y, 1));
    }

    // Plural simple forms, incl. count 0 writing nothing and
    // in-place (out == in) per element.
    {
        CSimpleTransform t;
        t.m_translate = CVector(1, 1, 1);
        t.m_heading = 0;
        RwV3d in[3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
        RwV3d out[3] = {{-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}};
        TransformPoints(out, 0, t, in);
        CHECK(out[0].x == -1 && out[2].z == -1);
        TransformPoints(out, 3, t, in);
        CHECK(out[0].x == 2 && out[1].y == 6 && out[2].z == 10);
        TransformVectors(out, 3, t, in);
        CHECK(out[0].x == 1 && out[1].y == 5 && out[2].z == 9);
        TransformVectors(in, 3, t, in);  // in place, heading 0
        CHECK(in[0].x == 1 && in[2].z == 9);
    }

    // Matrix forms: stage + double update even at count 0,
    // then one RW call per element with the working matrix.
    {
        stubWorkingMatrix = &fakeRw;
        CMatrix m;
        m.tx = 100;
        m.ty = 200;
        m.tz = 300;
        RwV3d in[2] = {{1, 2, 3}, {4, 5, 6}};
        RwV3d out[2] = {{-1, -1, -1}, {-1, -1, -1}};

        log_.clear();
        TransformPoints(out, 0, m, in);
        CHECK(LogEq({"CopyToRwMatrix(fake)", "RwMatrixUpdate(fake)"}));
        CHECK(out[0].x == -1);

        log_.clear();
        TransformPoints(out, 2, m, in);
        CHECK(LogEq({"CopyToRwMatrix(fake)", "RwMatrixUpdate(fake)",
                     "TransformPointRW(fake)",
                     "TransformPointRW(fake)"}));
        CHECK(out[0].x == 101 && out[0].y == 202 && out[0].z == 303);
        CHECK(out[1].x == 104 && out[1].z == 306);

        log_.clear();
        TransformVectors(out, 2, m, in);
        CHECK(LogEq({"CopyToRwMatrix(fake)", "RwMatrixUpdate(fake)",
                     "TransformVectorRW(fake)",
                     "TransformVectorRW(fake)"}));
        CHECK(out[0].x == 2 && out[1].z == 12);
    }

    if (failures == 0)
        std::printf("test_placeable_free: all checks passed\n");
    return failures ? 1 : 0;
}
