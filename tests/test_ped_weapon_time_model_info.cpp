// Host tests for PedWeaponTimeModelInfo.cpp (CPedModelInfo,
// CWeaponModelInfo, CTimeModelInfo, CLodTimeModelInfo).
// CBaseModelInfo/CClumpModelInfo/CColModel and the RenderWare
// externals are stubbed with recording fakes; at integration the
// real BaseModelInfo.cpp/ClumpModelInfo.cpp/ColModel.cpp replace
// those stubs (strong definitions here win over weak ones in
// tests/collision_stubs.cpp).
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/ModelInfo/PedWeaponTimeModelInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- CBaseModelInfo / atomic branch stubs ------------------------
CCamera TheCamera;

CBaseModelInfo::CBaseModelInfo() {
    std::memset(m_modelName, 0, sizeof(m_modelName));
    m_hashKey = 0;
    m_numRefs = 0;
    m_txdIndex = -1;
    m_alpha = 0;
    m_num2dEffects = 0;
    m_n2dEffects = 0;
    m_dynamicIndex = -1;
    m_flags = 0;
    m_pColModel = nullptr;
    m_lodDistance = 0.0f;
    m_pRwObject = nullptr;
}
CAtomicModelInfo* CBaseModelInfo::AsAtomicModelInfoPtr() {
    return nullptr;
}
CDamageAtomicModelInfo* CBaseModelInfo::AsDamageAtomicModelInfoPtr() {
    return nullptr;
}
CLodAtomicModelInfo* CBaseModelInfo::AsLodAtomicModelInfoPtr() {
    return nullptr;
}
CTimeInfo* CBaseModelInfo::GetTimeInfo() { return nullptr; }
void CBaseModelInfo::Init() { m_flags = 0xC0; }
void CBaseModelInfo::Shutdown() {}
void CBaseModelInfo::SetAnimFile(const char*) {}
void CBaseModelInfo::ConvertAnimFileIndex() {}
u_native CBaseModelInfo::GetAnimFileIndex() {
    return static_cast<u_native>(-1);
}

CAtomicModelInfo* CAtomicModelInfo::AsAtomicModelInfoPtr() {
    return this;
}
void CAtomicModelInfo::Init() { CBaseModelInfo::Init(); }
RwObject* CAtomicModelInfo::CreateInstance() { return nullptr; }
RwObject* CAtomicModelInfo::CreateInstance(RwMatrixTag*) {
    return nullptr;
}
void CAtomicModelInfo::DeleteRwObject() { m_pRwObject = nullptr; }
uint8 CAtomicModelInfo::GetModelType() { return 1; }
int32 CAtomicModelInfo::GetRwModelType() { return 1; }
void CAtomicModelInfo::SetAtomic(RpAtomic* atomic) {
    m_pRwObject = reinterpret_cast<RwObject*>(atomic);
}

uint8 CLodAtomicModelInfo::GetModelType() { return 8; }
CLodAtomicModelInfo* CLodAtomicModelInfo::AsLodAtomicModelInfoPtr() {
    return this;
}
void CLodAtomicModelInfo::Init() { CAtomicModelInfo::Init(); }

// --- CClumpModelInfo stubs ---------------------------------------
static int g_clumpInit, g_clumpSetClump, g_clumpDelete;
static RwObjectNameIdAssocation* g_frameIds;
static void* g_rendererData;
static RpAtomic* g_rendererAtomic;
static RwFrame* g_gunflashFrame;

void CClumpModelInfo::Init() {
    ++g_clumpInit;
    CBaseModelInfo::Init();
    m_animFileIndex = static_cast<unsigned long long>(-1);
}
void CClumpModelInfo::Shutdown() {}
void CClumpModelInfo::DeleteRwObject() {
    ++g_clumpDelete;
    m_pRwObject = nullptr;
}
uint8 CClumpModelInfo::GetModelType() { return 5; }
int32 CClumpModelInfo::GetRwModelType() { return 2; }
RwObject* CClumpModelInfo::CreateInstance() { return nullptr; }
RwObject* CClumpModelInfo::CreateInstance(RwMatrixTag*) {
    return nullptr;
}
void CClumpModelInfo::SetAnimFile(const char*) {}
void CClumpModelInfo::ConvertAnimFileIndex() {}
unsigned long long CClumpModelInfo::GetAnimFileIndex() {
    return m_animFileIndex;
}
CBoundingBox& CClumpModelInfo::GetBoundingBox() {
    return *m_pColModel;
}
void CClumpModelInfo::SetClump(RpClump* clump) {
    ++g_clumpSetClump;
    m_pRwObject = reinterpret_cast<RwObject*>(clump);
}
void CClumpModelInfo::SetFrameIds(RwObjectNameIdAssocation* data) {
    g_frameIds = data;
}
RwFrame* CClumpModelInfo::GetFrameFromName(RpClump*,
                                           const char* name) {
    return std::strcmp(name, "gunflash") == 0 ? g_gunflashFrame
                                              : nullptr;
}
RpAtomic* CClumpModelInfo::SetAtomicRendererCB(RpAtomic* atomic,
                                               void* data) {
    g_rendererAtomic = atomic;
    g_rendererData = data;
    return atomic;
}

// --- CColModel / primitives stubs --------------------------------
static int g_colCtor, g_colDtor, g_colDelete, g_allocateData;
static CColSphere g_spheres[12];
static CCollisionData g_colData;

CBoundingBox::CBoundingBox() {}
CCollisionData::CCollisionData() {}
CColModel::CColModel() {
    ++g_colCtor;
    m_level = 0xFF;
    m_pColData = nullptr;
}
CColModel::~CColModel() { ++g_colDtor; }
void* CColModel::operator new(std::size_t size) noexcept {
    return ::operator new(size);
}
void CColModel::operator delete(void* ptr) {
    ++g_colDelete;
    ::operator delete(ptr);
}
void CColModel::AllocateData(int32 nSpheres, int32, int32, int32,
                             int32, bool) {
    ++g_allocateData;
    CHECK(nSpheres == 12);
    std::memset(static_cast<void*>(g_spheres), 0xAB, sizeof(g_spheres));
    g_colData.m_pSphereArray = g_spheres;
    m_pColData = &g_colData;
}
void CSphere::Set(float radius, const CVector& centre) {
    m_fRadius = radius;
    m_vecCentre = centre;
}
void CBox::Set(const CVector& min, const CVector& max) {
    m_vecMin = min;
    m_vecMax = max;
}

// --- RenderWare fakes --------------------------------------------
// Hierarchy matrices: identity rotation, pos = (boneId, 0, 0).
static RwMatrixTag g_boneMatrices[64];
static RwMatrixTag g_working1, g_working2;
RwMatrixTag* CGame::m_pWorkingMatrix1 = &g_working1;
RwMatrixTag* CGame::m_pWorkingMatrix2 = &g_working2;

static void ResetMatrices() {
    for (int i = 0; i < 64; ++i) {
        std::memset(static_cast<void*>(&g_boneMatrices[i]), 0, sizeof(RwMatrixTag));
        g_boneMatrices[i].right.x = 1.0f;
        g_boneMatrices[i].up.y = 1.0f;
        g_boneMatrices[i].at.z = 1.0f;
        g_boneMatrices[i].pos.x = static_cast<float>(i);
    }
    std::memset(static_cast<void*>(&g_working1), 0, sizeof(g_working1));
    std::memset(static_cast<void*>(&g_working2), 0, sizeof(g_working2));
}

static int g_hierarchyFromClump;
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump*) {
    return reinterpret_cast<RpHAnimHierarchy*>(g_boneMatrices);
}
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump*) {
    ++g_hierarchyFromClump;
    return nullptr;
}
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy* h) {
    return reinterpret_cast<RwMatrixTag*>(h);
}
int32 RpHAnimIDGetIndex(RpHAnimHierarchy*, int32 id) { return id; }
RwMatrixTag* RwMatrixInvert(RwMatrixTag* out, const RwMatrixTag* in) {
    *out = *in;
    out->pos.x = -in->pos.x;
    out->pos.y = -in->pos.y;
    out->pos.z = -in->pos.z;
    return out;
}
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combine) {
    CHECK(static_cast<int32>(combine) == 1);
    matrix->pos.x += transform->pos.x;
    matrix->pos.y += transform->pos.y;
    matrix->pos.z += transform->pos.z;
    return matrix;
}
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32 count,
                            const RwMatrixTag* matrix) {
    for (int32 i = 0; i < count; ++i) {
        out[i].x = in[i].x + matrix->pos.x;
        out[i].y = in[i].y + matrix->pos.y;
        out[i].z = in[i].z + matrix->pos.z;
    }
    return out;
}

static RpAtomic* g_forAllAtomic;
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data) {
    callback(g_forAllAtomic, data);
    return clump;
}
RpAtomic* CVisibilityPlugins::RenderPedCB(RpAtomic* a) { return a; }
RpAtomic* CVisibilityPlugins::RenderWeaponCB(RpAtomic* a) {
    return a;
}

static const char* g_frameName;
const char* GetFrameNodeName(RwFrame*) { return g_frameName; }
static int g_forAllChildren;
RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrame* (*)(RwFrame*, void*), void*) {
    ++g_forAllChildren;
    return frame;
}

static RpAtomic* g_setFrameAtomic;
static RwFrame* g_setFrameFrame;
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame) {
    g_setFrameAtomic = atomic;
    g_setFrameFrame = frame;
    return atomic;
}
static RpClump* g_removedFrom;
static RpAtomic* g_removedAtomic;
RpClump* RpClumpRemoveAtomic(RpClump* clump, RpAtomic* atomic) {
    g_removedFrom = clump;
    g_removedAtomic = atomic;
    return clump;
}
static RpClump* g_addedTo;
static RpAtomic* g_addedAtomic;
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic) {
    g_addedTo = clump;
    g_addedAtomic = atomic;
    return clump;
}
static int g_resync;
RpAtomic* _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic) {
    ++g_resync;
    return atomic;
}
static RpAtomic* g_firstObject;
RpAtomic* GetFirstObject(RwFrame*) { return g_firstObject; }
static int g_alphaCalls;
static int32 g_alphaValue;
void CVehicle_SetComponentAtomicAlpha(RpAtomic*, int32 alpha) {
    ++g_alphaCalls;
    g_alphaValue = alpha;
}

// Fake clump/frame: frame matrix at frame+0x20, pos (10,0,0), so
// the inverted working matrix translates by (-10,0,0).
alignas(16) static char g_clumpBuf[0x100];
alignas(16) static char g_frameBuf[0x100];
static RpClump* MakeClump() {
    std::memset(g_clumpBuf, 0, sizeof(g_clumpBuf));
    std::memset(g_frameBuf, 0, sizeof(g_frameBuf));
    At<RwFrame*>(g_clumpBuf, 0x8) =
        reinterpret_cast<RwFrame*>(g_frameBuf);
    RwMatrixTag& matrix = At<RwMatrixTag>(g_frameBuf, 0x20);
    matrix.right.x = matrix.up.y = matrix.at.z = 1.0f;
    matrix.pos.x = 10.0f;
    return reinterpret_cast<RpClump*>(g_clumpBuf);
}

int main() {
    ResetMatrices();
    RpClump* clump = MakeClump();
    alignas(16) static char atomicBuf[0x100];
    g_forAllAtomic = reinterpret_cast<RpAtomic*>(atomicBuf);

    // --- CTimeModelInfo / CLodTimeModelInfo ---
    CTimeModelInfo time;
    CHECK(time.GetModelType() == 3);
    CHECK(time.GetTimeInfo() == &time.m_time);
    CHECK(reinterpret_cast<char*>(time.GetTimeInfo()) -
              reinterpret_cast<char*>(&time) ==
          0x48);
    time.m_time.SetTimes(20, 6);
    CHECK(time.m_time.GetTimeOn() == 20);
    CHECK(time.m_time.GetTimeOff() == 6);
    CBaseModelInfo* timeBase = &time;
    CHECK(timeBase->GetModelType() == 3);
    CHECK(timeBase->GetTimeInfo() == &time.m_time);
    CHECK(time.AsAtomicModelInfoPtr() == &time);

    CLodTimeModelInfo lodTime;
    lodTime.numChildren = 2;
    CHECK(lodTime.GetModelType() == 3);
    CHECK(lodTime.GetTimeInfo() == &lodTime.m_time);
    CHECK(reinterpret_cast<char*>(lodTime.GetTimeInfo()) -
              reinterpret_cast<char*>(&lodTime) ==
          0x4C);
    CHECK(lodTime.AsLodAtomicModelInfoPtr() == &lodTime);

    // --- CPedModelInfo basics ---
    CPedModelInfo ped;
    ped.m_pHitColModel = nullptr;
    CHECK(ped.GetModelType() == 7);
    CClumpModelInfo* pedClump = &ped;
    CHECK(pedClump->GetModelType() == 7);

    // IncrementVoice
    ped.m_FirstVoice = 5;
    ped.m_LastVoice = 7;
    ped.m_NextVoice = 5;
    ped.IncrementVoice();
    CHECK(ped.m_NextVoice == 6);
    ped.IncrementVoice();
    CHECK(ped.m_NextVoice == 7);
    ped.IncrementVoice();
    CHECK(ped.m_NextVoice == 5); // wraps to first
    ped.m_NextVoice = 2;         // below first
    ped.IncrementVoice();
    CHECK(ped.m_NextVoice == 5);
    ped.m_FirstVoice = -1;
    ped.IncrementVoice();
    CHECK(ped.m_NextVoice == -1);
    ped.m_FirstVoice = 5;
    ped.m_LastVoice = -1;
    ped.IncrementVoice();
    CHECK(ped.m_NextVoice == -1);

    // Inline accessors
    ped.SetCanDriveCars(0x12345);
    CHECK(ped.m_drivesWhichCars == 0x2345);
    CHECK(ped.CanPedDriveCars(0x4));
    CHECK(!ped.CanPedDriveCars(0x8));
    ped.SetFlags(0x10002);
    CHECK(ped.GetFlag(2));
    CHECK(!ped.GetFlag(1));
    ped.SetRadioStations(-3, 9);
    CHECK(ped.GetFirstRadioStation() == -3);
    CHECK(ped.GetSecondRadioStation() == 9);
    ped.SetRace(4);
    CHECK(ped.GetRace() == 4);
    ped.AddXtraAtomics(clump); // no-op, must not crash
    ped.SetFaceTexture(nullptr);
    CHECK(CPedModelInfo::GetLastFaceTexture() == nullptr);

    // Static tables
    CHECK(CPedModelInfo::m_pColNodeInfos[0].boneId == 5);
    CHECK(CPedModelInfo::m_pColNodeInfos[0].nPieceType == 9);
    CHECK_F(CPedModelInfo::m_pColNodeInfos[11].fRadius, 0.16f);
    CHECK(CPedModelInfo::m_pColNodeInfos[3].pName == nullptr);

    // --- CreateHitColModelSkinned via SetClump ---
    g_clumpSetClump = g_hierarchyFromClump = 0;
    ped.SetClump(clump);
    CHECK(g_clumpSetClump == 1);
    CHECK(g_frameIds == CPedModelInfo::m_pPedIds);
    CHECK(g_hierarchyFromClump == 1);
    CHECK(g_rendererData ==
          reinterpret_cast<void*>(&CVisibilityPlugins::RenderPedCB));
    CHECK(ped.m_pHitColModel != nullptr);
    CHECK(g_allocateData == 1);
    // Sphere 0: offset 0.05 + bone 5 - frame 10 = -4.95
    CHECK_F(g_spheres[0].m_vecCentre.x, -4.95f);
    CHECK_F(g_spheres[0].m_fRadius, 0.15f);
    CHECK(g_spheres[0].m_data.m_nSurfaceType == 0x3E);
    CHECK(g_spheres[0].m_data.m_nPieceType == 9);
    CHECK(g_spheres[0].m_data.m_lighting == 0xAB); // untouched
    // Sphere 3: offset -0.1 + bone 2 - 10 = -8.1
    CHECK_F(g_spheres[3].m_vecCentre.x, -8.1f);
    CHECK(g_spheres[3].m_data.m_nPieceType == 4);
    CHECK_F(ped.m_pHitColModel->m_sphereBound.m_fRadius, 1.5f);
    CHECK_F(ped.m_pHitColModel->m_sphereBound.m_vecCentre.x, 0.0f);
    CHECK_F(ped.m_pHitColModel->m_boxBound.m_vecMin.x, -0.5f);
    CHECK_F(ped.m_pHitColModel->m_boxBound.m_vecMin.z, -1.2f);
    CHECK_F(ped.m_pHitColModel->m_boxBound.m_vecMax.z, 1.2f);
    CHECK(ped.m_pHitColModel->m_level == 0);

    // SetClump again: hit model exists, not recreated.
    ped.SetClump(clump);
    CHECK(g_allocateData == 1);

    // --- AnimatePedColModelSkinned (existing model) ---
    CColModel* animated = ped.AnimatePedColModelSkinned(clump);
    CHECK(animated == ped.m_pHitColModel);
    CHECK_F(g_spheres[0].m_vecCentre.x, -4.95f);
    // Bounds centre: bone 3 - frame 10 = -7
    CHECK_F(animated->m_sphereBound.m_vecCentre.x, -7.0f);
    CHECK_F(animated->m_boxBound.m_vecMin.x, -8.2f);
    CHECK_F(animated->m_boxBound.m_vecMax.x, -5.8f);

    // --- AnimatePedColModelSkinnedWorld ---
    animated = ped.AnimatePedColModelSkinnedWorld(clump);
    CHECK(animated == ped.m_pHitColModel);
    CHECK_F(g_spheres[0].m_vecCentre.x, 5.05f); // 0.05 + bone 5
    CHECK_F(animated->m_sphereBound.m_vecCentre.x, 3.0f);
    CHECK_F(animated->m_boxBound.m_vecMin.x, 1.8f);
    CHECK_F(animated->m_boxBound.m_vecMax.x, 4.2f);

    // --- DeleteRwObject / destructor ---
    int dtorBefore = g_colDtor;
    ped.DeleteRwObject();
    CHECK(g_clumpDelete == 1);
    CHECK(ped.m_pHitColModel == nullptr);
    CHECK(g_colDtor == dtorBefore + 1);

    // Animate with no hit model: creates, returns un-animated
    // (bounds stay at origin).
    animated = ped.AnimatePedColModelSkinned(clump);
    CHECK(animated != nullptr);
    CHECK_F(animated->m_sphereBound.m_vecCentre.x, 0.0f);
    // World variant creates and animates.
    ped.DeleteRwObject();
    animated = ped.AnimatePedColModelSkinnedWorld(clump);
    CHECK_F(animated->m_sphereBound.m_vecCentre.x, 3.0f);
    dtorBefore = g_colDtor;
    {
        CPedModelInfo scoped;
        scoped.m_pHitColModel = ped.m_pHitColModel;
        ped.m_pHitColModel = nullptr;
    }
    CHECK(g_colDtor == dtorBefore + 1);

    // --- Free callbacks ---
    alignas(16) static char atomicA[0x100], atomicB[0x100];
    RpAtomic* list[2] = {nullptr, nullptr};
    RpAtomic** cursor = list;
    CHECK(GetAtomicListCB(reinterpret_cast<RpAtomic*>(atomicA),
                          &cursor) ==
          reinterpret_cast<RpAtomic*>(atomicA));
    CHECK(list[0] == reinterpret_cast<RpAtomic*>(atomicA));
    CHECK(cursor == list + 1);

    int32 count = 0;
    CountAtomicsCB(reinterpret_cast<RpAtomic*>(atomicA), &count);
    CountAtomicsCB(reinterpret_cast<RpAtomic*>(atomicB), &count);
    CHECK(count == 2);

    // Attach: B (listed) moves onto A's frame/clump.
    std::memset(atomicA, 0, sizeof(atomicA));
    std::memset(atomicB, 0, sizeof(atomicB));
    At<RwFrame*>(atomicA, 0x8) =
        reinterpret_cast<RwFrame*>(g_frameBuf);
    At<RpClump*>(atomicA, 0x58) = clump;
    alignas(16) static char otherClumpBuf[0x100];
    At<RpClump*>(atomicB, 0x58) =
        reinterpret_cast<RpClump*>(otherClumpBuf);
    RpAtomic* attachList[1] = {reinterpret_cast<RpAtomic*>(atomicB)};
    RpAtomic** attachCursor = attachList;
    AttachAtomicsFromListCB(reinterpret_cast<RpAtomic*>(atomicA),
                            &attachCursor);
    CHECK(g_setFrameAtomic ==
          reinterpret_cast<RpAtomic*>(atomicB));
    CHECK(g_setFrameFrame == reinterpret_cast<RwFrame*>(g_frameBuf));
    CHECK(g_removedFrom ==
          reinterpret_cast<RpClump*>(otherClumpBuf));
    CHECK(g_addedTo == clump);
    CHECK(g_addedAtomic == reinterpret_cast<RpAtomic*>(atomicB));
    CHECK(attachCursor == attachList + 1);

    // FindPedFrameFromNameCB: first character skipped both sides.
    struct FindData {
        const char* name;
        RwFrame* found;
    } find{"Xhead", nullptr};
    g_frameName = "Shead";
    RwFrame* frame = reinterpret_cast<RwFrame*>(g_frameBuf);
    CHECK(FindPedFrameFromNameCB(frame, &find) == nullptr);
    CHECK(find.found == frame);
    find = {"Xhead", nullptr};
    g_frameName = "Smid";
    g_forAllChildren = 0;
    CHECK(FindPedFrameFromNameCB(frame, &find) == frame);
    CHECK(find.found == nullptr);
    CHECK(g_forAllChildren == 1);

    // FindHeadRadiusCB
    std::memset(atomicA, 0, sizeof(atomicA));
    At<float>(atomicA, 0x44) = 0.25f;
    float radius = 0.0f;
    g_resync = 0;
    CHECK(FindHeadRadiusCB(
              reinterpret_cast<RwObject*>(atomicA), &radius) ==
          nullptr);
    CHECK_F(radius, 0.25f);
    CHECK(g_resync == 0);
    atomicA[0x78] = 2;
    FindHeadRadiusCB(reinterpret_cast<RwObject*>(atomicA), &radius);
    CHECK(g_resync == 1);

    // --- CWeaponModelInfo ---
    CWeaponModelInfo weapon;
    weapon.m_weaponInfo = 99;
    weapon.Init();
    CHECK(g_clumpInit == 1);
    CHECK(weapon.m_weaponInfo == 0);
    CHECK(weapon.GetModelType() == 4);
    weapon.SetWeaponInfo(31);
    CHECK(weapon.GetWeaponInfo() == 31);

    // SetClump without gunflash frame.
    g_gunflashFrame = nullptr;
    g_alphaCalls = 0;
    weapon.SetClump(clump);
    CHECK(g_rendererData == reinterpret_cast<void*>(
                                &CVisibilityPlugins::RenderWeaponCB));
    CHECK(g_alphaCalls == 0);

    // SetClump with gunflash atomic.
    alignas(16) static char flashAtomic[0x100];
    alignas(16) static char geometryBuf[0x100];
    alignas(16) static char morphBuf[0x100];
    std::memset(flashAtomic, 0, sizeof(flashAtomic));
    std::memset(morphBuf, 0, sizeof(morphBuf));
    At<void*>(flashAtomic, 0x30) = geometryBuf;
    At<void*>(geometryBuf, 0x28) = morphBuf;
    flashAtomic[2] = 7;
    g_firstObject = reinterpret_cast<RpAtomic*>(flashAtomic);
    g_gunflashFrame = reinterpret_cast<RwFrame*>(g_frameBuf);
    weapon.SetClump(clump);
    CHECK(g_alphaCalls == 1);
    CHECK(g_alphaValue == 0);
    CHECK(flashAtomic[2] == 0);
    CHECK_F(At<float>(morphBuf, 0x18), 16.0f);

    // Virtual dispatch through the clump base (slots 16/17 shape).
    CClumpModelInfo* weaponClump = &weapon;
    CHECK(weaponClump->GetModelType() == 4);
    g_clumpSetClump = 0;
    weaponClump->SetClump(clump);
    CHECK(g_clumpSetClump == 1);

    if (failures == 0)
        std::printf("all ped/weapon/time model info tests passed\n");
    return failures ? 1 : 0;
}
