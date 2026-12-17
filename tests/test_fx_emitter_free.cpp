// Host tests for the Effects/fxEmitter.cpp free functions
// (FxEmitterFree, reversed, not device-verified). Weak stubs
// for the already-reversed externals (FxManager_c matrix
// pool, CMaths::ms_SinTable storage, g_fxMan storage);
// strong stubs for the unreversed RenderWare calls and
// TempVertexBuffer storage. No libc/libm/std::/new/delete
// or vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Fx/FxEmitterFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- recording state ----
static void* currentRaster = nullptr;
static int renderStateGetCalls = 0, renderStateSetCalls = 0;
static int32 lastSetState = -1;
static void* lastSetValue = nullptr;
static int transformCalls = 0, primitiveCalls = 0, endCalls = 0;
static uint32 lastTransformCount = 0, lastTransformFlags = 0;
static RwMatrixTag* lastTransformMatrix = nullptr;
static int32 lastPrimitive = -1;
static bool transformReturnsNull = false;
static RwMatrixTag poolMatrix;
static RwMatrixTag updatedMatrix;
static int matrixCreateCalls = 0, matrixDestroyCalls = 0;
static RwMatrixTag* destroyedMatrix = nullptr;

// ---- weak stubs/storage: already reversed ----
__attribute__((weak)) alignas(16) char stub_g_fxMan[0x118]
    asm("g_fxMan");
__attribute__((weak)) float stub_SinTable[256]
    asm("_ZN6CMaths11ms_SinTableE");
__attribute__((weak)) RwMatrixTag* stub_FxRwMatrixCreate(void*)
    asm("_ZN11FxManager_c16FxRwMatrixCreateEv");
__attribute__((weak)) RwMatrixTag* stub_FxRwMatrixCreate(void*) {
    ++matrixCreateCalls;
    return &poolMatrix;
}
__attribute__((weak)) void stub_FxRwMatrixDestroy(void*,
                                                  RwMatrixTag*)
    asm("_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag");
__attribute__((weak)) void
stub_FxRwMatrixDestroy(void*, RwMatrixTag* matrix) {
    ++matrixDestroyCalls;
    destroyedMatrix = matrix;
}

// ---- strong stubs/storage: not yet reversed ----
RxObjSpace3DVertex TempVertexBuffer[8192];
int32 stub_RwRenderStateGet(int32, void*)
    asm("_Z16RwRenderStateGet13RwRenderStatePv");
int32 stub_RwRenderStateGet(int32 state, void* value) {
    ++renderStateGetCalls;
    CHECK(state == 1);
    *static_cast<void**>(value) = currentRaster;
    return 1;
}
int32 stub_RwRenderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stub_RwRenderStateSet(int32 state, void* value) {
    ++renderStateSetCalls;
    lastSetState = state;
    lastSetValue = value;
    currentRaster = value;
    return 1;
}
RxObjSpace3DVertex* stub_RwIm3DTransform(RxObjSpace3DVertex*,
                                         uint32, RwMatrixTag*,
                                         uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
RxObjSpace3DVertex* stub_RwIm3DTransform(
    RxObjSpace3DVertex* vertices, uint32 count,
    RwMatrixTag* matrix, uint32 flags) {
    ++transformCalls;
    CHECK(vertices == TempVertexBuffer);
    lastTransformCount = count;
    lastTransformMatrix = matrix;
    lastTransformFlags = flags;
    return transformReturnsNull ? nullptr : vertices;
}
int32 stub_RwIm3DRenderPrimitive(int32)
    asm("_Z21RwIm3DRenderPrimitive15RwPrimitiveType");
int32 stub_RwIm3DRenderPrimitive(int32 primType) {
    ++primitiveCalls;
    lastPrimitive = primType;
    return 1;
}
int32 stub_RwIm3DEnd() asm("_Z9RwIm3DEndv");
int32 stub_RwIm3DEnd() {
    ++endCalls;
    return 1;
}
RwV3d* stub_RwV3dNormalize(RwV3d*, const RwV3d*)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
RwV3d* stub_RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    const float len = std::sqrt(in->x * in->x + in->y * in->y +
                                in->z * in->z);
    *out = {in->x / len, in->y / len, in->z / len};
    return out;
}
RwV3d* stub_RwV3dTransformVectors(RwV3d*, const RwV3d*, int32,
                                  const RwMatrixTag*)
    asm("_Z21RwV3dTransformVectorsP5RwV3dPKS_iPK11RwMatrixTag");
RwV3d* stub_RwV3dTransformVectors(RwV3d* out, const RwV3d* in,
                                  int32 count,
                                  const RwMatrixTag* matrix) {
    CHECK(count == 1);
    const RwV3d v = *in;
    *out = {v.x * matrix->right.x + v.y * matrix->up.x +
                v.z * matrix->at.x,
            v.x * matrix->right.y + v.y * matrix->up.y +
                v.z * matrix->at.y,
            v.x * matrix->right.z + v.y * matrix->up.z +
                v.z * matrix->at.z};
    return out;
}
RwMatrixTag* stub_RwMatrixUpdate(RwMatrixTag*)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");
RwMatrixTag* stub_RwMatrixUpdate(RwMatrixTag* matrix) {
    updatedMatrix = *matrix;
    return matrix;
}

static void AddTri() {
    RenderAddTri(1, 2, 3, 4, 5, 6, 7, 8, 9, 0.1f, 0.2f, 0.3f,
                 0.4f, 0.5f, 0.6f, 0x1FF, -1, 0x102, 4, 5, 6, 7,
                 8, 9, 10, 11, 12);
}

int main() {
    static int fakeRasterA, fakeRasterB;
    RwMatrixTag matrix{};
    auto* rasterA = reinterpret_cast<RwRaster*>(&fakeRasterA);
    auto* rasterB = reinterpret_cast<RwRaster*>(&fakeRasterB);

    // RenderBegin: state set only when raster changes.
    currentRaster = rasterA;
    g_numTris = 9;
    g_numVertices = 27;
    g_pVertex3d = TempVertexBuffer + 5;
    RenderBegin(rasterA, &matrix, 0x1234);
    CHECK(renderStateGetCalls == 1);
    CHECK(renderStateSetCalls == 0);
    CHECK(g_pRaster == rasterA && g_pMatrix == &matrix);
    CHECK(g_rwFlags == 0x1234);
    CHECK(g_numTris == 0 && g_numVertices == 0);
    CHECK(g_pVertex3d == TempVertexBuffer);
    RenderBegin(rasterB, nullptr, 1);
    CHECK(renderStateSetCalls == 1 && lastSetState == 1);
    CHECK(lastSetValue == rasterB);
    RenderBegin(nullptr, nullptr, 1);
    CHECK(renderStateSetCalls == 2 && lastSetValue == nullptr);

    // RenderAddTri with raster: pos/colour/uv, normal kept.
    RenderBegin(rasterA, &matrix, 7);
    for (int i = 0; i < 3; ++i) {
        TempVertexBuffer[i].normal = {10.0f + i, 20, 30};
        TempVertexBuffer[i].u = TempVertexBuffer[i].v = -1;
    }
    AddTri();
    CHECK(TempVertexBuffer[0].pos.x == 1 &&
          TempVertexBuffer[0].pos.z == 3);
    CHECK(TempVertexBuffer[1].pos.x == 4 &&
          TempVertexBuffer[2].pos.z == 9);
    CHECK(TempVertexBuffer[0].colour == 0x0402FFFFu);
    CHECK(TempVertexBuffer[1].colour == 0x08070605u);
    CHECK(TempVertexBuffer[2].colour == 0x0C0B0A09u);
    CHECK_NEAR(TempVertexBuffer[0].u, 0.1f);
    CHECK_NEAR(TempVertexBuffer[1].v, 0.4f);
    CHECK_NEAR(TempVertexBuffer[2].u, 0.5f);
    CHECK_NEAR(TempVertexBuffer[2].v, 0.6f);
    CHECK(TempVertexBuffer[0].normal.x == 10 &&
          TempVertexBuffer[2].normal.x == 12);
    CHECK(g_pVertex3d == TempVertexBuffer + 3);
    CHECK(g_numTris == 1 && g_numVertices == 3);
    CHECK(transformCalls == 0);

    // No raster: u/v untouched.
    RenderBegin(nullptr, &matrix, 7);
    TempVertexBuffer[0].u = TempVertexBuffer[0].v = -2;
    AddTri();
    CHECK(TempVertexBuffer[0].u == -2 &&
          TempVertexBuffer[0].v == -2);
    CHECK(g_numTris == 1);

    // Flush boundary: old tris 4093 / old verts 2041 no flush.
    g_pVertex3d = TempVertexBuffer;
    g_numTris = 4093;
    g_numVertices = 2041;
    AddTri();
    CHECK(transformCalls == 0);
    CHECK(g_numTris == 4094 && g_numVertices == 2044);

    // Flush by old vertices >= 2042; count uses new tris.
    g_pVertex3d = TempVertexBuffer;
    g_numTris = 5;
    g_numVertices = 2042;
    AddTri();
    CHECK(transformCalls == 1 && primitiveCalls == 1 &&
          endCalls == 1);
    CHECK(lastTransformCount == 18);
    CHECK(lastTransformMatrix == &matrix &&
          lastTransformFlags == 7);
    CHECK(lastPrimitive == 3);
    CHECK(g_numTris == 0 && g_numVertices == 0);
    CHECK(g_pVertex3d == TempVertexBuffer);

    // Flush by old tris > 4093, transform null: still reset,
    // no primitive/end.
    transformReturnsNull = true;
    g_pVertex3d = TempVertexBuffer;
    g_numTris = 4094;
    g_numVertices = 0;
    AddTri();
    CHECK(transformCalls == 2 && primitiveCalls == 1 &&
          endCalls == 1);
    CHECK(lastTransformCount == 4095u * 3u);
    CHECK(g_numTris == 0 && g_numVertices == 0);
    transformReturnsNull = false;

    // RenderEnd with zero tris leaves state untouched.
    g_numTris = 0;
    g_numVertices = 7;
    g_pVertex3d = TempVertexBuffer + 2;
    RenderEnd();
    CHECK(transformCalls == 2);
    CHECK(g_numVertices == 7);
    CHECK(g_pVertex3d == TempVertexBuffer + 2);

    // RenderEnd flush + reset.
    g_numTris = 2;
    RenderEnd();
    CHECK(transformCalls == 3 && primitiveCalls == 2 &&
          endCalls == 2);
    CHECK(lastTransformCount == 6);
    CHECK(g_numTris == 0 && g_numVertices == 0);
    CHECK(g_pVertex3d == TempVertexBuffer);

    // RotateVecIntoVec: b=(0,0,1) gives right ~(0.8,-0.6,0),
    // at ~(0.6,0.8,0); flags/pads untouched, pos zeroed.
    for (auto& byte : reinterpret_cast<unsigned char (&)[sizeof(
             poolMatrix)]>(poolMatrix)) {
        byte = 0xAB;
    }
    RwV3d a{1, 0, 0}, b{0, 0, 1}, dst{};
    RotateVecIntoVec(&dst, &a, &b);
    CHECK(matrixCreateCalls == 1 && matrixDestroyCalls == 1);
    CHECK(destroyedMatrix == &poolMatrix);
    CHECK_NEAR(updatedMatrix.right.x, 0.8f);
    CHECK_NEAR(updatedMatrix.right.y, -0.6f);
    CHECK_NEAR(updatedMatrix.right.z, 0.0f);
    CHECK(updatedMatrix.up.z == 1);
    CHECK_NEAR(updatedMatrix.at.x, 0.6f);
    CHECK_NEAR(updatedMatrix.at.y, 0.8f);
    CHECK(updatedMatrix.pos.x == 0 && updatedMatrix.pos.y == 0 &&
          updatedMatrix.pos.z == 0);
    CHECK(updatedMatrix.flags == 0xABABABABu);
    CHECK(updatedMatrix.pad1 == 0xABABABABu);
    CHECK_NEAR(dst.x, 0.8f);
    CHECK_NEAR(dst.y, -0.6f);
    a = {0, 1, 0};
    RotateVecIntoVec(&dst, &a, &b);
    CHECK_NEAR(dst.z, 1.0f); // up column verbatim

    // RotateVecAboutVec with a real sine table.
    for (int i = 0; i < 256; ++i) {
        stub_SinTable[i] =
            std::sin(static_cast<float>(i) * 6.2831855f / 256.0f);
    }
    RwV3d vec{1, 0, 0}, axis{0, 0, 1};
    RotateVecAboutVec(&dst, &vec, &axis, 1.5707963f);
    CHECK_NEAR(dst.x, 0.0f);
    CHECK_NEAR(dst.y, 1.0f);
    CHECK_NEAR(dst.z, 0.0f);
    RotateVecAboutVec(&dst, &vec, &axis, 0.0f);
    CHECK_NEAR(dst.x, 1.0f);
    CHECK_NEAR(dst.y, 0.0f);

    // Negative angle: fcvtzu saturates to sin=table[0]=0,
    // cos=table[0]=0 (no wrap to -90 degrees).
    vec = {1, 2, 3};
    RotateVecAboutVec(&dst, &vec, &axis, -1.5707963f);
    CHECK_NEAR(dst.x, 0.0f);
    CHECK_NEAR(dst.y, 0.0f);
    CHECK_NEAR(dst.z, 3.0f);
    // NaN behaves the same.
    RotateVecAboutVec(&dst, &vec, &axis,
                      std::numeric_limits<float>::quiet_NaN());
    CHECK_NEAR(dst.x, 0.0f);
    CHECK_NEAR(dst.z, 3.0f);

    // Axis is not normalised.
    vec = {1, 0, 0};
    axis = {0, 0, 2};
    RotateVecAboutVec(&dst, &vec, &axis, 1.5707963f);
    CHECK_NEAR(dst.y, 2.0f);

    // Aliasing dst == vec: y row reads the new x (~0).
    vec = {1, 0, 0};
    axis = {0, 0, 1};
    RotateVecAboutVec(&vec, &vec, &axis, 1.5707963f);
    CHECK_NEAR(vec.x, 0.0f);
    CHECK_NEAR(vec.y, 0.0f);
    CHECK_NEAR(vec.z, 0.0f);

    if (failures == 0) {
        std::printf("test_fx_emitter_free: all checks passed\n");
    }
    return failures ? 1 : 0;
}
