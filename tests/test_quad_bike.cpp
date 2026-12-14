// Host tests for QuadBike.cpp (CQuadBike, 16 ledger symbols).
// Externals are weak stubs (weak in front of each out-of-line
// definition) so the real reversed definitions win when this
// test is linked into the full library; the exercised ones
// record their calls. No libc/libm/std::, global new/delete,
// or CQuadBike vtable/typeinfo stubs.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Vehicles/QuadBike.h"

#define WEAK __attribute__((weak))

namespace {
struct Record {
    int automobileCtor = 0;
    int automobileDtor = 0;
    int automobileProcessControl = 0;
    int automobileProcessAI = 0;
    bool automobileProcessAIReturn = true;
    int automobileProcessControlInputs = 0;
    int automobilePreRender = 0;
    int automobileSetupSuspensionLines = 0;
    int automobileResetSuspension = 0;
    int automobileProcessSuspension = 0;
    int hover = 0;
    int rideCtor = 0;
    int rideDtor = 0;
    int riderAnims = 0;
    CPed* riderPed = nullptr;
    int16 riderArg = -1;
    int turnForceCount = 0;
    CVector turnForce[8];
    CVector turnPoint[8];
    int driveBy = 0;
    int prune = 0;
    int getColModel = 0;
    bool isPlayer = false;
    int activeTaskType = -1;
    int16 steeringLeftRight = 0;
    int16 steeringUpDown = 0;
    int16 accelerate = 0;
    int inputType = 0;
    int damageReset = 0;
    int doorStatusCount = 0;
    int doorStatusDoor[8];
    uint32 doorStatusValue[8];
    int wheelStatusCount = 0;
    int bumperDamage = 0;
    int doorDamage = 0;
    int clumpForAll = 0;
    void* clumpData = nullptr;
    int getWheelPosnCount = 0;
    int getWheelPosnIndex[4];
    CVector wheelPosn{2.0f, 0.0f, 0.5f};
    int transmissionRotation = 0;
    RwFrame* transmissionFrame = nullptr;
    float transmissionA = 0.0f;
    float transmissionB = 0.0f;
    int matrixAttach = 0;
    int rotateYCount = 0;
    float rotateY[4];
    int rotateZCount = 0;
    float rotateZ = 0.0f;
    int updateRW = 0;
    void Reset() { *this = Record(); }
};
Record rec;
alignas(16) char padStorage[sizeof(CPad)];
CPad* fakePad = reinterpret_cast<CPad*>(padStorage);
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
} // namespace

// --- Weak data definitions for externals QuadBike.cpp reads ---
WEAK float CTimer::ms_fTimeStep = 1.0f;
WEAK uint8 CCheat::m_aCheatsActive[CCheat::NUM_CHEATS] = {};
WEAK CMouseControllerState CPad::NewMouseControllerState = {};
WEAK CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000] = {};
WEAK alignas(16) char handlingManagerStorage[0x10000]
    asm("mod_HandlingManager");
WEAK alignas(16) char vehicleRecordingUseCarAI[256]
    asm("_ZN17CVehicleRecording9bUseCarAIE");

// --- Weak functional stubs for exercised externals ---
WEAK CAutomobile::CAutomobile(int32, uint8, uint8)
    : CVehicle(0) {
    ++rec.automobileCtor;
}
WEAK CAutomobile::~CAutomobile() { ++rec.automobileDtor; }
WEAK void CAutomobile::ProcessControl() {
    ++rec.automobileProcessControl;
}
WEAK bool CAutomobile::ProcessAI(uint32&) {
    ++rec.automobileProcessAI;
    return rec.automobileProcessAIReturn;
}
WEAK void CAutomobile::ProcessControlInputs(uint8) {
    ++rec.automobileProcessControlInputs;
}
WEAK void CAutomobile::PreRender() { ++rec.automobilePreRender; }
WEAK void CAutomobile::SetupSuspensionLines() {
    ++rec.automobileSetupSuspensionLines;
}
WEAK void CAutomobile::ResetSuspension() {
    ++rec.automobileResetSuspension;
}
WEAK void CAutomobile::ProcessSuspension() {
    ++rec.automobileProcessSuspension;
}
WEAK void CAutomobile::DoHoverSuspensionRatios() { ++rec.hover; }
WEAK void CAutomobile::SetBumperDamage(ePanels, bool) {
    ++rec.bumperDamage;
}
WEAK void CAutomobile::SetDoorDamage(eDoors, bool) {
    ++rec.doorDamage;
}

WEAK void RideAnimCtorStub(void* data)
    asm("_ZN13CRideAnimDataC1Ev");
WEAK void RideAnimCtorStub(void* data) {
    ++rec.rideCtor;
    std::memset(data, 0, sizeof(CRideAnimData));
}
WEAK void RideAnimDtorStub(void*) asm("_ZN13CRideAnimDataD1Ev");
WEAK void RideAnimDtorStub(void*) { ++rec.rideDtor; }
WEAK void RiderAnimsStub(CPed* ped, CVehicle*, CRideAnimData*,
                         tBikeHandlingData*, int16 a)
    asm("_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas");
WEAK void RiderAnimsStub(CPed* ped, CVehicle*, CRideAnimData*,
                         tBikeHandlingData*, int16 a) {
    ++rec.riderAnims;
    rec.riderPed = ped;
    rec.riderArg = a;
}

WEAK CVector Multiply3x3(const CMatrix& m, const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
WEAK CVector Multiply3x3(const CVector& v, const CMatrix& m) {
    return CVector(m.xx * v.x + m.yx * v.y + m.zx * v.z,
                   m.xy * v.x + m.yy * v.y + m.zy * v.z,
                   m.xz * v.x + m.yz * v.y + m.zz * v.z);
}
WEAK void CPhysical::ApplyTurnForce(CVector force, CVector point) {
    if (rec.turnForceCount < 8) {
        rec.turnForce[rec.turnForceCount] = force;
        rec.turnPoint[rec.turnForceCount] = point;
    }
    ++rec.turnForceCount;
}
WEAK void CVehicle::DoDriveByShootings() { ++rec.driveBy; }
WEAK void CVehicle::SetTransmissionRotation(RwFrame* frame, float a,
                                            float b, CVector,
                                            bool) {
    ++rec.transmissionRotation;
    rec.transmissionFrame = frame;
    rec.transmissionA = a;
    rec.transmissionB = b;
}
WEAK void CVehicle::operator delete(void*) {}

WEAK CColModel& CEntity::GetColModel() {
    ++rec.getColModel;
    alignas(16) static char storage[sizeof(CColModel)];
    return *reinterpret_cast<CColModel*>(storage);
}
WEAK void CEntity::PruneReferences() { ++rec.prune; }
WEAK bool CPed::IsPlayer() const { return rec.isPlayer; }
WEAK CPad* CPlayerPed::GetPadFromPlayer() { return fakePad; }
WEAK CTask* CTaskManager::FindActiveTaskByType(int32 type) const {
    return type == rec.activeTaskType
               ? reinterpret_cast<CTask*>(0x1)
               : nullptr;
}
WEAK CPad* CPad::GetPad(int32) { return fakePad; }
WEAK int16 CPad::GetSteeringLeftRight() {
    return rec.steeringLeftRight;
}
WEAK int16 CPad::GetSteeringUpDown() { return rec.steeringUpDown; }
WEAK int16 CPad::GetAccelerate() { return rec.accelerate; }
WEAK int32 CHID::GetInputType() { return rec.inputType; }

WEAK void CDamageManager::ResetDamageStatus() { ++rec.damageReset; }
WEAK void CDamageManager::SetDoorStatus(eDoors door, uint32 status) {
    if (rec.doorStatusCount < 8) {
        rec.doorStatusDoor[rec.doorStatusCount] = door;
        rec.doorStatusValue[rec.doorStatusCount] = status;
    }
    ++rec.doorStatusCount;
}
WEAK void CDamageManager::SetWheelStatus(int32, uint32) {
    ++rec.wheelStatusCount;
}
WEAK void CVehicleModelInfo::GetWheelPosn(int32 index, CVector& posn,
                                          bool) {
    if (rec.getWheelPosnCount < 4)
        rec.getWheelPosnIndex[rec.getWheelPosnCount] = index;
    ++rec.getWheelPosnCount;
    posn = rec.wheelPosn;
}
WEAK RpAtomic* CVehicleModelInfo::HideAllComponentsAtomicCB(
    RpAtomic* atomic, void*) {
    return atomic;
}
WEAK RpClump* RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*)(RpAtomic*, void*), void* data) {
    ++rec.clumpForAll;
    rec.clumpData = data;
    return clump;
}
WEAK void CMatrix::Attach(RwMatrixTag*, bool) { ++rec.matrixAttach; }
WEAK void CMatrix::SetRotateY(float angle) {
    if (rec.rotateYCount < 4)
        rec.rotateY[rec.rotateYCount] = angle;
    ++rec.rotateYCount;
    tx = ty = tz = 0.0f; // like the real SetRotateY
}
WEAK void CMatrix::SetRotateZ(float angle) {
    ++rec.rotateZCount;
    rec.rotateZ = angle;
    tx = ty = tz = 0.0f;
}
WEAK void CMatrix::UpdateRW() const { ++rec.updateRW; }
WEAK CMatrix::~CMatrix() {}

WEAK alignas(16) char vehicleTypeInfo[64] asm("_ZTI8CVehicle");
WEAK long stub_matrix_assign() asm("_ZN7CMatrixaSERKS_");
WEAK long stub_matrix_assign() { return 0; }
WEAK long stub_vehicle_driving_anims()
    asm("_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh");
WEAK long stub_vehicle_driving_anims() { return 0; }
WEAK long stub_vehicle_ride_data()
    asm("_ZN8CVehicle15GetRideAnimDataEv");
WEAK long stub_vehicle_ride_data() { return 0; }
WEAK long stub_automobile_fix() asm("_ZN11CAutomobile3FixEv");
WEAK long stub_automobile_fix() { return 0; }
WEAK long stub_automobile_setup_damage()
    asm("_ZN11CAutomobile20SetupDamageAfterLoadEv");
WEAK long stub_automobile_setup_damage() { return 0; }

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
WEAK long stub_5() asm("_ZN11CAutomobile13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType");
WEAK long stub_5() { return 0; }
WEAK long stub_6() asm("_ZN11CAutomobile14FindWheelWidthEb");
WEAK long stub_6() { return 0; }
WEAK long stub_7() asm("_ZN11CAutomobile14GetTowHitchPosER7CVectorbP8CVehicle");
WEAK long stub_7() { return 0; }
WEAK long stub_8() asm("_ZN11CAutomobile18SetUpWheelColModelEP9CColModel");
WEAK long stub_8() { return 0; }
WEAK long stub_9() asm("_ZN11CAutomobile19GetNumContactWheelsEv");
WEAK long stub_9() { return 0; }
WEAK long stub_10() asm("_ZN11CAutomobile19RemoveRefsToVehicleEP7CEntity");
WEAK long stub_10() { return 0; }
WEAK long stub_11() asm("_ZN11CAutomobile21ProcessFlyingCarStuffEv");
WEAK long stub_11() { return 0; }
WEAK long stub_12() asm("_ZN11CAutomobile22IsRoomForPedToLeaveCarEjP7CVector");
WEAK long stub_12() { return 0; }
WEAK long stub_13() asm("_ZN11CAutomobile22ProcessEntityCollisionEP7CEntityP9CColPoint");
WEAK long stub_13() { return 0; }
WEAK long stub_14() asm("_ZN11CAutomobile23AddMovingCollisionSpeedER7CVector");
WEAK long stub_14() { return 0; }
WEAK long stub_15() asm("_ZN11CAutomobile25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long stub_15() { return 0; }
WEAK long stub_16() asm("_ZN11CAutomobile25GetComponentWorldPositionEiR7CVector");
WEAK long stub_16() { return 0; }
WEAK long stub_17() asm("_ZN11CAutomobile26DoBurstAndSoftGroundRatiosEv");
WEAK long stub_17() { return 0; }
WEAK long stub_18() asm("_ZN11CAutomobile28ProcessControlCollisionCheckEb");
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
WEAK long stub_25() asm("_ZN11CAutomobile9BurstTyreEhb");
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
WEAK long stub_33() asm("_ZN8CVehicle15ProcessOpenDoorEP4CPedjjjf");
WEAK long stub_33() { return 0; }
WEAK long stub_34() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long stub_34() { return 0; }
WEAK long stub_35() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long stub_35() { return 0; }
WEAK long stub_36() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long stub_36() { return 0; }
WEAK long stub_37() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long stub_37() { return 0; }
WEAK long stub_38() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long stub_38() { return 0; }
WEAK long stub_39() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long stub_39() { return 0; }
WEAK long stub_40() asm("_ZN9CPhysical3AddEv");
WEAK long stub_40() { return 0; }
WEAK long stub_41() asm("_ZN9CPhysical6RemoveEv");
WEAK long stub_41() { return 0; }
WEAK long stub_42() asm("_ZNK11CAutomobile11IsDoorReadyE6eDoors");
WEAK long stub_42() { return 0; }
WEAK long stub_43() asm("_ZNK11CAutomobile11IsDoorReadyEj");
WEAK long stub_43() { return 0; }
WEAK long stub_44() asm("_ZNK11CAutomobile12IsDoorClosedE6eDoors");
WEAK long stub_44() { return 0; }
WEAK long stub_45() asm("_ZNK11CAutomobile12IsDoorClosedEj");
WEAK long stub_45() { return 0; }
WEAK long stub_46() asm("_ZNK11CAutomobile12IsOpenTopCarEv");
WEAK long stub_46() { return 0; }
WEAK long stub_47() asm("_ZNK11CAutomobile13IsDoorMissingE6eDoors");
WEAK long stub_47() { return 0; }
WEAK long stub_48() asm("_ZNK11CAutomobile13IsDoorMissingEj");
WEAK long stub_48() { return 0; }
WEAK long stub_49() asm("_ZNK11CAutomobile15IsDoorFullyOpenE6eDoors");
WEAK long stub_49() { return 0; }
WEAK long stub_50() asm("_ZNK11CAutomobile15IsDoorFullyOpenEj");
WEAK long stub_50() { return 0; }
WEAK long stub_51() asm("_ZNK11CAutomobile18GetHeightAboveRoadEv");
WEAK long stub_51() { return 0; }
WEAK long stub_52() asm("_ZNK11CAutomobile18IsComponentPresentEi");
WEAK long stub_52() { return 0; }
WEAK long stub_53() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioE6eDoors");
WEAK long stub_53() { return 0; }
WEAK long stub_54() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioEj");
WEAK long stub_54() { return 0; }
WEAK long stub_55() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long stub_55() { return 0; }
WEAK long stub_56() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long stub_56() { return 0; }
WEAK long stub_57() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long stub_57() { return 0; }

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {
alignas(16) char quadStorage[sizeof(CQuadBike)];
alignas(16) char modelInfoStorage[0x100];
alignas(16) char pedStorage[sizeof(CPed)];
alignas(16) char intelligenceStorage[0x100];
CMatrix testMatrix;
tHandlingData testHandling;

// The stub CAutomobile ctor initialises nothing, so fields
// the real base ctor would set (model index, handling,
// matrix, status, recording id) are set by hand here; the
// buffer is zeroed first so no field is read uninitialised.
CQuadBike* MakeQuad() {
    std::memset(quadStorage, 0, sizeof(quadStorage));
    std::memset(modelInfoStorage, 0, sizeof(modelInfoStorage));
    modelInfoStorage[0x7A] = 3; // handlingId low byte
    CModelInfo::ms_modelInfoPtrs[411] =
        reinterpret_cast<CBaseModelInfo*>(modelInfoStorage);
    CQuadBike* quad = ::new (quadStorage) CQuadBike(411, 1);
    quad->m_nModelIndex = 411;
    testMatrix = CMatrix();
    testMatrix.xx = testMatrix.yy = testMatrix.zz = 1.0f;
    quad->m_pMat = &testMatrix;
    testHandling = tHandlingData();
    testHandling.CentreOfMass = CVector(1.0f, 2.0f, 3.0f);
    testHandling.fSteeringLock = 30.0f;
    quad->pHandling = &testHandling;
    quad->m_info.nType = 2;
    quad->m_info.nStatus = 0;
    quad->AutoPilot.RecordingNumber = -1;
    quad->m_fTurnMass = 10.0f;
    CTimer::ms_fTimeStep = 1.0f;
    return quad;
}
} // namespace

int main() {
    CHECK(sizeof(CQuadBike) == 0xC00);
    CHECK(sizeof(tBikeHandlingData) == 0x40);
    CHECK(vecQuadResistance.x == 0.995f);
    CHECK(vecQuadResistance.z == 1.0f);
    CHECK(bDoQuadDamping);
    CHECK(QUAD_HBSTEER_ANIM_MULT == -0.4f);

    // Ctor: anim group 10, vehicle type 2, bike handling
    // pointer arithmetic, suspension lines via the virtual
    // override (swing arm 1), rest zeroed.
    rec.Reset();
    CQuadBike* quad = MakeQuad();
    CHECK(rec.automobileCtor == 1);
    CHECK(rec.rideCtor == 1);
    CHECK(rec.automobileSetupSuspensionLines == 1);
    CHECK(quad->RideAnimData.m_animGroup == 10);
    CHECK(quad->m_vehicleType == 2);
    CHECK(reinterpret_cast<char*>(quad->pBikeHandling) -
              reinterpret_cast<char*>(&mod_HandlingManager) ==
          0x8F54 + 3 * 0x40);
    CHECK(quad->m_fSwingArmLength == 1.0f);
    CHECK(quad->m_fForkYOffset == 0.0f);
    CHECK(quad->m_fForkZOffset == 0.0f);
    CHECK(quad->m_fSteerAngleTan == 0.0f);
    CHECK(!quad->bWheelieForCamera);
    CHECK(quad->m_fSteerAngle == 0.0f);
    CHECK(quad->GetRideAnimData() == &quad->RideAnimData);

    // Small virtuals delegate / set the swing arm.
    rec.Reset();
    quad->m_fSwingArmLength = 0.0f;
    quad->SetupSuspensionLines();
    CHECK(quad->m_fSwingArmLength == 1.0f);
    CHECK(rec.automobileSetupSuspensionLines == 1);
    quad->ResetSuspension();
    quad->ProcessSuspension();
    CHECK(rec.automobileResetSuspension == 1);
    CHECK(rec.automobileProcessSuspension == 1);

    // ProcessDrivingAnims: offscreen gate only.
    rec.Reset();
    quad->m_nFlags.bOffscreen = true;
    quad->ProcessDrivingAnims(nullptr, 1);
    CHECK(rec.riderAnims == 0);
    quad->m_nFlags.bOffscreen = false;
    quad->ProcessDrivingAnims(nullptr, 1);
    CHECK(rec.riderAnims == 1);
    CHECK(rec.riderArg == 0);

    // Fix: unconditional door status 4, wheels 0, damaged
    // flag cleared, clump callback data 2.
    rec.Reset();
    quad->m_nVehicleFlags.bIsDamaged = true;
    quad->Fix();
    CHECK(rec.damageReset == 1);
    CHECK(rec.doorStatusCount == 4);
    CHECK(rec.doorStatusDoor[0] == FRONT_LEFT_DOOR);
    CHECK(rec.doorStatusDoor[3] == REAR_RIGHT_DOOR);
    CHECK(rec.doorStatusValue[0] == 4);
    CHECK(rec.wheelStatusCount == 4);
    CHECK(!quad->m_nVehicleFlags.bIsDamaged);
    CHECK(rec.clumpForAll == 1);
    CHECK(rec.clumpData == reinterpret_cast<void*>(2));

    // SetupDamageAfterLoad: node presence gates.
    rec.Reset();
    quad->SetupDamageAfterLoad();
    CHECK(rec.bumperDamage == 0);
    CHECK(rec.doorDamage == 0);
    static RwFrame frames[4];
    quad->m_aCarNodes[12] = &frames[0];
    quad->m_aCarNodes[13] = &frames[1];
    quad->SetupDamageAfterLoad();
    CHECK(rec.bumperDamage == 1);
    CHECK(rec.doorDamage == 1);
    quad->m_aCarNodes[12] = nullptr;
    quad->m_aCarNodes[13] = nullptr;

    // ProcessControlInputs lean easing + clamp + disable.
    rec.Reset();
    std::memset(padStorage, 0, sizeof(padStorage));
    rec.steeringUpDown = 128;
    quad->RideAnimData.m_fLeanFwd = 0.0f;
    quad->ProcessControlInputs(0);
    CHECK(rec.automobileProcessControlInputs == 1);
    CHECK(Near(quad->RideAnimData.m_fLeanFwd, 0.2f));
    fakePad->DisablePlayerControls = 1;
    quad->ProcessControlInputs(0);
    CHECK(quad->RideAnimData.m_fLeanFwd == 0.0f);
    fakePad->DisablePlayerControls = 0;
    quad->RideAnimData.m_fLeanFwd = 0.99f;
    CTimer::ms_fTimeStep = 10.0f;
    quad->ProcessControlInputs(0);
    CHECK(quad->RideAnimData.m_fLeanFwd == 1.0f);
    CTimer::ms_fTimeStep = 1.0f;

    // ProcessControl damping, all wheels down.
    quad = MakeQuad();
    rec.Reset();
    for (int i = 0; i < 4; ++i)
        quad->m_aWheelRatios[i] = 1.0f;
    quad->m_vecTurnSpeed = CVector(0.1f, 0.2f, 0.0f);
    quad->m_vecCOM = CVector(1.0f, 2.0f, 3.0f);
    quad->ProcessControl();
    CHECK(rec.automobileProcessControl == 1);
    CHECK(rec.turnForceCount == 2);
    CHECK(Near(rec.turnForce[0].z, -0.08654f));
    CHECK(Near(rec.turnPoint[0].x, 2.0f));
    CHECK(Near(rec.turnForce[1].z, 0.01481f));
    CHECK(Near(rec.turnPoint[1].y, 3.0f));
    // Status != 0: no damping, base only.
    rec.Reset();
    quad->m_info.nStatus = 4;
    quad->ProcessControl();
    CHECK(rec.turnForceCount == 0);
    CHECK(rec.automobileProcessControl == 1);
    // Wheelie branch: rear ratio below 1, nose up.
    quad = MakeQuad();
    rec.Reset();
    for (int i = 0; i < 4; ++i)
        quad->m_aWheelRatios[i] = 1.0f;
    quad->m_aWheelRatios[1] = 0.5f;
    testMatrix.zy = 0.5f;
    quad->pBikeHandling->fWheelieBalancePoint = 0.9f;
    quad->m_vecTurnSpeed = CVector(0.1f, 0.0f, 0.0f);
    quad->ProcessControl();
    CHECK(rec.turnForceCount == 2);
    CHECK(Near(rec.turnForce[1].z, 0.08411f));

    // ProcessAI: status != 0 delegates.
    quad = MakeQuad();
    rec.Reset();
    quad->m_info.nStatus = 4;
    uint32 flags = 7;
    CHECK(quad->ProcessAI(flags));
    CHECK(rec.automobileProcessAI == 1);
    CHECK(flags == 7);
    // Status 0, recording without car AI: early false, COM
    // untouched.
    quad = MakeQuad();
    rec.Reset();
    quad->AutoPilot.RecordingNumber = 2;
    *reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t>(&CVehicleRecording::bUseCarAI) + 2) = 0;
    quad->m_vecCOM = CVector(9.0f, 9.0f, 9.0f);
    CHECK(!quad->ProcessAI(flags));
    CHECK(quad->m_vecCOM.x == 9.0f);
    // No driver: COM reset from handling, false.
    *reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t>(&CVehicleRecording::bUseCarAI) + 2) = 1;
    CHECK(!quad->ProcessAI(flags));
    CHECK(quad->m_vecCOM.x == 1.0f);
    CHECK(rec.getColModel >= 1);

    // Player driver, task 823: full gas + handbrake.
    quad = MakeQuad();
    rec.Reset();
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(intelligenceStorage, 0, sizeof(intelligenceStorage));
    *reinterpret_cast<void**>(pedStorage + 0x538) =
        intelligenceStorage;
    quad->pDriver = reinterpret_cast<CPed*>(pedStorage);
    rec.isPlayer = true;
    rec.activeTaskType = 823;
    quad->m_fBrakePedal = 0.5f;
    CHECK(!quad->ProcessAI(flags));
    CHECK(rec.prune == 1);
    CHECK(quad->m_fGasPedal == 1.0f);
    CHECK(quad->m_fBrakePedal == 0.0f);
    CHECK(quad->m_nVehicleFlags.bIsHandbrakeOn);

    // Player driver, normal: lean + steer forces, bar angle,
    // drive-by, cheat hover.
    quad = MakeQuad();
    rec.Reset();
    std::memset(padStorage, 0, sizeof(padStorage));
    quad->pDriver = reinterpret_cast<CPed*>(pedStorage);
    rec.isPlayer = true;
    rec.activeTaskType = -1;
    rec.steeringLeftRight = 128;
    rec.steeringUpDown = 0;
    rec.accelerate = 0;
    for (int i = 0; i < 4; ++i)
        quad->m_aWheelRatios[i] = 1.0f;
    quad->nNoOfContactWheels = 4;
    quad->m_fBrakePedal = 1.0f;
    quad->m_vecMoveSpeed = CVector(0.05f, 0.0f, 0.0f);
    quad->RideAnimData.m_fLeanFwd = 0.5f;
    quad->RideAnimData.m_fLeanAngle = 0.2f;
    quad->m_fSteerAngle = 0.1f;
    quad->pBikeHandling->fLeanFwdCOMMult = 0.1f;
    quad->pBikeHandling->fLeanFwdForceMult = 2.0f;
    quad->pBikeHandling->fFullAnimAngle = 0.5f;
    quad->pBikeHandling->fDesLeanReturnFrac = 0.5f;
    CCheat::m_aCheatsActive[41] = 1;
    CHECK(!quad->ProcessAI(flags));
    CHECK(flags == 7);
    // LeanFwd eased to 0.6 by ProcessControlInputs first:
    // scalar 0.6 * 10 * 2 * 0.05 = 0.6.
    CHECK(rec.turnForceCount == 2);
    CHECK(Near(rec.turnForce[0].z, -0.6f));
    CHECK(Near(rec.turnPoint[0].y, 3.0f));
    CHECK(Near(rec.turnForce[1].x, 0.015f));
    CHECK(Near(rec.turnPoint[1].z, 4.0f));
    CHECK(Near(quad->RideAnimData.m_fLeanAngle, 0.147746f));
    CHECK(rec.driveBy == 1);
    CHECK(rec.hover == 1);
    CCheat::m_aCheatsActive[41] = 0;

    // PreRender node work.
    quad = MakeQuad();
    rec.Reset();
    quad->m_aCarNodes[14] = &frames[0];
    quad->m_aCarNodes[15] = &frames[1];
    quad->m_aCarNodes[16] = &frames[2];
    quad->m_aCarNodes[17] = &frames[3];
    quad->m_aWheelPitchAngles[1] = 0.3f;
    quad->m_aWheelPitchAngles[3] = 0.4f;
    quad->m_aWheelSuspensionHeights[0] = 1.5f;
    quad->m_aWheelSuspensionHeights[2] = 0.5f;
    quad->RideAnimData.m_fAnimLeanLeft = 0.5f;
    quad->PreRender();
    CHECK(rec.automobilePreRender == 1);
    CHECK(rec.getWheelPosnCount == 2);
    CHECK(rec.getWheelPosnIndex[0] == 1);
    CHECK(rec.getWheelPosnIndex[1] == 0);
    CHECK(rec.transmissionFrame == &frames[2]);
    CHECK(Near(rec.transmissionA, 0.3f));
    CHECK(Near(rec.transmissionB, 0.4f));
    CHECK(rec.matrixAttach == 3);
    CHECK(rec.rotateYCount == 2);
    CHECK(Near(rec.rotateY[0], 0.463648f));
    CHECK(Near(rec.rotateY[1], 0.0f));
    CHECK(rec.rotateZCount == 1);
    CHECK(Near(rec.rotateZ, -0.2f));
    CHECK(rec.updateRW == 3);

    // Dtor: RideAnimData dtor + base dtor.
    rec.Reset();
    quad->~CQuadBike();
    CHECK(rec.rideDtor == 1);
    CHECK(rec.automobileDtor == 1);

    if (failures == 0)
        std::printf("test_quad_bike: all checks passed\n");
    return failures ? 1 : 0;
}
