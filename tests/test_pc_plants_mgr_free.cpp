// Host tests for the Pipes/PC_PlantsMgr.cpp free functions
// (PCPlantsMgrFree, reversed, not device-verified). Weak
// out-of-line stubs for the already-reversed externals
// (CEntity::GetColModel, operator*(CMatrix, CVector),
// TransformPoint). No libc/libm/std::/new/delete/vtable/
// typeinfo stubs. The two __cxx_global_array_dtor stubs
// are local symbols and cannot be called from here; they
// are pinned by nm on the object instead.

#undef NDEBUG
#include "../source/game/Renderer/PCPlantsMgrFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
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

// ---- fixtures: raw storage, no ctor/vtable deps ----
alignas(16) static char entityBuf[sizeof(CEntity)];
alignas(16) static char colBuf[sizeof(CColModel)];
alignas(16) static char matrixBuf[sizeof(CMatrix)];
static CEntity* entity = reinterpret_cast<CEntity*>(entityBuf);
static CColModel* colModel = reinterpret_cast<CColModel*>(colBuf);
static CMatrix* matrix = reinterpret_cast<CMatrix*>(matrixBuf);

static std::vector<std::string> log_;
static const void* g_getColModelThis;
static const CMatrix* g_mulMatrix;
static CVector g_mulVec;
static const RwV3d* g_transformIn;
static const CSimpleTransform* g_transformOf;
static bool g_mutateCentreInMul;

__attribute__((weak)) CColModel& CEntity::GetColModel() {
    log_.push_back("GetColModel");
    g_getColModelThis = this;
    return *colModel;
}

__attribute__((weak)) CVector operator*(const CMatrix& mat,
                                        const CVector& vec) {
    log_.push_back("MatrixMul");
    g_mulMatrix = &mat;
    g_mulVec = vec;
    if (g_mutateCentreInMul)
        colModel->m_sphereBound.m_vecCentre = CVector(999, 999, 999);
    return CVector(mat.tx + vec.x, mat.ty + vec.y, mat.tz + vec.z);
}

__attribute__((weak)) void TransformPoint(
    RwV3d& out, const CSimpleTransform& transform, const RwV3d& in) {
    log_.push_back("TransformPoint");
    g_transformOf = &transform;
    g_transformIn = &in;
    out.x = transform.m_translate.x + in.x;
    out.y = transform.m_translate.y + in.y;
    out.z = transform.m_translate.z + in.z;
}

static void Reset(bool withMatrix, const CVector& centre, float radius) {
    std::memset(entityBuf, 0, sizeof(entityBuf));
    std::memset(colBuf, 0, sizeof(colBuf));
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    colModel->m_sphereBound.m_vecCentre = centre;
    colModel->m_sphereBound.m_fRadius = radius;
    entity->m_pMat = withMatrix ? matrix : nullptr;
    log_.clear();
    g_getColModelThis = nullptr;
    g_mulMatrix = nullptr;
    g_transformIn = nullptr;
    g_transformOf = nullptr;
    g_mutateCentreInMul = false;
}

int main() {
    // Matrix path, outside the sphere: world centre
    // (10,0,0), camera (13,4,0), dist 5, radius 2 -> 3^2.
    Reset(true, CVector(1, 2, 3), 2.0f);
    matrix->tx = 9; matrix->ty = -2; matrix->tz = -3;
    g_mutateCentreInMul = true; // centre copy must shield us
    float r = _CalcDistanceSqrToEntity(entity, CVector(13, 4, 0));
    CHECK(Near(r, 9.0f));
    CHECK(log_.size() == 2 && log_[0] == "GetColModel" &&
          log_[1] == "MatrixMul");
    CHECK(g_getColModelThis == entity);
    CHECK(g_mulMatrix == matrix);
    CHECK(Near(g_mulVec.x, 1) && Near(g_mulVec.y, 2) &&
          Near(g_mulVec.z, 3));

    // Simple-transform path, inside the sphere: quirk, the
    // plain squared centre distance comes back (1, not 0).
    // Centre passed in place (pointer identity pinned).
    Reset(false, CVector(1, 0, 0), 5.0f);
    entity->m_transform.m_translate = CVector(10, 0, 0);
    r = _CalcDistanceSqrToEntity(entity, CVector(12, 0, 0));
    CHECK(Near(r, 1.0f));
    CHECK(log_.size() == 2 && log_[0] == "GetColModel" &&
          log_[1] == "TransformPoint");
    CHECK(g_transformOf == &entity->m_transform);
    CHECK(g_transformIn == reinterpret_cast<const RwV3d*>(
                              &colModel->m_sphereBound.m_vecCentre));

    // Exactly on the sphere: dist == radius, no subtraction.
    Reset(false, CVector(0, 0, 0), 3.0f);
    r = _CalcDistanceSqrToEntity(entity, CVector(0, 3, 0));
    CHECK(Near(r, 9.0f));

    // Negative radius inflates: dist 5, radius -2 -> 7^2.
    Reset(true, CVector(0, 0, 0), -2.0f);
    r = _CalcDistanceSqrToEntity(entity, CVector(3, 4, 0));
    CHECK(Near(r, 49.0f));

    // Zero distance, zero radius.
    Reset(false, CVector(1, 1, 1), 0.0f);
    r = _CalcDistanceSqrToEntity(entity, CVector(1, 1, 1));
    CHECK(Near(r, 0.0f));

    // NaN radius / NaN camera: gt is false, dist kept, the
    // square stays NaN (no clamp, no branch taken).
    const float nan = std::numeric_limits<float>::quiet_NaN();
    Reset(false, CVector(0, 0, 0), nan);
    r = _CalcDistanceSqrToEntity(entity, CVector(3, 4, 0));
    CHECK(Near(r, 25.0f));
    Reset(false, CVector(0, 0, 0), 2.0f);
    r = _CalcDistanceSqrToEntity(entity, CVector(nan, 0, 0));
    CHECK(std::isnan(r));

    if (failures == 0)
        std::printf("test_pc_plants_mgr_free: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
