// Host tests for MonsterTruck.cpp (CMonsterTruck, 15
// ledger symbols). Externals are weak stubs (weak in front
// of each out-of-line definition) so the real reversed
// definitions win when this test is linked into the full
// library; the exercised ones record their calls. No
// libc/libm/std::, global new/delete, or CMonsterTruck
// vtable/typeinfo stubs.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Vehicles/MonsterTruck.h"

#define WEAK __attribute__((weak))

namespace {
struct Record {
    int automobileCtor = 0;
    int32 ctorModel = -1;
    int ctorCreatedBy = -1;
    int ctorSetupLines = -1;
    int automobileDtor = 0;
    int automobileProcessControl = 0;
    int automobilePCCCheck = 0;
    bool pccCheckArg = false;
    float pccCheckRatio = -1.0f; // base stub lowers ratio[0]
    float pccCheckHeight = -1.0f; // base stub sets height[0]
    int automobilePreRender = 0;
    int automobileResetSuspension = 0;
    int mallocCount = 0;
    std::size_t mallocSize = 0;
    int freeCount = 0;
    void* freePtr = nullptr;
    int getWheelPosnCount = 0;
    CVector wheelPosn[4] = {{1.0f, 2.0f, 0.5f},
                            {-1.0f, -2.0f, 0.5f},
                            {-1.0f, 2.0f, 0.5f},
                            {1.0f, -2.0f, 0.5f}};
    int diskSetCount = 0;
    int getColModelCount = 0;
    int registerReferenceCount = 0;
    CEntity** registerRefArg = nullptr;
    int allocateMatrixCount = 0;
    int updateMatrixCount = 0;
    int springAltCount = 0;
    float springStrength[4] = {};
    float springRatio[4] = {};
    float springBias[4] = {};
    CVector springDir[4];
    CVector springPoint[4];
    float impulseOut = 3.0f;
    int dampeningCount = 0;
    float dampeningValue[4] = {};
    float dampeningCap[4] = {};
    CVector dampeningDir[4];
    CVector dampeningSpeed[4];
    int applyForceCount = 0;
    void* applyForceThis = nullptr;
    CVector applyForceForce;
    CVector applyForcePoint;
    bool applyForceTurn = false;
    int vehicleDamageCount = 0;
    float vehicleDamageImpulse = 0.0f;
    int vehicleDamagePiece = -1;
    CEntity* vehicleDamageEntity = nullptr;
    int vehicleDamageWeapon = -1;
    int collisionRecordCount = 0;
    void* collisionRecordThis[4] = {};
    CEntity* collisionRecordArg[4] = {};
    int processColModelsCount = 0;
    int colReturn = 0;
    float colHeights[4] = {};
    bool colFlip = true;
    CColPoint* colPoints2 = nullptr;
    int transmissionCount = 0;
    RwFrame* transmissionFrame[2] = {};
    float transmissionA[2] = {};
    float transmissionB[2] = {};
    bool transmissionFlag[2] = {};
    int componentRotationCount = 0;
    RwFrame* componentFrame = nullptr;
    int componentAxis = -1;
    float componentAngle = 0.0f;
    bool componentFlag = false;
    void Reset() { *this = Record(); }
};
Record rec;
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
} // namespace

// --- Weak data definitions for externals MonsterTruck.cpp
// reads ---
WEAK float CTimer::ms_fTimeStep = 1.0f;
WEAK CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000] = {};
WEAK alignas(16) char vehicleTypeInfo[64] asm("_ZTI8CVehicle");

namespace {
alignas(16) char truckStorage[sizeof(CMonsterTruck)];
alignas(16) char entityStorage[sizeof(CAutomobile)];
alignas(16) char modelInfoStorage[0x100];
alignas(16) char colModelStorage[sizeof(CColModel)];
alignas(16) char otherColModelStorage[sizeof(CColModel)];
alignas(16) char colDataStorage[sizeof(CCollisionData)];
alignas(16) char otherColDataStorage[sizeof(CCollisionData)];
alignas(16) char diskStorage[4 * sizeof(CColDisk)];
CMatrix truckMatrix;
CMatrix entityMatrix;
tHandlingData testHandling;
CMonsterTruck* truckPtr = nullptr;
} // namespace

// --- Weak functional stubs for exercised externals ---
// The stub base ctor sets the fields the real one would
// (model index, handling) because CMonsterTruck's ctor
// immediately runs SetupSuspensionLines.
WEAK CAutomobile::CAutomobile(int32 modelIndex, uint8 createdBy,
                             uint8 setupSuspensionLines)
    : CVehicle(0) {
    ++rec.automobileCtor;
    rec.ctorModel = modelIndex;
    rec.ctorCreatedBy = createdBy;
    rec.ctorSetupLines = setupSuspensionLines;
    m_nModelIndex = static_cast<int16>(modelIndex);
    pHandling = &testHandling;
}
WEAK CAutomobile::~CAutomobile() { ++rec.automobileDtor; }
WEAK void CAutomobile::ProcessControl() {
    ++rec.automobileProcessControl;
}
WEAK void CAutomobile::ProcessControlCollisionCheck(bool a) {
    ++rec.automobilePCCCheck;
    rec.pccCheckArg = a;
    if (rec.pccCheckRatio >= 0.0f)
        m_aWheelRatios[0] = rec.pccCheckRatio;
    if (rec.pccCheckHeight >= 0.0f)
        m_aWheelSuspensionHeights[0] = rec.pccCheckHeight;
}
WEAK void CAutomobile::PreRender() { ++rec.automobilePreRender; }
WEAK void CAutomobile::ResetSuspension() {
    ++rec.automobileResetSuspension;
}
WEAK void CAutomobile::VehicleDamage(float impulse, uint16 piece,
                                     CEntity* entity, CVector*,
                                     CVector*,
                                     eWeaponType weapon) {
    ++rec.vehicleDamageCount;
    rec.vehicleDamageImpulse = impulse;
    rec.vehicleDamagePiece = piece;
    rec.vehicleDamageEntity = entity;
    rec.vehicleDamageWeapon = weapon;
}
WEAK void CVehicle::operator delete(void*) {}
WEAK void CVehicle::SetTransmissionRotation(RwFrame* frame, float a,
                                            float b, CVector,
                                            bool flag) {
    if (rec.transmissionCount < 2) {
        rec.transmissionFrame[rec.transmissionCount] = frame;
        rec.transmissionA[rec.transmissionCount] = a;
        rec.transmissionB[rec.transmissionCount] = b;
        rec.transmissionFlag[rec.transmissionCount] = flag;
    }
    ++rec.transmissionCount;
}
WEAK void CVehicle::SetComponentRotation(RwFrame* frame, int32 axis,
                                         float angle, bool flag) {
    ++rec.componentRotationCount;
    rec.componentFrame = frame;
    rec.componentAxis = axis;
    rec.componentAngle = angle;
    rec.componentFlag = flag;
}
WEAK void* CMemoryMgr::Malloc(unsigned long size) {
    ++rec.mallocCount;
    rec.mallocSize = size;
    return diskStorage;
}
WEAK void CMemoryMgr::Free(void* ptr) {
    ++rec.freeCount;
    rec.freePtr = ptr;
}
WEAK void CVehicleModelInfo::GetWheelPosn(int32 index,
                                          CVector& posn, bool) {
    ++rec.getWheelPosnCount;
    posn = rec.wheelPosn[index];
}
WEAK void CColDisk::Set(float radius, const CVector& centre,
                        const CVector& thicknessVec, float thickness,
                        uint8 surfaceType, uint8 pieceType,
                        uint8 lighting) {
    ++rec.diskSetCount;
    m_fRadius = radius;
    m_vecCentre = centre;
    m_vecThickness = thicknessVec;
    m_fThickness = thickness;
    m_data.m_nSurfaceType = surfaceType;
    m_data.m_nPieceType = pieceType;
    m_data.m_lighting = lighting;
}
WEAK CColModel& CEntity::GetColModel() {
    ++rec.getColModelCount;
    return *reinterpret_cast<CColModel*>(
        this == static_cast<CEntity*>(truckPtr)
            ? colModelStorage
            : otherColModelStorage);
}
WEAK void CEntity::RegisterReference(CEntity** ref) {
    ++rec.registerReferenceCount;
    rec.registerRefArg = ref;
}
WEAK void CPlaceable::AllocateMatrix() {
    ++rec.allocateMatrixCount;
    m_pMat = &entityMatrix;
}
WEAK void CSimpleTransform::UpdateMatrix(CMatrix*) const {
    ++rec.updateMatrixCount;
}
WEAK CMatrix::~CMatrix() {}
WEAK bool CPhysical::ApplySpringCollisionAlt(float strength,
                                             CVector& direction,
                                             CVector& point,
                                             float ratio, float bias,
                                             CVector&, float& impulse) {
    if (rec.springAltCount < 4) {
        rec.springStrength[rec.springAltCount] = strength;
        rec.springRatio[rec.springAltCount] = ratio;
        rec.springBias[rec.springAltCount] = bias;
        rec.springDir[rec.springAltCount] = direction;
        rec.springPoint[rec.springAltCount] = point;
    }
    ++rec.springAltCount;
    impulse = rec.impulseOut;
    return true;
}
WEAK bool CPhysical::ApplySpringDampening(float dampening, float cap,
                                          CVector& direction,
                                          CVector&, CVector& speed) {
    if (rec.dampeningCount < 4) {
        rec.dampeningValue[rec.dampeningCount] = dampening;
        rec.dampeningCap[rec.dampeningCount] = cap;
        rec.dampeningDir[rec.dampeningCount] = direction;
        rec.dampeningSpeed[rec.dampeningCount] = speed;
    }
    ++rec.dampeningCount;
    return true;
}
WEAK CVector CPhysical::GetSpeed(CVector point) {
    if (this == static_cast<CPhysical*>(truckPtr))
        return CVector(point.x + 1.0f, point.y, point.z);
    return CVector(point.x, point.y + 2.0f, point.z);
}
WEAK void CPhysical::ApplyForce(CVector force, CVector point,
                                bool applyTurn) {
    ++rec.applyForceCount;
    rec.applyForceThis = this;
    rec.applyForceForce = force;
    rec.applyForcePoint = point;
    rec.applyForceTurn = applyTurn;
}
WEAK void CPhysical::AddCollisionRecord(CEntity* entity) {
    if (rec.collisionRecordCount < 4) {
        rec.collisionRecordThis[rec.collisionRecordCount] = this;
        rec.collisionRecordArg[rec.collisionRecordCount] = entity;
    }
    ++rec.collisionRecordCount;
}
WEAK int32 CCollision::ProcessColModels(const CMatrix&, CColModel&,
                                        const CMatrix&, CColModel&,
                                        CColPoint*,
                                        CColPoint* colPoints2,
                                        float* depths, bool flip) {
    ++rec.processColModelsCount;
    rec.colFlip = flip;
    rec.colPoints2 = colPoints2;
    for (int32 i = 0; i < 4; ++i)
        depths[i] = rec.colHeights[i];
    return rec.colReturn;
}

// --- Weak inert stubs for the remaining vtable-only
// externals (never called here). ---
WEAK long stub_vehicle_ctor() asm("_ZN8CVehicleC2Eh");
WEAK long stub_vehicle_ctor() { return 0; }
WEAK long stub_vehicle_dtor() asm("_ZN8CVehicleD2Ev");
WEAK long stub_vehicle_dtor() { return 0; }
WEAK long stub_0() asm("_ZN11CAutomobile10SetTowLinkEP8CVehicleb");
WEAK long stub_0() { return 0; }
WEAK long stub_1() asm("_ZN11CAutomobile11PlayCarHornEv");
WEAK long stub_1() { return 0; }
WEAK long stub_2() asm("_ZN11CAutomobile12BreakTowLinkEv");
WEAK long stub_2() { return 0; }
WEAK long stub_3() asm("_ZN11CAutomobile12GetTowBarPosER7CVectorbP8CVehicle");
WEAK long stub_3() { return 0; }
WEAK long stub_4() asm("_ZN11CAutomobile13SetModelIndexEj");
WEAK long stub_4() { return 0; }
WEAK long stub_5() asm("_ZN11CAutomobile14FindWheelWidthEb");
WEAK long stub_5() { return 0; }
WEAK long stub_6() asm("_ZN11CAutomobile14GetTowHitchPosER7CVectorbP8CVehicle");
WEAK long stub_6() { return 0; }
WEAK long stub_7() asm("_ZN11CAutomobile19GetNumContactWheelsEv");
WEAK long stub_7() { return 0; }
WEAK long stub_8() asm("_ZN11CAutomobile19RemoveRefsToVehicleEP7CEntity");
WEAK long stub_8() { return 0; }
WEAK long stub_9() asm("_ZN11CAutomobile20ProcessControlInputsEh");
WEAK long stub_9() { return 0; }
WEAK long stub_10() asm("_ZN11CAutomobile20SetupDamageAfterLoadEv");
WEAK long stub_10() { return 0; }
WEAK long stub_11() asm("_ZN11CAutomobile21ProcessFlyingCarStuffEv");
WEAK long stub_11() { return 0; }
WEAK long stub_12() asm("_ZN11CAutomobile22IsRoomForPedToLeaveCarEjP7CVector");
WEAK long stub_12() { return 0; }
WEAK long stub_13() asm("_ZN11CAutomobile23AddMovingCollisionSpeedER7CVector");
WEAK long stub_13() { return 0; }
WEAK long stub_14() asm("_ZN11CAutomobile23DoHoverSuspensionRatiosEv");
WEAK long stub_14() { return 0; }
WEAK long stub_15() asm("_ZN11CAutomobile25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long stub_15() { return 0; }
WEAK long stub_16() asm("_ZN11CAutomobile25GetComponentWorldPositionEiR7CVector");
WEAK long stub_16() { return 0; }
WEAK long stub_17() asm("_ZN11CAutomobile26DoBurstAndSoftGroundRatiosEv");
WEAK long stub_17() { return 0; }
WEAK long stub_18() asm("_ZN11CAutomobile3FixEv");
WEAK long stub_18() { return 0; }
WEAK long stub_19() asm("_ZN11CAutomobile4LoadEv");
WEAK long stub_19() { return 0; }
WEAK long stub_20() asm("_ZN11CAutomobile4SaveEv");
WEAK long stub_20() { return 0; }
WEAK long stub_21() asm("_ZN11CAutomobile6RenderEv");
WEAK long stub_21() { return 0; }
WEAK long stub_22() asm("_ZN11CAutomobile8OpenDoorEP4CPedi6eDoorsfb");
WEAK long stub_22() { return 0; }
WEAK long stub_23() asm("_ZN11CAutomobile8TeleportE7CVectorh");
WEAK long stub_23() { return 0; }
WEAK long stub_24() asm("_ZN11CAutomobile9BlowUpCarEP7CEntityh");
WEAK long stub_24() { return 0; }
WEAK long stub_25() asm("_ZN11CAutomobile9ProcessAIERj");
WEAK long stub_25() { return 0; }
WEAK long stub_26() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long stub_26() { return 0; }
WEAK long stub_27() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long stub_27() { return 0; }
WEAK long stub_28() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long stub_28() { return 0; }
WEAK long stub_29() asm("_ZN7CEntity3AddERK5CRect");
WEAK long stub_29() { return 0; }
WEAK long stub_30() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long stub_30() { return 0; }
WEAK long stub_31() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long stub_31() { return 0; }
WEAK long stub_32() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long stub_32() { return 0; }
WEAK long stub_33() asm("_ZN8CVehicle15GetRideAnimDataEv");
WEAK long stub_33() { return 0; }
WEAK long stub_34() asm("_ZN8CVehicle15ProcessOpenDoorEP4CPedjjjf");
WEAK long stub_34() { return 0; }
WEAK long stub_35() asm("_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh");
WEAK long stub_35() { return 0; }
WEAK long stub_36() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long stub_36() { return 0; }
WEAK long stub_37() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long stub_37() { return 0; }
WEAK long stub_38() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long stub_38() { return 0; }
WEAK long stub_39() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long stub_39() { return 0; }
WEAK long stub_40() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long stub_40() { return 0; }
WEAK long stub_41() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long stub_41() { return 0; }
WEAK long stub_42() asm("_ZN9CPhysical3AddEv");
WEAK long stub_42() { return 0; }
WEAK long stub_43() asm("_ZN9CPhysical6RemoveEv");
WEAK long stub_43() { return 0; }
WEAK long stub_44() asm("_ZNK11CAutomobile11IsDoorReadyE6eDoors");
WEAK long stub_44() { return 0; }
WEAK long stub_45() asm("_ZNK11CAutomobile11IsDoorReadyEj");
WEAK long stub_45() { return 0; }
WEAK long stub_46() asm("_ZNK11CAutomobile12IsDoorClosedE6eDoors");
WEAK long stub_46() { return 0; }
WEAK long stub_47() asm("_ZNK11CAutomobile12IsDoorClosedEj");
WEAK long stub_47() { return 0; }
WEAK long stub_48() asm("_ZNK11CAutomobile12IsOpenTopCarEv");
WEAK long stub_48() { return 0; }
WEAK long stub_49() asm("_ZNK11CAutomobile13IsDoorMissingE6eDoors");
WEAK long stub_49() { return 0; }
WEAK long stub_50() asm("_ZNK11CAutomobile13IsDoorMissingEj");
WEAK long stub_50() { return 0; }
WEAK long stub_51() asm("_ZNK11CAutomobile15IsDoorFullyOpenE6eDoors");
WEAK long stub_51() { return 0; }
WEAK long stub_52() asm("_ZNK11CAutomobile15IsDoorFullyOpenEj");
WEAK long stub_52() { return 0; }
WEAK long stub_53() asm("_ZNK11CAutomobile18GetHeightAboveRoadEv");
WEAK long stub_53() { return 0; }
WEAK long stub_54() asm("_ZNK11CAutomobile18IsComponentPresentEi");
WEAK long stub_54() { return 0; }
WEAK long stub_55() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioE6eDoors");
WEAK long stub_55() { return 0; }
WEAK long stub_56() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioEj");
WEAK long stub_56() { return 0; }
WEAK long stub_57() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long stub_57() { return 0; }
WEAK long stub_58() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long stub_58() { return 0; }
WEAK long stub_59() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long stub_59() { return 0; }

WEAK long stub_extra_0() asm("_ZN11CAutomobile22ProcessEntityCollisionEP7CEntityP9CColPoint");
WEAK long stub_extra_0() { return 0; }
WEAK long stub_extra_1() asm("_ZN11CAutomobile18SetUpWheelColModelEP9CColModel");
WEAK long stub_extra_1() { return 0; }
WEAK long stub_extra_2() asm("_ZN11CAutomobile9BurstTyreEhb");
WEAK long stub_extra_2() { return 0; }
WEAK long stub_extra_3() asm("_ZN11CAutomobile20SetupSuspensionLinesEv");
WEAK long stub_extra_3() { return 0; }
WEAK long stub_extra_4() asm("_ZN11CAutomobile17ProcessSuspensionEv");
WEAK long stub_extra_4() { return 0; }

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {
// The stub CAutomobile ctor initialises little, so the
// buffer is zeroed first and fields the real base ctor
// would set are set by hand; no field is read
// uninitialised.
CMonsterTruck* MakeTruck(int32 model = 406) {
    rec.Reset();
    std::memset(truckStorage, 0, sizeof(truckStorage));
    std::memset(modelInfoStorage, 0, sizeof(modelInfoStorage));
    std::memset(colModelStorage, 0, sizeof(colModelStorage));
    std::memset(otherColModelStorage, 0,
                sizeof(otherColModelStorage));
    std::memset(colDataStorage, 0, sizeof(colDataStorage));
    std::memset(otherColDataStorage, 0,
                sizeof(otherColDataStorage));
    std::memset(diskStorage, 0, sizeof(diskStorage));
    testHandling = tHandlingData();
    testHandling.fSuspensionForce = 0.25f; // spring factor 0
    testHandling.fSuspensionDamping = 0.7f;
    testHandling.fSuspensionUpperLimit = 0.3f;
    testHandling.fSuspensionLowerLimit = -0.2f;
    testHandling.fSuspensionBias = 0.6f;

    auto* modelInfo =
        reinterpret_cast<CVehicleModelInfo*>(modelInfoStorage);
    auto* colModel = reinterpret_cast<CColModel*>(colModelStorage);
    auto* colData =
        reinterpret_cast<CCollisionData*>(colDataStorage);
    auto* otherColModel =
        reinterpret_cast<CColModel*>(otherColModelStorage);
    otherColModel->m_pColData =
        reinterpret_cast<CCollisionData*>(otherColDataStorage);
    colModel->m_pColData = colData;
    colModel->m_boxBound.m_vecMin = CVector(-1.0f, -2.0f, 0.9f);
    colModel->m_boxBound.m_vecMax = CVector(1.0f, 2.0f, 1.0f);
    colModel->m_sphereBound.m_fRadius = 1.0f;
    modelInfo->m_pColModel = colModel;
    modelInfo->m_wheelScale = 2.0f;
    CModelInfo::ms_modelInfoPtrs[model] =
        reinterpret_cast<CBaseModelInfo*>(modelInfoStorage);

    CMonsterTruck* truck =
        ::new (truckStorage) CMonsterTruck(model, 1);
    truckPtr = truck;
    ::new (&truckMatrix) CMatrix();
    truckMatrix.xx = truckMatrix.yy = truckMatrix.zz = 1.0f;
    truck->m_pMat = &truckMatrix;
    truck->m_info.nType = 2;
    truck->m_info.nStatus = 0;
    truck->m_fMass = 100.0f;
    CTimer::ms_fTimeStep = 1.0f;
    return truck;
}

CAutomobile* MakeEntity(uint8 type) {
    std::memset(entityStorage, 0, sizeof(entityStorage));
    CAutomobile* entity = ::new (entityStorage) CAutomobile(400, 1, 0);
    ::new (&entityMatrix) CMatrix();
    entityMatrix.xx = entityMatrix.yy = entityMatrix.zz = 1.0f;
    entityMatrix.tx = 5.0f;
    entity->m_pMat = &entityMatrix;
    entity->m_info.nType = type;
    entity->m_info.nStatus = 0;
    entity->m_fMass = 50.0f;
    return entity;
}
} // namespace

int main() {
    CHECK(sizeof(CMonsterTruck) == 0xBE0);
    CHECK(Near(CMonsterTruck::DUMPER_COL_ANGLEMULT, 0.0002f));
    CHECK(Near(fWheelExtensionRate, 0.1f));

    // Ctor + SetupSuspensionLines.
    CMonsterTruck* truck = MakeTruck();
    CHECK(rec.automobileCtor == 1);
    CHECK(rec.ctorModel == 406 && rec.ctorCreatedBy == 1);
    CHECK(rec.ctorSetupLines == 0);
    CHECK(truck->m_vehicleType == 1);
    CHECK(truck->m_nAutomobileFlags.bIsMonsterTruck);
    for (int32 i = 0; i < 4; ++i) {
        CHECK(Near(truck->m_aBigTyreCompression[i], 1.0f));
        CHECK(Near(truck->m_fSuspensionLength[i], 0.8f));
        CHECK(Near(truck->m_fLineLength[i], 0.3f));
        CHECK(Near(truck->m_aWheelRatios[i], 1.0f));
        CHECK(Near(truck->m_aWheelSuspensionHeights[i], 0.8f));
    }
    CHECK(Near(truck->m_fWheelRadius, 1.0f));
    // Orig fnmsub (batch53): height = radius +
    // (suspLen-lineLen)*springFactor - suspLen; springFactor
    // is 0 here, so 1.0 + 0 - 0.8 = 0.2 (not the old flipped
    // 1.8). Wheel heights above stay 0.8 = radius - height.
    CHECK(Near(truck->m_fHeightAboveRoad, 0.2f));
    CHECK(Near(truck->m_fRearHeightAboveRoad, 0.2f));
    CHECK(rec.mallocCount == 1);
    CHECK(rec.mallocSize == 4 * sizeof(CColDisk));
    CHECK(rec.freeCount == 0);
    auto* colData =
        reinterpret_cast<CCollisionData*>(colDataStorage);
    auto* colModel = reinterpret_cast<CColModel*>(colModelStorage);
    CHECK(colData->m_useDisksNotLines == 1);
    CHECK(colData->m_nNoOfDisks == 4);
    const uint8 pieces[4] = {13, 15, 14, 16};
    for (int32 i = 0; i < 4; ++i) {
        const CColDisk& disk = colData->m_pDiskArray[i];
        CHECK(Near(disk.m_fRadius, 1.0f));
        CHECK(Near(disk.m_fThickness, 0.6f));
        CHECK(Near(disk.m_vecThickness.x, i < 2 ? -1.0f : 1.0f));
        CHECK(disk.m_data.m_nSurfaceType == 60);
        CHECK(disk.m_data.m_nPieceType == pieces[i]);
        CHECK(disk.m_data.m_lighting == 255);
    }
    // boxMin.z lowered to height - radius = 0.2 - 1.0.
    CHECK(Near(colModel->m_boxBound.m_vecMin.z, -0.8f));
    CHECK(Near(colModel->m_sphereBound.m_fRadius,
               std::sqrt(6.0f)));

    // Second setup reuses the disk array; clearing the
    // disks flag frees and reallocates it.
    truck->SetupSuspensionLines();
    CHECK(rec.mallocCount == 1 && rec.freeCount == 0);
    colData->m_useDisksNotLines = 0;
    truck->SetupSuspensionLines();
    CHECK(rec.mallocCount == 2 && rec.freeCount == 1);
    CHECK(rec.freePtr == diskStorage);

    // ResetSuspension.
    truck->m_aWheelSuspensionHeights[0] = 9.0f;
    truck->m_aBigTyreCompression[0] = 0.5f;
    truck->ResetSuspension();
    CHECK(rec.automobileResetSuspension == 1);
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.3f));
    CHECK(Near(truck->m_aBigTyreCompression[0], 1.0f));

    // ExtendSuspension: delta 0.1 * 1 * 2 = 0.2, clamped
    // to [line, suspension], ratios reset to 1.
    CTimer::ms_fTimeStep = 2.0f;
    truck->m_aWheelSuspensionHeights[0] = 0.8f;
    truck->m_aWheelSuspensionHeights[1] = 0.4f;
    truck->m_aWheelSuspensionHeights[2] = 1.5f;
    truck->m_aWheelSuspensionHeights[3] = 0.55f;
    truck->m_aWheelRatios[0] = 0.2f;
    truck->ExtendSuspension();
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.6f));
    CHECK(Near(truck->m_aWheelSuspensionHeights[1], 0.3f));
    CHECK(Near(truck->m_aWheelSuspensionHeights[2], 0.8f));
    CHECK(Near(truck->m_aWheelSuspensionHeights[3], 0.35f));
    CHECK(Near(truck->m_aWheelRatios[0], 1.0f));

    // ProcessControl: ratio recompute with low clamp,
    // stationary means no extension.
    CTimer::ms_fTimeStep = 1.0f;
    truck->m_aWheelRatios[0] = 0.5f;
    truck->m_aWheelSuspensionHeights[0] = 0.55f; // ratio 0.5
    truck->m_aWheelRatios[1] = 0.5f;
    truck->m_aWheelSuspensionHeights[1] = 1.3f; // ratio -1 -> 0
    truck->m_aWheelRatios[2] = 1.0f;
    truck->m_aWheelRatios[3] = 2.0f; // -> 1
    truck->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    truck->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    truck->ProcessControl();
    CHECK(rec.automobileProcessControl == 1);
    CHECK(Near(truck->m_aWheelRatios[0], 0.5f));
    CHECK(Near(truck->m_aWheelRatios[1], 0.0f));
    CHECK(Near(truck->m_aWheelRatios[2], 1.0f));
    CHECK(Near(truck->m_aWheelRatios[3], 1.0f));
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.55f));
    // Moving: extension runs (delta 0.1), ratios back to 1.
    truck->m_vecMoveSpeed.x = 1.0f;
    truck->ProcessControl();
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.45f));
    CHECK(Near(truck->m_aWheelRatios[0], 1.0f));
    // Postponed: no extension.
    truck->m_nFlags.bWasPostponed = true;
    truck->m_aWheelSuspensionHeights[0] = 0.55f;
    truck->ProcessControl();
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.55f));
    truck->m_nFlags.bWasPostponed = false;

    // ProcessControlCollisionCheck: extension, base call,
    // ratio recompute WITHOUT the low clamp (the base
    // check is what lowers ratios below 1 in between).
    truck->m_aWheelSuspensionHeights[0] = 0.75f;
    rec.pccCheckRatio = 0.5f;
    truck->ProcessControlCollisionCheck(true);
    CHECK(rec.automobilePCCCheck == 1 && rec.pccCheckArg);
    // Extended to 0.65, ratio (0.8-0.65)/0.5 = 0.3.
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.65f));
    CHECK(Near(truck->m_aWheelRatios[0], 0.3f));
    // Height above the suspension length after the base
    // check: negative ratio survives (no clamp here).
    rec.pccCheckHeight = 1.3f;
    truck->ProcessControlCollisionCheck(false);
    CHECK(Near(truck->m_aWheelRatios[0], -1.0f));
    rec.pccCheckRatio = -1.0f;
    rec.pccCheckHeight = -1.0f;

    // ProcessSuspension.
    truck = MakeTruck();
    truckMatrix.tx = 10.0f;
    truck->m_aWheelRatios[0] = 0.25f;
    truck->m_aWheelRatios[1] = 1.0f;
    truck->m_aWheelRatios[2] = 0.5f;
    truck->m_aWheelRatios[3] = 0.75f;
    for (int32 i = 0; i < 4; ++i) {
        truck->m_aWheelColPoints[i].m_vecPosition =
            CVector(11.0f, 1.0f, 0.0f);
        truck->m_aWheelColPoints[i].m_vecNormal =
            CVector(0.0f, 0.0f, 0.8f);
        truck->m_aWheelColPoints[i].m_dataB.m_nPieceType = 7;
    }
    CAutomobile* ground = MakeEntity(2);
    truck->m_aGroundPhysicalPtrs[0] = ground;
    truck->m_aGroundOffsets[0] = CVector(1.0f, 0.0f, 0.0f);
    truck->ProcessSuspension();
    CHECK(rec.springAltCount == 3);
    CHECK(Near(rec.springStrength[0], 0.25f));
    CHECK(Near(rec.springBias[0], 0.6f)); // wheel 0 front
    CHECK(Near(rec.springBias[1], 0.6f)); // wheel 2 front
    CHECK(Near(rec.springBias[2], 0.4f)); // wheel 3 rear
    CHECK(Near(rec.springDir[0].z, -1.0f));
    CHECK(Near(rec.springPoint[0].x, 1.0f));
    CHECK(Near(rec.springPoint[0].y, 1.0f));
    CHECK(rec.dampeningCount == 3);
    CHECK(Near(rec.dampeningValue[0], 0.7f));
    CHECK(Near(rec.dampeningCap[0], 3.0f));
    // Normal z 0.8 > 0.35: dampening dir is -normal.
    CHECK(Near(rec.dampeningDir[0].z, -0.8f));
    // Speed: truck (point + x) minus ground (point + 2y).
    CHECK(Near(rec.dampeningSpeed[0].x, 1.0f));
    CHECK(Near(rec.dampeningSpeed[0].y, -1.0f));
    // Crush damage on the ground vehicle (ratio < 0.5).
    CHECK(rec.vehicleDamageCount == 1);
    CHECK(Near(rec.vehicleDamageImpulse,
               (0.05f - 0.25f * 0.05f) * 100.0f));
    CHECK(rec.vehicleDamagePiece == 7);
    CHECK(rec.vehicleDamageEntity == truck);
    CHECK(rec.vehicleDamageWeapon == 49);
    // Downward force on the ground vehicle.
    CHECK(rec.applyForceCount == 1);
    CHECK(rec.applyForceThis == ground);
    CHECK(Near(rec.applyForceForce.z,
               50.0f * (0.8f * -0.05f * 0.75f)));
    CHECK(Near(rec.applyForcePoint.x, 6.0f));
    CHECK(rec.applyForceTurn);
    for (int32 i = 0; i < 4; ++i)
        CHECK(truck->m_aGroundPhysicalPtrs[i] == nullptr);

    // PreRender.
    truck = MakeTruck();
    RwFrame* node19 = reinterpret_cast<RwFrame*>(0x1900);
    RwFrame* node20 = reinterpret_cast<RwFrame*>(0x2000);
    RwFrame* node22 = reinterpret_cast<RwFrame*>(0x2200);
    truck->m_aCarNodes[19] = node19;
    truck->m_aCarNodes[20] = node20;
    truck->m_aCarNodes[22] = node22;
    truck->m_aWheelSuspensionHeights[0] = 2.0f; // clamp to 0.8
    truck->m_aWheelSuspensionHeights[1] = 0.4f;
    truck->m_aWheelSuspensionHeights[2] = 0.6f;
    truck->m_aWheelSuspensionHeights[3] = 0.7f;
    truck->m_nSuspensionHydraulics = 1000;
    truck->PreRender();
    CHECK(rec.automobilePreRender == 1);
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.8f));
    CHECK(rec.transmissionCount == 2);
    CHECK(rec.transmissionFrame[0] == node19);
    CHECK(Near(rec.transmissionA[0], 0.8f));
    CHECK(Near(rec.transmissionB[0], 0.6f));
    CHECK(rec.transmissionFlag[0]);
    CHECK(rec.transmissionFrame[1] == node20);
    CHECK(Near(rec.transmissionA[1], 0.4f));
    CHECK(Near(rec.transmissionB[1], 0.7f));
    CHECK(!rec.transmissionFlag[1]);
    CHECK(rec.componentRotationCount == 1);
    CHECK(rec.componentFrame == node22);
    CHECK(rec.componentAxis == 0);
    CHECK(Near(rec.componentAngle, 0.0002f * 1000.0f));
    CHECK(rec.componentFlag);
    // Non-Dumper model: no component rotation.
    truck->m_nModelIndex = 444;
    truck->PreRender();
    CHECK(rec.componentRotationCount == 1);

    // Weak header functions always refuse.
    CHECK(!truck->SetUpWheelColModel(nullptr));
    CHECK(!truck->BurstTyre(0, true));

    // ProcessEntityCollision, vehicle entity.
    truck = MakeTruck();
    CAutomobile* entity = MakeEntity(2);
    entity->m_storedCollisionLighting[0] = 42;
    truck->m_nFlags.bUsesCollision = true;
    for (int32 i = 0; i < 4; ++i) {
        truck->m_aWheelSuspensionHeights[i] = 0.5f;
        truck->m_aWheelColPoints[i].m_vecPosition =
            CVector(6.0f, 1.0f, 0.0f);
        truck->m_aWheelColPoints[i].m_dataB.m_lighting = 9;
        truck->m_aWheelColPoints[i].m_dataB.m_nSurfaceType = 33;
    }
    rec.colReturn = 2;
    rec.colHeights[0] = 0.7f; // grows
    rec.colHeights[1] = 0.4f; // shrinks, ignored
    rec.colHeights[2] = 0.5f; // equal, ignored
    rec.colHeights[3] = 0.9f; // grows
    CColPoint outPoints[4];
    int32 num = static_cast<CAutomobile*>(truck)
                    ->ProcessEntityCollision(entity, outPoints);
    CHECK(num == 2);
    CHECK(rec.processColModelsCount == 1);
    CHECK(!rec.colFlip);
    CHECK(rec.colPoints2 == truck->m_aWheelColPoints);
    CHECK(truck->m_nVehicleFlags.bVehicleColProcessed);
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.7f));
    CHECK(Near(truck->m_aWheelSuspensionHeights[1], 0.5f));
    CHECK(Near(truck->m_aWheelRatios[0], 0.0f));
    CHECK(Near(truck->m_aWheelRatios[3], 0.0f));
    CHECK(truck->m_aGroundPhysicalPtrs[0] == entity);
    CHECK(truck->m_aGroundPhysicalPtrs[3] == entity);
    CHECK(rec.registerReferenceCount == 2);
    CHECK(Near(truck->m_aGroundOffsets[0].x, 1.0f));
    // Lighting overwritten from the other vehicle.
    CHECK(truck->m_storedCollisionLighting[0] == 42);
    CHECK(truck->m_LastMaterialToHaveBeenStandingOn == 33);
    CHECK(rec.collisionRecordCount == 2);
    CHECK(rec.collisionRecordThis[0] == truck);
    CHECK(rec.collisionRecordArg[0] == entity);
    CHECK(rec.collisionRecordThis[1] == entity);
    CHECK(rec.collisionRecordArg[1] == truck);
    CHECK(!truck->m_nFlags.bHasHitWall);

    // Building entity: visibility pointer, tunnel bits,
    // hit-wall flag, no reciprocal record.
    truck = MakeTruck();
    entity = MakeEntity(1);
    entity->m_nFlags.bTunnel = true;
    truck->m_nFlags.bUsesCollision = true;
    for (int32 i = 0; i < 4; ++i)
        truck->m_aWheelSuspensionHeights[i] = 0.5f;
    rec.colReturn = 1;
    rec.colHeights[0] = 0.7f;
    rec.colHeights[1] = rec.colHeights[2] = rec.colHeights[3] =
        0.5f;
    num = static_cast<CAutomobile*>(truck)
              ->ProcessEntityCollision(entity, outPoints);
    CHECK(num == 1);
    CHECK(truck->pEntityWeAreOnForVisibilityCheck == entity);
    CHECK(truck->m_nFlags.bTunnel);
    CHECK(!truck->m_nFlags.bTunnelTransition);
    CHECK(truck->m_nFlags.bHasHitWall);
    CHECK(rec.collisionRecordCount == 1);
    CHECK(truck->m_aGroundPhysicalPtrs[0] == nullptr);

    // Skip-line-col: disks zeroed for the call, restored
    // to a hardcoded 4, no wheel processing.
    truck = MakeTruck();
    entity = MakeEntity(2);
    truck->m_nPhysicalFlags.bSkipLineCol = true;
    truck->m_nFlags.bUsesCollision = true;
    for (int32 i = 0; i < 4; ++i)
        truck->m_aWheelSuspensionHeights[i] = 0.5f;
    rec.colReturn = 0;
    rec.colHeights[0] = 0.9f;
    num = static_cast<CAutomobile*>(truck)
              ->ProcessEntityCollision(entity, outPoints);
    CHECK(num == 0);
    CHECK(colData->m_nNoOfDisks == 4);
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.5f));
    CHECK(rec.collisionRecordCount == 0);

    // No bUsesCollision with col points: wheels skipped.
    truck = MakeTruck();
    entity = MakeEntity(2);
    for (int32 i = 0; i < 4; ++i)
        truck->m_aWheelSuspensionHeights[i] = 0.5f;
    rec.colReturn = 3;
    rec.colHeights[0] = 0.9f;
    num = static_cast<CAutomobile*>(truck)
              ->ProcessEntityCollision(entity, outPoints);
    CHECK(num == 3);
    CHECK(Near(truck->m_aWheelSuspensionHeights[0], 0.5f));
    CHECK(rec.registerReferenceCount == 0);

    // Dtor runs the base dtor.
    truck->~CMonsterTruck();
    CHECK(rec.automobileDtor == 1);

    if (failures == 0)
        std::printf("test_monster_truck: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
