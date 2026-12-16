// The 9 free functions of Core/Placeable.cpp, reimplemented
// from the arm64 disassembly at 0x4EB6D4..0x4EBC2C of the
// locked target build (see PlaceableFree.h). Status: reversed,
// NOT yet verified on device.
#include "PlaceableFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "../Renderer/RwVector.h"  // RwV3dTransformPoint/Vector
#include "Game.h"                  // CGame::m_pWorkingMatrix1

// 0x4EB6D4: counts in free/used1/used2 order, then a tail
// sprintf (format string TERAMATI at 0x750578). The counting
// walks are inlined in the original; GetNum* is the same walk.
void PrintNumMatrices(char* buffer) {
    const int32 numFree = gMatrixList.GetNumFree();
    const int32 numUsed1 = gMatrixList.GetNumUsed1();
    const int32 numUsed2 = gMatrixList.GetNumUsed2();
    std::sprintf(buffer, "Free %d, Used %d, Used2 %d", numFree,
                 numUsed1, numUsed2);
}

// Shared per-element forms. Store order matches the original:
// out.x first, then in is re-read for out.y (aliasing quirk),
// z last. The expressions keep the original fmadd/fnmsub
// grouping: x = c*x - s*y, y = s*x + c*y.
static void TransformPointCS(RwV3d& out,
                             const CSimpleTransform& transform,
                             const RwV3d& in, float c, float s) {
    out.x = transform.m_translate.x + (c * in.x - s * in.y);
    out.y = transform.m_translate.y + (s * in.x + c * in.y);
    out.z = in.z + transform.m_translate.z;
}

static void TransformVectorCS(RwV3d& out, const RwV3d& in, float c,
                              float s) {
    out.x = c * in.x - s * in.y;
    out.y = s * in.x + c * in.y;
    // Raw word copy in the original (ldr/str w8): bit-exact z,
    // including NaN payloads.
    std::memcpy(&out.z, &in.z, sizeof(out.z));
}

// 0x4EB774.
RwV3d TransformPoint(const CSimpleTransform& transform,
                     const RwV3d& in) {
    const float c = std::cos(transform.m_heading);
    const float s = std::sin(transform.m_heading);
    RwV3d out;
    TransformPointCS(out, transform, in, c, s);
    return out;
}

// 0x4EB7E0.
void TransformPoint(RwV3d& out, const CSimpleTransform& transform,
                    const RwV3d& in) {
    const float c = std::cos(transform.m_heading);
    const float s = std::sin(transform.m_heading);
    TransformPointCS(out, transform, in, c, s);
}

// 0x4EB86C. Scalar form of the original's NEON+tail loop; the
// translate is re-read per element like the scalar tail (the
// NEON chunk preloads it once — observable only if out
// overlaps the transform itself, BELUM TERBUKTI anyone relies
// on that). Trip count is uint32: negative count wraps.
void TransformPoints(RwV3d* out, int32 count,
                     const CSimpleTransform& transform,
                     const RwV3d* in) {
    const float c = std::cos(transform.m_heading);
    const float s = std::sin(transform.m_heading);
    uint32 remaining = static_cast<uint32>(count);
    if (!remaining)
        return;
    do {
        TransformPointCS(*out, transform, *in, c, s);
        ++out;
        ++in;
    } while (--remaining);
}

// 0x4EBA0C.
RwV3d TransformVector(const CSimpleTransform& transform,
                      const RwV3d& in) {
    const float c = std::cos(transform.m_heading);
    const float s = std::sin(transform.m_heading);
    RwV3d out;
    TransformVectorCS(out, in, c, s);
    return out;
}

// 0x4EBA64.
void TransformVector(RwV3d& out, const CSimpleTransform& transform,
                     const RwV3d& in) {
    const float c = std::cos(transform.m_heading);
    const float s = std::sin(transform.m_heading);
    TransformVectorCS(out, in, c, s);
}

// 0x4EBACC.
void TransformVectors(RwV3d* out, int32 count,
                      const CSimpleTransform& transform,
                      const RwV3d* in) {
    const float c = std::cos(transform.m_heading);
    const float s = std::sin(transform.m_heading);
    uint32 remaining = static_cast<uint32>(count);
    if (!remaining)
        return;
    do {
        TransformVectorCS(*out, *in, c, s);
        ++out;
        ++in;
    } while (--remaining);
}

// 0x4EBB54 / 0x4EBBC0: stage the matrix in the shared working
// RW matrix (CopyToRwMatrix + a second RwMatrixUpdate, both
// even for count == 0), then transform element by element,
// reloading m_pWorkingMatrix1 each iteration as the original
// does.
void TransformVectors(RwV3d* out, int32 count, const CMatrix& matrix,
                      const RwV3d* in) {
    matrix.CopyToRwMatrix(CGame::m_pWorkingMatrix1);
    RwMatrixUpdate(CGame::m_pWorkingMatrix1);
    uint32 remaining = static_cast<uint32>(count);
    if (!remaining)
        return;
    do {
        RwV3dTransformVector(out, in, CGame::m_pWorkingMatrix1);
        ++out;
        ++in;
    } while (--remaining);
}

void TransformPoints(RwV3d* out, int32 count, const CMatrix& matrix,
                     const RwV3d* in) {
    matrix.CopyToRwMatrix(CGame::m_pWorkingMatrix1);
    RwMatrixUpdate(CGame::m_pWorkingMatrix1);
    uint32 remaining = static_cast<uint32>(count);
    if (!remaining)
        return;
    do {
        RwV3dTransformPoint(out, in, CGame::m_pWorkingMatrix1);
        ++out;
        ++in;
    } while (--remaining);
}
