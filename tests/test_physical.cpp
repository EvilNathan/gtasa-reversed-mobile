// Host tests for CPhysical (source/game/Core/Physical.cpp).
// External dependencies not linked here are stubbed below with
// their original mangled names; recording stubs let the tests
// assert on calls the original makes. Run at -O2 as well as -O0.
#include "../source/game/Core/Physical.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/ModelInfo/BaseModelInfo.h"

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// --- Minimal redeclaration matching Physical.cpp ---
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};
CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000];

// --- Recording state ---
static int g_audioCalls = 0;
static int g_missionAudioCalls = 0;
static int g_sparkCalls = 0;
static int g_registerCalls = 0;
static int g_cleanupCalls = 0;
static int g_worldAddCalls = 0;
static int g_worldRemoveCalls = 0;
static CColModel g_colModel;
static CVector g_boundCentre;

// --- CEntity / CPlaceable stubs ---
CPlaceable::CPlaceable() {}
CPlaceable::~CPlaceable() {}
void CPlaceable::AllocateMatrix() {
    if (!m_pMat)
        m_pMat = new CMatrix();
}
void CPlaceable::AllocateStaticMatrix() { AllocateMatrix(); }
void CPlaceable::SetMatrix(const CMatrix& matrix) {
    AllocateMatrix();
    *m_pMat = matrix;
}
void CSimpleTransform::UpdateMatrix(CMatrix* matrix) const {
    matrix->SetUnity();
    matrix->tx = m_translate.x;
    matrix->ty = m_translate.y;
    matrix->tz = m_translate.z;
}
void CSimpleTransform::UpdateRwMatrix(RwMatrixTag*) const {}

CEntity::CEntity() {
    m_pRwObject = nullptr;
    std::memset(&m_nFlags, 0, sizeof(m_nFlags));
    RandomSeed = 0;
    m_nModelIndex = 0;
    pReferences = nullptr;
    m_pLastRenderedLink = nullptr;
    m_nScanCode = 0;
    m_iplIndex = 0;
    m_areaCode = 0;
    m_pLod = nullptr;
    numLodChildren = 0;
    numLodChildrenRendered = 0;
    m_info.nType = 0;
    m_info.nStatus = 4;
}
CEntity::~CEntity() {}
void CEntity::Add() {}
void CEntity::Add(const CRect&) {}
void CEntity::Remove() {}
void CEntity::SetIsStatic(bool isStatic) {
    m_nFlags.bIsStatic = isStatic;
}
void CEntity::SetModelIndex(uint32) {}
void CEntity::SetModelIndexNoCreate(uint32) {}
void CEntity::CreateRwObject() {}
void CEntity::DeleteRwObject() {}
CRect CEntity::GetBoundRect() const { return CRect(); }
void CEntity::ProcessControl() {}
void CEntity::ProcessCollision() {}
void CEntity::ProcessShift() {}
bool CEntity::TestCollision(bool) { return false; }
void CEntity::Teleport(CVector, uint8) {}
void CEntity::SpecialEntityPreCollisionStuff(CPhysical*, bool,
                                             bool&, bool&, bool&,
                                             bool&) {}
uint8 CEntity::SpecialEntityCalcCollisionSteps(bool&, bool&) {
    return 1;
}
void CEntity::PreRender() {}
void CEntity::Render() {}
bool CEntity::SetupLighting() { return false; }
void CEntity::RemoveLighting(bool) {}
void CEntity::FlagToDestroyWhenNextProcessed() {}
CVector CEntity::GetBoundCentre() const { return g_boundCentre; }
CColModel& CEntity::GetColModel() { return g_colModel; }
bool CEntity::GetIsTouching(const CVector&, float) const {
    return false;
}
bool CEntity::DoesNotCollideWithFlyers() { return false; }
void CEntity::RegisterReference(CEntity**) { ++g_registerCalls; }
void CEntity::CleanUpOldReference(CEntity**) { ++g_cleanupCalls; }
void CEntity::UpdateRwFrame() {}

// --- World / engine stubs ---
CSector CWorld::ms_aSectors[120 * 120];
CRepeatSector CWorld::ms_aRepeatSectors[16 * 16];
CPtrNodeDoubleLink* CWorld::ms_listMovingEntityPtrs = nullptr;
uint16 CWorld::ms_nCurrentScanCode = 1;
CColPoint CWorld::m_aTempColPts[32];
uint8 CWorld::PlayerInFocus = 0;
uint8 CWorld::bNoMoreCollisionTorque = 0;
uint8 CWorld::bSecondShift = 0;
CVector CWorld::SnookerTableMin;
CVector CWorld::SnookerTableMax;
uint8 CWorld::Players[0x1D8 * 2];
void CWorld::Add(CEntity*) { ++g_worldAddCalls; }
void CWorld::Remove(CEntity*) { ++g_worldRemoveCalls; }
void CWorld::ClearScanCodes() {}

CAudioEngine AudioEngine;
void CAudioEngine::ReportCollision(CEntity*, CEntity*, uint8,
                                   uint8, CVector&, CVector*,
                                   float, float, uint8, uint8) {
    ++g_audioCalls;
}
void CAudioEngine::ReportMissionAudioEvent(uint16, CObject*) {
    ++g_missionAudioCalls;
}
Fx_c g_fx;
void Fx_c::AddSparks(CVector&, CVector&, float, int32, CVector,
                     uint8, float, float) {
    ++g_sparkCalls;
}
void Fx_c::TriggerWaterHydrant(CVector&) {}
void CCarCtrl::SwitchVehicleToRealPhysics(CVehicle*) {}
float CCarCtrl::FindGhostRoadHeight(CVehicle*) { return 0.0f; }
bool CCullZones::DoExtraAirResistanceForPlayer() { return false; }
void CGlass::WindowRespondsToCollision(CEntity*, float, CVector,
                                       CVector, bool) {}
void CGlass::WindowRespondsToSoftCollision(CEntity*, float) {}
void CPickups::CreateSomeMoney(CVector, int32) {}
void CStats::IncrementStat(uint16, float) {}
CRealTimeShadowManager g_realTimeShadowMan;
void CRealTimeShadowManager::ReturnRealTimeShadow(
    CRealTimeShadow*) {}
float CTimeCycle::GetAmbientRed_BeforeBrightness() { return 0.3f; }
float CTimeCycle::GetAmbientGreen_BeforeBrightness() {
    return 0.3f;
}
float CTimeCycle::GetAmbientBlue_BeforeBrightness() { return 0.3f; }
uint8 CTimeCycle::m_CurrentColours[0xA0];
int32 CGame::currArea = 0;
// CCheat::m_aCheatsActive defined in Cheat.cpp (weak stub wins if not pulled)
bool CPed::IsPlayer() const { return false; }
void CPed::KillPedWithCar(CVehicle*, float, bool) {}
void CObject::ObjectDamage(float, CVector*, CVector*, CEntity*,
                           eWeaponType) {}
float CVehicle::m_fAirResistanceMult = 2.5f;
void CBike::CalculateLeanMatrix() {}
void* CPedIntelligence::GetTaskClimb() const { return nullptr; }
CPed* FindPlayerPed(int32) { return nullptr; }
CVehicle* FindPlayerVehicle(int32, bool) { return nullptr; }
void RtQuatConvertFromMatrix(RtQuat* quat, const RwMatrixTag*) {
    quat->imag = CVector(0.0f, 0.0f, 0.0f);
    quat->real = 1.0f;
}
RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    static RwMatrixTag mat{};
    return &mat;
}
CMatrix operator*(const CMatrix& a, const CMatrix& b) {
    CMatrix out = a;
    out.tx = a.tx + b.tx;
    out.ty = a.ty + b.ty;
    out.tz = a.tz + b.tz;
    return out;
}
int32 CCollision::ProcessColModels(const CMatrix&, CColModel&,
                                   const CMatrix&, CColModel&,
                                   CColPoint*, CColPoint*, float*,
                                   bool) {
    return 0;
}
void* CPtrNodeDoubleLink::operator new(std::size_t size) {
    return std::malloc(size);
}
void CPtrNodeDoubleLink::operator delete(void* ptr) {
    std::free(ptr);
}
void* CEntryInfoNode::operator new(std::size_t size) {
    return std::malloc(size);
}
void CEntryInfoNode::operator delete(void* ptr) { std::free(ptr); }
void CEntryInfoList::Flush() {
    CEntryInfoNode* entry = m_pHead;
    while (entry) {
        CEntryInfoNode* next = entry->m_pNext;
        delete entry->m_pPtrNode;
        delete entry;
        entry = next;
    }
    m_pHead = nullptr;
}
SurfaceInfos_c g_surfaceInfos;
float SurfaceInfos_c::GetAdhesiveLimit(CColPoint&) { return 1.0f; }
int32 SurfaceInfos_c::GetFrictionEffect(uint32) { return 0; }
int32 SurfaceInfos_c::GetAdhesionGroup(uint32) { return 0; }

int16 MI_FIRE_HYDRANT = -1;
int16 MI_PARKINGMETER = -1;
int16 MI_PARKINGMETER2 = -1;
int16 MI_BARRIER1 = -1;
int16 MI_POOL_CUE_BALL = 3100;
float HIGHSPEED_ELASTICITY_MULT_COPCAR = 2.0f;
float PHYSICAL_SHIFT_SPEED_DAMP = 0.707f;
float SOFTCOL_DEPTH_MIN = 0.5f;
float SOFTCOL_DEPTH_MULT = 2.0f;
float SOFTCOL_SPEED_MULT = 0.95f;
float SOFTCOL_SPEED_MULT2 = 1.05f;
float SOFTCOL_CARLINE_SPEED_MULT = 0.4f;
float DAMPING_LIMIT_IN_FRAME = 0.25f;
float DAMPING_LIMIT_OF_SPRING_FORCE = 0.999f;
float PHYSICAL_CAR_FRICTION_MULT = 150.0f;
float PHYSICAL_CARCAR_FRICTION_MULT = 1.0f;
float PHYSICAL_CAR_FRICTION_SPEED_LIMSQR = 0.02f;
float PHYSICAL_CAR_FRICTION_TURN_LIMSQR = 0.01f;
float TEST_ADD_AMBIENT_LIGHT_FRAC = 0.5f;

static CPhysical* MakePhysical(int32 type) {
    // Oversized zeroed storage: Physical.cpp reaches derived
    // fields by raw offset (up to +0x7B0).
    void* storage = std::calloc(1, 0xC00);
    CPhysical* p = new (storage) CPhysical();
    p->SetType(type);
    p->m_fElasticity = 0.0f;
    return p;
}

int main() {
    CTimer::ms_fTimeStep = 1.0f;
    CTimer::m_snTimeInMilliseconds = 12345;
    g_colModel.m_sphereBound.m_fRadius = 1.0f;
    alignas(16) static char modelInfoStorage[0x48];
    CBaseModelInfo* modelInfo =
        reinterpret_cast<CBaseModelInfo*>(modelInfoStorage);
    modelInfo->m_pColModel = &g_colModel;
    CModelInfo::ms_modelInfoPtrs[0] = modelInfo;

    // Ctor defaults.
    {
        CPhysical p;
        CHECK(p.m_fMass == 1.0f && p.m_fTurnMass == 1.0f);
        CHECK_NEAR(p.m_fAirResistance, 0.1f);
        CHECK(p.m_nPhysicalFlags.bDoGravity);
        CHECK(p.m_nFlags.bUsesCollision);
        CHECK_NEAR(p.m_fPrevDistFromCam, 100.0f);
        CHECK_NEAR(p.m_lightingFromCollision, 1.0f);
        CHECK(p.m_pMat != nullptr);
    }
    // Forces and speed.
    {
        CPhysical* p = MakePhysical(4);
        p->m_fMass = 2.0f;
        p->ApplyMoveForce(CVector(2.0f, 0.0f, 0.0f));
        CHECK_NEAR(p->m_vecMoveSpeed.x, 1.0f);
        p->m_nPhysicalFlags.bDoorPhysics = 1;
        p->ApplyMoveForce(CVector(2.0f, 0.0f, 0.0f));
        CHECK_NEAR(p->m_vecMoveSpeed.x, 1.0f);
        p->m_nPhysicalFlags.bDoorPhysics = 0;
        p->m_fTurnMass = 2.0f;
        p->ApplyTurnForce(CVector(0.0f, 0.0f, 2.0f),
                          CVector(1.0f, 0.0f, 0.0f));
        CHECK_NEAR(p->m_vecTurnSpeed.y, -1.0f);
        CVector speed = p->GetSpeed(CVector(1.0f, 0.0f, 0.0f));
        CHECK_NEAR(speed.x, 1.0f);
        p->ApplyGravity();
        CHECK_NEAR(p->m_vecMoveSpeed.z, -0.008f);
        p->~CPhysical();
        std::free(p);
    }
    // ApplySpeed integrates position.
    {
        CPhysical* p = MakePhysical(4);
        p->m_vecMoveSpeed = CVector(1.0f, 2.0f, 3.0f);
        p->ApplySpeed();
        CHECK_NEAR(p->m_pMat->tx, 1.0f);
        CHECK_NEAR(p->m_pMat->ty, 2.0f);
        CHECK_NEAR(p->m_pMat->tz, 3.0f);
        p->~CPhysical();
        std::free(p);
    }
    // Pool-ball wall bounce.
    {
        CWorld::SnookerTableMin = CVector(-10.0f, -10.0f, 0.0f);
        CWorld::SnookerTableMax = CVector(10.0f, 10.0f, 1.0f);
        CPhysical* p = MakePhysical(4);
        p->m_nPhysicalFlags.bPoolBallPhysics = 1;
        p->m_nPhysicalFlags.bDoGravity = 0;
        p->m_pMat->tx = 9.5f;
        p->m_vecMoveSpeed = CVector(1.0f, 0.0f, 0.0f);
        p->ApplySpeed();
        CHECK(p->m_vecMoveSpeed.x < 0.0f);
        p->~CPhysical();
        std::free(p);
    }
    // Friction (float) opposes tangential motion.
    {
        CPhysical* p = MakePhysical(4);
        p->m_vecMoveSpeed = CVector(1.0f, 0.0f, -1.0f);
        CColPoint col;
        col.m_vecPosition = CVector();
        col.m_vecNormal = CVector(0.0f, 0.0f, 1.0f);
        CHECK(p->ApplyFriction(10.0f, col));
        CHECK(p->m_vecMoveFriction.x < 0.0f);
        p->m_nPhysicalFlags.bInfiniteMass = 1;
        CHECK(!p->ApplyFriction(10.0f, col));
        p->~CPhysical();
        std::free(p);
    }
    // Collision records.
    {
        CPhysical* p = MakePhysical(2);
        CPhysical* q = MakePhysical(2);
        p->m_nPhysicalFlags.bUsesCollisionRecords = 1;
        At<int16>(p, 0x59C) = -1;
        At<int16>(q, 0x59C) = -1;
        p->AddCollisionRecord(q);
        p->AddCollisionRecord(q);
        CHECK(p->m_nNoOfCollisionRecords == 1);
        CHECK(p->GetHasCollidedWith(q));
        CHECK(!p->GetHasCollidedWithAnyObject());
        CHECK(At<int16>(p, 0x59C) == 15000);
        CHECK(p->m_LastCollisionTime == 12345);
        p->RemoveRefsToEntity(q);
        CHECK(p->m_nNoOfCollisionRecords == 0);
        p->~CPhysical();
        std::free(p);
        q->~CPhysical();
        std::free(q);
    }
    // Moving list + sector Add/Remove.
    {
        CPhysical* p = MakePhysical(4);
        p->AddToMovingList();
        CHECK(CWorld::ms_listMovingEntityPtrs != nullptr);
        p->AddToMovingList();
        p->RemoveFromMovingList();
        CHECK(CWorld::ms_listMovingEntityPtrs == nullptr);
        g_boundCentre = CVector();
        p->Add();
        CHECK(p->m_listEntryInfo.m_pHead != nullptr);
        p->Remove();
        CHECK(p->m_listEntryInfo.m_pHead == nullptr);
        p->~CPhysical();
        std::free(p);
    }
    // ApplyCollision against a static entity.
    {
        CPhysical* p = MakePhysical(4);
        CPhysical* wall = MakePhysical(1);
        p->m_vecMoveSpeed = CVector(0.0f, 0.0f, -1.0f);
        CColPoint col;
        col.m_vecPosition = CVector();
        col.m_vecNormal = CVector(0.0f, 0.0f, 1.0f);
        float impulse = 0.0f;
        int audioBefore = g_audioCalls;
        CHECK(p->ApplyCollision(wall, col, impulse));
        CHECK(impulse > 0.0f);
        CHECK(g_audioCalls == audioBefore + 1);
        CHECK(p->m_vecMoveSpeed.z > -1.0f);
        p->~CPhysical();
        std::free(p);
        wall->~CPhysical();
        std::free(wall);
    }
    // Two-body ApplyCollision conserves the approach sign.
    {
        CPhysical* a = MakePhysical(4);
        CPhysical* b = MakePhysical(4);
        a->m_pMat->tx = -1.0f;
        b->m_pMat->tx = 1.0f;
        a->m_vecMoveSpeed = CVector(1.0f, 0.0f, 0.0f);
        CColPoint col;
        col.m_vecPosition = CVector();
        col.m_vecNormal = CVector(-1.0f, 0.0f, 0.0f);
        float impulseA = 0.0f, impulseB = 0.0f;
        CHECK(a->ApplyCollision(b, col, impulseA, impulseB));
        CHECK(impulseA > 0.0f);
        CHECK(a->m_vecMoveSpeed.x < 1.0f);
        a->~CPhysical();
        std::free(a);
        b->~CPhysical();
        std::free(b);
    }
    // Springs.
    {
        CPhysical* p = MakePhysical(4);
        CVector dir(0.0f, 0.0f, 1.0f), point;
        float impulse = 0.0f;
        CHECK(p->ApplySpringCollision(1.0f, dir, point, 0.5f,
                                      1.0f, impulse));
        CHECK(impulse > 0.0f);
        CHECK(p->m_vecMoveSpeed.z < 0.0f);
        CHECK(p->ApplySpringCollision(1.0f, dir, point, 1.0f,
                                      1.0f, impulse));
        p->~CPhysical();
        std::free(p);
    }
    // Lighting + damage gating.
    {
        CPhysical* p = MakePhysical(4);
        CHECK_NEAR(p->GetLightingFromCol(true), 1.0f + 0.3f);
        uint8 out = 0xFF;
        CHECK(p->CanPhysicalBeDamaged(
                  static_cast<eWeaponType>(0), &out) == 1);
        p->m_nPhysicalFlags.bNotDamagedByMelee = 1;
        CHECK(p->CanPhysicalBeDamaged(
                  static_cast<eWeaponType>(0), &out) == 0);
        CHECK(p->CanPhysicalBeDamaged(
                  static_cast<eWeaponType>(60), &out) == 1);
        p->~CPhysical();
        std::free(p);
    }
    // Attach / detach.
    {
        CPhysical* a = MakePhysical(4);
        CPhysical* b = MakePhysical(4);
        static float objectData[8] = {};
        At<void*>(a, 0x1C4) = objectData;
        b->m_pMat->tx = 5.0f;
        int registerBefore = g_registerCalls;
        CHECK(a->AttachEntityToEntity(b, CVector(1.0f, 0.0f, 0.0f),
                                      CVector()) == b);
        CHECK(g_registerCalls == registerBefore + 1);
        CHECK_NEAR(a->m_pMat->tx, 6.0f);
        a->DettachAutoAttachedEntity();
        CHECK(a->m_pAttachToEntity == nullptr);
        a->~CPhysical();
        std::free(a);
        b->~CPhysical();
        std::free(b);
    }
    // ProcessControl / SkipPhysics reset state.
    {
        CPhysical* p = MakePhysical(4);
        p->m_nPhysicalFlags.bCollidedThisFrame = 1;
        p->m_vecMoveFriction = CVector(1.0f, 0.0f, 0.0f);
        p->SkipPhysics();
        CHECK(!p->m_nPhysicalFlags.bCollidedThisFrame);
        CHECK_NEAR(p->m_vecMoveFriction.x, 0.0f);
        p->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        p->ProcessControl();
        CHECK(p->m_vecMoveSpeed.z < 0.0f); // gravity
        p->~CPhysical();
        std::free(p);
    }
    // GetBoundRect.
    {
        CPhysical* p = MakePhysical(4);
        g_boundCentre = CVector(10.0f, 20.0f, 0.0f);
        CRect rect = p->GetBoundRect();
        CHECK_NEAR(rect.left, 9.0f);
        CHECK_NEAR(rect.top, 21.0f);
        CHECK_NEAR(rect.right, 11.0f);
        CHECK_NEAR(rect.bottom, 19.0f);
        p->~CPhysical();
        std::free(p);
    }

    if (g_failures == 0)
        std::printf("test_physical: all checks passed\n");
    return g_failures ? 1 : 0;
}

// Link stubs for repo TUs pulled in by the test build.
CColModel::CColModel() { m_pColData = nullptr; }
CColModel::~CColModel() {}
SurfaceInfos_c::SurfaceInfos_c() {}
SurfaceInfos_c::~SurfaceInfos_c() {}
int32 RwMatrixDestroy(RwMatrixTag*) { return 1; }
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) { return matrix; }
double OS_TimeAccurate() { return 0.0; }
CBoundingBox::CBoundingBox() {}
