// Host tests for CPedPath/CPedPathNode (reversed, NOT verified
// on device). Externals already reversed in other repo files
// (CEntity::GetColModel/GetBoundCentre, CPlaceable::
// AllocateMatrix, CSimpleTransform::UpdateMatrix, CWorld scan
// code statics/AdvanceCurrentScanCode/ClearScanCodes,
// CModelInfo::ms_modelInfoPtrs) are weak stubs here, attribute
// in front of the out-of-line definition.
#undef NDEBUG
#include "../source/game/Control/PedPath.h"
#include "../source/game/Core/World.h"
#include "../source/game/ModelInfo/BaseModelInfo.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define WEAK __attribute__((weak))

static bool Near(float a, float b) { return std::fabs(a - b) < 0.001f; }

// ---- fake collision model / model info ----
alignas(16) static char g_colStorage[sizeof(CColModel)];
static CColModel* g_colModel =
    reinterpret_cast<CColModel*>(g_colStorage);
alignas(16) static char g_modelStorage[sizeof(CBaseModelInfo)];
static CBaseModelInfo* g_modelInfo =
    reinterpret_cast<CBaseModelInfo*>(g_modelStorage);

WEAK CBaseModelInfo* StubModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK uint16 CWorld::ms_nCurrentScanCode;
WEAK CRepeatSector CWorld::ms_aRepeatSectors[256];

static int g_clearScanCount;
WEAK void CWorld::ClearScanCodes() { g_clearScanCount++; }
WEAK void CWorld::AdvanceCurrentScanCode() {
    if (ms_nCurrentScanCode == 0xFFFF) {
        ClearScanCodes();
        ms_nCurrentScanCode = 1;
    } else {
        ++ms_nCurrentScanCode;
    }
}

// ---- fake entities / matrices (raw storage, no ctor/vptr) ----
alignas(16) static char g_entityStorage[16][sizeof(CEntity)];
static int g_entityNext;
alignas(16) static char g_matrixStorage[16][sizeof(CMatrix)];
static int g_matrixNext;
alignas(16) static char g_allocMatrixStorage[sizeof(CMatrix)];
static int g_allocateCount, g_updateMatrixCount;

static CMatrix* NewMatrix(float tx, float ty) {
    CMatrix* m = reinterpret_cast<CMatrix*>(
        g_matrixStorage[g_matrixNext++ % 16]);
    std::memset(static_cast<void*>(m), 0, sizeof(CMatrix));
    m->xx = m->yy = m->zz = 1.0f;
    m->tx = tx;
    m->ty = ty;
    return m;
}

static CEntity* NewEntity(float tx, float ty, int32 type = 2) {
    CEntity* e = reinterpret_cast<CEntity*>(
        g_entityStorage[g_entityNext++ % 16]);
    std::memset(static_cast<void*>(e), 0, sizeof(CEntity));
    e->m_pMat = NewMatrix(tx, ty);
    e->m_transform.m_translate = CVector(tx, ty, 0.0f);
    e->m_nFlags.bUsesCollision = 1;
    e->m_nModelIndex = 7;
    e->m_info.nType = static_cast<uint8>(type);
    return e;
}

WEAK CColModel& CEntity::GetColModel() { return *g_colModel; }
WEAK CVector CEntity::GetBoundCentre() const {
    return m_pMat ? CVector(m_pMat->tx, m_pMat->ty, m_pMat->tz)
                  : m_transform.m_translate;
}
WEAK void CPlaceable::AllocateMatrix() {
    g_allocateCount++;
    m_pMat = reinterpret_cast<CMatrix*>(g_allocMatrixStorage);
}
WEAK void CSimpleTransform::UpdateMatrix(CMatrix* matrix) const {
    g_updateMatrixCount++;
    std::memset(static_cast<void*>(matrix), 0, sizeof(CMatrix));
    matrix->xx = matrix->yy = matrix->zz = 1.0f;
    matrix->tx = m_translate.x;
    matrix->ty = m_translate.y;
    matrix->tz = m_translate.z;
}

static void SetBox(float minX, float minY, float maxX, float maxY,
                   float radius) {
    std::memset(g_colStorage, 0, sizeof(g_colStorage));
    g_colModel->m_boxBound.m_vecMin = CVector(minX, minY, -1.0f);
    g_colModel->m_boxBound.m_vecMax = CVector(maxX, maxY, 1.0f);
    g_colModel->m_sphereBound.m_fRadius = radius;
    std::memset(g_modelStorage, 0, sizeof(g_modelStorage));
    g_modelInfo->m_pColModel = g_colModel;
    StubModelInfoPtrs[7] = g_modelInfo;
}

static CPedPathNode g_nodes[40][40];
static void ResetNodes() {
    for (int x = 0; x < 40; x++)
        for (int y = 0; y < 40; y++) {
            g_nodes[x][y].BlockedState = CPedPathNode::BLST_FREE;
            g_nodes[x][y].X = static_cast<int8>(x);
            g_nodes[x][y].Y = static_cast<int8>(y);
            g_nodes[x][y].DistanceToTarget =
                CPedPathNode::LARGESTPOSSIBLEDISTANCE;
            g_nodes[x][y].pNext = g_nodes[x][y].pPrevious = nullptr;
        }
}
static int CountBlocked(int state = -1) {
    int n = 0;
    for (int x = 0; x < 40; x++)
        for (int y = 0; y < 40; y++)
            if (state < 0 ? g_nodes[x][y].BlockedState != 0
                          : g_nodes[x][y].BlockedState == state)
                n++;
    return n;
}
static void ResetSectors() {
    for (auto& sector : CWorld::ms_aRepeatSectors)
        for (auto& list : sector.m_ptrListArray)
            list.m_pHead = nullptr;
}

int main() {
    CHECK(sizeof(CPedPathNode) == 0x18);
    CHECK(sizeof(CPedPath) == 0x1);
    CHECK(CPedPathNode::BLST_BUILDING == 2);
    CHECK(CPedPath::PPFLG_FREETHENJUMP == 2);

    // --- AddBlockade, identity matrix at origin ---
    // Grid point (i,j) offset = (i*0.7-14, j*0.7-14). Box
    // min(-1,-2) max(1,2): |dx| < 1.3 -> i 19..21,
    // -2.3 < dy < 2.3 -> j 17..23.
    SetBox(-1.0f, -2.0f, 1.0f, 2.0f, 20.0f);
    ResetNodes();
    g_nodes[20][20].BlockedState = CPedPathNode::BLST_BUILDING;
    CVector topLeft(-14.0f, -14.0f, 0.0f);
    CPedPath::AddBlockade(NewEntity(0.0f, 0.0f), g_nodes,
                          &topLeft);
    CHECK(CountBlocked() == 21);
    CHECK(CountBlocked(CPedPathNode::BLST_CAR) == 20);
    // Pre-blocked cell keeps its state.
    CHECK(g_nodes[20][20].BlockedState ==
          CPedPathNode::BLST_BUILDING);
    CHECK(g_nodes[18][20].BlockedState == 0);
    CHECK(g_nodes[22][20].BlockedState == 0);
    CHECK(g_nodes[20][16].BlockedState == 0);
    CHECK(g_nodes[20][24].BlockedState == 0);

    // --- bound-sphere early-outs ---
    SetBox(-1.0f, -2.0f, 1.0f, 2.0f, 1.0f);
    ResetNodes();
    CPedPath::AddBlockade(NewEntity(100.0f, 0.0f), g_nodes,
                          &topLeft);
    CHECK(CountBlocked() == 0);
    CPedPath::AddBlockade(NewEntity(-100.0f, 0.0f), g_nodes,
                          &topLeft);
    CHECK(CountBlocked() == 0);
    CPedPath::AddBlockade(NewEntity(0.0f, 100.0f), g_nodes,
                          &topLeft);
    CHECK(CountBlocked() == 0);

    // --- rotated 90 degrees: side/front swap ---
    SetBox(-1.0f, -2.0f, 1.0f, 2.0f, 20.0f);
    ResetNodes();
    CEntity* rotated = NewEntity(0.0f, 0.0f);
    rotated->m_pMat->xx = 0.0f;
    rotated->m_pMat->yx = 1.0f;
    rotated->m_pMat->xy = -1.0f;
    rotated->m_pMat->yy = 0.0f;
    CPedPath::AddBlockade(rotated, g_nodes, &topLeft);
    CHECK(CountBlocked() == 21);
    CHECK(g_nodes[17][20].BlockedState == 1);
    CHECK(g_nodes[23][20].BlockedState == 1);
    CHECK(g_nodes[20][19].BlockedState == 1);
    CHECK(g_nodes[20][21].BlockedState == 1);
    CHECK(g_nodes[20][18].BlockedState == 0);
    CHECK(g_nodes[16][20].BlockedState == 0);

    // --- no matrix yet: AllocateMatrix + UpdateMatrix ---
    ResetNodes();
    CEntity* noMat = NewEntity(0.0f, 0.0f);
    noMat->m_pMat = nullptr;
    g_allocateCount = g_updateMatrixCount = 0;
    CPedPath::AddBlockade(noMat, g_nodes, &topLeft);
    CHECK(g_allocateCount == 1);
    CHECK(g_updateMatrixCount == 1);
    CHECK(CountBlocked() == 21);

    // --- AddBuildingBlockade: type gate + BLST_CAR quirk ---
    ResetNodes();
    CPedPath::AddBuildingBlockade(NewEntity(0.0f, 0.0f, 2),
                                  g_nodes, &topLeft);
    CHECK(CountBlocked() == 0);
    CPedPath::AddBuildingBlockade(NewEntity(0.0f, 0.0f, 1),
                                  g_nodes, &topLeft);
    CHECK(CountBlocked() == 21);
    CHECK(CountBlocked(CPedPathNode::BLST_CAR) == 21);
    CHECK(CountBlocked(CPedPathNode::BLST_BUILDING) == 0);

    // --- sector lists: scan-code + bUsesCollision gates ---
    SetBox(-1.0f, -2.0f, 1.0f, 2.0f, 20.0f);
    CWorld::ms_nCurrentScanCode = 42;
    CEntity* scanned = NewEntity(0.0f, 0.0f);
    scanned->m_nScanCode = 42;
    CEntity* noCollision = NewEntity(0.0f, 0.0f);
    noCollision->m_nFlags.bUsesCollision = 0;
    CEntity* eligible = NewEntity(0.0f, 0.0f);
    CPtrNode nodes[3];
    nodes[0] = {scanned, &nodes[1]};
    nodes[1] = {noCollision, &nodes[2]};
    nodes[2] = {eligible, nullptr};
    CPtrList list;
    list.m_pHead = &nodes[0];
    ResetNodes();
    CPedPath::AddBlockadeSectorList(list, g_nodes, &topLeft);
    CHECK(CountBlocked() == 21);
    CHECK(eligible->m_nScanCode == 42);
    CHECK(noCollision->m_nScanCode == 0);
    // Second pass: everyone is scanned or collision-free.
    ResetNodes();
    CPedPath::AddBlockadeSectorList(list, g_nodes, &topLeft);
    CHECK(CountBlocked() == 0);
    // Building sector list stamps the scan code even when the
    // entity turns out not to be a building.
    CEntity* notBuilding = NewEntity(0.0f, 0.0f, 2);
    CPtrNode bNode{notBuilding, nullptr};
    CPtrList bList;
    bList.m_pHead = &bNode;
    ResetNodes();
    CPedPath::AddBuildingBlockadeSectorList(bList, g_nodes,
                                            &topLeft);
    CHECK(CountBlocked() == 0);
    CHECK(notBuilding->m_nScanCode == 42);

    // --- CalcPedRoute: rejects ---
    CVector points[32];
    int16 num = -1;
    ResetSectors();
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_CANJUMPCARS,
                                 CVector(0, 0, 0),
                                 CVector(24, 0, 0), points, &num,
                                 20) == 0);
    CHECK(num == 0);
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_CANJUMPCARS,
                                 CVector(0, 0, 0),
                                 CVector(0, 0, 24), points, &num,
                                 20) == 0);
    // Same cell.
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_CANJUMPCARS,
                                 CVector(0, 0, 0),
                                 CVector(0, 0, 0), points,
                                 &num, 20) == 0);
    CHECK(num == 0);

    // --- CalcPedRoute: straight line, Flag = CANJUMPCARS ---
    // TopLeft = (-10.5, -14, 0); start cell (15,20), target
    // (25,20): 10 straight steps. Points are preset to TopLeft
    // xy with z=99 to expose the never-incremented C quirk:
    // points[0] ends as plain TopLeftPoint, points[1..] keep
    // their preset z.
    for (auto& p : points)
        p = CVector(-10.5f, -14.0f, 99.0f);
    CWorld::ms_nCurrentScanCode = 7;
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_CANJUMPCARS,
                                 CVector(0, 0, 0), CVector(7, 0, 0),
                                 points, &num, 20) == 1);
    CHECK(num == 10);
    CHECK(CWorld::ms_nCurrentScanCode == 8);
    CHECK(Near(points[0].x, -10.5f) && Near(points[0].y, -14.0f) &&
          Near(points[0].z, 0.0f));
    CHECK(Near(points[1].x, 1.4f) && Near(points[1].y, 0.0f) &&
          Near(points[1].z, 99.0f));
    CHECK(Near(points[9].x, 7.0f) && Near(points[9].y, 0.0f));
    // Requested cap and zero request.
    for (auto& p : points)
        p = CVector(-10.5f, -14.0f, 99.0f);
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_CANJUMPCARS,
                                 CVector(0, 0, 0), CVector(7, 0, 0),
                                 points, &num, 3) == 1);
    CHECK(num == 3);
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_CANJUMPCARS,
                                 CVector(0, 0, 0), CVector(7, 0, 0),
                                 points, &num, 0) == 1);
    CHECK(num == 0);
    // Scan-code wraparound.
    CWorld::ms_nCurrentScanCode = 0xFFFF;
    g_clearScanCount = 0;
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_CANJUMPCARS,
                                 CVector(0, 0, 0), CVector(7, 0, 0),
                                 points, &num, 20) == 1);
    CHECK(g_clearScanCount == 1);
    CHECK(CWorld::ms_nCurrentScanCode == 1);

    // --- CalcPedRoute: blockade detour, Flag = FREEPATHONLY ---
    // Vehicle at (3.5,0), box +-0.5: blocks cells X 19..21,
    // Y 19..21, so the straight row is cut and the route must
    // detour (diagonals keep it at 10 points, none inside the block).
    SetBox(-0.5f, -0.5f, 0.5f, 0.5f, 10.0f);
    ResetSectors();
    CEntity* car = NewEntity(3.5f, 0.0f);
    CPtrNode carNode{car, nullptr};
    // Sectors x 59..60, y 59..60 -> repeat indices below.
    for (int sy = 59; sy <= 60; sy++)
        for (int sx = 59; sx <= 60; sx++)
            CWorld::ms_aRepeatSectors[((sy & 15) << 4) | (sx & 15)]
                .m_ptrListArray[0]
                .m_pHead = &carNode;
    for (auto& p : points)
        p = CVector(-10.5f, -14.0f, 99.0f);
    CWorld::ms_nCurrentScanCode = 100;
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_FREEPATHONLY,
                                 CVector(0, 0, 0), CVector(7, 0, 0),
                                 points, &num, 32) == 1);
    CHECK(num == 10);
    bool detoured = false;
    for (int i = 1; i < num; i++)
        if (!Near(points[i].y, 0.0f))
            detoured = true;
    CHECK(detoured);
    CHECK(car->m_nScanCode == 101);
    for (int i = 1; i < num; i++) {
        int cellX = static_cast<int>(
            std::lround((points[i].x + 10.5f) / 0.7f));
        int cellY = static_cast<int>(
            std::lround((points[i].y + 14.0f) / 0.7f));
        CHECK(!(cellX >= 19 && cellX <= 21 && cellY >= 19 &&
                cellY <= 21));
    }
    CHECK(Near(points[num - 1].x, 7.0f));
    // Same setup with CANJUMPCARS ignores the car entirely.
    for (auto& p : points)
        p = CVector(-10.5f, -14.0f, 99.0f);
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_CANJUMPCARS,
                                 CVector(0, 0, 0), CVector(7, 0, 0),
                                 points, &num, 32) == 1);
    CHECK(num == 10);

    // --- CalcPedRoute: target walled in -> no route ---
    SetBox(-3.0f, -3.0f, 3.0f, 3.0f, 10.0f);
    ResetSectors();
    CEntity* wall = NewEntity(7.0f, 0.0f);
    CPtrNode wallNode{wall, nullptr};
    for (int sy = 59; sy <= 60; sy++)
        for (int sx = 59; sx <= 60; sx++)
            CWorld::ms_aRepeatSectors[((sy & 15) << 4) | (sx & 15)]
                .m_ptrListArray[2]
                .m_pHead = &wallNode;
    num = -1;
    CHECK(CPedPath::CalcPedRoute(CPedPath::PPFLG_FREETHENJUMP,
                                 CVector(0, 0, 0), CVector(7, 0, 0),
                                 points, &num, 32) == 0);
    CHECK(num == 0);

    if (failures == 0)
        std::printf("test_ped_path: all checks passed\n");
    return failures ? 1 : 0;
}
