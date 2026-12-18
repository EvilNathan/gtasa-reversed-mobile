// Host tests for RwMatrix (bamatrix.cpp). No device, no game
// process. The externals this TU calls (_rwInvSqrt,
// RwV3dLength, _rwerror, RwErrorSet, RwFreeListCreate...,
// RwFreeListDestroy) are not reversed yet (ledger: unmapped),
// so they get strong recording fakes with the original mangled
// names. No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwMatrix.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}
static bool NearV(const RwV3d& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}
template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// ---- recording fakes for unreversed externals ----
static int g_errorCalls;
static int32 g_errorCode;
static std::string g_errorMessage;
static int g_errorSetCalls;
static int32 g_errorSetPlugin, g_errorSetCode;
struct RwErrorFake {
    int32 pluginID;
    int32 errorCode;
};
int32 _rwerror(int32 code, ...) {
    va_list args;
    va_start(args, code);
    g_errorMessage = va_arg(args, const char*);
    va_end(args);
    g_errorCalls++;
    g_errorCode = code;
    return 777;
}
void RwErrorSet(RwError* error) {
    const RwErrorFake* fake =
        reinterpret_cast<const RwErrorFake*>(error);
    g_errorSetCalls++;
    g_errorSetPlugin = fake->pluginID;
    g_errorSetCode = fake->errorCode;
}
float _rwInvSqrt(float value) {
    return value > 0.0f ? 1.0f / std::sqrt(value) : 0.0f;
}
float RwV3dLength(const RwV3d* vector) {
    return std::sqrt(vector->x * vector->x +
                     vector->y * vector->y +
                     vector->z * vector->z);
}
static int32 g_createEntrySize, g_createBlockSize, g_createAlign;
static int32 g_createPrealloc;
static void* g_createStorage;
static bool g_failCreate;
static int g_destroyFreeListCalls;
alignas(8) static unsigned char g_freeList[0x38];
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList) {
    g_createEntrySize = entrySize;
    g_createBlockSize = entriesPerBlock;
    g_createAlign = alignment;
    g_createPrealloc = numBlocksToPrealloc;
    g_createStorage = freeList;
    if (g_failCreate)
        return nullptr;
    return reinterpret_cast<RwFreeList*>(g_freeList);
}
void RwFreeListDestroy(RwFreeList*) { g_destroyFreeListCalls++; }

// ---- engine block ----
alignas(16) static unsigned char g_engine[0x400];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engine;
static void*& GlobalsFreeList() {
    return At<void*>(g_engine, 0x300);
}
static int32& GlobalsOptimizations() {
    return At<int32>(g_engine, 0x308);
}
static bool g_failAlloc;
static void* FakeFreeListAlloc(RwFreeList*) {
    if (g_failAlloc)
        return nullptr;
    void* entry = std::malloc(0x40);
    std::memset(entry, 0xAB, 0x40);
    return entry;
}
static int g_freeCalls;
static void FakeFreeListFree(RwFreeList*, void* entry) {
    g_freeCalls++;
    std::free(entry);
}
static void InstallEngineFns() {
    At<void*>(g_engine, 0x268) =
        reinterpret_cast<void*>(&FakeFreeListAlloc);
    At<void*>(g_engine, 0x270) =
        reinterpret_cast<void*>(&FakeFreeListFree);
}

static RwMatrixTag Make(RwV3d right, RwV3d up, RwV3d at,
                        RwV3d pos, uint32 flags) {
    RwMatrixTag matrix;
    matrix.right = right;
    matrix.up = up;
    matrix.at = at;
    matrix.pos = pos;
    matrix.flags = flags;
    matrix.pad1 = matrix.pad2 = matrix.pad3 = 0xABABABAB;
    return matrix;
}
static RwMatrixTag Identity(uint32 flags = 0x20003) {
    return Make({1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0, 0, 0},
                flags);
}
static RwV3d TransformPoint(const RwV3d& point,
                            const RwMatrixTag& matrix) {
    return {point.x * matrix.right.x + point.y * matrix.up.x +
                point.z * matrix.at.x + matrix.pos.x,
            point.x * matrix.right.y + point.y * matrix.up.y +
                point.z * matrix.at.y + matrix.pos.y,
            point.x * matrix.right.z + point.y * matrix.up.z +
                point.z * matrix.at.z + matrix.pos.z};
}
static bool IsIdentity(const RwMatrixTag& matrix) {
    return NearV(matrix.right, 1, 0, 0) &&
           NearV(matrix.up, 0, 1, 0) &&
           NearV(matrix.at, 0, 0, 1) &&
           NearV(matrix.pos, 0, 0, 0);
}

static int g_multFnCalls;
static void CountingMultFn(RwMatrixTag* dst,
                           const RwMatrixTag* src1,
                           const RwMatrixTag* src2) {
    g_multFnCalls++;
    *dst = *src1;
    dst->pos.x += src2->pos.x;
}

int main() {
    InstallEngineFns();
    std::memset(g_engine + 0x300, 0, 0x28);

    // Open: default free-list params, tolerances, optimizations.
    CHECK(_rwMatrixOpen(g_engine, 0x300, 0) == g_engine);
    CHECK(g_createEntrySize == 0x40 && g_createBlockSize == 256 &&
          g_createAlign == 4 && g_createPrealloc == 1);
    CHECK(g_createStorage != nullptr);
    CHECK(GlobalsFreeList() == g_freeList);
    CHECK(GlobalsOptimizations() == 0x20000);
    RwMatrixTolerance tolerances;
    CHECK(RwEngineGetMatrixTolerances(&tolerances) == 1);
    CHECK(Near(tolerances.normal, 0.01f) &&
          Near(tolerances.orthogonal, 0.01f) &&
          Near(tolerances.identity, 0.01f));
    tolerances = {0.1f, 0.2f, 0.3f};
    CHECK(RwEngineSetMatrixTolerances(&tolerances) == 1);
    RwMatrixTolerance readBack;
    RwEngineGetMatrixTolerances(&readBack);
    CHECK(Near(readBack.normal, 0.1f) &&
          Near(readBack.orthogonal, 0.2f) &&
          Near(readBack.identity, 0.3f));
    tolerances = {0.01f, 0.01f, 0.01f};
    RwEngineSetMatrixTolerances(&tolerances);

    // Create/Destroy: identity, flags, pads left as allocated.
    RwMatrixTag* created = RwMatrixCreate();
    CHECK(created != nullptr && IsIdentity(*created));
    CHECK(created->flags == 0x20003);
    CHECK(created->pad1 == 0xABABABAB &&
          created->pad2 == 0xABABABAB &&
          created->pad3 == 0xABABABAB);
    CHECK(RwMatrixDestroy(created) == 1 && g_freeCalls == 1);
    g_failAlloc = true;
    CHECK(RwMatrixCreate() == nullptr);
    g_failAlloc = false;

    // Multiply: (p A) B == p (A B), flags are ANDed.
    RwMatrixTag a = Make({1, 2, 0}, {0, 1, 3}, {2, 0, 1},
                         {5, -2, 7}, 0x20003);
    RwMatrixTag b = Make({0, 1, 0}, {-1, 0, 2}, {1, 1, 1},
                         {-3, 4, 0}, 0x3);
    RwMatrixTag product;
    CHECK(RwMatrixMultiply(&product, &a, &b) == &product);
    CHECK(product.flags == 0x3);
    const RwV3d point = {1.5f, -2.0f, 0.25f};
    RwV3d sequential = TransformPoint(TransformPoint(point, a), b);
    RwV3d combined = TransformPoint(point, product);
    CHECK(NearV(combined, sequential.x, sequential.y,
                sequential.z));

    // Custom mult fn, then null restores MatrixMultiply.
    CHECK(_rwMatrixSetMultFn(&CountingMultFn) == 1);
    RwMatrixMultiply(&product, &a, &b);
    CHECK(g_multFnCalls == 1 && Near(product.pos.x, a.pos.x + b.pos.x));
    CHECK(_rwMatrixSetMultFn(nullptr) == 1);
    RwMatrixMultiply(&product, &a, &b);
    CHECK(g_multFnCalls == 1);
    CHECK(NearV(TransformPoint(point, product), sequential.x,
                sequential.y, sequential.z));

    // Determinant and error measures.
    RwMatrixTag scaled = Identity();
    RwV3d scale = {2, 3, 4};
    RwMatrixScale(&scaled, &scale, rwCOMBINEREPLACE);
    CHECK(Near(_rwMatrixDeterminant(&scaled), 24.0f));
    RwMatrixTag identity = Identity();
    CHECK(Near(_rwMatrixDeterminant(&identity), 1.0f));
    CHECK(Near(_rwMatrixNormalError(&identity), 0.0f));
    CHECK(Near(_rwMatrixOrthogonalError(&identity), 0.0f));
    CHECK(Near(_rwMatrixIdentityError(&identity), 0.0f));
    RwMatrixTag stretched = Make({2, 0, 0}, {0, 1, 0}, {0, 0, 1},
                                 {1, 0, 0}, 0);
    CHECK(Near(_rwMatrixNormalError(&stretched), 9.0f));
    CHECK(Near(_rwMatrixIdentityError(&stretched), 2.0f));
    RwMatrixTag skewed = Make({1, 0, 0}, {1, 0, 0}, {0, 0, 1},
                              {0, 0, 0}, 0);
    CHECK(Near(_rwMatrixOrthogonalError(&skewed), 1.0f));

    // Optimize only rewrites flags.
    RwMatrixTag optimized = Identity(0xFF);
    CHECK(RwMatrixOptimize(&optimized, nullptr) == &optimized);
    CHECK(optimized.flags == (0xFFu & ~0x20003u) + 0x20003u);
    optimized = stretched;
    optimized.flags = 0x20003;
    RwMatrixOptimize(&optimized, nullptr);
    CHECK(optimized.flags == 0x2); // up/at orthogonal only
    CHECK(NearV(optimized.right, 2, 0, 0));
    RwMatrixTag updated = Identity();
    CHECK(RwMatrixUpdate(&updated) == &updated);
    CHECK(updated.flags == 0);

    // OrthoNormalize a perturbed rotation.
    RwMatrixTag perturbed = Make({1, 0.1f, 0}, {-0.05f, 1, 0.2f},
                                 {0, -0.1f, 1}, {3, 4, 5}, 0x20000);
    RwMatrixTag ortho;
    ortho.flags = 0x20000;
    CHECK(RwMatrixOrthoNormalize(&ortho, &perturbed) == &ortho);
    CHECK(ortho.flags == 0x3);
    CHECK(NearV(ortho.pos, 3, 4, 5));
    CHECK(_rwMatrixNormalError(&ortho) < 1e-6f);
    CHECK(_rwMatrixOrthogonalError(&ortho) < 1e-6f);
    CHECK(Near(_rwMatrixDeterminant(&ortho), 1.0f));
    // Zero right vector: rebuilt from up/at.
    RwMatrixTag degenerate = Make({0, 0, 0}, {0, 1, 0}, {0, 0, 1},
                                  {0, 0, 0}, 0);
    RwMatrixOrthoNormalize(&ortho, &degenerate);
    CHECK(IsIdentity(ortho));

    // Rotate about Z by 90 degrees, all combine modes.
    RwMatrixTag rotated = Identity(0x20003);
    RwV3d zAxis = {0, 0, 5}; // non-unit on purpose
    CHECK(RwMatrixRotate(&rotated, &zAxis, 90.0f,
                         rwCOMBINEREPLACE) == &rotated);
    CHECK(NearV(rotated.right, 0, 1, 0));
    CHECK(NearV(rotated.up, -1, 0, 0));
    CHECK(NearV(rotated.at, 0, 0, 1));
    CHECK(rotated.flags == 0x3);
    RwMatrixTag pre = Identity(0x3);
    RwV3d shift = {10, 0, 0};
    RwMatrixTranslate(&pre, &shift, rwCOMBINEPOSTCONCAT);
    RwMatrixRotate(&pre, &zAxis, 90.0f, rwCOMBINEPRECONCAT);
    CHECK(NearV(pre.right, 0, 1, 0));
    CHECK(NearV(pre.pos, 10, 0, 0)); // rotation applied first
    CHECK(pre.flags == 0x3);
    RwMatrixTag post = pre;
    RwMatrixRotate(&post, &zAxis, -90.0f, rwCOMBINEPOSTCONCAT);
    CHECK(NearV(post.right, 1, 0, 0));
    CHECK(NearV(post.pos, 0, -10, 0)); // pos rotated

    // Invalid combine: error reported, null returned, but
    // RwMatrixRotate still returns the matrix (quirk).
    const RwOpCombineType invalid =
        static_cast<RwOpCombineType>(7);
    RwMatrixTag victim = Identity();
    CHECK(RwMatrixScale(&victim, &scale, invalid) == nullptr);
    CHECK(g_errorCalls == 1 &&
          g_errorCode == static_cast<int32>(0x80000003u));
    CHECK(g_errorMessage == "Invalid combination type");
    CHECK(g_errorSetCalls == 1 && g_errorSetPlugin == 0 &&
          g_errorSetCode == 777);
    CHECK(RwMatrixRotate(&victim, &zAxis, 10.0f, invalid) ==
          &victim);
    CHECK(g_errorCalls == 2);
    CHECK(RwMatrixTranslate(&victim, &shift, invalid) == nullptr);
    CHECK(RwMatrixTransform(&victim, &identity, invalid) ==
          nullptr);
    CHECK(RwMatrixRotateOneMinusCosineSine(&victim, &zAxis, 0.0f,
                                           1.0f, invalid) ==
          nullptr);
    CHECK(g_errorCalls == 5);

    // Invert: generic, orthonormal, identity-optimization.
    RwMatrixTag general = Make({2, 0.5f, 0}, {0, 3, 1},
                               {1, 0, 4}, {5, -6, 7}, 0);
    RwMatrixTag inverse;
    CHECK(RwMatrixInvert(&inverse, &general) == &inverse);
    CHECK(inverse.flags == 0);
    RwMatrixMultiply(&product, &general, &inverse);
    CHECK(IsIdentity(product));
    RwMatrixTag rotation = Identity(0x3);
    RwMatrixRotate(&rotation, &zAxis, 30.0f, rwCOMBINEREPLACE);
    rotation.pos = {1, 2, 3};
    rotation.flags = 0x3;
    RwMatrixInvert(&inverse, &rotation);
    CHECK(inverse.flags == 0x3);
    RwMatrixMultiply(&product, &rotation, &inverse);
    CHECK(IsIdentity(product));
    RwMatrixTag identityFlagged = Make({9, 9, 9}, {9, 9, 9},
                                       {9, 9, 9}, {9, 9, 9},
                                       0x20000);
    RwMatrixInvert(&inverse, &identityFlagged);
    CHECK(NearV(inverse.right, 9, 9, 9)); // copied verbatim
    CHECK(_rwMatrixSetOptimizations(0) == 1);
    RwMatrixInvert(&inverse, &identityFlagged);
    CHECK(!NearV(inverse.right, 9, 9, 9)); // generic path now
    CHECK(_rwMatrixSetOptimizations(0x20000) == 1);

    // Scale modes and flag/pad quirks.
    RwMatrixTag scaledReplace = Identity(0x20003);
    RwMatrixScale(&scaledReplace, &scale, rwCOMBINEREPLACE);
    CHECK(NearV(scaledReplace.right, 2, 0, 0));
    CHECK(NearV(scaledReplace.up, 0, 3, 0));
    CHECK(NearV(scaledReplace.at, 0, 0, 4));
    CHECK(scaledReplace.flags == 0);
    // REPLACE identity init never stores to pad1/pad2/pad3
    // (TERAMATI 0x27EA9C store set skips 0x1C/0x2C/0x3C).
    CHECK(scaledReplace.pad1 == 0xABABABAB &&
          scaledReplace.pad2 == 0xABABABAB &&
          scaledReplace.pad3 == 0xABABABAB);
    RwMatrixTag scaledPre = general;
    scaledPre.flags = 0x20003;
    RwMatrixScale(&scaledPre, &scale, rwCOMBINEPRECONCAT);
    CHECK(NearV(scaledPre.right, 4, 1, 0));
    CHECK(NearV(scaledPre.up, 0, 9, 3));
    CHECK(NearV(scaledPre.pos, 5, -6, 7));
    CHECK(scaledPre.flags == 0);
    RwMatrixTag scaledPost = general;
    RwMatrixScale(&scaledPost, &scale, rwCOMBINEPOSTCONCAT);
    CHECK(NearV(scaledPost.right, 4, 1.5f, 0));
    CHECK(NearV(scaledPost.pos, 10, -18, 28));

    // Translate modes and flag quirk.
    RwMatrixTag translated = Identity(0x20003);
    RwV3d offset = {1, 2, 3};
    RwMatrixTranslate(&translated, &offset, rwCOMBINEREPLACE);
    CHECK(IsIdentity(translated) == false);
    CHECK(NearV(translated.pos, 1, 2, 3));
    CHECK(translated.flags == 0x3);
    CHECK(translated.pad1 == 0xABABABAB &&
          translated.pad2 == 0xABABABAB);
    RwMatrixTranslate(&translated, &offset, rwCOMBINEPOSTCONCAT);
    CHECK(NearV(translated.pos, 2, 4, 6));
    CHECK(translated.flags == 0x3);
    RwMatrixTag translatedPre = Identity(0x3);
    RwMatrixRotate(&translatedPre, &zAxis, 90.0f,
                   rwCOMBINEREPLACE);
    RwV3d xShift = {10, 0, 0};
    RwMatrixTranslate(&translatedPre, &xShift,
                      rwCOMBINEPRECONCAT);
    CHECK(NearV(translatedPre.pos, 0, 10, 0));

    // Transform modes.
    RwMatrixTag transformed = Identity(0x20003);
    RwMatrixTransform(&transformed, &general, rwCOMBINEREPLACE);
    CHECK(NearV(transformed.right, 2, 0.5f, 0));
    CHECK(transformed.flags == 0);
    RwMatrixTag transformPre = Identity(0x3);
    RwMatrixTransform(&transformPre, &rotation,
                      rwCOMBINEPRECONCAT);
    CHECK(NearV(transformPre.pos, 1, 2, 3));
    CHECK(transformPre.flags == 0x3);
    RwMatrixTag transformPost = Identity(0x3);
    RwMatrixTransform(&transformPost, &rotation,
                      rwCOMBINEPOSTCONCAT);
    CHECK(NearV(transformPost.pos, 1, 2, 3));

    // QueryRotate: 90 degrees about Z with a centre.
    RwMatrixTag query = Identity(0x3);
    RwMatrixRotate(&query, &zAxis, 90.0f, rwCOMBINEREPLACE);
    query.pos = {1, 0, 0};
    RwV3d axis, centre;
    float angle = 0.0f;
    CHECK(RwMatrixQueryRotate(&query, &axis, &angle, &centre) ==
          &query);
    CHECK(NearV(axis, 0, 0, 1));
    CHECK(Near(angle, 90.0f));
    // Quirk (TERAMATI): centre comes from inverting the
    // singular (I - M), so det == 0 and invDet == 1; for a
    // pure Z rotation only inverse.at.z (= 2) survives.
    CHECK(NearV(centre, 0, 0, 0));
    query.pos = {0, 0, 3};
    RwMatrixQueryRotate(&query, &axis, &angle, &centre);
    CHECK(NearV(centre, 0, 0, 6));
    // 180 degrees about X: axis rebuilt from the diagonal.
    RwV3d xAxis = {1, 0, 0};
    RwMatrixTag halfTurn = Identity(0x3);
    RwMatrixRotate(&halfTurn, &xAxis, 180.0f, rwCOMBINEREPLACE);
    RwMatrixQueryRotate(&halfTurn, &axis, &angle, &centre);
    CHECK(NearV(axis, 1, 0, 0));
    CHECK(Near(angle, 180.0f));
    CHECK(NearV(centre, 0, 0, 0));
    // Identity: zero axis, zero angle.
    RwMatrixQueryRotate(&identity, &axis, &angle, &centre);
    CHECK(NearV(axis, 0, 0, 0));
    CHECK(Near(angle, 0.0f));

    // Close frees the list; reopening honours new params;
    // a failing create makes Open return null.
    CHECK(_rwMatrixClose(g_engine, 0x300, 0) == g_engine);
    CHECK(g_destroyFreeListCalls == 1);
    CHECK(GlobalsFreeList() == nullptr);
    CHECK(_rwMatrixClose(g_engine, 0x300, 0) == g_engine);
    CHECK(g_destroyFreeListCalls == 1);
    RwMatrixSetFreeListCreateParams(64, 2);
    CHECK(_rwMatrixOpen(g_engine, 0x300, 0) == g_engine);
    CHECK(g_createBlockSize == 64 && g_createPrealloc == 2);
    CHECK(_rwMatrixClose(g_engine, 0x300, 0) == g_engine);
    g_failCreate = true;
    CHECK(_rwMatrixOpen(g_engine, 0x300, 0) == nullptr);
    g_failCreate = false;
    RwMatrixSetFreeListCreateParams(256, 1);

    if (failures == 0)
        std::printf("test_rw_matrix: all checks passed\n");
    return failures ? 1 : 0;
}
