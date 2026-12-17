#include "FxEmitterFree.h"

// FxEmitterFree — see FxEmitterFree.h. Reimplemented from
// the arm64 disassembly at 0x436C48..0x4370C0 of the locked
// target. Status: reversed, NOT yet verified.

// ---- Globals (fxEmitter.cpp:80-85, .bss, zero-init) ----
RwRaster* g_pRaster;       // 0xA06358
RwMatrixTag* g_pMatrix;    // 0xA06360
RwIm3DVertex* g_pVertex3d; // 0xA06368
uint32 g_rwFlags;          // 0xA06370
int32 g_numTris;           // 0xA06374
int32 g_numVertices;       // 0xA06378

// ---- Externals (asm labels are the original mangled
// names; RenderWare/FxManager_c/CMaths, not reversed here
// unless noted in the header) ----
extern RxObjSpace3DVertex TempVertexBuffer[]
    asm("TempVertexBuffer"); // 0xCFE6F8, Sprite.cpp TU
int32 RwRenderStateGet(int32 state, void* value)
    asm("_Z16RwRenderStateGet13RwRenderStatePv");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
                                    uint32 numVertices,
                                    RwMatrixTag* matrix,
                                    uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 RwIm3DRenderPrimitive(int32 primType)
    asm("_Z21RwIm3DRenderPrimitive15RwPrimitiveType");
int32 RwIm3DEnd() asm("_Z9RwIm3DEndv");
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
RwV3d* RwV3dTransformVectors(RwV3d* out, const RwV3d* in,
                             int32 count,
                             const RwMatrixTag* matrix)
    asm("_Z21RwV3dTransformVectorsP5RwV3dPKS_iPK11RwMatrixTag");
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");
// FxManager_c pool (reversed, Fx/FxManager.cpp; its header
// cannot be included with FxEmitter.h, see header note).
extern uint8 g_fxMan[] asm("g_fxMan"); // 0xA06380
RwMatrixTag* FxMan_FxRwMatrixCreate(void* man)
    asm("_ZN11FxManager_c16FxRwMatrixCreateEv");
void FxMan_FxRwMatrixDestroy(void* man, RwMatrixTag* matrix)
    asm("_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag");
extern float ext_SinTable[] asm("_ZN6CMaths11ms_SinTableE");

namespace {

// Shared flush tail of RenderAddTri/RenderEnd (TERAMATI):
// transform the buffered tris, draw primitive 3, end, and
// reset counters/ptr even when the transform returns null.
void FlushTris() {
    if (RwIm3DTransform(TempVertexBuffer,
                        static_cast<uint32>(g_numTris * 3),
                        g_pMatrix, g_rwFlags)) {
        RwIm3DRenderPrimitive(3);
        RwIm3DEnd();
    }
    g_numTris = 0;
    g_numVertices = 0;
    g_pVertex3d = TempVertexBuffer;
}

uint32 PackColour(int32 r, int32 g, int32 b, int32 a) {
    return static_cast<uint32>(static_cast<uint8>(r)) |
           (static_cast<uint32>(static_cast<uint8>(g)) << 8) |
           (static_cast<uint32>(static_cast<uint8>(b)) << 16) |
           (static_cast<uint32>(static_cast<uint8>(a)) << 24);
}

// fcvtzu semantics (TERAMATI): NaN/negative -> 0, overflow
// saturates to UINT32_MAX, otherwise truncation.
uint32 Fcvtzu(float value) {
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 4294967296.0f) {
        return 0xFFFFFFFFu;
    }
    return static_cast<uint32>(value);
}

RwV3d Cross(const RwV3d& a, const RwV3d& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}

} // namespace

void RenderBegin(RwRaster* raster, RwMatrixTag* matrix,
                 uint32 flags) {
    g_pMatrix = matrix;
    g_rwFlags = flags;
    g_pRaster = raster;
    g_numTris = 0;
    g_numVertices = 0;
    g_pVertex3d = TempVertexBuffer;
    void* current = nullptr;
    RwRenderStateGet(1, &current);
    if (current != raster) {
        RwRenderStateSet(1, raster);
    }
}

void RenderAddTri(float x1, float y1, float z1, float x2,
                  float y2, float z2, float x3, float y3,
                  float z3, float u1, float v1, float u2,
                  float v2, float u3, float v3, int32 r1,
                  int32 g1, int32 b1, int32 a1, int32 r2,
                  int32 g2, int32 b2, int32 a2, int32 r3,
                  int32 g3, int32 b3, int32 a3) {
    RxObjSpace3DVertex* v = g_pVertex3d;
    v[0].pos = {x1, y1, z1};
    v[0].colour = PackColour(r1, g1, b1, a1);
    v[1].pos = {x2, y2, z2};
    v[1].colour = PackColour(r2, g2, b2, a2);
    v[2].pos = {x3, y3, z3};
    v[2].colour = PackColour(r3, g3, b3, a3);
    if (g_pRaster) {
        v[0].u = u1;
        v[0].v = v1;
        v[1].u = u2;
        v[1].v = v2;
        v[2].u = u3;
        v[2].v = v3;
    }
    g_pVertex3d = v + 3;
    const int32 oldVertices = g_numVertices;
    g_numVertices = oldVertices + 3;
    const int32 oldTris = g_numTris;
    g_numTris = oldTris + 1;
    if (oldTris > 4093 || oldVertices >= 2042) {
        FlushTris();
    }
}

void RenderEnd() {
    if (g_numTris == 0) {
        return;
    }
    FlushTris();
}

void RotateVecIntoVec(RwV3d* dst, RwV3d* a, RwV3d* b) {
    // Constants TERAMATI (.rodata 0x74447C..0x744488, in
    // memory order 0.5657f, 0.7071f, 0.4243f); the cross
    // operand spelling below reproduces the exact formula.
    RwV3d right = Cross({0.4243f, 0.5657f, 0.7071f}, *b);
    RwV3dNormalize(&right, &right);
    RwMatrixTag* matrix = FxMan_FxRwMatrixCreate(g_fxMan);
    matrix->right = right;
    matrix->up = *b;
    matrix->at = Cross(*b, right);
    matrix->pos = {0.0f, 0.0f, 0.0f};
    RwMatrixUpdate(matrix);
    RwV3dTransformVectors(dst, a, 1, matrix);
    FxMan_FxRwMatrixDestroy(g_fxMan, matrix);
}

void RotateVecAboutVec(RwV3d* dst, RwV3d* vec, RwV3d* axis,
                       float angle) {
    const float scaled = angle * 256.0f / 6.2831855f;
    const float sin = ext_SinTable[Fcvtzu(scaled) & 0xFF];
    const float cos =
        ext_SinTable[Fcvtzu(scaled + 64.0f) & 0xFF];
    const float t = 1.0f - cos;
    const float ax = axis->x, ay = axis->y, az = axis->z;
    // vec is re-read per row after each store, as in the
    // original: with dst == vec the y/z rows see the new
    // x (and z sees the new y) (TERAMATI aliasing quirk).
    dst->x = vec->x * (cos + t * ax * ax) +
             vec->y * (t * ax * ay - sin * az) +
             vec->z * (t * ax * az + sin * ay);
    dst->y = vec->x * (t * ax * ay + sin * az) +
             vec->y * (cos + t * ay * ay) +
             vec->z * (t * ay * az - sin * ax);
    dst->z = vec->x * (t * ax * az - sin * ay) +
             vec->y * (t * ay * az + sin * ax) +
             vec->z * (cos + t * az * az);
}
