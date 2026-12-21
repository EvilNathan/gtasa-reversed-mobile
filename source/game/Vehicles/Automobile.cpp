// CAutomobile — see Automobile.h for scope/status. Bodies from
// the arm64 disassembly of the locked target build; addresses
// in the header. gta-reversed PC Automobile.cpp was the logic
// reference; where mobile differs (constants, call order,
// inlined CDoor::Init, extra fields) the disassembly wins and
// the difference is noted. Status: reversed, NOT verified.

#include "Automobile.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {

// Raw-offset access for fields of stand-in classes (CPed,
// CObject, CCamera, RwObject, ...) whose layouts are not
// reversed yet; offsets TERAMATI at each use site.
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

CVehicleModelInfo* ModelInfo(const CEntity* entity) {
    return reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]);
}

cTransmission& Transmission(CVehicle* vehicle) {
    return *reinterpret_cast<cTransmission*>(
        vehicle->pHandling->Transmission);
}

} // namespace

// CAEVehicleAudioEntity methods: the member type is the opaque
// stand-in from Vehicle.h, so declare the real symbols with
// asm labels (original mangled names TERAMATI via PLT).
void AudioInitialise(void* audio, CEntity* entity)
    asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity");
void AudioTerminate(void* audio)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
void AudioService(void* audio)
    asm("_ZN21CAEVehicleAudioEntity7ServiceEv");
void AudioAddEvent(void* audio, int32 event, float volume)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
void AudioAddEventEntity(void* audio, int32 event, CEntity* entity)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEiP7CEntity");
int32 AudioGetVehicleType(void* audio)
    asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv");

namespace {

float Clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

} // namespace

// 0x66E500. Member-init order in the original: CVehicle base,
// Damage.ResetDamageStatus + fWheelDamageEffect = 0.5, Door[]
// memset 0, BouncingPanels component indices -1, ChassisDoor
// zeroed. CDoor::Init is inlined at every door (open/closed
// angles, m_nDirn, m_nAxis stored directly; m_nDoorState,
// m_fAngle, m_fPrevAngle, m_fAngVel stay 0 from the memset).
CAutomobile::CAutomobile(int32 modelIndex, uint8 createdBy,
                         uint8 setupSuspensionLines)
    : CVehicle(createdBy) {
    Damage.ResetDamageStatus();
    Damage.fWheelDamageEffect = 0.5f;
    std::memset(Door, 0, sizeof(Door));
    for (auto& panel : BouncingPanels)
        panel.m_nComponentIndex = -1;
    std::memset(&ChassisDoor, 0, sizeof(ChassisDoor));

    CVehicleModelInfo* modelInfo = reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[modelIndex]);
    uint8 handlingId = static_cast<uint8>(modelInfo->m_handlingId);
    m_baseVehicleType = 0;
    m_vehicleType = 0;
    m_BlowUpTimer = 0.0f;
    nBrakesOn = 0;
    // Whole flag byte stored: bTaxiLight from the static, plus
    // bCanBeVisiblyDamaged | bTankExplodesCars (0x30).
    At<uint8>(this, 0xA84) = static_cast<uint8>(
        0x30 | (m_sAllTaxiLights ? 1 : 0));
    SetModelIndex(static_cast<uint32>(modelIndex)); // virtual

    // pHandling points into mod_HandlingManager's array at
    // +0x14 + handlingId * 0xE0 (TERAMATI); spelled as the
    // array element it is.
    pHandling = reinterpret_cast<tHandlingData*>(
        reinterpret_cast<char*>(&mod_HandlingManager) + 0x14 +
        handlingId * sizeof(tHandlingData));
    hFlagsLocal = pHandling->hFlags;
    if ((hFlagsLocal & 0x10000) && (std::rand() & 3) == 0)
        AddVehicleUpgrade(MI_HYDRAULICS);
    pFlyingHandling = mod_HandlingManager.GetFlyingPointer(handlingId);

    fBrakeCount = 20.0f;
    m_fGasPedalAudioRevs = 0.0f;
    m_fEngineForce = 0.0f;
    modelInfo->ChooseVehicleColour(m_colour1, m_colour2, m_colour3,
                                   m_colour4, 1);

    m_nVehicleFlags.bIsVan = false;
    m_nVehicleFlags.bIsBus = false;
    m_nVehicleFlags.bIsBig = false;
    m_nVehicleFlags.bLowVehicle = false;
    if (pHandling->mFlags & 0x1)
        m_nVehicleFlags.bIsVan = true;
    if (pHandling->mFlags & 0x8)
        m_nVehicleFlags.bIsBig = true;
    if (pHandling->mFlags & 0x2)
        m_nVehicleFlags.bIsBus = true;
    if (pHandling->mFlags & 0x4)
        m_nVehicleFlags.bLowVehicle = true;

    // Front doors (Door[2], Door[3]).
    {
        float angle = m_nVehicleFlags.bIsBus ? -1.5707964f
                                             : -1.2566371f;
        Door[FRONT_LEFT_DOOR].m_fOpenAngle = angle;
        Door[FRONT_LEFT_DOOR].m_fClosedAngle = 0.0f;
        Door[FRONT_LEFT_DOOR].m_nDirn = 0x14;
        Door[FRONT_LEFT_DOOR].m_nAxis = 2;
        Door[FRONT_RIGHT_DOOR].m_fOpenAngle = -angle;
        Door[FRONT_RIGHT_DOOR].m_fClosedAngle = 0.0f;
        Door[FRONT_RIGHT_DOOR].m_nDirn = 0x14;
        Door[FRONT_RIGHT_DOOR].m_nAxis = 2;
    }

    // Rear doors (Door[4], Door[5]).
    if (m_nModelIndex == 432) { // Rhino: extra wheel positions
        for (int32 i = REAR_LEFT_DOOR; i <= REAR_RIGHT_DOOR; ++i) {
            Door[i].m_fOpenAngle = 1.0f;
            Door[i].m_fClosedAngle = 1.0f;
            At<float>(&Door[i], 0x8) = 1.0f;
            At<float>(&Door[i], 0xC) = 1.0f;
        }
        At<uint8>(GetFirstObject(m_aCarNodes[6]), 0x2) = 0;
        At<uint8>(GetFirstObject(m_aCarNodes[3]), 0x2) = 0;
    } else if (m_nVehicleFlags.bIsVan) {
        Door[REAR_LEFT_DOOR].m_fOpenAngle = -1.5707964f;
        Door[REAR_LEFT_DOOR].m_fClosedAngle = 0.0f;
        Door[REAR_LEFT_DOOR].m_nDirn = 0x10;
        Door[REAR_LEFT_DOOR].m_nAxis = 2;
        Door[REAR_RIGHT_DOOR].m_fOpenAngle = 1.5707964f;
        Door[REAR_RIGHT_DOOR].m_fClosedAngle = 0.0f;
        Door[REAR_RIGHT_DOOR].m_nDirn = 0x13;
        Door[REAR_RIGHT_DOOR].m_nAxis = 2;
    } else {
        Door[REAR_LEFT_DOOR].m_fOpenAngle = -1.2566371f;
        Door[REAR_LEFT_DOOR].m_fClosedAngle = 0.0f;
        Door[REAR_LEFT_DOOR].m_nDirn = 0x14;
        Door[REAR_LEFT_DOOR].m_nAxis = 2;
        Door[REAR_RIGHT_DOOR].m_fOpenAngle = 1.2566371f;
        Door[REAR_RIGHT_DOOR].m_fClosedAngle = 0.0f;
        Door[REAR_RIGHT_DOOR].m_nDirn = 0x14;
        Door[REAR_RIGHT_DOOR].m_nAxis = 2;
    }

    // Bonnet (Door[0]): mFlags bit 4 = reverse bonnet.
    if (pHandling->mFlags & 0x10) {
        Door[BONNET].m_fOpenAngle = -0.9424779f;
        Door[BONNET].m_nDirn = 0x24;
    } else {
        Door[BONNET].m_fOpenAngle = 0.9424779f;
        Door[BONNET].m_nDirn = 0x21;
    }
    Door[BONNET].m_fClosedAngle = 0.0f;
    Door[BONNET].m_nAxis = 0;

    // Boot (Door[1]): mFlags bit 5 = hanging, bit 6 = tailgate.
    if (pHandling->mFlags & 0x20) {
        Door[BOOT].m_fOpenAngle = -1.2566371f;
        Door[BOOT].m_nDirn = 0x15;
    } else if (pHandling->mFlags & 0x40) {
        Door[BOOT].m_fOpenAngle = 1.5707964f;
        Door[BOOT].m_nDirn = 0x12;
    } else {
        Door[BOOT].m_fOpenAngle = -0.9424779f;
        Door[BOOT].m_nDirn = 0x14;
    }
    Door[BOOT].m_fClosedAngle = 0.0f;
    Door[BOOT].m_nAxis = 0;

    // mFlags bit 8 = no doors.
    if (pHandling->mFlags & 0x100) {
        Damage.SetDoorStatus(FRONT_LEFT_DOOR, 4);
        Damage.SetDoorStatus(FRONT_RIGHT_DOOR, 4);
        Damage.SetDoorStatus(REAR_LEFT_DOOR, 4);
        Damage.SetDoorStatus(REAR_RIGHT_DOOR, 4);
    }

    for (float& rotation : DoorRotation)
        rotation = static_cast<float>(std::rand()) * 4.6566129e-10f *
                       0.3f -
                   0.15f;

    if (m_nModelIndex == 531 && m_aCarNodes[21]) { // towtruck
        if (BouncingPanels[0].m_nComponentIndex == -1)
            BouncingPanels[0].SetPanel(21, 2, 1.0f);
    } else if (m_nModelIndex == 525 && m_aCarNodes[17]) { // tractor
        if (BouncingPanels[0].m_nComponentIndex == -1)
            BouncingPanels[0].SetPanel(17, 1, 1.0f);
    }

    // Swinging chassis: hFlags bit 28.
    if (hFlagsLocal & 0x10000000) {
        ChassisDoor.m_nDoorState = 1;
        float mult = 0.02f;
        if (m_nModelIndex == 419 || m_nModelIndex == 598)
            mult = 0.03f;
        else if (m_nModelIndex == 409)
            mult = 0.01f;
        ChassisDoor.m_fOpenAngle = mult * 3.1415927f;
        ChassisDoor.m_fClosedAngle = mult * -3.1415927f;
        ChassisDoor.m_nDirn = 0xC4;
        ChassisDoor.m_nAxis = 2;
    } else if (m_nModelIndex == 544) { // firela
        ChassisDoor.m_fOpenAngle = 0.31415927f;
        ChassisDoor.m_fClosedAngle = -0.31415927f;
        ChassisDoor.m_nDirn = 0x184;
        ChassisDoor.m_nAxis = 2;
        ChassisDoor.m_nDoorState = 1;
    }

    m_vecOldMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecOldTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_fMass = pHandling->fMass;
    m_fTurnMass = pHandling->fTurnMass;
    m_vecCOM = pHandling->CentreOfMass;
    m_fElasticity = 0.05f;
    m_fBuoyancyConstant = pHandling->fBuoyancyConstant;
    m_fAirResistance = pHandling->fDragCoeff;
    if (m_fAirResistance > 0.01f)
        m_fAirResistance = m_fAirResistance * 0.5f / 1000.0f;

    ZRotSpeed = 0.0f;
    fPrevSpeed = 0.0f;
    ZRot = 0.0f;
    m_fSteerAngle = 0.0f;
    m_fGasPedal = 0.0f;
    m_fBrakePedal = 0.0f;
    pEntityThatSetUsOnFire = nullptr;
    m_fGasPedalAudioRevs = 0.0f;
    m_cHorn = 0;
    m_nHornPattern = 0;
    for (int32 i = 0; i < 4; ++i) {
        m_aGroundPhysicalPtrs[i] = nullptr;
        m_aGroundOffsets[i] = CVector(0.0f, 0.0f, 0.0f);
        m_aWheelRatios[i] = 1.0f;
        m_aRatioHistory[i] = 1.0f;
        m_aWheelCounts[i] = 0.0f;
        m_aWheelPitchAngles[i] = 0.0f;
        m_aWheelAngularVelocity[i] = 0.0f;
        m_aWheelLongitudinalSlip[i] = 0.0f;
        aWheelSkidmarkType[i] = SKIDMARKTYPE_DEFAULT;
        bWheelBloody[i] = false;
        bMoreSkidMarks[i] = false;
        m_aWheelState[i] = WS_ROLLING;
    }
    m_nBusDoorStart = 0;
    m_nSuspensionHydraulics = 0;
    m_nOldSuspensionHydraulics = 0;
    nNoOfContactWheels = 0;
    m_nDriveWheelsOnGround = 0;
    m_nDriveWheelsOnGroundLastFrame = 0;
    m_fHeightAboveRoad = 0.0f;
    m_fRearHeightAboveRoad = 0.0f;
    m_fExtraTractionMult = 1.0f;
    m_fTyreTemp = 1.0f;

    if (setupSuspensionLines)
        SetupSuspensionLines(); // virtual

    m_nNumPassengers = 0;
    SetStatus(2); // STATUS_SIMPLE (INFERENSI name)
    if (m_eDoorLockState == CARLOCK_UNLOCKED &&
        IsLawEnforcementVehicle())
        m_eDoorLockState = CARLOCK_LOCKED_INITIALLY;

    LeftDoorOpenForDriveBys = 0.0f;
    RightDoorOpenForDriveBys = 0.0f;
    GunOrientation = 0.0f;
    GunElevation = 0.05f;
    HeliRequestedOrientation = -1.0f;
    m_HarvesterTimer = 0;

    if (m_nModelIndex == 432) { // Rhino
        m_nPhysicalFlags.bNotDamagedByBullets = true;
        m_nPhysicalFlags.bIgnoresExplosions = true;
    } else if (m_nModelIndex == -2) {
        At<uint8>(GetFirstObject(m_aCarNodes[5]), 0x2) = 0;
        if (m_nModelIndex == -2) { // redundant check in original
            CMatrix matrix;
            matrix.Attach(&m_aCarNodes[2]->modelling, false);
            CMatrix other(&m_aCarNodes[5]->modelling, false);
            matrix.SetTranslate(other.tx + 0.1f, 0.0f, other.tz);
            matrix.UpdateRW();
        }
    }

    m_pFxSysNitro1 = nullptr;
    m_pFxSysNitro2 = nullptr;
    AudioInitialise(&m_VehicleAudioEntity, this);
    m_heliDustRatio = 0.0f;
    m_statusWhenEngineBlown = 0;
}

// 0x66ED78 (D0 deleting at 0x66ECD4 tail-calls
// CVehicle::operator delete after the same body; compiler
// generated here). Quirk: m_fxSysEngFire is killed here, the
// other two fx systems are CVehicle's problem.
CAutomobile::~CAutomobile() {
    if (m_fxSysEngFire) {
        m_fxSysEngFire->Kill();
        m_fxSysEngFire = nullptr;
    }
    StopNitroEffect();
    AudioTerminate(&m_VehicleAudioEntity);
}

// 0x66ED3C
void CAutomobile::StopNitroEffect() {
    if (m_pFxSysNitro1) {
        m_pFxSysNitro1->Kill();
        m_pFxSysNitro1 = nullptr;
    }
    if (m_pFxSysNitro2) {
        m_pFxSysNitro2->Kill();
        m_pFxSysNitro2 = nullptr;
    }
}

// 0x66EDE8
void CAutomobile::SetModelIndex(uint32 index) {
    CVehicle::SetModelIndex(index);
    SetupModelNodes();
}

// 0x66EE24
void CAutomobile::SetupModelNodes() {
    std::memset(m_aCarNodes, 0, sizeof(m_aCarNodes));
    CClumpModelInfo::FillFrameArray(
        reinterpret_cast<RpClump*>(m_pRwObject), m_aCarNodes);
}

// 0x66F37C
int32 CAutomobile::GetJackedCounter() { return 500; }

// 0x670DD4 / 0x670DD8: empty in the original.
void CAutomobile::HideAllComps() {}
void CAutomobile::ShowAllComps() {}

// 0x67E570: bare true (TERAMATI disasm: orr w0,wzr,#1).
bool CAutomobile::IsRoomForPedToLeaveCar(uint32, CVector*) {
    return true;
}

// 0x67FB98: returns the ped argument (TERAMATI: mov x0,x3).
CPed* CAutomobile::KnockPedOutCar(eWeaponType, uint16, CPed* ped) {
    return ped;
}

// 0x681370 / 0x681378
float CAutomobile::GetHeightAboveRoad() const {
    return m_fHeightAboveRoad;
}
int32 CAutomobile::GetNumContactWheels() { return nNoOfContactWheels; }

// 0x67D2C8: Bool8 return; no drive wheels on the ground.
bool CAutomobile::GetAllWheelsOffGround() const {
    return m_nDriveWheelsOnGround == 0;
}

// 0x5793EC / 0x579440: Damage (0x18 bytes) via a malloc'd
// copy, quirk kept.
bool CAutomobile::Save() {
    CVehicle::Save();
    void* buffer = std::malloc(sizeof(Damage));
    std::memcpy(buffer, &Damage, sizeof(Damage));
    CGenericGameStorage::_SaveDataToWorkBuffer(
        buffer, static_cast<int32>(sizeof(Damage)));
    std::free(buffer);
    return true;
}
bool CAutomobile::Load() {
    CVehicle::Load();
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &Damage, static_cast<int32>(sizeof(Damage)));
    return true;
}

// 0x67637C / 0x67E47C
void CAutomobile::SetTaxiLight(bool enable) {
    m_nAutomobileFlags.bTaxiLight = enable;
}
void CAutomobile::SetAllTaxiLights(bool enable) {
    m_sAllTaxiLights = enable ? 1 : 0;
}

// 0x67E04C
void CAutomobile::FixTyre(eWheels wheel) {
    Damage.SetWheelStatus(wheel, 0);
}

// 0x673B94
void CAutomobile::ReduceHornCounter() {
    if (m_cHorn)
        --m_cHorn;
}

// 0x679700: AutoPilot slowing flags are at AutoPilot+0x4B.
void CAutomobile::PlayHornIfNecessary() {
    if ((At<uint8>(&AutoPilot, 0x4B) & 3) &&
        HasCarStoppedBecauseOfLight())
        return;
    PlayCarHorn(); // virtual
}

// 0x6728D8 / 0x6728E0
void CAutomobile::SetHeliOrientation(float angle) {
    HeliRequestedOrientation = angle;
}
void CAutomobile::ClearHeliOrientation() {
    HeliRequestedOrientation = -1.0f;
}

// 0x67EEC8: duration clamped to at least 1000ms (unsigned).
void CAutomobile::SetBusDoorTimer(uint32 time, uint8 startedInPast) {
    if (time < 1000)
        time = 1000;
    m_nBusDoorStart = startedInPast
                          ? CTimer::m_snTimeInMilliseconds - 500
                          : CTimer::m_snTimeInMilliseconds;
    m_nBusDoorTimer = m_nBusDoorStart + time;
}

// 0x679DDC: ratio history is NOT reset (quirk).
void CAutomobile::ResetSuspension() {
    for (int32 i = 0; i < 4; ++i) {
        m_aWheelRatios[i] = 1.0f;
        m_aWheelCounts[i] = 0.0f;
        m_aWheelPitchAngles[i] = 0.0f;
        m_aWheelState[i] = WS_ROLLING;
    }
}

// 0x670AC0: out untouched when the node is missing (quirk).
void CAutomobile::GetComponentWorldPosition(int32 component,
                                            CVector& pos) {
    RwFrame* frame = m_aCarNodes[component];
    if (frame) {
        RwMatrixTag* ltm = RwFrameGetLTM(frame);
        pos.x = At<float>(ltm, 0x30);
        pos.y = At<float>(ltm, 0x34);
        pos.z = At<float>(ltm, 0x38);
    }
}

// 0x670AFC
bool CAutomobile::IsComponentPresent(int32 component) const {
    return m_aCarNodes[component] != nullptr;
}

// 0x670DDC / 0x670E94 / 0x670EA4
float CAutomobile::GetDooorAngleOpenRatio(eDoors door) const {
    return Door[door].GetAngleOpenRatio();
}
bool CAutomobile::IsDoorClosed(eDoors door) const {
    return Door[door].IsClosed();
}
bool CAutomobile::IsDoorMissing(eDoors door) const {
    return Damage.GetDoorStatus(door) == 4;
}

// 0x670DEC / 0x670E40: second test is the virtual
// IsDoorMissing (vtable slot 34).
bool CAutomobile::IsDoorReady(eDoors door) const {
    return Door[door].IsClosed() || IsDoorMissing(door);
}
bool CAutomobile::IsDoorFullyOpen(eDoors door) const {
    return Door[door].IsFullyOpen() || IsDoorMissing(door);
}

// 0x670EC8: models 439/480 with both comps present.
bool CAutomobile::IsOpenTopCar() const {
    if (m_nModelIndex == 439 || m_nModelIndex == 480)
        return m_comp1 != 0 && m_comp2 != 0;
    return false;
}

extern void EventEditableResponseCtor(void* event)
    asm("_ZN22CEventEditableResponseC2Ev");
extern void EventEditableResponseDtor(void* event)
    asm("_ZN22CEventEditableResponseD2Ev");

namespace {
// CEventSoundQuiet, constructed inline in the original (no ctor
// symbol): CEventEditableResponse base + vtable + fields
// ped 0x18, volume 0x20, time 0x24 (-1 = fill in), pos 0x28
// (TERAMATI in OpenDoor and the weak accessors at 0x59F758).
struct EventSoundQuiet {
    alignas(8) uint8 m_pad[0x38];
};
extern char EventSoundQuietVtable[]
    asm("_ZTV16CEventSoundQuiet");

void AddSoundQuietEvent(CPed* ped, float volume) {
    EventSoundQuiet event;
    EventEditableResponseCtor(&event);
    At<void*>(&event, 0x00) = EventSoundQuietVtable + 0x10;
    At<CPed*>(&event, 0x18) = ped;
    At<float>(&event, 0x20) = volume;
    At<int32>(&event, 0x24) = -1;
    At<uint32>(&event, 0x28) = 0;
    At<uint64>(&event, 0x2C) = 0;
    ped->RegisterReference(
        reinterpret_cast<CEntity**>(&At<CPed*>(&event, 0x18)));
    if (At<int32>(&event, 0x24) == -1) {
        At<uint32>(&event, 0x24) = CTimer::m_snTimeInMilliseconds;
        At<CVector>(&event, 0x28) = ped->GetPosition();
    }
    GetEventGlobalGroup()->Add(
        *reinterpret_cast<CEvent*>(&event), false);
    if (At<CPed*>(&event, 0x18))
        At<CPed*>(&event, 0x18)->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&At<CPed*>(&event, 0x18)));
    At<void*>(&event, 0x00) = EventSoundQuietVtable + 0x10;
    EventEditableResponseDtor(&event);
}

} // namespace

// 0x670B10. Mobile differences vs PC: closing a door only
// downgrades damage status 1->0 / 3->2 (no SetDoorClosed),
// the close path calls FindPlayerVehicle(-1, false) and
// discards the result (quirk), audio events are 0x4E+door
// (open) / 0x54+door (close), and the frame matrix rotation
// is rebuilt from the door angle on its axis, preserving the
// original translation (CDoor::UpdateFrameMatrix inlined).
void CAutomobile::OpenDoor(CPed* ped, int32 nodeIndex, eDoors door,
                           float ratio, bool playSound) {
    RwFrame* frame = m_aCarNodes[nodeIndex];
    if (!frame)
        return;
    CMatrix frameMatrix(&frame->modelling, false);
    CVector translation(frameMatrix.tx, frameMatrix.ty,
                        frameMatrix.tz);
    bool wasClosed = Door[door].IsClosed();
    if (wasClosed) {
        RwFrameForAllObjects(frame,
                             CVehicleModelInfo::ClearAtomicFlagCB,
                             reinterpret_cast<void*>(0x400));
        Door[door].Open(ratio);
        if (Door[door].m_fAngle != Door[door].m_fClosedAngle) {
            RwFrameForAllObjects(frame,
                                 CVehicleModelInfo::SetAtomicFlagCB,
                                 reinterpret_cast<void*>(0x400));
            if (playSound) {
                AudioAddEvent(&m_VehicleAudioEntity, 0x4E + door,
                              0.0f);
                if (ped)
                    AddSoundQuietEvent(ped, 60.0f);
            }
        }
    } else {
        Door[door].Open(ratio);
        if (ratio == 0.0f) {
            uint32 status = Damage.GetDoorStatus(door);
            if (status == 1)
                Damage.SetDoorStatus(door, 0);
            else if (status == 3)
                Damage.SetDoorStatus(door, 2);
            if (playSound) {
                AudioAddEvent(&m_VehicleAudioEntity, 0x54 + door,
                              0.0f);
                FindPlayerVehicle(-1, false); // result discarded
                if (ped)
                    AddSoundQuietEvent(ped, 120.0f);
            }
        }
    }
    CVector rotation(0.0f, 0.0f, 0.0f);
    At<float>(&rotation, Door[door].m_nAxis * 4) = Door[door].m_fAngle;
    frameMatrix.SetRotate(rotation.x, rotation.y, rotation.z);
    frameMatrix.tx += translation.x;
    frameMatrix.ty += translation.y;
    frameMatrix.tz += translation.z;
    frameMatrix.UpdateRW();
}

// 0x681150 / 0x6811B8 / 0x681228 / 0x681290 / 0x6812F8:
// seat-index overloads; 8/9/10/11 map to FR/RR/FL/RL, 18 is
// the "no door" seat (ready/missing true, others false/0),
// anything else falls through to false/0 (no assert in this
// build). All dispatch through the eDoors virtuals.
float CAutomobile::GetDooorAngleOpenRatio(uint32 door) const {
    switch (door) {
    case 8: return GetDooorAngleOpenRatio(FRONT_RIGHT_DOOR);
    case 9: return GetDooorAngleOpenRatio(REAR_RIGHT_DOOR);
    case 10: return GetDooorAngleOpenRatio(FRONT_LEFT_DOOR);
    case 11: return GetDooorAngleOpenRatio(REAR_LEFT_DOOR);
    default: return 0.0f;
    }
}
bool CAutomobile::IsDoorReady(uint32 door) const {
    switch (door) {
    case 8: return IsDoorReady(FRONT_RIGHT_DOOR);
    case 9: return IsDoorReady(REAR_RIGHT_DOOR);
    case 10: return IsDoorReady(FRONT_LEFT_DOOR);
    case 11: return IsDoorReady(REAR_LEFT_DOOR);
    case 18: return true;
    default: return false;
    }
}
bool CAutomobile::IsDoorFullyOpen(uint32 door) const {
    switch (door) {
    case 8: return IsDoorFullyOpen(FRONT_RIGHT_DOOR);
    case 9: return IsDoorFullyOpen(REAR_RIGHT_DOOR);
    case 10: return IsDoorFullyOpen(FRONT_LEFT_DOOR);
    case 11: return IsDoorFullyOpen(REAR_LEFT_DOOR);
    default: return false;
    }
}
bool CAutomobile::IsDoorClosed(uint32 door) const {
    switch (door) {
    case 8: return IsDoorClosed(FRONT_RIGHT_DOOR);
    case 9: return IsDoorClosed(REAR_RIGHT_DOOR);
    case 10: return IsDoorClosed(FRONT_LEFT_DOOR);
    case 11: return IsDoorClosed(REAR_LEFT_DOOR);
    default: return false;
    }
}
bool CAutomobile::IsDoorMissing(uint32 door) const {
    switch (door) {
    case 8: return IsDoorMissing(FRONT_RIGHT_DOOR);
    case 9: return IsDoorMissing(REAR_RIGHT_DOOR);
    case 10: return IsDoorMissing(FRONT_LEFT_DOOR);
    case 11: return IsDoorMissing(REAR_LEFT_DOOR);
    case 18: return true;
    default: return false;
    }
}

// 0x66EE5C. Lines are allocated straight with
// CMemoryMgr::Malloc (12 for Rhino, else 4) when the col model
// has none; hadLines gates the ground-clearance pass. The
// GetVehicleAppearance() pair is a no-op quirk kept as-is.
void CAutomobile::SetupSuspensionLines() {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    CColModel* colModel = &GetColModel();
    CCollisionData* colData = colModel->m_pColData;
    bool hadLines = colData->m_pLineArray != nullptr;
    if (!hadLines) {
        int32 numLines = m_nModelIndex == 432 ? 12 : 4;
        colData->m_nNoOfLines = static_cast<int8>(numLines);
        colData->m_pLineArray = reinterpret_cast<CColLine*>(
            CMemoryMgr::Malloc(numLines * sizeof(CColLine)));
    }

    for (int32 i = 0; i < 4; ++i) {
        CVector wheelPos;
        modelInfo->GetWheelPosn(i, wheelPos, false);
        if (m_vehicleType == 2) // quad
            wheelPos.x += wheelPos.x > 0.0f ? 0.15f : -0.15f;
        m_aWheelSuspensionHeights[i] = wheelPos.z;
        CColLine& line = colData->m_pLineArray[i];
        line.m_vecStart = CVector(
            wheelPos.x, wheelPos.y,
            wheelPos.z + pHandling->fSuspensionUpperLimit);
        float wheelScale = (i == 0 || i == 2)
                               ? modelInfo->m_wheelScale
                               : modelInfo->m_wheelScaleRear;
        // Orig fmadd wheelScale*-0.5 + (lower-upper), then
        // + start (0x66EF94); association matters (batch51).
        line.m_vecEnd = CVector(
            wheelPos.x, wheelPos.y,
            line.m_vecStart.z +
                std::fma(wheelScale, -0.5f,
                         pHandling->fSuspensionLowerLimit -
                             pHandling->fSuspensionUpperLimit));
        m_fSuspensionLength[i] = pHandling->fSuspensionUpperLimit -
                                 pHandling->fSuspensionLowerLimit;
        m_fLineLength[i] = line.m_vecStart.z - line.m_vecEnd.z;
    }

    if (GetVehicleAppearance() != 5)
        GetVehicleAppearance();

    float springFactor =
        1.0f - 1.0f / (pHandling->fSuspensionForce * 4.0f);
    // Orig fnmsub + fmadd (0x66F034/0x66F038): fnmsub
    // Rd,Rn,Rm,Ra is Rn*Rm-Ra, not Ra-Rn*Rm (batch53
    // mode-10 height sign proved the rev form flipped:
    // ws0/z0 orig +0.1 vs rev -0.1, ws2/z5 orig
    // -3.8999996 vs rev +5.8999996). Same for the
    // wheel heights fnmsub at 0x66F070..0x66F098:
    // wheelScale*0.5 - height.
    m_fHeightAboveRoad = std::fma(
        modelInfo->m_wheelScale, 0.5f,
        std::fma(m_fSuspensionLength[0], springFactor,
                 -colData->m_pLineArray[0].m_vecStart.z));
    m_fRearHeightAboveRoad = std::fma(
        modelInfo->m_wheelScaleRear, 0.5f,
        std::fma(m_fSuspensionLength[3], springFactor,
                 -colData->m_pLineArray[3].m_vecStart.z));
    // Front height used for all four (quirk).
    m_aWheelSuspensionHeights[0] = std::fma(
        modelInfo->m_wheelScale, 0.5f, -m_fHeightAboveRoad);
    m_aWheelSuspensionHeights[1] = std::fma(
        modelInfo->m_wheelScaleRear, 0.5f,
        -m_fHeightAboveRoad);
    m_aWheelSuspensionHeights[2] = std::fma(
        modelInfo->m_wheelScale, 0.5f, -m_fHeightAboveRoad);
    m_aWheelSuspensionHeights[3] = std::fma(
        modelInfo->m_wheelScaleRear, 0.5f,
        -m_fHeightAboveRoad);

    if (colData->m_pLineArray[0].m_vecEnd.z <
        colModel->m_boxBound.m_vecMin.z)
        colModel->m_boxBound.m_vecMin.z =
            colData->m_pLineArray[0].m_vecEnd.z;
    auto magnitude = [](const CVector& v) {
        return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    };
    float minMag = magnitude(colModel->m_boxBound.m_vecMin);
    float maxMag = magnitude(colModel->m_boxBound.m_vecMax);
    float boundMag = minMag > maxMag ? minMag : maxMag;
    if (colModel->m_sphereBound.m_fRadius < boundMag)
        colModel->m_sphereBound.m_fRadius = boundMag;

    if (m_nModelIndex == 441) { // rcbandit
        colModel->m_sphereBound.m_fRadius = 2.0f;
        for (int32 i = 0; i < colData->m_nNoOfSpheres; ++i)
            colData->m_pSphereArray[i].m_fRadius = 0.3f;
    }

    // mFlags bit 30 = force ground clearance.
    if (!hadLines && (pHandling->mFlags & 0x40000000)) {
        float minZ = (m_nModelIndex == 571 ? 0.12f : 0.25f) -
                     m_fHeightAboveRoad;
        for (int32 i = 0; i < colData->m_nNoOfSpheres; ++i) {
            CColSphere& sphere = colData->m_pSphereArray[i];
            if (sphere.m_vecCentre.z - sphere.m_fRadius < minZ) {
                if (sphere.m_fRadius > 0.4f) {
                    float radius = sphere.m_vecCentre.z - minZ;
                    sphere.m_fRadius = radius > 0.4f ? radius : 0.4f;
                }
                sphere.m_vecCentre.z = minZ + sphere.m_fRadius;
            }
        }
    }

    if (m_nModelIndex == 432) { // Rhino: 8 extra lines
        int32 lineIndex = 4;
        for (int32 i = 0; i < 4; i += 2) {
            for (int32 j = 0; j < 4; ++j, ++lineIndex) {
                float t = static_cast<float>(j + 1) * 0.2f;
                CColLine& line = colData->m_pLineArray[lineIndex];
                const CColLine& a = colData->m_pLineArray[i];
                const CColLine& b = colData->m_pLineArray[i + 1];
                line.m_vecStart = CVector(
                    a.m_vecStart.x + (b.m_vecStart.x - a.m_vecStart.x) * t,
                    a.m_vecStart.y + (b.m_vecStart.y - a.m_vecStart.y) * t,
                    a.m_vecStart.z + (b.m_vecStart.z - a.m_vecStart.z) * t);
                line.m_vecEnd = CVector(
                    a.m_vecEnd.x + (b.m_vecEnd.x - a.m_vecEnd.x) * t,
                    a.m_vecEnd.y + (b.m_vecEnd.y - a.m_vecEnd.y) * t,
                    a.m_vecEnd.z + (b.m_vecEnd.z - a.m_vecEnd.z) * t);
            }
        }
    }
}

// 0x670F14
void CAutomobile::RemoveRefsToVehicle(CEntity* entity) {
    for (auto& ptr : m_aGroundPhysicalPtrs)
        if (ptr == entity)
            ptr = nullptr;
}

// 0x6717EC: physicalFlags bit 13 forces true, bit 8 forces
// false (names BELUM TERBUKTI); otherwise all ratios >= 1 and
// the car is actually moving.
bool CAutomobile::IsInAir() {
    uint32 flags = At<uint32>(this, 0x64);
    if (flags & 0x2000)
        return true;
    if (flags & 0x100)
        return false;
    for (float ratio : m_aWheelRatios)
        if (ratio < 1.0f)
            return false;
    return m_vecMoveSpeed.x != 0.0f || m_vecMoveSpeed.y != 0.0f ||
           m_vecMoveSpeed.z != 0.0f;
}

// 0x672838: mission 20, cruise 100, status 3; altitude fields
// live past sizeof(CAutomobile) in the CHeli subclass
// (0xBE8/0xBF0, TERAMATI offsets).
void CAutomobile::TellHeliToGoToCoors(float x, float y, float z,
                                      float altitudeMin,
                                      float altitudeMax) {
    AutoPilot.TargetCoors = CVector(x, y, z);
    AutoPilot.Mission = 20;
    AutoPilot.CruiseSpeed = 100;
    At<float>(this, 0xBF0) = altitudeMin;
    At<float>(this, 0xBE8) = altitudeMax;
    SetStatus(3);
    if (ZRot == 0.0f) {
        const CMatrix& mat = GetMatrix();
        ZRot = CGeneral::GetATanOfXY(mat.xy, mat.yy) + 3.1415927f;
        while (ZRot > 6.2831855f)
            ZRot -= 6.2831855f;
    }
}

// 0x6728EC: mission 22, cruise 0; note max(altitudeMax, z)
// stored at 0xBE8 and altitudeMin at 0xBF0 (TERAMATI, swapped
// vs the PC naming).
void CAutomobile::TellPlaneToGoToCoors(float x, float y, float z,
                                       float altitudeMin,
                                       float altitudeMax) {
    AutoPilot.TargetCoors = CVector(x, y, z);
    AutoPilot.Mission = 22;
    AutoPilot.CruiseSpeed = 0;
    At<float>(this, 0xBF0) = altitudeMin;
    At<float>(this, 0xBE8) = altitudeMax > z ? altitudeMax : z;
    SetStatus(3);
    if (ZRot == 0.0f) {
        const CMatrix& mat = GetMatrix();
        ZRot = CGeneral::GetATanOfXY(mat.xy, mat.yy);
    }
    m_nVehicleFlags.bEngineOn = true;
}

// 0x672964: status in {0, 3, 8}, cheat 56 (cars fly).
void CAutomobile::ProcessFlyingCarStuff() {
    uint32 status = GetStatus();
    if (status > 8 || !((1u << status) & 0x109))
        return;
    if (!CCheat::m_aCheatsActive[56])
        return;
    if (CTimer::ms_fTimeStep <= 0.0f)
        return;
    float speed = std::sqrt(m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                            m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                            m_vecMoveSpeed.z * m_vecMoveSpeed.z);
    if (speed <= 0.0f)
        return;
    FlyingControl(static_cast<eFlightModel>(3), -9999.9902f,
                  -9999.9902f, -9999.9902f, -9999.9902f);
}

// 0x680C68 (degrees) / 0x680CBC (radians, quirk).
float CAutomobile::GetCarRoll() {
    const CMatrix& mat = GetMatrix();
    float len = std::sqrt(mat.xx * mat.xx + mat.yx * mat.yx);
    if (mat.zz < 0.0f)
        len = -len;
    return std::atan2(mat.zx, len) * 180.0f / 3.1415927f;
}
float CAutomobile::GetCarPitch() {
    const CMatrix& mat = GetMatrix();
    float len = std::sqrt(mat.xy * mat.xy + mat.yy * mat.yy);
    if (mat.zz < 0.0f)
        len = -len;
    return std::atan2(mat.zy, len);
}

// 0x680CE8: hFlagsLocal wheel-width bits (front 8..11, rear
// 12..15), first set bit wins; kart (571) x1.5 last.
float CAutomobile::FindWheelWidth(bool rear) {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    float width = (rear ? modelInfo->m_wheelScaleRear
                        : modelInfo->m_wheelScale) /
                  0.7f * 0.25f;
    int32 baseBit = rear ? 12 : 8;
    if (hFlagsLocal & (0xFu << baseBit)) {
        static const float mults[4] = {0.65f, 0.8f, 1.1f, 1.25f};
        for (int32 i = 0; i < 4; ++i)
            if (hFlagsLocal & (1u << (baseBit + i))) {
                width *= mults[i];
                break;
            }
    }
    if (m_nModelIndex == 571)
        width *= 1.5f;
    return width;
}

// 0x67984C
void CAutomobile::Teleport(CVector pos, uint8 resetRotation) {
    CWorld::Remove(this);
    if (m_pMat) {
        m_pMat->tx = pos.x;
        m_pMat->ty = pos.y;
        m_pMat->tz = pos.z;
    } else {
        m_transform.m_translate = pos;
    }
    if (resetRotation) {
        if (m_pMat) {
            CVector translation(m_pMat->tx, m_pMat->ty, m_pMat->tz);
            m_pMat->SetRotate(0.0f, 0.0f, 0.0f);
            m_pMat->tx += translation.x;
            m_pMat->ty += translation.y;
            m_pMat->tz += translation.z;
        } else {
            m_transform.m_heading = 0.0f;
        }
    }
    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    ResetSuspension(); // virtual
    CWorld::Add(this);
}

// 0x67D2D8: reload mass/turnMass/buoyancy/airResistance from
// handling when this is the player's (or remote) vehicle.
void CAutomobile::DebugCode() {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    void* remoteVehicle = At<void*>(
        CWorld::Players + CWorld::PlayerInFocus * 0x1D8, 0xE0);
    if ((playerVehicle == this && !remoteVehicle) ||
        remoteVehicle == this) {
        const tHandlingData* handling =
            reinterpret_cast<const tHandlingData*>(
                reinterpret_cast<const char*>(&mod_HandlingManager) +
                0x14 +
                static_cast<uint8>(modelInfo->m_handlingId) *
                    sizeof(tHandlingData));
        m_fMass = handling->fMass;
        m_fTurnMass = handling->fTurnMass;
        m_fBuoyancyConstant = handling->fBuoyancyConstant;
        float drag = handling->fDragCoeff;
        if (drag > 0.01f)
            drag = drag * 0.5f / 1000.0f;
        m_fAirResistance = drag;
    }
}

namespace {
// pOldMatTexture @ 0xCA1E40 (TERAMATI, 8 B .bss, lokal
// _ZL14pOldMatTexture di asli). Definisi storage TU ini:
// sebelumnya hanya extern sehingga rev_pOldMatTexture
// adapter tidak ada dan referensi rev mengikat stub/objek
// asli.
RwTexture* pOldMatTexture asm("pOldMatTexture");
} // namespace
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
uint8 CAutomobile::m_sAllTaxiLights; // 0xCA1E18 .bss

// 0x67C5A4 / 0x67C5D4: plate material at modelInfo+0x50,
// texture refcount at texture+0x64 (TERAMATI offsets).
void CAutomobile::CustomCarPlate_BeforeRenderingStart(
    CVehicleModelInfo* modelInfo) {
    void* material = At<void*>(modelInfo, 0x50);
    if (!material)
        return;
    RwTexture* texture = At<RwTexture*>(material, 0x00);
    pOldMatTexture = texture;
    ++At<int32>(texture, 0x64);
    RpMaterialSetTexture(
        reinterpret_cast<RpMaterial*>(material), pCustomPlateTexture);
}
void CAutomobile::CustomCarPlate_AfterRenderingStop(
    CVehicleModelInfo* modelInfo) {
    void* material = At<void*>(modelInfo, 0x50);
    if (!material)
        return;
    RpMaterialSetTexture(reinterpret_cast<RpMaterial*>(material),
                         pOldMatTexture);
    RwTextureDestroy(pOldMatTexture);
    pOldMatTexture = nullptr;
}

// 0x67F230
bool CAutomobile::GetTowHitchPos(CVector& pos, bool checkModelInfo,
                                 CVehicle*) {
    if (!checkModelInfo)
        return false;
    pos.x = 0.0f;
    pos.y = ModelInfo(this)->GetColModel().m_boxBound.m_vecMax.y -
            0.5f;
    pos.z = 0.5f - m_fHeightAboveRoad;
    pos = GetMatrix() * pos;
    return true;
}

// 0x67FC6C: boot status 0->1->3, 2->3; angVel -2 always.
void CAutomobile::PopBootUsingPhysics() {
    uint32 status = Damage.GetDoorStatus(BOOT);
    if (status == 0) {
        Damage.SetDoorStatus(BOOT, 1);
        Damage.SetDoorStatus(BOOT, 3);
    } else if (status == 2) {
        Damage.SetDoorStatus(BOOT, 3);
    }
    Door[BOOT].m_fAngVel = -2.0f;
}

// 0x67FAD8: only status 5 is handled (mobile).
bool CAutomobile::BreakTowLink() {
    if (m_pTowingVehicle) {
        if (m_pTowingVehicle->m_pVehicleBeingTowed)
            m_pTowingVehicle->m_pVehicleBeingTowed
                ->CleanUpOldReference(reinterpret_cast<CEntity**>(
                    &m_pTowingVehicle->m_pVehicleBeingTowed));
        m_pTowingVehicle->m_pVehicleBeingTowed = nullptr;
        m_pTowingVehicle->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pTowingVehicle));
        m_pTowingVehicle = nullptr;
    }
    if (GetStatus() != 5)
        return false;
    if (pDriver)
        SetStatus(pDriver->IsPlayer() ? 0 : 3);
    else
        SetStatus(m_nHealth >= 1.0f ? 4 : 5);
    return true;
}

// 0x67FCCC: node 17, no null check (quirk).
void CAutomobile::CloseBoot() {
    RwFrame* frame = m_aCarNodes[17];
    Door[BOOT].m_fAngle = Door[BOOT].m_fClosedAngle;
    CMatrix frameMatrix(&frame->modelling, false);
    CVector translation(frameMatrix.tx, frameMatrix.ty,
                        frameMatrix.tz);
    CVector rotation(0.0f, 0.0f, 0.0f);
    At<float>(&rotation, Door[BOOT].m_nAxis * 4) =
        Door[BOOT].m_fAngle;
    frameMatrix.SetRotate(rotation.x, rotation.y, rotation.z);
    frameMatrix.tx += translation.x;
    frameMatrix.ty += translation.y;
    frameMatrix.tz += translation.z;
    frameMatrix.UpdateRW();
}

// 0x679188: repeated FindPlayerVehicle calls kept.
void CAutomobile::ScanForCrimes() {
    if (!FindPlayerVehicle(-1, false))
        return;
    if (FindPlayerVehicle(-1, false)->m_baseVehicleType != 0)
        return;
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    if (!playerVehicle->CarAlarmState ||
        playerVehicle->CarAlarmState == 0xFFFF)
        return;
    if (playerVehicle->GetStatus() == 5)
        return;
    playerVehicle = FindPlayerVehicle(-1, false);
    CVector a = playerVehicle->GetPosition();
    CVector b = GetPosition();
    CVector diff(a.x - b.x, a.y - b.y, a.z - b.z);
    if (diff.x * diff.x + diff.y * diff.y + diff.z * diff.z >= 400.0f)
        return;
    CPlayerPed* player = At<CPlayerPed*>(
        CWorld::Players + CWorld::PlayerInFocus * 0x1D8, 0x00);
    player->SetWantedLevelNoDrop(1);
}

// 0x679294: sector scan around the car (50-unit sectors,
// 16x16 repeat sectors of stride 0x18).
bool CAutomobile::RcbanditCheckHitWheels() const {
    CVector pos = GetPosition();
    auto sector = [](float v) {
        int32 s = static_cast<int32>((v) / 50.0f + 60.0f);
        return s < 0 ? 0 : s;
    };
    int32 maxX = sector(pos.x + 2.0f);
    if (maxX > 0x77)
        maxX = 0x77;
    int32 maxY = sector(pos.y + 2.0f);
    if (maxY > 0x77)
        maxY = 0x77;
    int32 minY = sector(pos.y - 2.0f);
    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        ++CWorld::ms_nCurrentScanCode;
    }
    if (minY > maxY)
        return false;
    int32 minX = sector(pos.x - 2.0f);
    for (int32 y = minY; y <= maxY; ++y) {
        for (int32 x = minX; x <= maxX; ++x) {
            uint8* sectorPtr = CWorld::ms_aRepeatSectors +
                               ((y & 0xF) << 4 | (x & 0xF)) * 0x18;
            if (RcbanditCheck1CarWheels(
                    *reinterpret_cast<CPtrList*>(sectorPtr)))
                return true;
        }
    }
    return false;
}

// CPhysical methods not declared in Vehicle.h's stand-in.
extern void PhysicalSkipPhysics(void* physical)
    asm("_ZN9CPhysical11SkipPhysicsEv");
extern void PhysicalApplyMoveSpeed(void* physical)
    asm("_ZN9CPhysical14ApplyMoveSpeedEv");
extern void PhysicalApplyTurnSpeed(void* physical)
    asm("_ZN9CPhysical14ApplyTurnSpeedEv");
extern bool PhysicalCheckCollision(void* physical)
    asm("_ZN9CPhysical14CheckCollisionEv");

// 0x67974C: entity flag bit 4 cleared, physicalFlags bits
// 12/15 cleared, m_fMovingSpeed (0x120) zeroed, ratios reset;
// ends with flag bits 4/5 -> bit 5 set only.
void CAutomobile::ProcessControlCollisionCheck(bool applySpeed) {
    CMatrix saved = GetMatrix();
    At<uint64>(this, 0x28) &= ~0x10ull;
    PhysicalSkipPhysics(this);
    At<uint32>(this, 0x64) &= ~0x9000u;
    At<float>(this, 0x120) = 0.0f;
    for (float& ratio : m_aWheelRatios)
        ratio = 1.0f;
    if (applySpeed) {
        PhysicalApplyMoveSpeed(this);
        PhysicalApplyTurnSpeed(this);
        for (int32 tries = 0; PhysicalCheckCollision(this) &&
                              tries < 5;
             ++tries) {
            GetMatrix() = saved;
            PhysicalApplyMoveSpeed(this);
            PhysicalApplyTurnSpeed(this);
        }
    } else {
        uint64 flags = At<uint64>(this, 0x28);
        At<uint64>(this, 0x28) = flags & ~1ull;
        PhysicalCheckCollision(this);
        At<uint64>(this, 0x28) =
            (At<uint64>(this, 0x28) & ~1ull) | (flags & 1ull);
    }
    At<uint64>(this, 0x28) =
        (At<uint64>(this, 0x28) & ~0x30ull) | 0x20ull;
}

// 0x679D18: bonnet node 16.
CPhysical* CAutomobile::RemoveBonnetInPedCollision() {
    if (!m_aCarNodes[16])
        return nullptr;
    uint32 status = Damage.GetDoorStatus(BONNET);
    if (status != 1 && status != 3)
        return nullptr;
    if (Door[BONNET].m_fAngle <= Door[BONNET].m_fOpenAngle * 0.4f)
        return nullptr;
    CPhysical* component = SpawnFlyingComponent(16, 2);
    AudioAddEventEntity(&m_VehicleAudioEntity, 0x5D, component);
    SetComponentVisibility(m_aCarNodes[16], 0);
    Damage.SetDoorStatus(BONNET, 4);
    return component;
}

// 0x676F80
void CAutomobile::BoostJumpControl() {
    if (!pDriver || !pDriver->IsPlayer())
        return;
    if (!static_cast<CPlayerPed*>(FindPlayerPed(-1))
             ->GetPadFromPlayer()
             ->GetJump())
        return;
    if (m_aWheelRatios[0] >= 1.0f)
        return;
    ApplyMoveForce(CVector(0.0f, 0.0f, m_fMass * 0.15f));
    const CMatrix& mat = GetMatrix();
    float k = m_fTurnMass * 0.01f;
    ApplyTurnForce(CVector(mat.xz * k, mat.yz * k, mat.zz * k),
                   CVector(mat.xy, mat.yy, mat.zy));
}

// 0x67E490
void CAutomobile::PlayCarHorn() {
    bool alarmActive = CarAlarmState && CarAlarmState != 0xFFFF &&
                       GetStatus() != 5;
    if (alarmActive || m_cHorn)
        return;
    if (m_NoHornCount) {
        --m_NoHornCount;
        return;
    }
    int32 timer = (std::rand() & 0x7F) + 0x96;
    m_NoHornCount = static_cast<uint8>(timer);
    int32 r = timer & 7;
    if (r <= 1) {
        m_cHorn = 45;
    } else if (r <= 3) {
        if (pDriver && AutoPilot.SlowingDownForCar)
            pDriver->Say(0x16, 0, 1.0f, 0, 0, 0);
        m_cHorn = 45;
    } else if (pDriver) {
        pDriver->Say(0x16, 0, 1.0f, 0, 0, 0);
    }
}

namespace {

// CVehicleStructure damageable mask at m_pStructure+0x35C,
// bit per car node (TERAMATI in the damage setters).
bool IsComponentDamageable(const CAutomobile* car, int32 node) {
    const void* structure =
        At<const void*>(ModelInfo(car), 0x90);
    return (At<uint32>(structure, 0x35C) & (1u << node)) != 0;
}

// CGeneral::GetRandomNumberInRange(0, range) inlined:
// (rand() & 0xFFFF) / 65536 * range, truncated (TERAMATI).
int32 RandomInRange(float range) {
    return static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * range);
}

// First free bouncing-panel slot; the search runs over
// BouncingPanels[0..2] and then ChassisDoor reinterpreted as a
// fourth panel (its m_nDirn read as m_nComponentIndex) —
// quirk kept. Returns nullptr when the node is already
// bouncing or no slot is free.
CBouncingPanel* FindBouncingPanel(CAutomobile* car, int32 node) {
    CBouncingPanel* slots[4] = {&car->BouncingPanels[0],
                                &car->BouncingPanels[1],
                                &car->BouncingPanels[2],
                                reinterpret_cast<CBouncingPanel*>(
                                    &car->ChassisDoor)};
    for (CBouncingPanel* slot : slots) {
        if (slot->m_nComponentIndex == -1)
            return slot;
        if (slot->m_nComponentIndex == node)
            return nullptr;
    }
    return nullptr;
}

float BouncingPanelMult() {
    return static_cast<float>(std::rand()) * -4.6566129e-10f *
               0.3f -
           0.2f;
}

} // namespace

// 0x6729EC
void CAutomobile::SetBumperDamage(ePanels panel, bool dontSpawn) {
    uint32 status = Damage.GetPanelStatus(panel);
    int32 node = CDamageManager::GetCarNodeIndexFromPanel(panel);
    RwFrame* frame = m_aCarNodes[node];
    if (!frame || !IsComponentDamageable(this, node))
        return;
    if (status == 1) {
        SetComponentVisibility(frame, 2);
    } else if (status == 3) {
        if (!dontSpawn)
            SpawnFlyingComponent(node, 0);
        SetComponentVisibility(m_aCarNodes[node], 0);
    } else if (status == 2) {
        if (pHandling->mFlags & 0x10000000)
            return;
        if (CBouncingPanel* slot = FindBouncingPanel(this, node))
            slot->SetPanel(static_cast<int16>(node), 0,
                           BouncingPanelMult());
    }
}

// 0x6731C0
void CAutomobile::SetPanelDamage(ePanels panel, bool dontSpawn) {
    uint32 status = Damage.GetPanelStatus(panel);
    int32 node = CDamageManager::GetCarNodeIndexFromPanel(panel);
    RwFrame* frame = m_aCarNodes[node];
    if (!frame || !IsComponentDamageable(this, node))
        return;
    if (status == 1) {
        if (panel == WINDSCREEN_PANEL)
            AudioAddEvent(&m_VehicleAudioEntity, 0x5B, 0.0f);
        SetComponentVisibility(frame, 2);
    } else if (status == 3) {
        if (dontSpawn) {
            if (panel == WINDSCREEN_PANEL)
                CGlass::CarWindscreenShatters(this, false);
        } else {
            SpawnFlyingComponent(node, 5);
        }
        SetComponentVisibility(m_aCarNodes[node], 0);
    } else if (status == 2) {
        if (pHandling->mFlags & 0x10000000)
            return;
        CBouncingPanel* slot = FindBouncingPanel(this, node);
        // Nodes 14/15/18 never bounce (mask 0x4C000).
        if (!slot || (node <= 18 && ((1u << node) & 0x4C000))) {
            SetComponentVisibility(frame, 2);
            return;
        }
        slot->SetPanel(static_cast<int16>(node), 1,
                       BouncingPanelMult());
        SetComponentVisibility(frame, 2);
    }
}

// 0x6733BC
void CAutomobile::SetDoorDamage(eDoors door, bool dontSpawn) {
    uint32 status = Damage.GetDoorStatus(door);
    int32 node = CDamageManager::GetCarNodeIndexFromDoor(door);
    RwFrame* frame = m_aCarNodes[node];
    if (!frame)
        return;
    if (!CanDoorsBeDamaged() && door >= FRONT_LEFT_DOOR &&
        status >= 3) {
        Door[door].Open(0.0f);
        Damage.SetDoorStatus(door, 2);
        return;
    }
    if (door == BOOT && (pHandling->mFlags & 0x80)) {
        if (status == 3)
            status = 4;
        else if (status == 1)
            status = IsComponentDamageable(this, node) ? 2 : 4;
        Damage.SetDoorStatus(BOOT, status);
    }
    switch (status) {
    case 1:
        RwFrameForAllObjects(frame,
                             CVehicleModelInfo::SetAtomicFlagCB,
                             reinterpret_cast<void*>(0x400));
        if (door == BONNET)
            Door[BONNET].m_fAngVel = 0.2f;
        break;
    case 2:
        if (IsComponentDamageable(this, node))
            SetComponentVisibility(frame, 2);
        if (Door[door].m_fPrevAngle != 0.0f) {
            Door[door].m_fAngle = 0.0f;
            Door[door].m_fPrevAngle = 0.0f;
            Door[door].m_fAngVel = 0.0f;
            CMatrix frameMatrix(&frame->modelling, false);
            CVector translation(frameMatrix.tx, frameMatrix.ty,
                                frameMatrix.tz);
            frameMatrix.SetRotate(0.0f, 0.0f, 0.0f);
            frameMatrix.tx += translation.x;
            frameMatrix.ty += translation.y;
            frameMatrix.tz += translation.z;
            frameMatrix.UpdateRW();
            AudioAddEvent(&m_VehicleAudioEntity, 0x54 + door, 0.0f);
        }
        break;
    case 3:
        if (!dontSpawn) {
            if (door == BONNET) {
                CPhysical* component = SpawnFlyingComponent(node, 3);
                AudioAddEventEntity(&m_VehicleAudioEntity, 0x5D,
                                    component);
            } else if (door == BOOT) {
                SpawnFlyingComponent(node, 4);
            } else {
                SpawnFlyingComponent(node, 2);
            }
        }
        SetComponentVisibility(frame, 0);
        break;
    case 4:
        SetComponentVisibility(frame, 0);
        break;
    default:
        break;
    }
}

// 0x6736BC
void CAutomobile::SetRandomDamage(bool removeStuff) {
    int32 numDoors = RandomInRange(removeStuff ? 6.0f : 1.0f);
    uint32 picked = 0;
    for (int32 i = 0; i < numDoors; ++i) {
        int32 pick = RandomInRange(static_cast<float>(numDoors - i));
        int32 door = -1;
        for (int32 j = 0; j < 6; ++j) {
            if (!(picked & (1u << j)) && pick-- == 0) {
                door = j;
                break;
            }
        }
        if (door < 0)
            continue;
        picked |= 1u << door;
        if (Damage.GetDoorStatus(static_cast<eDoors>(door)) != 0)
            continue;
        int32 node = CDamageManager::GetCarNodeIndexFromDoor(
            static_cast<eDoors>(door));
        if (!IsComponentDamageable(this, node))
            continue;
        Damage.SetDoorStatus(static_cast<eDoors>(door), 2);
        SetComponentVisibility(m_aCarNodes[node], 2);
    }

    int32 numPanels;
    if (numDoors == 0)
        numPanels = removeStuff ? 1 + RandomInRange(3.0f) : 1;
    else
        numPanels = RandomInRange(removeStuff ? 4.0f : 1.0f);
    picked = (1u << REAR_LEFT_PANEL) | (1u << REAR_RIGHT_PANEL) |
             (1u << WINDSCREEN_PANEL);
    for (int32 i = 0; i < numPanels; ++i) {
        int32 pick =
            RandomInRange(static_cast<float>(numPanels - i));
        int32 panel = -1;
        for (int32 j = 0; j < 7; ++j) {
            if (!(picked & (1u << j)) && pick-- == 0) {
                panel = j;
                break;
            }
        }
        if (panel < 0)
            continue;
        picked |= 1u << panel;
        if (Damage.GetPanelStatus(panel) != 0)
            continue;
        int32 node = CDamageManager::GetCarNodeIndexFromPanel(
            static_cast<ePanels>(panel));
        if (!IsComponentDamageable(this, node))
            continue;
        Damage.SetPanelStatus(panel, 1);
        SetComponentVisibility(m_aCarNodes[node], 2);
    }
}

// 0x673990
void CAutomobile::SetTotalDamage(bool randomness) {
    for (int32 i = 0; i < 6; ++i) {
        int32 node = CDamageManager::GetCarNodeIndexFromDoor(
            static_cast<eDoors>(i));
        RwFrame* frame = m_aCarNodes[node];
        if (!frame)
            continue;
        if (!randomness || RandomInRange(3.0f)) {
            if (Damage.GetDoorStatus(static_cast<eDoors>(i)) == 0 &&
                IsComponentDamageable(this, node)) {
                Damage.SetDoorStatus(static_cast<eDoors>(i), 2);
                SetComponentVisibility(frame, 2);
            }
        } else {
            Damage.SetDoorStatus(static_cast<eDoors>(i), 4);
            SetComponentVisibility(frame, 0);
        }
    }
    for (int32 i = 0; i < 7; ++i) {
        if (i == REAR_LEFT_PANEL || i == REAR_RIGHT_PANEL)
            continue;
        int32 node = CDamageManager::GetCarNodeIndexFromPanel(
            static_cast<ePanels>(i));
        RwFrame* frame = m_aCarNodes[node];
        if (!frame)
            continue;
        if (!randomness || RandomInRange(3.0f)) {
            if (Damage.GetPanelStatus(i) == 0 &&
                IsComponentDamageable(this, node)) {
                Damage.SetPanelStatus(i, 1);
                SetComponentVisibility(frame, 2);
            }
        } else {
            Damage.SetPanelStatus(i, 3);
            SetComponentVisibility(frame, 0);
        }
    }
}

// 0x67DF0C
void CAutomobile::Fix() {
    Damage.ResetDamageStatus();
    if (pHandling->mFlags & 0x100) { // no doors
        Damage.SetDoorStatus(FRONT_LEFT_DOOR, 4);
        Damage.SetDoorStatus(FRONT_RIGHT_DOOR, 4);
        Damage.SetDoorStatus(REAR_LEFT_DOOR, 4);
        Damage.SetDoorStatus(REAR_RIGHT_DOOR, 4);
    }
    At<uint64>(this, 0x568) &= ~0x10000ull; // bIsDamaged
    RpClumpForAllAtomics(
        reinterpret_cast<RpClump*>(m_pRwObject),
        CVehicleModelInfo::HideAllComponentsAtomicCB,
        reinterpret_cast<void*>(2));
    for (int32 i = 8; i < 25; ++i) {
        RwFrame* frame = m_aCarNodes[i];
        if (!frame)
            continue;
        CMatrix frameMatrix(&frame->modelling, false);
        frameMatrix.SetTranslate(frameMatrix.tx, frameMatrix.ty,
                                 frameMatrix.tz);
        frameMatrix.UpdateRW();
    }
    for (int32 i = 0; i < 4; ++i)
        Damage.SetWheelStatus(i, 0);
    for (auto& panel : BouncingPanels)
        panel.ResetPanel();
}

// 0x67E368: node/argument pairs TERAMATI.
void CAutomobile::SetupDamageAfterLoad() {
    if (m_aCarNodes[12])
        SetBumperDamage(FRONT_BUMPER, false);
    if (m_aCarNodes[16])
        SetDoorDamage(BONNET, false);
    if (m_aCarNodes[13])
        SetBumperDamage(REAR_BUMPER, false);
    if (m_aCarNodes[17])
        SetDoorDamage(BOOT, false);
    if (m_aCarNodes[10])
        SetDoorDamage(FRONT_LEFT_DOOR, false);
    if (m_aCarNodes[8])
        SetDoorDamage(FRONT_RIGHT_DOOR, false);
    if (m_aCarNodes[11])
        SetDoorDamage(REAR_LEFT_DOOR, false);
    if (m_aCarNodes[9])
        SetDoorDamage(REAR_RIGHT_DOOR, false);
    if (m_aCarNodes[15])
        SetPanelDamage(FRONT_LEFT_PANEL, false);
    if (m_aCarNodes[14])
        SetPanelDamage(FRONT_RIGHT_PANEL, false);
}

namespace {
void FixNodeMatrix(RwFrame* frame) {
    CMatrix frameMatrix(&frame->modelling, false);
    frameMatrix.SetTranslate(frameMatrix.tx, frameMatrix.ty,
                             frameMatrix.tz);
    frameMatrix.UpdateRW();
}
} // namespace

// 0x67E058
void CAutomobile::FixDoor(int32 node, eDoors door) {
    if (pHandling->mFlags & 0x100)
        return;
    Door[door].Open(0.0f);
    Damage.SetDoorStatus(door, 0);
    if (RwFrame* frame = m_aCarNodes[node]) {
        SetComponentVisibility(frame, 1);
        FixNodeMatrix(frame);
    }
}

// 0x67E10C
void CAutomobile::PopDoor(int32 node, eDoors door, bool spawn) {
    if (Damage.GetDoorStatus(door) == 4)
        return;
    if (spawn) {
        if (door == BOOT) {
            SpawnFlyingComponent(node, 4);
        } else if (door == BONNET) {
            CPhysical* component = SpawnFlyingComponent(node, 3);
            AudioAddEventEntity(&m_VehicleAudioEntity, 0x5D,
                                component);
        } else {
            SpawnFlyingComponent(node, 2);
        }
    }
    Damage.SetDoorStatus(door, 4);
    SetComponentVisibility(m_aCarNodes[node], 0);
}

// 0x67E1EC
void CAutomobile::FixPanel(int32 node, ePanels panel) {
    Damage.SetPanelStatus(panel, 0);
    for (auto& bouncing : BouncingPanels)
        if (bouncing.m_nComponentIndex == node)
            bouncing.ResetPanel();
    if (RwFrame* frame = m_aCarNodes[node]) {
        SetComponentVisibility(frame, 1);
        FixNodeMatrix(frame);
    }
}

// 0x67E2B0
void CAutomobile::PopPanel(int32 node, ePanels panel, bool spawn) {
    if (Damage.GetPanelStatus(panel) == 3)
        return;
    if (spawn)
        SpawnFlyingComponent(node, panel <= FRONT_RIGHT_PANEL ? 0 : 5);
    Damage.SetPanelStatus(panel, 3);
    SetComponentVisibility(m_aCarNodes[node], 0);
}

// 0x67FBA0: boot status 0 or 2.
void CAutomobile::PopBoot() {
    uint32 status = Damage.GetDoorStatus(BOOT);
    if ((status | 2) != 2)
        return;
    RwFrame* frame = m_aCarNodes[17];
    Door[BOOT].m_fAngle = Door[BOOT].m_fOpenAngle;
    CMatrix frameMatrix(&frame->modelling, false);
    CVector translation(frameMatrix.tx, frameMatrix.ty,
                        frameMatrix.tz);
    CVector rotation(0.0f, 0.0f, 0.0f);
    At<float>(&rotation, Door[BOOT].m_nAxis * 4) = Door[BOOT].m_fAngle;
    frameMatrix.SetRotate(rotation.x, rotation.y, rotation.z);
    frameMatrix.tx += translation.x;
    frameMatrix.ty += translation.y;
    frameMatrix.tz += translation.z;
    frameMatrix.UpdateRW();
}

// 0x67FD80: node indices 10/8/11/9 (TERAMATI).
void CAutomobile::CloseAllDoors() {
    if (!IsDoorMissing(FRONT_LEFT_DOOR))
        OpenDoor(nullptr, 10, FRONT_LEFT_DOOR, 0.0f, true);
    if (ModelInfo(this)->m_numDoors < 2)
        return;
    if (!IsDoorMissing(FRONT_RIGHT_DOOR))
        OpenDoor(nullptr, 8, FRONT_RIGHT_DOOR, 0.0f, true);
    if (ModelInfo(this)->m_numDoors < 3)
        return;
    if (!IsDoorMissing(REAR_LEFT_DOOR))
        OpenDoor(nullptr, 11, REAR_LEFT_DOOR, 0.0f, true);
    if (!IsDoorMissing(REAR_RIGHT_DOOR))
        OpenDoor(nullptr, 9, REAR_RIGHT_DOOR, 0.0f, true);
}

// 0x67638C: virtual IsDoorMissing/OpenDoor/IsDoorClosed
// dispatch (BLR in summary).
void CAutomobile::ProcessAutoBusDoors() {
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (m_nBusDoorTimer <= now) {
        if (m_nBusDoorStart) {
            if (!IsDoorMissing(FRONT_LEFT_DOOR) &&
                (m_nGettingInFlags & 1))
                OpenDoor(nullptr, 10, FRONT_LEFT_DOOR, 0.0f, true);
            if (!IsDoorMissing(FRONT_RIGHT_DOOR) &&
                (m_nGettingInFlags & 4))
                OpenDoor(nullptr, 8, FRONT_RIGHT_DOOR, 0.0f, true);
            m_nBusDoorTimer = 0;
            m_nBusDoorStart = 0;
        }
    } else if (m_nBusDoorTimer && now > m_nBusDoorTimer - 500) {
        if (!IsDoorMissing(FRONT_LEFT_DOOR) &&
            (m_nGettingInFlags & 1)) {
            if (IsDoorClosed(FRONT_LEFT_DOOR)) {
                m_nBusDoorStart = 0;
                OpenDoor(nullptr, 10, FRONT_LEFT_DOOR, 0.0f, true);
            } else {
                float ratio = 1.0f - static_cast<float>(
                                         now - m_nBusDoorTimer + 500) /
                                         500.0f;
                OpenDoor(nullptr, 10, FRONT_LEFT_DOOR, ratio, true);
            }
        }
        if (!IsDoorMissing(FRONT_RIGHT_DOOR) &&
            (m_nGettingInFlags & 4)) {
            if (IsDoorClosed(FRONT_RIGHT_DOOR))
                m_nBusDoorTimer = now;
            OpenDoor(nullptr, 8, FRONT_RIGHT_DOOR, 0.0f, true);
        }
    }
}

// 0x677034: hFlagsLocal bit 19 = nitro installed; tyre-temp
// rates are timestep*0.001 both ways (mobile).
void CAutomobile::NitrousControl(int8 boost) {
    CPad* pad = nullptr;
    if (At<uint8>(this, 0x5A) <= 7 && pDriver->IsPlayer())
        pad = static_cast<CPlayerPed*>(pDriver)->GetPadFromPlayer();
    if (boost >= 1) {
        m_fTyreTemp = 1.0f;
        m_nNitroBoosts = boost;
        hFlagsLocal |= 0x80000;
        StopNitroEffect();
        return;
    }
    if (boost < 0) {
        m_fTyreTemp = 1.0f;
        m_nNitroBoosts = 0;
        hFlagsLocal &= ~0x80000u;
        StopNitroEffect();
        return;
    }
    if (m_fTyreTemp == 1.0f && m_nNitroBoosts >= 1) {
        if (GetStatus() != 3) {
            if (!pad || !pad->GetNitroFired() ||
                pad->GetLookLeft(true) || pad->GetLookRight(true) ||
                pad->GetLookBehindForCar()) {
                StopNitroEffect();
                return;
            }
        }
        m_fTyreTemp = -1e-6f;
        if (m_nNitroBoosts > 100) {
            StopNitroEffect();
            return;
        }
        --m_nNitroBoosts;
        StopNitroEffect();
        return;
    }
    if (m_fTyreTemp < 0.0f) {
        m_fTyreTemp += CTimer::ms_fTimeStep * -0.001f;
        if (m_fTyreTemp < -1.0f) {
            m_fTyreTemp = 1e-6f;
            if (!m_nNitroBoosts) {
                hFlagsLocal &= ~0x80000u;
                RemoveUpgrade(15);
                m_fTyreTemp = 1.0f;
            }
        }
        float power = m_fGasPedal > 0.0f
                          ? std::fabs(m_fGasPedal) * 0.5f + 0.5f
                          : 0.5f;
        DoNitroEffect(power);
        return;
    }
    float a = 1.0f - m_fGasPedal;
    if (a < 0.25f)
        a = 0.25f;
    m_fTyreTemp += CTimer::ms_fTimeStep * 0.001f * a;
    if (m_fTyreTemp > 1.0f)
        m_fTyreTemp = 1.0f;
    DoNitroEffect(0.5f - m_fTyreTemp * 0.5f);
}

// 0x676D28
void CAutomobile::TowTruckControl() {
    if (GetStatus() != 0)
        return;
    if (!pDriver || !pDriver->IsPlayer())
        return;
    CPad* pad = static_cast<CPlayerPed*>(pDriver)->GetPadFromPlayer();
    if (!pad)
        return;
    int16 upDown = pad->GetCarGunUpDown(false, this, 0.0f, false);
    if (std::abs(upDown) > 10) {
        float speed = upDown > 0 ? 2.0f : 6.0f;
        int32 step = static_cast<int32>(
            static_cast<float>(upDown) * speed *
            CTimer::ms_fTimeStep);
        if (upDown > 0) {
            int32 limit = m_pVehicleBeingTowed
                              ? TOWTRUCK_HOIST_UP_LIMIT
                              : 0;
            int32 angle = m_nSuspensionHydraulics - step;
            m_nSuspensionHydraulics = static_cast<uint16>(
                angle > limit ? angle : limit);
        } else if (m_nSuspensionHydraulics <
                   TOWTRUCK_HOIST_DOWN_LIMIT) {
            int32 angle = m_nSuspensionHydraulics - step;
            m_nSuspensionHydraulics = static_cast<uint16>(
                angle < TOWTRUCK_HOIST_DOWN_LIMIT
                    ? angle
                    : TOWTRUCK_HOIST_DOWN_LIMIT);
        }
    }
    if (m_nSuspensionHydraulics != TOWTRUCK_HOIST_DOWN_LIMIT ||
        m_pVehicleBeingTowed)
        return;
    CVector towBarPos;
    if (!GetTowBarPos(towBarPos, false, this))
        return;
    CEntity* entities[16];
    int16 numEntities = 0;
    CWorld::FindObjectsInRange(towBarPos, 10.0f, true, &numEntities,
                               16, entities, false, true, false,
                               false, false);
    for (int32 i = 0; i < numEntities; ++i) {
        CVehicle* vehicle = reinterpret_cast<CVehicle*>(entities[i]);
        if (vehicle == this)
            continue;
        CVector hitchPos;
        if (!vehicle->GetTowHitchPos(hitchPos, true, this))
            continue;
        if (At<uint32>(vehicle, 0x568) & 0x100000)
            continue; // locked (INFERENSI bit)
        float dx = hitchPos.x - towBarPos.x;
        float dy = hitchPos.y - towBarPos.y;
        if (std::fabs(hitchPos.z - towBarPos.z) < 1.0f &&
            dx * dx + dy * dy < 0.25f) {
            vehicle->SetTowLink(this, false);
            m_nSuspensionHydraulics -= 100;
            break;
        }
    }
}

// 0x67F2A8: model cases TERAMATI (524/525/403/591/485/537/
// 606/607/608/610/611/612...); misc node 20.
bool CAutomobile::GetTowBarPos(CVector& pos, bool ignoreModelType,
                               CVehicle* attachTo) {
    if (m_nModelIndex == 531 || m_nModelIndex == 525) {
        float baseY = -1.05f;
        if (m_nModelIndex == 525) {
            if (attachTo && attachTo->m_vehicleType == 11 &&
                attachTo->m_nModelIndex != 610)
                return false;
            baseY = -0.6f;
        } else if (attachTo && attachTo->m_vehicleType == 11) {
            return false;
        }
        pos.x = 0.0f;
        pos.y = baseY +
                ModelInfo(this)->GetColModel().m_boxBound.m_vecMin.y;
        pos.z = ((1.0f - static_cast<float>(m_nSuspensionHydraulics) /
                             static_cast<float>(
                                 TOWTRUCK_HOIST_DOWN_LIMIT)) *
                     0.5f +
                 0.5f) -
                m_fHeightAboveRoad;
        pos = GetMatrix() * pos;
        return true;
    }
    if (m_aCarNodes[20]) {
        bool useNode = false;
        switch (m_nModelIndex) {
        case 514: case 515: case 403: case 591:
            useNode = true;
            break;
        case 485:
            useNode = attachTo && attachTo->m_nModelIndex == 607;
            break;
        case 537: case 606: case 607: case 608:
            useNode = attachTo &&
                      (attachTo->m_nModelIndex == 606 ||
                       attachTo->m_nModelIndex == 607 ||
                       attachTo->m_nModelIndex == 608);
            break;
        default:
            break;
        }
        if (useNode) {
            RwMatrixTag* ltm = RwFrameGetLTM(m_aCarNodes[20]);
            pos = CVector(At<float>(ltm, 0x30), At<float>(ltm, 0x34),
                          At<float>(ltm, 0x38));
            return true;
        }
    }
    return GetTowHitchPos(pos, ignoreModelType, attachTo);
}

extern void PhysicalRemoveFromMovingList(void* physical)
    asm("_ZN9CPhysical20RemoveFromMovingListEv");
extern void PhysicalAddToMovingList(void* physical)
    asm("_ZN9CPhysical15AddToMovingListEv");

// 0x67F474
bool CAutomobile::SetTowLink(CVehicle* tractor,
                             bool placeOnRoadProperly) {
    if (!tractor || m_pTowingVehicle)
        return false;
    switch (GetStatus()) {
    case 3: case 5: case 4:
        break;
    case 2:
        return false;
    default:
        CCarCtrl::SwitchVehicleToRealPhysics(this);
        break;
    }
    SetStatus(5);
    m_pTowingVehicle = tractor;
    tractor->RegisterReference(
        reinterpret_cast<CEntity**>(&m_pTowingVehicle));
    m_pTowingVehicle->m_pVehicleBeingTowed = this;
    RegisterReference(reinterpret_cast<CEntity**>(
        &m_pTowingVehicle->m_pVehicleBeingTowed));
    PhysicalRemoveFromMovingList(this);
    PhysicalAddToMovingList(this);
    PhysicalRemoveFromMovingList(tractor);
    PhysicalAddToMovingList(tractor);
    if (!placeOnRoadProperly) {
        UpdateTrailerLink(true, false);
        return true;
    }
    if (tractor->m_nModelIndex == 531 ||
        tractor->m_nModelIndex == 525)
        reinterpret_cast<CAutomobile*>(tractor)
            ->m_nSuspensionHydraulics = TOWTRUCK_HOIST_UP_LIMIT;
    // SetHeading(tractor heading) via matrix rotate Z.
    const CMatrix& tractorMat = tractor->GetMatrix();
    GetMatrix().SetRotateZOnly(
        std::atan2(-tractorMat.xy, tractorMat.yy));
    CVector towHitchPos, towBarPos;
    if (GetTowHitchPos(towHitchPos, true, this) &&
        tractor->GetTowBarPos(towBarPos, true, this)) {
        CVector pos = GetPosition();
        CVector newPos(towBarPos.x - (towHitchPos.x - pos.x),
                       towBarPos.y - (towHitchPos.y - pos.y),
                       towBarPos.z - (towHitchPos.z - pos.z));
        if (m_pMat) {
            m_pMat->tx = newPos.x;
            m_pMat->ty = newPos.y;
            m_pMat->tz = newPos.z;
        } else {
            m_transform.m_translate = newPos;
        }
        PlaceOnRoadProperly();
        return true;
    }
    return false;
}

// 0x67DD98: component ids 13/14/15/16 map via table
// 0x03010200 (TERAMATI); stat 0x81, audio 0x5A.
bool CAutomobile::BurstTyre(uint8 component, bool physicalEffect) {
    if (m_nModelIndex == 432)
        return false;
    if (At<uint32>(this, 0x64) & 0x20000000)
        return false; // tyres don't burst (INFERENSI bit)
    if (At<uint8>(this, 0x67) & 0x20)
        return false; // scorched (INFERENSI bit)
    int32 wheel = component;
    if (component >= 13 && component <= 16)
        wheel = (0x03010200 >> ((component - 13) * 8)) & 0xFF;
    if (Damage.GetWheelStatus(wheel))
        return false;
    Damage.SetWheelStatus(wheel, 1);
    CStats::IncrementStat(0x81, 1.0f);
    AudioAddEvent(&m_VehicleAudioEntity, 0x5A, 0.0f);
    if (GetStatus() == 2)
        CCarCtrl::SwitchVehicleToRealPhysics(this);
    if (physicalEffect) {
        const CMatrix& mat = GetMatrix();
        float force = (static_cast<float>(std::rand()) *
                           4.6566129e-10f * 0.06f -
                       0.03f) *
                      fBurstForceMult;
        ApplyMoveForce(CVector(mat.xx * force * m_fMass,
                               mat.yx * force * m_fMass,
                               mat.zx * force * m_fMass));
        force = (static_cast<float>(std::rand()) * 4.6566129e-10f *
                     0.06f -
                 0.03f) *
                fBurstForceMult;
        ApplyTurnForce(CVector(mat.xx * force * m_fTurnMass,
                               mat.yx * force * m_fTurnMass,
                               mat.zx * force * m_fTurnMass),
                       CVector(mat.xy, mat.yy, mat.zy));
        m_nNoOfStaticFrames = 0; // orig +0xE8
    }
    return true;
}

// 0x67DB78: wheel nodes 5/7/2/4 (+6/3 middle), surface 0x43,
// pieces 0xD/0xF/0xE/0x10, lighting 0xFF.
bool CAutomobile::SetUpWheelColModel(CColModel* wheelCol) {
    // Orig gate mask 0x67DBB4: model-531 in {8,40,48,49}
    // (batch52 TERAMATI; rev had 525/532/571, so the
    // fixture gate model 525 returned false vs orig true).
    if (m_nModelIndex == 539 || m_nModelIndex == 571 ||
        m_nModelIndex == 579 || m_nModelIndex == 580)
        return false;
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    CColModel& colModel = GetColModel();
    wheelCol->m_boxBound = colModel.m_boxBound;
    wheelCol->m_sphereBound = colModel.m_sphereBound;
    CCollisionData* colData = wheelCol->m_pColData;
    struct WheelDef { int32 node; bool rear; uint8 piece; };
    static const WheelDef wheels[4] = {
        {5, false, 0xD}, {7, true, 0xF}, {2, false, 0xE},
        {4, true, 0x10}};
    CMatrix matrix;
    for (int32 i = 0; i < 4; ++i) {
        matrix.Attach(&m_aCarNodes[wheels[i].node]->modelling, false);
        float scale = wheels[i].rear ? modelInfo->m_wheelScaleRear
                                     : modelInfo->m_wheelScale;
        colData->m_pSphereArray[i].Set(
            scale * 0.5f,
            CVector(matrix.tx, matrix.ty, matrix.tz), 0x43,
            wheels[i].piece, 0xFF);
    }
    if (m_aCarNodes[6] && m_aCarNodes[3]) {
        matrix.Attach(&m_aCarNodes[6]->modelling, false);
        colData->m_pSphereArray[4].Set(
            modelInfo->m_wheelScaleRear * 0.5f,
            CVector(matrix.tx, matrix.ty, matrix.tz), 0x43, 0xF,
            0xFF);
        matrix.Attach(&m_aCarNodes[3]->modelling, false);
        colData->m_pSphereArray[5].Set(
            modelInfo->m_wheelScaleRear * 0.5f,
            CVector(matrix.tx, matrix.ty, matrix.tz), 0x43, 0x10,
            0xFF);
        colData->m_nNoOfSpheres = 6;
    } else {
        colData->m_nNoOfSpheres = 4;
    }
    return true;
}

// 0x67EEFC: colliding entities inline at this+0xF0, count
// byte at 0xE9 (TERAMATI).
void CAutomobile::BlowUpCarsInPath() {
    float speed = std::sqrt(m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                            m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                            m_vecMoveSpeed.z * m_vecMoveSpeed.z);
    if (speed <= 0.1f)
        return;
    if (!m_nAutomobileFlags.bTankExplodesCars)
        return;
    int32 count = At<uint8>(this, 0xE9);
    for (int32 i = 0; i < count; ++i) {
        CEntity* entity = At<CEntity*>(this, 0xF0 + i * 8);
        if (!entity || entity->GetType() != 2)
            continue;
        CVehicle* vehicle = reinterpret_cast<CVehicle*>(entity);
        if (vehicle->m_nModelIndex == 432)
            continue;
        if (At<uint8>(vehicle, 0x67) & 0x20)
            continue;
        if (this == FindPlayerVehicle(-1, false))
            CCrime::ReportCrime(static_cast<eCrimeType>(0x11),
                                vehicle, FindPlayerPed(-1));
        vehicle->BlowUpCar(this, false);
        count = At<uint8>(this, 0xE9);
    }
}

namespace {
extern float DumperColAngleMult
    asm("_ZN13CMonsterTruck20DUMPER_COL_ANGLEMULTE");
extern float AndromColAngleMult
    asm("_ZN6CPlane21ANDROM_COL_ANGLE_MULTE");
extern char ThePathsRaw[] asm("ThePaths");
} // namespace

// 0x670A1C: models 406/486/443/592/530, nodes 22/20/24.
float CAutomobile::GetMovingCollisionOffset() {
    if (!m_nSuspensionHydraulics)
        return 0.0f;
    switch (m_nModelIndex) {
    case 406:
        return m_aCarNodes[22]
                   ? m_nSuspensionHydraulics * DumperColAngleMult
                   : 0.0f;
    case 486:
        return m_nSuspensionHydraulics * -0.0001f;
    case 443:
        return m_aCarNodes[20] ? m_nSuspensionHydraulics * 0.0002f
                               : 0.0f;
    case 592:
        return m_aCarNodes[24]
                   ? m_nSuspensionHydraulics * AndromColAngleMult
                   : 0.0f;
    case 530:
        return m_nSuspensionHydraulics * 0.0006f;
    default:
        return 0.0f;
    }
}

// 0x6707F4
CVector CAutomobile::AddMovingCollisionSpeed(CVector& point) {
    if (GetStatus() != 0 && GetStatus() != 9) {
        if (VehicleCreatedBy != 2 ||
            (!m_nSuspensionHydraulics &&
             !m_nOldSuspensionHydraulics))
            return CVector(0.0f, 0.0f, 0.0f);
    }
    int32 angleDiff = static_cast<int32>(m_nSuspensionHydraulics) -
                      static_cast<int32>(m_nOldSuspensionHydraulics);
    if (angleDiff > 100 || angleDiff < -100)
        return CVector(0.0f, 0.0f, 0.0f);
    float colAngleMult = 0.0f;
    CVector colPivot(0.0f, 0.0f, 0.0f);
    RwFrame* node = nullptr;
    switch (m_nModelIndex) {
    case 406:
        node = m_aCarNodes[22];
        colAngleMult = DumperColAngleMult;
        break;
    case 486:
        colAngleMult = -0.0001f;
        colPivot = PACKER_COL_PIVOT;
        break;
    case 443:
        node = m_aCarNodes[20];
        if (node)
            colAngleMult = 0.0002f;
        break;
    case 592:
        node = m_aCarNodes[24];
        if (node)
            colAngleMult = AndromColAngleMult;
        break;
    case 530: {
        float rot = static_cast<float>(angleDiff) /
                    CTimer::ms_fTimeStep * 0.0006f * 2.0f;
        const CMatrix& mat = GetMatrix();
        return CVector(mat.xz * rot, mat.yz * rot, mat.zz * rot);
    }
    default:
        break;
    }
    if (colAngleMult == 0.0f)
        return CVector(0.0f, 0.0f, 0.0f);
    if (node) {
        RwMatrixTag* modelling = &node->modelling;
        colPivot = CVector(At<float>(modelling, 0x30),
                           At<float>(modelling, 0x34),
                           At<float>(modelling, 0x38));
    }
    CVector rotation(static_cast<float>(angleDiff) /
                         CTimer::ms_fTimeStep * colAngleMult,
                     0.0f, 0.0f);
    CVector pos = Multiply3x3(GetMatrix(), rotation);
    CVector pivotPos = Multiply3x3(GetMatrix(), colPivot);
    CVector distance(point.x - pivotPos.x, point.y - pivotPos.y,
                     point.z - pivotPos.z);
    return CrossProduct(pos, distance);
}

// 0x3DF6C4: raw CPathFind layout (TERAMATI offsets): node
// arrays at ThePaths+0x1008+area*8, links +0x1248, etc.
bool CAutomobile::HasCarStoppedBecauseOfLight() const {
    if (GetStatus() != 1)
        return false;
    auto checkLink = [this](uint32 fromNode, uint16 toArea,
                            uint16 toNode) {
        char* paths = ThePathsRaw;
        void* areaPtr = At<void*>(paths, 0x1008 + (fromNode & 0xFFFF) * 8);
        if (!areaPtr)
            return false;
        char* node = static_cast<char*>(areaPtr) +
                     (fromNode >> 16) * 0x28;
        int32 numLinks = At<uint16>(node, 0x20) & 0xF;
        int16 linkIndex = At<int16>(node, 0x18);
        uint16* links = At<uint16*>(
            paths, 0x1488 + (fromNode & 0xFFFF) * 8);
        uint16* linkAreas = At<uint16*>(
            paths, 0x1B48 + (fromNode & 0xFFFF) * 8);
        for (int32 i = 0; i < numLinks; ++i) {
            if (links[(linkIndex + i) * 2] != toArea ||
                links[(linkIndex + i) * 2 + 1] != toNode)
                continue;
            uint16 target = linkAreas[linkIndex + i];
            void* targetArea =
                At<void*>(paths, 0x1008 + (target >> 10) * 8);
            if (!targetArea)
                continue;
            char* targetNode =
                static_cast<char*>(
                    At<void*>(paths, 0x1248 + (target >> 10) * 8)) +
                (target & 0x3FF) * 0xE;
            if (At<uint8>(targetNode, 0xC) & 3)
                return true;
        }
        return false;
    };
    uint32 oldNode = At<uint32>(&AutoPilot, 0x00);
    uint32 newNode = At<uint32>(&AutoPilot, 0x04);
    (void)newNode; // dummy nol-codegen
    if (!At<void*>(ThePathsRaw, 0x1008 + (oldNode & 0xFFFF) * 8))
        return false;
    if (!At<void*>(ThePathsRaw,
                   0x1008 + At<uint16>(&AutoPilot, 0x04) * 8))
        return false;
    if (checkLink(oldNode, At<uint16>(&AutoPilot, 0x04),
                  At<uint16>(&AutoPilot, 0x06)))
        return true;
    uint32 veryOldNode = At<uint32>(&AutoPilot, 0x08);
    if (static_cast<int16>(veryOldNode) == -1)
        return false;
    if (!At<void*>(ThePathsRaw, 0x1008 + (veryOldNode & 0xFFFF) * 8))
        return false;
    return checkLink(veryOldNode, At<uint16>(&AutoPilot, 0x00),
                     At<uint16>(&AutoPilot, 0x02));
}

// 0x670F14
void CAutomobile::dmgDrawCarCollidingParticles(
    const CVector& position, float force, eWeaponType weapon) {
    if (!GetIsOnScreen())
        return;
    if (weapon != 0 && weapon != 14) { // unarmed / flowers
        CVector dir = m_vecMoveSpeed;
        float speedMag = dir.NormaliseAndMag();
        CVector pos = position;
        g_fx.AddSparks(pos, dir, speedMag * -10.0f,
                       (static_cast<int32>(force) / 10 + 4) % 64,
                       m_vecMoveSpeed, 1, 0.3f, 1.0f);
    }
    CVector myPos = GetPosition();
    CVector fxPos(myPos.x + (position.x - myPos.x) * 0.7f,
                  myPos.y + (position.y - myPos.y) * 0.7f,
                  myPos.z + (position.z - myPos.z) * 0.7f);
    float speed = std::sqrt(m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                            m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                            m_vecMoveSpeed.z * m_vecMoveSpeed.z);
    uint32 numSmokes = static_cast<uint32>(
        speed * CTimer::ms_fTimeStep * 4.0f);
    if (numSmokes < 1)
        numSmokes = 1;
    for (uint32 i = 0; i < numSmokes; ++i) {
        // Orig 0x671008/0x6710BC (batch59 disasm): mult
        // tail 0.1 (not 1.0), smoke system at g_fx+0x40
        // (not +0x10), AddParticle(-1, 1.2, force, 0).
        FxPrtMult_c mult(0.4f, 0.4f, 0.4f, 0.6f, 0.4f, 1.0f, 0.1f);
        CVector vel(0.0f, 0.0f, 0.0f);
        At<FxSystem_c*>(&g_fx, 0x40)
            ->AddParticle(reinterpret_cast<RwV3d*>(&fxPos),
                          reinterpret_cast<RwV3d*>(&vel), 0.0f,
                          &mult, -1.0f, 1.2f, force, 0);
    }
    // Orig 0x67110C: debris only above 0.0625 (rev had
    // the gate inverted); brightness is
    // m_lightingFromCollision +0x188 (not +0x60).
    if (speed * speed > 0.0625f) {
        RwRGBA colour =
            CVehicleModelInfo::ms_vehicleColourTable[m_colour1];
        float brightness = At<float>(this, 0x188);
        colour.red = static_cast<uint8>(colour.red * brightness);
        colour.green = static_cast<uint8>(colour.green * brightness);
        colour.blue = static_cast<uint8>(colour.blue * brightness);
        g_fx.AddDebris(fxPos, colour, 0.06f,
                       static_cast<int32>(force) / 100 + 1);
    }
}

// 0x67EFE8
void CAutomobile::DoNitroEffect(float power) {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    CVector exhaust = At<CVector>(modelInfo, 0x5C0);
    bool submerged[2] = {false, false};
    CVector exhausts[2] = {exhaust, exhaust};
    exhausts[1].x = -exhaust.x;
    for (int32 i = 0; i < 2; ++i) {
        if (i == 1 && !GetHasDualExhausts())
            break;
        if (At<uint32>(this, 0x64) & 0x400000) { // touching water
            CVector point = GetMatrix() * exhausts[i];
            float level = 0.0f;
            if (CWaterLevel::GetWaterLevel(point.x, point.y, point.z,
                                           &level, true, nullptr) &&
                level >= point.z)
                submerged[i] = true;
        }
    }
    RwMatrixTag* modelling =
        m_pMat ? m_pMat->m_pRwMat : nullptr;
    FxSystem_c** systems[2] = {&m_pFxSysNitro1, &m_pFxSysNitro2};
    for (int32 i = 0; i < 2; ++i) {
        if (i == 1 && !GetHasDualExhausts())
            break;
        FxSystem_c* system = *systems[i];
        if (system) {
            system->SetConstTime(1, std::fabs(power));
            int32 status = system->GetPlayStatus();
            if (status == 1 && submerged[i])
                system->Stop();
            else if (status == 0 && !submerged[i])
                system->Play();
        } else if (!submerged[0] && modelling) {
            char name[] = "nitro";
            system = g_fxMan.CreateFxSystem(
                name, reinterpret_cast<RwV3d*>(&exhausts[i]),
                modelling, 1);
            *systems[i] = system;
            if (system) {
                system->SetLocalParticles(1);
                system->Play();
            }
        }
    }
}

// 0x67F698
void CAutomobile::PlaceOnRoadProperly() {
    CColModel& colModel = GetColModel();
    float startY = colModel.m_pColData->m_pLineArray[0].m_vecStart.y;
    float endY = -colModel.m_pColData->m_pLineArray[3].m_vecStart.y;
    CVector pos = GetPosition();
    const CMatrix& mat = GetMatrix();
    CVector forward(mat.xy, mat.yy, mat.zy);
    CVector rearCheck(pos.x - forward.x * endY,
                      pos.y - forward.y * endY, pos.z);
    CVector frontCheck(pos.x + forward.x * startY,
                       pos.y + forward.y * startY, pos.z);
    auto probe = [this](CVector& check, float& lightingSlot) {
        CColPoint colPoint;
        CEntity* colEntity = nullptr;
        bool found = false;
        float colZ = 0.0f;
        if (CWorld::ProcessVerticalLine(
                check, check.z + 5.0f, colPoint, colEntity, true,
                false, false, false, false, false, nullptr)) {
            At<uint8>(this, 0x4C) = At<uint8>(colEntity, 0x4C);
            colZ = colPoint.m_vecPosition.z;
            At<CEntity*>(this, 0x5F0) = colEntity;
            found = true;
        }
        if (CWorld::ProcessVerticalLine(
                check, check.z - 5.0f, colPoint, colEntity, true,
                false, false, false, false, false, nullptr)) {
            if (!found || std::fabs(check.z - colPoint.m_vecPosition.z) <
                              std::fabs(check.z - colZ)) {
                At<uint8>(this, 0x4C) = At<uint8>(colEntity, 0x4C);
                colZ = colPoint.m_vecPosition.z;
                At<CEntity*>(this, 0x5F0) = colEntity;
                lightingSlot = colPoint.m_dataB.m_lighting;
                check.z = colZ;
                return;
            }
        }
        if (found) {
            lightingSlot = colPoint.m_dataB.m_lighting;
            check.z = colZ;
        }
    };
    probe(frontCheck, At<float>(&StoredCollPolys[0], 0x28));
    probe(rearCheck, At<float>(&StoredCollPolys[1], 0x28));
    frontCheck.z += GetHeightAboveRoad(); // virtual
    rearCheck.z += m_fRearHeightAboveRoad;
    float length = endY + startY;
    CMatrix& matrix = GetMatrix();
    matrix.xx = (frontCheck.y - rearCheck.y) / length;
    matrix.yx = -((frontCheck.x - rearCheck.x) / length);
    matrix.zx = 0.0f;
    CVector newForward(frontCheck.x - rearCheck.x,
                       frontCheck.y - rearCheck.y,
                       frontCheck.z - rearCheck.z);
    newForward.Normalise();
    matrix.xy = newForward.x;
    matrix.yy = newForward.y;
    matrix.zy = newForward.z;
    CVector right(matrix.xx, matrix.yx, matrix.zx);
    CVector up = CrossProduct(right, newForward);
    matrix.xz = up.x;
    matrix.yz = up.y;
    matrix.zz = up.z;
    CVector newPos((frontCheck.x * endY + rearCheck.x * startY) /
                       length,
                   (frontCheck.y * endY + rearCheck.y * startY) /
                       length,
                   (frontCheck.z * endY + rearCheck.z * startY) /
                       length);
    matrix.tx = newPos.x;
    matrix.ty = newPos.y;
    matrix.tz = newPos.z;
    if (m_vehicleType == 4) // plane
        At<float>(this, 0xBE0) =
            CGeneral::GetATanOfXY(newForward.x, newForward.y);
}

// 0x67E578: CPtrList node layout head/next/entity/scanCode
// offsets INFERENSI from the walk.
bool CAutomobile::RcbanditCheck1CarWheels(CPtrList& list) const {
    CColModel& colModel = ModelInfo(this)->GetColModel();
    struct Node {
        Node* next;
        Node* prev;
        CEntity* entity;
    };
    for (Node* node = reinterpret_cast<Node*>(list.m_pHead); node;
         node = node->next) {
        CVehicle* vehicle =
            reinterpret_cast<CVehicle*>(node->entity);
        if (vehicle == this || vehicle->GetType() != 2 ||
            vehicle->m_nModelIndex == 441)
            continue;
        if (At<uint16>(vehicle, 0x5E) == CWorld::ms_nCurrentScanCode)
            continue;
        At<uint16>(vehicle, 0x5E) = CWorld::ms_nCurrentScanCode;
        CVector myPos = GetPosition();
        CVector otherPos = vehicle->GetPosition();
        if (std::fabs(myPos.x - otherPos.x) >= 10.0f ||
            std::fabs(myPos.y - otherPos.y) >= 10.0f)
            continue;
        CAutomobile* other = reinterpret_cast<CAutomobile*>(vehicle);
        CVehicleModelInfo* otherInfo = ModelInfo(vehicle);
        for (int32 i = 0; i < 4; ++i) {
            if (other->m_aRatioHistory[i] >= 1.0f &&
                other->GetStatus() != 2)
                continue;
            CVector wheelPos;
            otherInfo->GetWheelPosn(i, wheelPos, false);
            CMatrix inverted;
            Invert(const_cast<CAutomobile*>(this)->GetMatrix(), inverted);
            CColSphere sphere;
            sphere.m_vecCentre =
                inverted * (vehicle->GetMatrix() * wheelPos);
            sphere.m_fRadius = otherInfo->m_wheelScale * 0.25f;
            if (CCollision::TestSphereBox(sphere,
                                          colModel.m_boxBound))
                return true;
        }
    }
    return false;
}

extern void CameraCamShake(void* camera, float a, float b, float c, float d)
    asm("_ZN7CCamera8CamShakeEffff");
extern void SetClumpForAllAtomicsFlag(RpClump* clump, int32 flag)
    asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");

namespace {
extern uint8 UseNewsHeli
    asm("_ZN7CWanted30bUseNewsHeliInAdditionToPoliceE");

// Shared BlowUpCar / BlowUpCarCutSceneNoExtras body
// (0x67D3AC / 0x67D804).
void BlowUpCarImpl(CAutomobile* car, CEntity* damager,
                   bool dontShakeCam, bool dontSpawnStuff,
                   bool noExplosion, bool hideExplosionFx,
                   bool forCutScene, bool makeSound) {
    // Batch50 TERAMATI orig 0x67D3D8: tbz bit 5 at
    // +0x56A (bCanBeDamaged, Vehicle.h flags byte 2);
    // the old &1 gate never matched the seeded/real bit.
    if (!(At<uint8>(car, 0x56A) & 0x20)) // can be damaged
        return;
    if (forCutScene) {
        if (car->m_vehicleType == 4 && car->GetStatus() != 0) {
            int32 mission = car->AutoPilot.Mission;
            if (mission >= 22 && mission <= 28) {
                car->AutoPilot.Mission = 29; // crash and burn
                return;
            }
        }
    } else if (damager == FindPlayerPed(-1) ||
               damager == FindPlayerVehicle(-1, false)) {
        uint8* playerInfo =
            CWorld::Players + CWorld::PlayerInFocus * 0x1D8;
        At<int32>(playerInfo, 0x17C) += 20;
        At<float>(playerInfo, 0x184) += 10.0f;
        CStats::IncrementStat(
            0x7D, 4000.0f + static_cast<float>(std::rand()) *
                                4.6566129e-10f * 5999.0f);
    }
    if (car->m_nModelIndex == 488)
        UseNewsHeli = 0;
    if (!noExplosion)
        car->m_vecMoveSpeed.z += 0.13f;
    car->SetStatus(5);
    At<uint32>(car, 0x64) |= 0x20000000; // scorched
    car->m_nTimeOfDeath = CTimer::m_snTimeInMilliseconds;
    SetClumpForAllAtomicsFlag(
        reinterpret_cast<RpClump*>(car->m_pRwObject), 0x4000);
    car->Damage.FuckCarCompletely(false);
    bool isRc = forCutScene ? car->m_nModelIndex == 441
                            : (car->m_nModelIndex == 441 ||
                               car->m_nModelIndex == 564);
    if (!isRc) {
        car->SetBumperDamage(FRONT_BUMPER, dontSpawnStuff);
        car->SetBumperDamage(REAR_BUMPER, dontSpawnStuff);
        for (int32 door = 0; door < 6; ++door)
            car->SetDoorDamage(static_cast<eDoors>(door),
                               dontSpawnStuff);
        if (!dontSpawnStuff)
            car->SpawnFlyingComponent(5, 1);
        if (!noExplosion) {
            void* atomic = nullptr;
            RwFrameForAllObjects(car->m_aCarNodes[5],
                                 GetCurrentAtomicObjectCB, &atomic);
            if (atomic)
                At<uint8>(atomic, 0x2) = 0;
        }
    }
    At<uint8>(car, 0x61A) &= 0xF8; // bomb on board
    car->m_nHealth = 0.0f;
    car->DelayedExplosion = 0;
    if (!dontShakeCam) {
        CVector pos = car->GetPosition();
        CameraCamShake(&TheCamera, 0.4f, pos.x, pos.y, pos.z);
    }
    car->KillPedsInVehicle();
    if (!forCutScene)
        car->KillPedsGettingInVehicle();
    At<uint64>(car, 0x568) &= ~0xA0ull; // lights/engine/siren
    At<uint8>(car, 0x61A) &= 0xE7;      // override lights
    car->m_nAutomobileFlags.bTaxiLight = false;
    if (At<uint64>(car, 0x568) & 0x100000000ull) {
        At<uint64>(car, 0x568) &= ~0x100000000ull;
        --CCarCtrl::NumAmbulancesOnDuty;
    }
    if (At<uint64>(car, 0x568) & 0x200000000ull) {
        At<uint64>(car, 0x568) &= ~0x200000000ull;
        --CCarCtrl::NumFireTrucksOnDuty;
    }
    car->ChangeLawEnforcerState(0);
    if (!noExplosion) {
        CDarkel::RegisterCarBlownUpByPlayer(car, 0);
        gFireManager.StartFire(car, damager, 0.8f, 1, 7000, 0);
        if (forCutScene) {
            CExplosion::AddExplosion(
                car, damager, static_cast<eExplosionType>(1),
                car->GetPosition(), 0, makeSound, -1.0f,
                hideExplosionFx);
        } else {
            float maxOffset =
                (car->m_vehicleType == 0 || car->m_vehicleType == 2)
                    ? 0.75f
                    : 0.1f;
            auto randomOffset = [maxOffset]() {
                return static_cast<float>(std::rand()) *
                           4.6566129e-10f * 2.0f * maxOffset -
                       maxOffset;
            };
            CVector boxMax =
                car->GetColModel().m_boxBound.m_vecMax;
            CVector offset(randomOffset() * boxMax.x,
                           randomOffset() * boxMax.y,
                           (maxOffset + 0.5f) * boxMax.z);
            const CMatrix& mat = car->GetMatrix();
            CVector pos = car->GetPosition();
            CVector explPos(
                pos.x + mat.xx * offset.x + mat.xy * offset.y,
                pos.y + mat.yx * offset.x + mat.yy * offset.y,
                pos.z + mat.zx * offset.x + mat.zy * offset.y -
                    offset.z);
            CExplosion::AddExplosion(
                car, damager,
                static_cast<eExplosionType>(isRc ? 5 : 4), explPos,
                0, makeSound, -1.0f, hideExplosionFx);
        }
    }
}
} // namespace

// 0x67D3AC
void CAutomobile::BlowUpCar(CEntity* damager, uint8 hideExplosionFx) {
    BlowUpCarImpl(this, damager, false, false, false,
                  hideExplosionFx, false, true);
}

// 0x67D804
void CAutomobile::BlowUpCarCutSceneNoExtras(bool dontShakeCam,
                                            bool dontSpawnStuff,
                                            bool noExplosion,
                                            bool makeSound) {
    BlowUpCarImpl(this, nullptr, dontShakeCam, dontSpawnStuff,
                  noExplosion, false, true, makeSound);
}

extern void EventVehicleOnFireCtor(void* event, CVehicle* vehicle)
    asm("_ZN19CEventVehicleOnFireC1EP8CVehicle");
extern void EventVehicleOnFireDtor(void* event)
    asm("_ZN19CEventVehicleOnFireD1Ev");
extern void EventDangerCtor(void* event, CEntity* entity, float radius)
    asm("_ZN12CEventDangerC1EP7CEntityf");
extern void EventDangerDtor(void* event) asm("_ZN12CEventDangerD1Ev");

namespace {
struct EventVehicleOnFire {
    alignas(8) uint8 m_pad[0x20];
};
struct EventDanger {
    alignas(8) uint8 m_pad[0x28];
};
} // namespace

// 0x6711C0
void CAutomobile::ProcessCarOnFireAndExplode(
    uint8 explodeImmediately) {
    auto decreaseHealth = [this]() {
        if (Damage.GetEngineStatus() > 225 && m_nHealth > 250.0f)
            m_nHealth -= 2.0f;
        ProcessDelayedExplosion();
    };
    auto setFxVelocity = [this, &decreaseHealth]() {
        if (m_fxSysEngFire) {
            CVector vel(m_vecMoveSpeed.x * 50.0f,
                        m_vecMoveSpeed.y * 50.0f,
                        m_vecMoveSpeed.z * 50.0f);
            m_fxSysEngFire->SetVelAdd(
                reinterpret_cast<RwV3d*>(&vel));
        }
        decreaseHealth();
    };
    auto createFx = [this](bool carFire) {
        if (m_pMat && m_pMat->m_pRwMat) {
            char nameCar[] = "fire_car";
            char nameLarge[] = "fire_large";
            CVector dummy = At<CVector>(ModelInfo(this), 0x5B4);
            m_fxSysEngFire = g_fxMan.CreateFxSystem(
                carFire ? nameCar : nameLarge,
                reinterpret_cast<RwV3d*>(&dummy), m_pMat->m_pRwMat,
                1);
        }
        if (m_fxSysEngFire) {
            m_fxSysEngFire->Play();
            EventVehicleOnFire event;
            EventVehicleOnFireCtor(&event, this);
            GetEventGlobalGroup()->Add(
                *reinterpret_cast<CEvent*>(&event), false);
            EventVehicleOnFireDtor(&event);
        }
    };

    bool drowning = (At<uint64>(this, 0x568) >> 40) & 1;
    if (m_nHealth < 250.0f && GetStatus() != 5 && !drowning) {
        bool planeOrHeli =
            m_vehicleType == 4 || m_vehicleType == 3;
        bool useCarFire = !m_fxSysEngFire && !planeOrHeli;
        float timeStepMs = CTimer::ms_fTimeStep * 20.0f;
        if (planeOrHeli) {
            if (!m_statusWhenEngineBlown)
                m_statusWhenEngineBlown = IsInAir() ? 2 : 1;
            if (!explodeImmediately) {
                bool isRc = m_nModelIndex == 464 ||
                            m_nModelIndex == 465 ||
                            m_nModelIndex == 501 ||
                            m_nModelIndex == 441 ||
                            m_nModelIndex == 564;
                m_BlowUpTimer += (m_statusWhenEngineBlown || isRc)
                                     ? timeStepMs
                                     : timeStepMs / 5.0f;
                if (m_BlowUpTimer > 5000.0f) {
                    BlowUpCar(pEntityThatSetUsOnFire, false);
                } else if (CTimer::m_FrameCounter % 2 == 0) {
                    FxPrtMult_c mult = isRc
                        ? (GetStatus() == 8
                               ? FxPrtMult_c(0, 0, 0.5f, 0.4f, 0.1f,
                                             1, 0.1f)
                               : FxPrtMult_c(0, 0, 0.15f, 0.4f, 0.3f,
                                             1, 0.3f))
                        : FxPrtMult_c(0, 0, 0, 0.4f, 1, 1, 0.3f);
                    auto random = [](float range) {
                        return static_cast<float>(std::rand()) *
                                   4.6566129e-10f * 2.0f * range -
                               range;
                    };
                    float posRange = isRc ? 0.7f : 2.0f;
                    float velRange = isRc ? 0.5f : 1.5f;
                    CVector pos = GetPosition();
                    CVector fxPos(pos.x + random(posRange),
                                  pos.y + random(posRange), pos.z);
                    CVector vel(random(velRange), random(velRange),
                                std::fabs(random(isRc ? 0.4f : 1.0f)));
                    At<FxSystem_c*>(&g_fx, 0x10)
                        ->AddParticle(
                            reinterpret_cast<RwV3d*>(&fxPos),
                            reinterpret_cast<RwV3d*>(&vel), 0.0f,
                            &mult, 1.0f, 1.0f, 1.0f, 1);
                }
                if (GetStatus() == 0 || GetStatus() == 8) {
                    if (!m_fxSysEngFire && m_BlowUpTimer > 2500.0f) {
                        createFx(false);
                        setFxVelocity();
                        return;
                    }
                } else if (!isRc &&
                           static_cast<float>(std::rand()) *
                                   4.6566129e-10f * 100.0f <
                               1.2f) {
                    CExplosion::AddExplosion(
                        this, pEntityThatSetUsOnFire,
                        static_cast<eExplosionType>(2), GetPosition(),
                        0, true, -1.0f, false);
                }
                if (!useCarFire) {
                    setFxVelocity();
                    return;
                }
                createFx(true);
                setFxVelocity();
            } else {
                BlowUpCar(pEntityThatSetUsOnFire, false);
                setFxVelocity();
            }
            return;
        }
        m_BlowUpTimer += timeStepMs;
        if (m_BlowUpTimer > 5000.0f)
            BlowUpCar(pEntityThatSetUsOnFire, false);
        if (useCarFire)
            createFx(true);
        setFxVelocity();
        return;
    }
    m_BlowUpTimer = 0.0f;
    if (m_fxSysEngFire) {
        m_fxSysEngFire->Kill();
        m_fxSysEngFire = nullptr;
    }
    decreaseHealth();
}

// 0x680DB0
void CAutomobile::DoHeliDustEffect(float timeConstMult,
                                   float fxMaxZMult) {
    auto killDust = [this]() {
        if (m_fxSysHeliDust) {
            m_fxSysHeliDust->Kill();
            m_fxSysHeliDust = nullptr;
            m_heliDustRatio = 0.0f;
        }
    };
    CVector pos = GetPosition();
    CVector camPos = At<CVector>(&TheCamera, 0x30);
    float dx = camPos.x - pos.x, dy = camPos.y - pos.y,
          dz = camPos.z - pos.z;
    if (dx * dx + dy * dy + dz * dz >= 2500.0f) {
        killDust();
        return;
    }
    if (m_vehicleType == 3) {
        if (At<float>(this, 0xBD8) < 0.1125f) { // rotor speed
            killDust();
            return;
        }
    } else if (m_vehicleType != 4) {
        killDust();
        return;
    }
    CColPoint groundPoint;
    CEntity* hitEntity = nullptr;
    bool hitGround = CWorld::ProcessVerticalLine(
        pos, -1000.0f, groundPoint, hitEntity, true, false, false,
        false, false, false, nullptr);
    (void)hitGround; // hasil asli tak dipakai (dummy nol-codegen)
    bool groundSand =
        g_surfaceInfos.IsSand(groundPoint.m_dataB.m_nSurfaceType);
    float waterLevel = -1000.0f;
    bool hasWater = CWaterLevel::GetWaterLevel(
        pos.x, pos.y, pos.z, &waterLevel, false, nullptr);
    bool underWater =
        hasWater && waterLevel > groundPoint.m_vecPosition.z;
    float groundZ = underWater ? waterLevel
                               : groundPoint.m_vecPosition.z;
    float distToGround = pos.z - groundZ;
    float baseMaxZ = (m_nModelIndex == 501 || m_nModelIndex == 465)
                         ? 3.0f
                         : 30.0f;
    float maxZ = baseMaxZ * fxMaxZMult;
    if (distToGround >= maxZ) {
        killDust();
        return;
    }
    if (CTimer::m_FrameCounter % 20 == 0) {
        float dangerRadius = m_nModelIndex == 520 ? 30.0f : 20.0f;
        if (distToGround < dangerRadius) {
            EventDanger event;
            EventDangerCtor(&event, this, dangerRadius);
            GetEventGlobalGroup()->Add(
                *reinterpret_cast<CEvent*>(&event), false);
            EventDangerDtor(&event);
        }
    }
    if (!m_fxSysHeliDust) {
        char name[] = "heli_dust";
        CVector origin(0.0f, 0.0f, 0.0f);
        m_fxSysHeliDust = g_fxMan.CreateFxSystem(
            name, reinterpret_cast<RwV3d*>(&origin), nullptr, 1);
        if (!m_fxSysHeliDust)
            return;
        m_fxSysHeliDust->SetLocalParticles(1);
        m_fxSysHeliDust->Play();
    }
    float progress = (maxZ - distToGround) / maxZ * timeConstMult;
    float progressSq = progress * progress;
    if (m_heliDustRatio < progressSq) {
        m_heliDustRatio += 0.04f;
        if (m_heliDustRatio > progressSq)
            m_heliDustRatio = progressSq;
    } else if (m_heliDustRatio > progressSq) {
        m_heliDustRatio -= 0.04f;
        if (m_heliDustRatio < progressSq)
            m_heliDustRatio = progressSq;
    }
    m_fxSysHeliDust->SetConstTime(1, m_heliDustRatio);
    CVector offset(pos.x, pos.y, groundZ);
    m_fxSysHeliDust->SetOffsetPos(reinterpret_cast<RwV3d*>(&offset));
    m_fxSysHeliDust->EnablePrim(0, !underWater && !groundSand);
    m_fxSysHeliDust->EnablePrim(1, !underWater && groundSand);
    m_fxSysHeliDust->EnablePrim(2, underWater);
}

extern void* ObjectOperatorNew(std::size_t size)
    asm("_ZN7CObjectnwEm");
extern void ObjectCtor(void* object) asm("_ZN7CObjectC1Ev");
extern void ObjectCtorModel(void* object, int32 model, bool a)
    asm("_ZN7CObjectC1Eib");
extern void PedDamageCalcCtor(void* c, const CEntity* e, float d,
                       int32 weapon, int32 piece, bool a)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
extern void PedDamageCalcDtor(void* c)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
extern void PedDamageCalcCompute(void* c, CPed* ped, void* response,
                          bool a)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
extern void EventDamageCtor(void* e, CEntity* src, uint32 time,
                     int32 weapon, int32 piece, uint8 dir, bool a,
                     bool b)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
extern void EventDamageDtor(void* e) asm("_ZN12CEventDamageD1Ev");
extern bool EventDamageAffectsPed(void* e, CPed* ped)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
extern void EventKnockOffBikeCtor(void* e, CVehicle* v,
                           const CVector& a, const CVector& b,
                           float intensity, float c, int32 weapon,
                           int8 d, int32 f, CPed* ped, bool g,
                           bool h)
    asm("_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb");
extern void EventKnockOffBikeDtor(void* e)
    asm("_ZN18CEventKnockOffBikeD1Ev");
extern void EventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern void WeaponCtor(void* w, int32 type, int32 ammo)
    asm("_ZN7CWeaponC1E11eWeaponTypei");
extern void WeaponFireInstantHit(void* w, CEntity* a, CVector* b,
                          CVector* c, CEntity* d, CVector* e,
                          CVector* f, bool g, bool h)
    asm("_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb");
extern void WeaponAddGunshell(void* w, CEntity* e, const CVector& pos,
                       const float* dir, float size)
    asm("_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df");
extern void WeaponDoTankDoomAiming(CEntity* a, CEntity* b, CVector* c,
                            CVector* d)
    asm("_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_");
extern void* TaskManagerFindActive(void* tm, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern void* TaskManagerSimplest(void* tm)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");

namespace {
extern void* ObjectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern void* PedPool asm("_ZN6CPools11ms_pPedPoolE");
// CPool<T,U>::GetAt is inlined in the original (no out-of-line
// symbol in the ledger; the real pools are CPool<CPed,CCopPed>
// and CPool<CObject,CCutsceneObject>), so define it locally
// from the pool layout (TERAMATI, Core/Pools.h + Rope.cpp /
// Streaming.cpp pool scans): storage +0x00, flag bytes +0x08
// (bit 7 / signed < 0 = free slot), size +0x10. Stride is
// sizeof(U): ped 0x9C8 (CCopPed), object 0x220
// (CCutsceneObject). No bounds check, as in the other pool
// scans; the caller bounds i by the pool size. Returns
// nullptr for a free slot.
CPed* PedPoolGetAt(int32 i) {
    if (At<int8*>(PedPool, 0x8)[i] < 0)
        return nullptr;
    return reinterpret_cast<CPed*>(At<char*>(PedPool, 0x0) +
                                   i * 0x9C8);
}
CObject* ObjectPoolGetAt(int32 i) {
    if (At<int8*>(ObjectPool, 0x8)[i] < 0)
        return nullptr;
    return reinterpret_cast<CObject*>(At<char*>(ObjectPool, 0x0) +
                                      i * 0x220);
}
} // namespace

// 0x672B74
CPhysical* CAutomobile::SpawnFlyingComponent(int32 node,
                                             uint32 collisionType) {
    if (CObject::nNoTempObjects >= 150)
        return nullptr;
    RwFrame* frame = m_aCarNodes[node];
    if (!frame)
        return nullptr;
    void* atomic = nullptr;
    RwFrameForAllObjects(frame, GetCurrentAtomicObjectCB, &atomic);
    if (!atomic)
        return nullptr;
    At<uint8>(ObjectPool, 0x18) = 1; // deal with no memory
    CObject* object = reinterpret_cast<CObject*>(
        ObjectOperatorNew(sizeof(CObject)));
    At<uint8>(ObjectPool, 0x18) = 0;
    if (!object)
        return nullptr;
    ObjectCtor(object);
    RwMatrixTag* ltm = RwFrameGetLTM(frame);
    CVector framePos(At<float>(ltm, 0x30), At<float>(ltm, 0x34),
                     At<float>(ltm, 0x38));
    auto setModel = [object](int32 model) {
        At<void*>(object, 0x20) = nullptr;
        object->m_nModelIndex = static_cast<int16>(model);
    };
    if (node == 18) { // windscreen
        setModel(328);
    } else {
        switch (collisionType) {
        case 0: {
            setModel(326);
            CVector pos = GetPosition();
            const CMatrix& mat = GetMatrix();
            float dot = (framePos.x - pos.x) * mat.xx +
                        (framePos.y - pos.y) * mat.yx +
                        (framePos.z - pos.z) * mat.zx;
            object->m_vecCOM = CVector(-dot, 0.0f, 0.0f);
            break;
        }
        case 1:
            setModel(327);
            break;
        case 2:
            setModel(329);
            object->m_vecCOM = CVector(0.0f, -0.5f, 0.0f);
            At<uint8>(object, 0x1A0) = 1; // draw last
            break;
        case 3:
            setModel(328);
            object->m_vecCOM = CVector(0.0f, 0.4f, 0.0f);
            break;
        case 4:
            setModel(330);
            object->m_vecCOM = CVector(0.0f, -0.3f, 0.0f);
            break;
        default:
            setModel(331);
            break;
        }
    }
    object->RefModelInfo(m_nModelIndex);
    RwFrame* newFrame = RwFrameCreate();
    void* cloned = RpAtomicClone(
        reinterpret_cast<RpAtomic*>(atomic));
    RpAtomicSetFrame(reinterpret_cast<RpAtomic*>(cloned), newFrame);
    std::memcpy(&newFrame->modelling, ltm, sizeof(RwMatrixTag));
    CVisibilityPlugins::SetAtomicRenderCallback(
        reinterpret_cast<RpAtomic*>(cloned), nullptr);
    object->AttachToRwObject(
        reinterpret_cast<RwObject*>(cloned), true);
    At<uint8>(object, 0x1A1) = 1; // dont stream
    object->m_fMass = 10.0f;
    object->m_fTurnMass = 25.0f;
    object->m_fAirResistance = 0.97f;
    object->m_fElasticity = 0.1f;
    object->m_fBuoyancyConstant = 0.106666f;
    At<uint8>(object, 0x19C) = 3; // temporary
    At<uint32>(object, 0x64) &= ~0x40000u; // not static
    At<uint8>(object, 0x1A2) = m_colour1;
    At<uint8>(object, 0x1A3) = m_colour2;
    object->SetRemapTexture(m_pRemapTexture, m_remapTxdName);
    ++CObject::nNoTempObjects;
    uint32 removal = CObject::nNoTempObjects <= 20
                         ? (CObject::nNoTempObjects <= 10 ? 20000
                                                         : 10000)
                         : 4000;
    At<uint32>(object, 0x1A8) =
        CTimer::m_snTimeInMilliseconds + removal;
    bool bonnetBootWindscreen =
        collisionType == 3 || collisionType == 4 || node == 18;
    float moveSpeedZ;
    if (m_vecMoveSpeed.z <= 0.0f) {
        if (GetMatrix().zz > 0.0f && bonnetBootWindscreen)
            moveSpeedZ = 0.04f - m_vecMoveSpeed.z * 1.5f;
        else
            moveSpeedZ = m_vecMoveSpeed.z * 0.25f;
    } else {
        moveSpeedZ = m_vecMoveSpeed.z * 1.5f;
    }
    object->m_vecMoveSpeed = CVector(m_vecMoveSpeed.x * 0.75f,
                                     m_vecMoveSpeed.y * 0.75f,
                                     moveSpeedZ);
    object->m_vecTurnSpeed = CVector(m_vecTurnSpeed.x * 2.0f,
                                     m_vecTurnSpeed.y * 2.0f,
                                     m_vecTurnSpeed.z * 2.0f);
    CVector objPos = object->GetPosition();
    CVector myPos = GetPosition();
    CVector dir(objPos.x - myPos.x, objPos.y - myPos.y,
                objPos.z - myPos.z);
    dir.Normalise();
    const CMatrix& mat = GetMatrix();
    if (bonnetBootWindscreen) {
        dir.x += mat.xz;
        dir.y += mat.yz;
        dir.z += mat.zz;
        if (mat.zz > 0.0f && object->m_pMat) {
            float speed2d = std::sqrt(m_vecMoveSpeed.x *
                                          m_vecMoveSpeed.x +
                                      m_vecMoveSpeed.y *
                                          m_vecMoveSpeed.y);
            object->m_pMat->tx += mat.xz * speed2d;
            object->m_pMat->ty += mat.yz * speed2d;
            object->m_pMat->tz += mat.zz * speed2d;
        }
    }
    object->ApplyMoveForce(dir);
    if (collisionType == 1) {
        object->m_fTurnMass = 5.0f;
        object->m_vecTurnSpeed.x = 0.5f;
        object->m_fAirResistance = 0.99f;
    }
    if (GetStatus() == 5 && IsVisible()) {
        CVector camPos = At<CVector>(&TheCamera, 0x30);
        CVector camDir(camPos.x - myPos.x, camPos.y - myPos.y,
                       camPos.z - myPos.z);
        if (dir.x * camDir.x + dir.y * camDir.y +
                dir.z * camDir.z >
            -0.5f) {
            camDir.Normalise();
            camDir.z += 0.3f;
            object->ApplyMoveForce(
                CVector(camDir.x * 5.0f, camDir.y * 5.0f,
                        camDir.z * 5.0f));
        }
    }
    if (CCollision::ProcessColModels(
            object->GetMatrix(), object->GetColModel(), GetMatrix(),
            GetColModel(), CWorld::m_aTempColPts, nullptr, nullptr,
            false) > 0)
        At<CEntity*>(object, 0x18C) = this;
    if (At<uint32>(this, 0x64) & 0x20000000)
        At<uint32>(object, 0x64) |= 0x20000000;
    CWorld::Add(object);
    return object;
}

// 0x673BA8
void CAutomobile::ProcessBuoyancy() {
    // Dead ambient-colour computation kept (mobile calls it).
    volatile float ambient = CTimeCycle::GetAmbientRed_Obj() +
                             CTimeCycle::GetAmbientGreen_Obj() +
                             CTimeCycle::GetAmbientBlue_Obj() +
                             static_cast<float>(std::rand());
    (void)ambient;
    CVector turnPoint, force;
    if (!mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancyConstant,
                                      &turnPoint, &force)) {
        At<uint64>(this, 0x568) &= ~(1ull << 40); // drowning
        At<uint32>(this, 0x64) &= ~0xC00000u;
        m_fBuoyancyConstant = pHandling->fBuoyancyConstant;
        for (int32 i = 0; i < 4; ++i) {
            if (m_aWheelRatios[i] < 1.0f &&
                g_surfaceInfos.IsWater(
                    m_aWheelColPoints[i].m_dataB.m_nSurfaceType)) {
                const CMatrix& mat = GetMatrix();
                CVector point = m_aWheelColPoints[i].m_vecPosition;
                CVector pos = GetPosition();
                CVector offset(point.x + mat.xz * 0.3f - pos.x,
                               point.y + mat.yz * 0.3f - pos.y,
                               point.z + mat.zz * 0.3f - pos.z);
                (void)GetSpeed(offset);
            }
        }
        return;
    }
    if (m_vehicleType == 4 && m_vecMoveSpeed.z < -1.0f)
        BlowUpCar(this, false);
    At<uint32>(this, 0x64) |= 0x400000; // touching water
    float timeStep = CTimer::ms_fTimeStep > 0.01f
                         ? CTimer::ms_fTimeStep
                         : 0.01f;
    float usedMass = m_fMass / 125.0f;
    float forceZ = force.z / (timeStep * usedMass);
    if (usedMass > m_fBuoyancyConstant)
        forceZ *= 1.05f * usedMass / m_fBuoyancyConstant;
    if (At<uint32>(this, 0x64) & 0x800000)
        forceZ *= 1.5f;
    float mult = 1.0f - forceZ / 20.0f;
    if (mult < 0.5f)
        mult = 0.5f;
    float speedMult = std::pow(mult, CTimer::ms_fTimeStep);
    bool drowning = (At<uint64>(this, 0x568) >> 40) & 1;
    if (m_nModelIndex != 539 || GetMatrix().zz <= 0.3f || drowning) {
        m_vecMoveSpeed.x *= speedMult;
        m_vecMoveSpeed.y *= speedMult;
        m_vecMoveSpeed.z *= speedMult;
        m_vecTurnSpeed.x *= speedMult;
        m_vecTurnSpeed.y *= speedMult;
        m_vecTurnSpeed.z *= speedMult;
    }
    bool rotorKilled = false;
    if ((pHandling->mFlags & 0x200000) &&
        At<float>(this, 0xBD8) > 0.15f) {
        bool forceKill = false;
        if (m_nModelIndex != 447 && m_nModelIndex != 417) {
            float usedForce = forceZ * 8.0f;
            if (usedForce < 1.0f)
                usedForce = 1.0f;
            ApplyMoveForce(CVector(force.x * -2.0f / usedForce,
                                   force.y * -2.0f / usedForce,
                                   force.z * -2.0f / usedForce));
            m_vecTurnSpeed.x *= speedMult;
            m_vecTurnSpeed.y *= speedMult;
            m_vecTurnSpeed.z *= speedMult;
            if (forceZ <= 0.9f)
                return;
            forceKill = true;
        }
        if (forceZ > 3.0f || forceKill) {
            At<float>(this, 0xBD8) = 0.0f;
            rotorKilled = true;
        }
    }
    At<uint32>(this, 0x64) |= 0x400000;
    ApplyMoveForce(force);
    ApplyTurnForce(force, turnPoint);
    if ((m_nModelIndex == 447 || m_nModelIndex == 417) &&
        forceZ < 3.0f &&
        (GetMatrix().zz > -0.5f || forceZ < 0.6f)) {
        At<uint64>(this, 0x568) &= ~(1ull << 40);
        At<uint32>(this, 0x64) &= ~0x800000u;
        return;
    }
    if ((CCheat::m_aCheatsActive[56] || m_nModelIndex == 539) &&
        GetStatus() == 0 && GetMatrix().zz > 0.3f && !drowning) {
        At<uint32>(this, 0x64) &= ~0x800000u;
        return;
    }
    bool anyWheelOffGround = false;
    for (float ratio : m_aWheelRatios)
        if (ratio >= 1.0f)
            anyWheelOffGround = true;
    if (rotorKilled || forceZ >= 1.0f ||
        (forceZ > 0.6f && anyWheelOffGround)) {
        At<uint64>(this, 0x568) |= (1ull << 40);
        At<uint32>(this, 0x64) |= 0x800000;
        if (m_vecMoveSpeed.z < -0.1f)
            m_vecMoveSpeed.z = -0.1f;
        if (m_fMass * 8.0f / 1250.0f < m_fBuoyancyConstant)
            m_fBuoyancyConstant -= m_fMass * 0.01f / 1250.0f;
        if (m_fBuoyancyConstant < m_fMass / 125.0f)
            m_nVehicleFlags.bEngineOn = false;
        auto processPed = [this](CPed* ped, bool driver) {
            if (!ped)
                return;
            At<uint32>(ped, 0x64) |= 0x400000;
            if (!ped->IsPlayer() &&
                m_nAutomobileFlags.bWaterTight)
                return;
            bool anyContact = false;
            for (float ratio : m_aWheelRatios)
                if (ratio < 1.0f)
                    anyContact = true;
            if (m_vehicleType != 2 || anyContact) {
                if (ped->IsPlayer()) {
                    static_cast<CPlayerPed*>(ped)
                        ->HandlePlayerBreath(true, 1.0f);
                } else {
                    // Drowning damage event (external classes).
                    alignas(8) uint8 calc[0x30];
                    alignas(8) uint8 event[0x60];
                    PedDamageCalcCtor(calc, this,
                                      CTimer::ms_fTimeStep, 53, 3,
                                      false);
                    EventDamageCtor(event, this,
                                    CTimer::m_snTimeInMilliseconds,
                                    53, 3, 0, false, true);
                    if (EventDamageAffectsPed(event, ped))
                        PedDamageCalcCompute(
                            calc, ped,
                            event + 0x30, true);
                    else
                        At<uint8>(event, 0x38) = 1;
                    EventGroupAdd(At<void*>(ped, 0x2B0), event,
                                  false);
                    EventDamageDtor(event);
                    PedDamageCalcDtor(calc);
                }
            } else {
                float intensity = std::sqrt(
                                      m_vecMoveSpeed.x *
                                          m_vecMoveSpeed.x +
                                      m_vecMoveSpeed.y *
                                          m_vecMoveSpeed.y +
                                      m_vecMoveSpeed.z *
                                          m_vecMoveSpeed.z) *
                                  m_fMass;
                CVector negSpeed(-m_vecMoveSpeed.x,
                                 -m_vecMoveSpeed.y,
                                 -m_vecMoveSpeed.z);
                negSpeed.Normalise();
                alignas(8) uint8 event[0x80];
                EventKnockOffBikeCtor(event, this, m_vecMoveSpeed,
                                      negSpeed, intensity, 0.0f,
                                      54, 0, 0, nullptr, false,
                                      false);
                EventGroupAdd(At<void*>(ped, 0x2B0), event, false);
                EventKnockOffBikeDtor(event);
                if (ped->IsPlayer())
                    static_cast<CPlayerPed*>(ped)
                        ->HandlePlayerBreath(true, 1.0f);
                if (driver)
                    m_nVehicleFlags.bEngineOn = false;
            }
        };
        processPed(pDriver, true);
        for (CPed* passenger : pPassengers)
            processPed(passenger, false);
    } else {
        At<uint64>(this, 0x568) &= ~(1ull << 40);
        At<uint32>(this, 0x64) &= ~0x800000u;
    }
}

// 0x67FEB8
void CAutomobile::DoHoverSuspensionRatios() {
    if (GetMatrix().zz < 0.3f ||
        ((At<uint64>(this, 0x568) >> 40) & 1))
        return;
    CCollisionData* colData = GetColModel().m_pColData;
    for (int32 i = 0; i < 4; ++i) {
        CColLine& line = colData->m_pLineArray[i];
        CVector start = GetMatrix() * line.m_vecStart;
        CVector end = GetMatrix() * line.m_vecEnd;
        float colPointZ = -100.0f;
        if (m_aWheelRatios[i] < 1.0f)
            colPointZ = m_aWheelColPoints[i].m_vecPosition.z;
        float waterLevel = 0.0f;
        if (CWaterLevel::GetWaterLevel(end.x, end.y, end.z,
                                       &waterLevel, false,
                                       nullptr) &&
            waterLevel > colPointZ && end.z - 1.0f < waterLevel) {
            if (waterLevel <= end.z)
                m_aWheelRatios[i] = 1.0f;
            else if (waterLevel <= start.z)
                m_aWheelRatios[i] =
                    (start.z - waterLevel) / (start.z - end.z);
            else
                m_aWheelRatios[i] = 0.0f;
            CVector point(
                start.x + (end.x - start.x) * m_aWheelRatios[i],
                start.y + (end.y - start.y) * m_aWheelRatios[i],
                waterLevel);
            m_aWheelColPoints[i].m_vecPosition = point;
            m_aWheelColPoints[i].m_vecNormal =
                CVector(0.0f, 0.0f, 1.0f);
        }
    }
}

// 0x680050
void CAutomobile::DoBurstAndSoftGroundRatios() {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    const CMatrix& mat = GetMatrix();
    float forwardSpeed = std::fabs(m_vecMoveSpeed.x * mat.xy +
                                   m_vecMoveSpeed.y * mat.yy +
                                   m_vecMoveSpeed.z * mat.zy);
    for (int32 i = 0; i < 4; ++i) {
        float remaining = (m_fLineLength[i] - m_fSuspensionLength[i]) /
                          m_fLineLength[i];
        uint32 status = Damage.GetWheelStatus(i);
        if (status == 2) {
            m_aWheelRatios[i] = 1.0f;
        } else if (status == 1) {
            int32 val = RandomInRange(forwardSpeed * 40.0f + 98.0f);
            if (val < 100) {
                m_aWheelRatios[i] += remaining * 0.25f;
                if (m_aWheelRatios[i] > 1.0f)
                    m_aWheelRatios[i] = 1.0f;
            }
        } else if (m_aWheelRatios[i] >= 1.0f ||
                   g_surfaceInfos.GetAdhesionGroup(
                       m_aWheelColPoints[i]
                           .m_dataB.m_nSurfaceType) != 3 ||
                   m_nModelIndex == 432) {
            if (m_aWheelRatios[i] < 1.0f &&
                m_aWheelColPoints[i].m_dataB.m_nSurfaceType == 15) {
                float wheelSize = (i == 0 || i == 2)
                                      ? modelInfo->m_wheelScale
                                      : modelInfo->m_wheelScaleRear;
                float factor = 1.5f / (wheelSize * 0.5f);
                if (forwardSpeed > 0.3f)
                    factor *= forwardSpeed / 0.3f;
                float inv = 1.0f / factor;
                float rotFactor = inv * m_aWheelPitchAngles[i];
                float rotFract = rotFactor - std::floor(rotFactor);
                float timeFactor =
                    (CTimer::ms_fTimeStep *
                         m_aWheelAngularVelocity[i] +
                     m_aWheelPitchAngles[i]) *
                    inv;
                float timeFract =
                    timeFactor - std::floor(timeFactor);
                if ((m_aWheelAngularVelocity[i] > 0.0f &&
                     timeFract < rotFract) ||
                    (m_aWheelAngularVelocity[i] < 0.0f &&
                     timeFract > rotFract)) {
                    m_aWheelRatios[i] -= remaining * 0.3f;
                    if (m_aWheelRatios[i] < 0.2f)
                        m_aWheelRatios[i] = 0.2f;
                }
            }
        } else {
            float offroad = 0.3f;
            if (hFlagsLocal & 0x400000)
                offroad = 0.15f;
            else if (hFlagsLocal & 0x200000)
                offroad = 0.2f;
            float adhesion = 1.0f - forwardSpeed / 0.3f * 0.7f -
                             CWeather::WetRoads * 0.7f;
            if (adhesion < 0.4f)
                adhesion = 0.4f;
            m_aWheelRatios[i] += offroad * remaining * adhesion;
            if (m_aWheelRatios[i] > 1.0f)
                m_aWheelRatios[i] = 1.0f;
        }
    }
}

// 0x679404
void CAutomobile::DoSoftGroundResistance(uint32& extraFlags) {
    bool touchingSand = false, touchingRail = false;
    for (int32 i = 0; i < 4; ++i) {
        uint32 group = g_surfaceInfos.GetAdhesionGroup(
            m_aWheelColPoints[i].m_dataB.m_nSurfaceType);
        if (group == 3 && m_aWheelRatios[i] < 1.0f)
            touchingSand = true;
        if (m_aWheelColPoints[i].m_dataB.m_nSurfaceType == 15 &&
            m_aWheelRatios[i] < 1.0f)
            touchingRail = true;
    }
    const CMatrix& mat = GetMatrix();
    CVector up(mat.xz, mat.yz, mat.zz);
    float dot = m_vecMoveSpeed.x * up.x + m_vecMoveSpeed.y * up.y +
                m_vecMoveSpeed.z * up.z;
    CVector speed(m_vecMoveSpeed.x - dot * up.x,
                  m_vecMoveSpeed.y - dot * up.y,
                  m_vecMoveSpeed.z - dot * up.z);
    if (touchingSand && m_nModelIndex != 441 &&
        m_nModelIndex != 432) {
        float ability = 0.005f;
        float speedSq = speed.x * speed.x + speed.y * speed.y +
                        speed.z * speed.z;
        if (speedSq <= 0.09f) {
            m_nAutomobileFlags.bIsBoggedDownInSand = true;
        } else {
            float magnitude = speed.NormaliseAndMag();
            speed.x *= 0.3f;
            speed.y *= 0.3f;
            speed.z *= 0.3f;
            float factor = 1.0f - magnitude * 2.0f;
            if (factor < 0.2f)
                factor = 0.2f;
            ability *= factor;
        }
        if (hFlagsLocal & 0x400000)
            ability *= 0.3f;
        else if (hFlagsLocal & 0x200000)
            ability *= 0.6f;
        if (CWeather::WetRoads > 0.2f)
            ability *= 1.2f - CWeather::WetRoads;
        float direction =
            -(ability * CTimer::ms_fTimeStep * m_fMass);
        ApplyMoveForce(CVector(speed.x * direction,
                               speed.y * direction,
                               speed.z * direction));
        extraFlags |= 1;
    } else if (touchingRail && m_nModelIndex != 441 &&
               m_nModelIndex != 432) {
        float direction = -(CTimer::ms_fTimeStep * m_fMass *
                            ms_fRailTrackResistance);
        ApplyMoveForce(CVector(speed.x * direction,
                               speed.y * direction,
                               speed.z * direction));
    }
}

// 0x679928
void CAutomobile::ProcessSwingingDoor(int32 node, eDoors doorIndex) {
    RwFrame* frame = m_aCarNodes[node];
    if (!frame)
        return;
    uint32 status = Damage.GetDoorStatus(doorIndex);
    if (status == 4)
        return;
    if (status == 0) {
        if (CumulativeDamage <= 100.0f || doorIndex == BONNET)
            return;
        if (GetStatus() != 0 && GetStatus() != 4)
            return;
    }
    CDoor& door = Door[doorIndex];
    CMatrix frameMatrix(&frame->modelling, false);
    CVector framePos(frameMatrix.tx, frameMatrix.ty, frameMatrix.tz);
    const CMatrix& mat = GetMatrix();
    CVector impactPoint(mat.xx * framePos.x + mat.xy * framePos.y +
                            mat.xz * framePos.z,
                        mat.yx * framePos.x + mat.yy * framePos.y +
                            mat.yz * framePos.z,
                        mat.zx * framePos.x + mat.zy * framePos.y +
                            mat.zz * framePos.z);
    if (status == 0 && CanDoorsBeDamaged()) {
        if (door.ProcessImpact(this, m_vecOldMoveSpeed,
                               m_vecOldTurnSpeed, impactPoint))
            Damage.SetDoorStatus(doorIndex, 1);
    }
    if (Damage.GetDoorStatus(doorIndex) != 1)
        return;
    if (doorIndex == BONNET && (door.m_nDirn & 0xC0) == 0x40) {
        float swing = std::sin(door.m_fAngle + 0.1f) * 0.05f;
        door.m_fAngVel += swing * (mat.xy * m_vecMoveSpeed.x +
                                   mat.yy * m_vecMoveSpeed.y +
                                   mat.zy * m_vecMoveSpeed.z);
    }
    if (door.Process(this, m_vecOldMoveSpeed, m_vecOldTurnSpeed,
                     impactPoint)) {
        Damage.SetDoorStatus(doorIndex, 0);
        AudioAddEvent(&m_VehicleAudioEntity, 0x4E + doorIndex, 0.0f);
    }
    // Update frame matrix from door angle.
    float angle = door.m_fAngle;
    if (door.m_nAxis == 0)
        frameMatrix.SetRotate(angle, 0.0f, 0.0f);
    else if (door.m_nAxis == 1)
        frameMatrix.SetRotate(0.0f, angle, 0.0f);
    else
        frameMatrix.SetRotate(0.0f, 0.0f, angle);
    frameMatrix.tx = framePos.x;
    frameMatrix.ty = framePos.y;
    frameMatrix.tz = framePos.z;
    frameMatrix.UpdateRW();
    if (doorIndex == BONNET &&
        Damage.GetDoorStatus(BONNET) == 1 &&
        mat.xy * m_vecMoveSpeed.x + mat.yy * m_vecMoveSpeed.y +
                mat.zy * m_vecMoveSpeed.z >
            0.4f) {
        CPhysical* flying = SpawnFlyingComponent(16, 2);
        AudioAddEventEntity(&m_VehicleAudioEntity, 0x5D, flying);
        SetComponentVisibility(m_aCarNodes[16], 0);
        Damage.SetDoorStatus(BONNET, 4);
        if (flying) {
            flying->m_vecMoveSpeed = CVector(
                m_vecMoveSpeed.x * 0.4f + mat.xx * 0.1f,
                m_vecMoveSpeed.y * 0.4f + mat.yx * 0.1f,
                m_vecMoveSpeed.z * 0.4f + mat.zx * 0.1f);
            float upSign = (std::rand() & 1) ? 0.5f : -0.5f;
            flying->m_vecMoveSpeed.x += mat.xz * upSign;
            flying->m_vecMoveSpeed.y += mat.yz * upSign;
            flying->m_vecMoveSpeed.z += mat.zz * upSign;
            flying->ApplyTurnForce(
                CVector(mat.xz * 10.0f, mat.yz * 10.0f,
                        mat.zz * 10.0f),
                CVector(mat.xy, mat.yy, mat.zy));
        }
    }
}

// 0x677C58
void CAutomobile::ProcessHarvester() {
    if (GetStatus() != 0)
        return;
    CStreaming::m_bStreamHarvesterModelsThisFrame = true;
    float speed2d = std::sqrt(m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                              m_vecMoveSpeed.y * m_vecMoveSpeed.y);
    const CMatrix& mat = GetMatrix();
    CVector pos = GetPosition();
    auto inFront = [&](CVector other) {
        float dx = other.x - pos.x, dy = other.y - pos.y,
              dz = other.z - pos.z;
        float forward = dx * mat.xy + dy * mat.yy + dz * mat.zy;
        if (forward <= 4.0f || forward >= 5.0f)
            return false;
        float right = std::fabs(dx * mat.xx + dy * mat.yx +
                                dz * mat.zx);
        if (right >= 4.0f)
            return false;
        float up = std::fabs(dx * mat.xz + dy * mat.yz + dz * mat.zz);
        return up < 4.0f;
    };
    if (speed2d > 0.01f) {
        if (CTimer::m_FrameCounter & 1) {
            int32 poolSize = At<int32>(PedPool, 0x10);
            for (int32 i = poolSize - 1; i >= 0; --i) {
                CPed* ped = PedPoolGetAt(i);
                if (!ped || ped->IsPlayer())
                    continue;
                if (inFront(ped->GetPosition())) {
                    At<uint8>(ped, 0x66) |= 0x80;
                    m_HarvesterTimer = 20;
                    AudioAddEvent(&m_VehicleAudioEntity, 0x6B, 0.0f);
                }
            }
        } else {
            int32 poolSize = At<int32>(ObjectPool, 0x10);
            for (int32 i = poolSize - 1; i >= 0; --i) {
                CObject* object = ObjectPoolGetAt(i);
                if (!object)
                    continue;
                if (object->m_nModelIndex != MI_GRASSHOUSE &&
                    object->m_nModelIndex != MI_GRASSPLANT)
                    continue;
                if (inFront(object->GetPosition()))
                    object->ObjectDamage(99999.0f, nullptr, nullptr,
                                         this,
                                         static_cast<eWeaponType>(52));
            }
        }
    }
    if (!m_HarvesterTimer)
        return;
    CVector spawnPos = GetMatrix() * CVector(-1.2f, -3.8f, 1.5f);
    auto randomRange = [](float low, float high) {
        return low + static_cast<float>(std::rand()) *
                         4.6566129e-10f * (high - low);
    };
    CVector velocity(mat.xy * -0.1f + randomRange(-0.05f, 0.05f),
                     mat.yy * -0.1f + randomRange(-0.05f, 0.05f),
                     mat.zy * -0.1f);
    int32 bodyPartModel = -1;
    switch (m_HarvesterTimer - 1) {
    case 0:
    case 6:
        bodyPartModel = MI_HARVESTERBODYPART1;
        break;
    case 1:
    case 3:
        bodyPartModel = MI_HARVESTERBODYPART2;
        break;
    case 2:
        bodyPartModel = MI_HARVESTERBODYPART3;
        break;
    case 5:
        bodyPartModel = MI_HARVESTERBODYPART4;
        break;
    default:
        break;
    }
    if (CLocalisation::ShootLimbs() && bodyPartModel >= 0) {
        CObject* limb = reinterpret_cast<CObject*>(
            ObjectOperatorNew(sizeof(CObject)));
        ObjectCtorModel(limb, bodyPartModel, true);
        limb->SetMatrix(GetMatrix());
        if (limb->m_pMat) { limb->m_pMat->tx = spawnPos.x; limb->m_pMat->ty = spawnPos.y; limb->m_pMat->tz = spawnPos.z; }
        limb->m_vecMoveSpeed = velocity;
        limb->m_vecTurnSpeed =
            CVector(randomRange(-0.04f, 0.12f),
                    randomRange(-0.04f, 0.12f),
                    randomRange(-0.04f, 0.12f));
        At<uint8>(limb, 0x19C) = 3;
        if (limb->m_pMat) limb->m_pMat->UpdateRW();
        limb->UpdateRwFrame();
        At<uint32>(limb, 0x64) &= ~0x40000u;
        ++CObject::nNoTempObjects;
        CWorld::Add(limb);
    }
    --m_HarvesterTimer;
    if (CLocalisation::Blood() && m_HarvesterTimer % 3 == 0) {
        FxPrtMult_c mult(0.15f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
        At<FxSystem_c*>(&g_fx, 0x10)
            ->AddParticle(reinterpret_cast<RwV3d*>(&spawnPos),
                          reinterpret_cast<RwV3d*>(&velocity), 0.0f,
                          &mult, 1.0f, 1.0f, 1.0f, 1);
    }
}

// 0x676588
void CAutomobile::TankControl() {
    if (m_nModelIndex == 564 && GetStatus() == 8) {
        if (CPad::GetPad(0)->CarGunJustDown() &&
            CTimer::m_snTimeInMilliseconds >
                At<uint32>(this, 0x6A0) + TIGER_GUNFIRE_RATE) {
            alignas(8) uint8 weapon[0x30];
            WeaponCtor(weapon, 38, 5000);
            CVector tigerPos = TIGER_GUN_POS;
            CVector point = GetMatrix() *
                            CVector(tigerPos.x + CTimer::ms_fTimeStep *
                                                     m_vecMoveSpeed.x,
                                    tigerPos.y + CTimer::ms_fTimeStep *
                                                     m_vecMoveSpeed.y,
                                    tigerPos.z + CTimer::ms_fTimeStep *
                                                     m_vecMoveSpeed.z);
            WeaponFireInstantHit(weapon, this, &point, &point,
                                 nullptr, nullptr, nullptr, false,
                                 true);
            float direction[2] = {0.0f, 0.1f};
            WeaponAddGunshell(weapon, this, point, direction,
                              0.025f);
            AudioEngine.ReportWeaponEvent(0x5F, static_cast<eWeaponType>(38), this);
            At<uint32>(this, 0x6A0) =
                CTimer::m_snTimeInMilliseconds;
        }
        return;
    }
    if (GetStatus() != 0 || m_nModelIndex != 432)
        return;
    if (CGameLogic::GameState != 0 || !pDriver ||
        !pDriver->IsPlayer())
        return;
    CPad* pad = static_cast<CPlayerPed*>(pDriver)
                    ->GetPadFromPlayer();
    if (!pad)
        return;
    const float pi = 3.1415927f, twoPi = 6.2831855f;
    if (At<uint16>(&TheCamera, 0x2B8) != 3) {
        GunOrientation -= static_cast<float>(
                              pad->GetCarGunLeftRight(false, false)) *
                          CTimer::ms_fTimeStep * 0.015f / 128.0f;
        GunElevation += static_cast<float>(
                            pad->GetCarGunUpDown(false, this, 0.0f,
                                                 false)) *
                        CTimer::ms_fTimeStep * 0.005f / 128.0f;
    } else {
        CVector front = At<CVector>(&TheCamera, 0x2C0);
        const CMatrix& mat = GetMatrix();
        CVector local(mat.xx * front.x + mat.yx * front.y +
                          mat.zx * front.z,
                      mat.xy * front.x + mat.yy * front.y +
                          mat.zy * front.z,
                      mat.xz * front.x + mat.yz * front.y +
                          mat.zz * front.z);
        float vertical = std::atan2(-local.x, local.y);
        float horizontal =
            std::atan2(local.z, std::sqrt(local.x * local.x +
                                          local.y * local.y)) +
            0.2617994f;
        if (vertical < GunOrientation - pi)
            vertical += twoPi;
        else if (vertical > GunOrientation + pi)
            vertical -= twoPi;
        float diff = vertical - GunOrientation;
        float step = CTimer::ms_fTimeStep * 0.015f;
        if (diff < -step)
            GunOrientation -= step;
        else if (diff > step)
            GunOrientation += step;
        diff = horizontal - GunElevation;
        step = CTimer::ms_fTimeStep * 0.005f;
        if (diff > step)
            GunElevation += step;
        else if (diff >= -step)
            GunElevation = horizontal;
        else
            GunElevation -= step;
    }
    if (GunOrientation > pi)
        GunOrientation -= twoPi;
    else if (GunOrientation < -pi)
        GunOrientation += twoPi;
    const float maxElevation = 0.6108653f;
    const float minElevation = -0.12217306f;
    if (GunElevation > maxElevation) {
        GunElevation = maxElevation;
    } else if (GunOrientation > 1.5707964f ||
               GunOrientation < -1.5707964f) {
        float cosVertical = std::cos(GunOrientation) * 1.3f;
        float elevation = -0.05235988f;
        if (cosVertical >= -1.0f)
            elevation = minElevation -
                        cosVertical * (elevation - minElevation);
        if (elevation > GunElevation)
            GunElevation = elevation;
    } else if (GunElevation < minElevation) {
        GunElevation = minElevation;
    }
    if (!pad->CarGunJustDown())
        return;
    uint8* playerInfo =
        CWorld::Players + CWorld::PlayerInFocus * 0x1D8;
    if (CTimer::m_snTimeInMilliseconds <=
        At<uint32>(playerInfo, 0x188) + 800)
        return;
    At<uint32>(playerInfo, 0x188) = CTimer::m_snTimeInMilliseconds;
    CVector point(std::sin(-GunOrientation),
                  std::cos(GunOrientation), std::sin(GunElevation));
    const CMatrix& mat = GetMatrix();
    point = CVector(mat.xx * point.x + mat.xy * point.y +
                        mat.xz * point.z,
                    mat.yx * point.x + mat.yy * point.y +
                        mat.yz * point.z,
                    mat.zx * point.x + mat.zy * point.y +
                        mat.zz * point.z);
    CVector turretPos;
    if (m_aCarNodes[22]) {
        RwMatrixTag* ltm = RwFrameGetLTM(m_aCarNodes[22]);
        turretPos = CVector(At<float>(ltm, 0x30),
                            At<float>(ltm, 0x34),
                            At<float>(ltm, 0x38));
        CVector pos = GetPosition();
        CVector speed = GetSpeed(CVector(turretPos.x - pos.x,
                                         turretPos.y - pos.y,
                                         turretPos.z - pos.z));
        turretPos.x += speed.x * CTimer::ms_fTimeStep;
        turretPos.y += speed.y * CTimer::ms_fTimeStep;
        turretPos.z += speed.z * CTimer::ms_fTimeStep;
    } else {
        turretPos = GetMatrix() * CVector(0.0f, 0.0f, 0.0f);
    }
    CVector pos = GetPosition();
    CVector distance(turretPos.x - pos.x, turretPos.y - pos.y,
                     turretPos.z - pos.z);
    ApplyForce(CVector(point.x * -0.1f * m_fMass,
                       point.y * -0.1f * m_fMass,
                       point.z * -0.1f * m_fMass),
               distance, true);
    CVector endPoint(turretPos.x + point.x * 60.0f,
                     turretPos.y + point.y * 60.0f,
                     turretPos.z + point.z * 60.0f);
    WeaponDoTankDoomAiming(this, pDriver, &turretPos, &endPoint);
    CColPoint colPoint;
    CEntity* entity = nullptr;
    CWorld::pIgnoreEntity = this;
    CWorld::ProcessLineOfSight(turretPos, endPoint, colPoint, entity,
                               true, true, true, true, true, true,
                               false, false);
    CWorld::pIgnoreEntity = nullptr;
    CVector explosionPos = endPoint;
    if (entity) {
        explosionPos = CVector(
            colPoint.m_vecPosition.x -
                (colPoint.m_vecPosition.x - turretPos.x) * 0.04f,
            colPoint.m_vecPosition.y -
                (colPoint.m_vecPosition.y - turretPos.y) * 0.04f,
            colPoint.m_vecPosition.z -
                (colPoint.m_vecPosition.z - turretPos.z) * 0.04f);
    }
    CExplosion::AddExplosion(nullptr, FindPlayerPed(-1),
                             static_cast<eExplosionType>(7),
                             explosionPos, 0, true, -1.0f, false);
    CVector target(explosionPos.x - turretPos.x,
                   explosionPos.y - turretPos.y,
                   explosionPos.z - turretPos.z);
    g_fx.TriggerTankFire(turretPos, target);
}

// 0x6F05A8
void CAutomobile::FireTruckControl(CFire* fire) {
    const float pi = 3.1415927f, twoPi = 6.2831855f;
    bool playerVehicle = this == FindPlayerVehicle(-1, false);
    if (!playerVehicle) {
        if (GetStatus() != 4 || !fire)
            return;
        CVector firePos = At<CVector>(fire, 0x10);
        CVector pos = GetPosition();
        float shootDir =
            std::atan2(-(firePos.x - pos.x), firePos.y - pos.y);
        const CMatrix& mat = GetMatrix();
        float heading = std::atan2(-mat.xy, mat.yy);
        if (shootDir > heading + pi)
            shootDir -= twoPi;
        else if (shootDir < heading - pi)
            shootDir += twoPi;
        float vertical = shootDir - heading;
        if (vertical > GunOrientation + pi)
            vertical -= twoPi;
        else if (vertical < GunOrientation - pi)
            vertical += twoPi;
        float diff = vertical - GunOrientation;
        float step = CTimer::ms_fTimeStep * 0.01f;
        if (std::fabs(diff) >= step)
            GunOrientation += diff <= 0.0f ? -step : step;
        GunElevation =
            std::sin(static_cast<float>(
                         CTimer::m_snTimeInMilliseconds % 4096) *
                     0.0015339808f) *
            0.15f;
    } else {
        if (At<uint16>(&TheCamera, 0x2B8) != 3) {
            CPad* pad = CPad::GetPad(0);
            GunOrientation -=
                static_cast<float>(
                    pad->GetCarGunLeftRight(false, false)) *
                CTimer::ms_fTimeStep * 0.05f / 128.0f;
            GunElevation +=
                static_cast<float>(
                    pad->GetCarGunUpDown(false, this, 0.0f, false)) *
                (CTimer::ms_fTimeStep / 50.0f) / 128.0f;
        } else {
            CVector front = At<CVector>(&TheCamera, 0x2C0);
            const CMatrix& mat = GetMatrix();
            CVector local(mat.xx * front.x + mat.yx * front.y +
                              mat.zx * front.z,
                          mat.xy * front.x + mat.yy * front.y +
                              mat.zy * front.z,
                          mat.xz * front.x + mat.yz * front.y +
                              mat.zz * front.z);
            float vertical = std::atan2(-local.x, local.y);
            float horizontal =
                std::atan2(local.z, std::sqrt(local.x * local.x +
                                              local.y * local.y)) +
                (m_nModelIndex == 601 ? 0.3840f : 0.2617994f);
            if (vertical > GunOrientation + pi)
                vertical -= twoPi;
            else if (vertical < GunOrientation - pi)
                vertical += twoPi;
            float diff = vertical - GunOrientation;
            float step = CTimer::ms_fTimeStep * 0.05f;
            if (diff > step)
                GunOrientation += step;
            else if (diff < -step)
                GunOrientation -= step;
            diff = horizontal - GunElevation;
            step = CTimer::ms_fTimeStep / 50.0f;
            if (diff > step)
                GunElevation += step;
            else if (diff < -step)
                GunElevation -= step;
        }
        if (GunOrientation > pi)
            GunOrientation -= twoPi;
        else if (GunOrientation < -pi)
            GunOrientation += twoPi;
        float minElevation =
            m_nModelIndex == 601 ? -0.1745329f : -0.34906587f;
        float maxElevation =
            m_nModelIndex == 601 ? 0.6108653f : 0.34906587f;
        if (GunElevation < minElevation)
            GunElevation = minElevation;
        else if (GunElevation > maxElevation)
            GunElevation = maxElevation;
        if (!CPad::GetPad(0)->GetCarGunFired(false, false))
            return;
    }
    CVector turretPos;
    if (m_aCarNodes[20]) {
        RwMatrixTag* ltm = RwFrameGetLTM(m_aCarNodes[20]);
        turretPos = CVector(At<float>(ltm, 0x30),
                            At<float>(ltm, 0x34),
                            At<float>(ltm, 0x38));
    } else {
        turretPos = GetMatrix() * CVector(0.0f, 1.5f, 1.8f);
    }
    CVector point(-std::sin(GunOrientation) *
                      std::cos(GunElevation),
                  std::cos(GunOrientation) *
                      std::cos(GunElevation),
                  std::sin(GunElevation));
    const CMatrix& mat = GetMatrix();
    point = CVector(mat.xx * point.x + mat.xy * point.y +
                        mat.xz * point.z,
                    mat.yx * point.x + mat.yy * point.y +
                        mat.yz * point.z,
                    mat.zx * point.x + mat.zy * point.y +
                        mat.zz * point.z);
    if (m_aCarNodes[20]) {
        float distance = m_nModelIndex == 601 ? 2.0f : 1.2f;
        turretPos.x += point.x * distance;
        turretPos.y += point.y * distance;
        turretPos.z += point.z * distance;
        CVector pos = GetPosition();
        CVector speed = GetSpeed(CVector(turretPos.x - pos.x,
                                         turretPos.y - pos.y,
                                         turretPos.z - pos.z));
        turretPos.x += speed.x * CTimer::ms_fTimeStep;
        turretPos.y += speed.y * CTimer::ms_fTimeStep;
        turretPos.z += speed.z * CTimer::ms_fTimeStep;
    }
    point.z += static_cast<float>(std::rand() & 15) * 0.001f;
    float pointScale = m_nModelIndex == 601 ? 0.4f : 0.5f;
    CVector endPoint(m_vecMoveSpeed.x + point.x * pointScale,
                     m_vecMoveSpeed.y + point.y * pointScale,
                     m_vecMoveSpeed.z * 0.3f + point.z * pointScale);
    CWaterCannons::UpdateOne(
        static_cast<uint32>(reinterpret_cast<uintptr_t>(this)),
        &turretPos, &endPoint);
}

// 0x66F384
void CAutomobile::HydraulicControl() {
    if (GetStatus() == 4) {
        if (VehicleCreatedBy != 2 || m_nSpecialColModel < 0)
            return;
    } else if (GetStatus() != 0) {
        return;
    }
    if (hFlagsLocal & 0x80000) // hydraulic none
        return;
    CPlayerPed* driver = nullptr;
    if (GetStatus() == 0) {
        if (pDriver && pDriver->IsPlayer())
            driver = static_cast<CPlayerPed*>(pDriver);
        if (CGameLogic::GameState != 0)
            return;
    }
    if (!GetSpecialColModel())
        return;
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    float wheelRadius = modelInfo->m_wheelScale * 0.5f;
    CCollisionData* colData =
        m_aSpecialColModel[m_nSpecialColModel].m_pColData;
    tHydraulicData& hydraulic =
        m_aSpecialHydraulicData[m_nSpecialColModel];
    float normalUpper = hydraulic.fStdUpper;
    float normalLower = hydraulic.fStdLower;
    float extendedUpper = hydraulic.fJackedUpper;
    float extendedLower = hydraulic.fJackedLower;
    float normalSpring = normalUpper - normalLower;
    float extendedSpring = extendedUpper - extendedLower;
    if (extendedUpper >= 100.0f) {
        float minZ = 0.0f;
        for (int32 i = 0; i < colData->m_nNoOfSpheres; ++i) {
            CColSphere& sphere = colData->m_pSphereArray[i];
            float z = sphere.m_vecCentre.z - sphere.m_fRadius;
            if (z < minZ)
                minZ = z;
        }
        CVector wheelPos;
        modelInfo->GetWheelPosn(0, wheelPos, false);
        float limitExtend = minZ - wheelPos.z;
        normalLower = pHandling->fSuspensionLowerLimit;
        normalUpper = pHandling->fSuspensionUpperLimit;
        normalSpring = normalUpper - normalLower;
        if (hFlagsLocal & 0x40000)
            normalSpring *= 1.5f;
        normalUpper = normalSpring + normalLower;
        hydraulic.fStdUpper = normalUpper;
        hydraulic.fStdLower = normalLower;
        float extend = (hFlagsLocal & 0x40000) ? 0.4f : 0.2f;
        extendedUpper = normalUpper - extend;
        extendedLower = normalLower - extend;
        if (extendedUpper < limitExtend)
            extendedUpper = limitExtend;
        extendedSpring = extendedUpper - extendedLower;
        hydraulic.fJackedUpper = extendedUpper;
        hydraulic.fJackedLower = extendedLower;
        float idleOffset = 0.15f * normalSpring;
        hydraulic.fStoppedUpper =
            normalUpper - idleOffset;
        hydraulic.fStoppedLower =
            normalLower + idleOffset;
        float wheelHeight = limitExtend + wheelRadius - 0.1f;
        if (wheelHeight <
            hydraulic.fStoppedLower) {
            float height =
                hydraulic.fStoppedLower -
                wheelHeight;
            hydraulic.fStoppedUpper -= height;
            hydraulic.fStoppedLower -= height;
        }
    }
    bool setPrevRatio = false;
    if (m_nSuspensionHydraulics >= 20 || fPrevSpeed <= 0.02f ||
        m_fGasPedal == 0.0f) {
        if (m_nSuspensionHydraulics &&
            m_nSuspensionHydraulics < 61 && fPrevSpeed < 0.01f) {
            --m_nSuspensionHydraulics;
            if (m_nSuspensionHydraulics == 1)
                AudioAddEvent(&m_VehicleAudioEntity, 0x62, 0.0f);
        }
    } else if (m_nSuspensionHydraulics) {
        ++m_nSuspensionHydraulics;
    } else {
        m_nSuspensionHydraulics = 20;
        AudioAddEvent(&m_VehicleAudioEntity, 0x61, 0.0f);
        setPrevRatio = true;
    }
    bool triggered = false;
    float wheelPositions[4];
    float suspensionChange[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    CVector pos;
    if (driver && driver->GetPadFromPlayer()->HornJustDown()) {
        bool extend = m_nSuspensionHydraulics < 500;
        m_nSuspensionHydraulics = extend ? 500 : 60;
        float spring = extend ? extendedSpring : normalSpring;
        float upper = extend ? extendedUpper : normalUpper;
        float lineLength = spring + wheelRadius;
        for (int32 i = 0; i < 4; ++i) {
            CColLine& line = colData->m_pLineArray[i];
            wheelPositions[i] =
                line.m_vecStart.z -
                m_fLineLength[i] * m_aWheelRatios[i];
            modelInfo->GetWheelPosn(i, pos, false);
            pos.z += upper;
            line.m_vecStart = pos;
            pos.z -= lineLength;
            line.m_vecEnd = pos;
            m_fSuspensionLength[i] = spring;
            m_fLineLength[i] = lineLength;
            if (m_aWheelRatios[i] < 1.0f) {
                float compressed =
                    (line.m_vecStart.z - wheelPositions[i]) /
                    lineLength;
                m_aWheelRatios[i] =
                    compressed < 1.0f ? compressed : 1.0f;
            }
        }
        AudioAddEvent(&m_VehicleAudioEntity, extend ? 0x60 : 0x5F, 0.0f);
        triggered = true;
    }
    if (!triggered) {
        if (GetStatus() == 4) {
            for (int32 i = 0; i < 4; ++i)
                suspensionChange[i] =
                    hydraulic.aScriptControl[i];
        } else if (driver &&
                   !driver->GetPadFromPlayer()
                        ->GetHydraulicJump()) {
            float leftRight = static_cast<float>(
                driver->GetPadFromPlayer()->GetCarGunLeftRight(
                    false, false));
            float upDown = static_cast<float>(
                driver->GetPadFromPlayer()->GetCarGunUpDown(
                    false, this, 0.0f, false));
            float jumpFactor =
                std::sqrt(upDown * upDown + leftRight * leftRight) *
                1.5f / 128.0f;
            float angle = std::atan2(leftRight, upDown) - 0.7853982f;
            float rearRight = std::cos(angle) * jumpFactor;
            float frontRight = std::sin(angle) * jumpFactor;
            suspensionChange[0] = rearRight < 0.0f ? -rearRight : 0.0f;
            suspensionChange[1] = frontRight < 0.0f ? -frontRight : 0.0f;
            suspensionChange[2] = frontRight > 0.0f ? frontRight : 0.0f;
            suspensionChange[3] = rearRight > 0.0f ? rearRight : 0.0f;
        }
        float maxDelta = 0.0f;
        bool allZero = suspensionChange[0] == 0.0f &&
                       suspensionChange[1] == 0.0f &&
                       suspensionChange[2] == 0.0f &&
                       suspensionChange[3] == 0.0f;
        if (m_nSuspensionHydraulics < 500) {
            if (allZero) {
                if (m_nSuspensionHydraulics == 0) {
                    normalUpper =
                        hydraulic.fStoppedUpper;
                    normalLower =
                        hydraulic.fStoppedLower;
                    normalSpring = normalUpper - normalLower;
                }
            } else {
                if (m_nSuspensionHydraulics == 0)
                    for (float& change : suspensionChange)
                        change = 0.0f;
                m_nSuspensionHydraulics = 60;
            }
        } else if (m_nSuspensionHydraulics < 504) {
            ++m_nSuspensionHydraulics;
        }
        for (int32 i = 0; i < 4; ++i) {
            CColLine& line = colData->m_pLineArray[i];
            if (suspensionChange[i] > 1.0f)
                suspensionChange[i] = 1.0f;
            float spring, upper;
            if (m_nSuspensionHydraulics < 500) {
                spring = (extendedSpring - normalSpring) *
                             suspensionChange[i] +
                         normalSpring;
                upper = (extendedUpper - normalUpper) *
                            suspensionChange[i] +
                        normalUpper;
            } else {
                spring = (normalSpring - extendedSpring) *
                             suspensionChange[i] +
                         extendedSpring;
                upper = (normalUpper - extendedUpper) *
                            suspensionChange[i] +
                        extendedUpper;
            }
            float lineLength = spring + wheelRadius;
            wheelPositions[i] =
                line.m_vecStart.z -
                m_fLineLength[i] * m_aWheelRatios[i];
            modelInfo->GetWheelPosn(i, pos, false);
            pos.z += upper;
            line.m_vecStart = pos;
            pos.z -= lineLength;
            float delta = std::fabs(pos.z - line.m_vecEnd.z);
            if (delta > maxDelta)
                maxDelta = delta;
            line.m_vecEnd = pos;
            m_fLineLength[i] = lineLength;
            m_fSuspensionLength[i] = spring;
            if (m_aWheelRatios[i] < 1.0f) {
                float compressed =
                    (line.m_vecStart.z - wheelPositions[i]) /
                    lineLength;
                m_aWheelRatios[i] =
                    compressed < 1.0f ? compressed : 1.0f;
            }
        }
        float limitDiff = extendedLower - normalLower;
        if (limitDiff != 0.0f &&
            std::fabs(maxDelta / limitDiff) > 0.01f) {
            float f = (limitDiff + maxDelta) * 0.5f / limitDiff;
            f = Clamp(f, 0.0f, 1.0f);
            if (f < 0.4f || f > 0.6f)
                setPrevRatio = true;
            if (f < 0.5f - CTimer::ms_fTimeStep * 0.05f)
                AudioAddEvent(&m_VehicleAudioEntity, 0x5F, 0.0f);
            else if (f > CTimer::ms_fTimeStep * 0.05f + 0.5f)
                AudioAddEvent(&m_VehicleAudioEntity, 0x60, 0.0f);
            else if (f > CTimer::ms_fTimeStep * 0.025f + 0.5f)
                AudioAddEvent(&m_VehicleAudioEntity, 0x5F, 0.0f);
        }
    }
    if (setPrevRatio || triggered) {
        for (int32 i = 0; i < 4; ++i) {
            float t = 1.0f - m_fSuspensionLength[i] /
                                 m_fLineLength[i];
            m_aRatioHistory[i] =
                (m_aWheelRatios[i] - t) / (1.0f - t);
        }
    }
    for (float& wheel : hydraulic.aScriptControl)
        wheel = 0.0f;
}

// 0x66FF88
bool CAutomobile::UpdateMovingCollision(float angle) {
    bool hasMisc = m_nModelIndex == 406 || m_nModelIndex == 486 ||
                   m_nModelIndex == 443 || m_nModelIndex == 592 ||
                   m_nModelIndex == 530;
    if (hasMisc)
        m_nOldSuspensionHydraulics = m_nSuspensionHydraulics;
    CPad* pad = nullptr;
    if (GetStatus() == 0) {
        if (!pDriver || !pDriver->IsPlayer() ||
            CGameLogic::GameState != 0)
            return false;
        pad = static_cast<CPlayerPed*>(pDriver)->GetPadFromPlayer();
    } else if (VehicleCreatedBy != 2 || angle < 0.0f ||
               (!hasMisc && m_nModelIndex != 544)) {
        return false;
    }
    if (m_nModelIndex == 524 || m_nModelIndex == 544) {
        m_nOldSuspensionHydraulics = m_nSuspensionHydraulics;
        if (angle >= 0.0f) {
            m_nSuspensionHydraulics = static_cast<uint16>(
                angle * DEFAULT_COLLISION_EXTENDLIMIT);
            return false;
        }
        if (!pad)
            return false;
        int32 upDown = pad->GetCarGunUpDown(false, this, 0.0f, false);
        if (upDown < -10) {
            int32 value = m_nSuspensionHydraulics -
                          static_cast<int32>(
                              2.0f * (static_cast<float>(upDown) /
                                      128.0f) *
                              10.0f * CTimer::ms_fTimeStep);
            m_nSuspensionHydraulics = static_cast<uint16>(
                value < DEFAULT_COLLISION_EXTENDLIMIT
                    ? value
                    : DEFAULT_COLLISION_EXTENDLIMIT);
            return false;
        }
        if (!m_nSuspensionHydraulics)
            return false;
        int32 value = m_nSuspensionHydraulics -
                      static_cast<int32>(
                          (static_cast<float>(upDown + 100) * 10.0f *
                           CTimer::ms_fTimeStep) /
                          128.0f);
        m_nSuspensionHydraulics =
            static_cast<uint16>(value < 0 ? 0 : value);
        return false;
    }
    CColModel& modelCol = ModelInfo(this)->GetColModel();
    CCollisionData* colData = modelCol.m_pColData;
    if (!GetSpecialColModel())
        return false;
    CColModel& special = m_aSpecialColModel[m_nSpecialColModel];
    CCollisionData* specialData = special.m_pColData;
    m_nOldSuspensionHydraulics = m_nSuspensionHydraulics;
    if (angle < 0.0f) {
        if (!pad ||
            std::abs(pad->GetCarGunUpDown(false, this, 0.0f,
                                          false)) <= 10)
            return false;
        float mult = 10.0f;
        if (m_nModelIndex == 530)
            mult *= pad->GetCarGunUpDown(false, this, 0.0f, false) >= 0
                        ? -2.0f
                        : -1.0f;
        int32 value = m_nSuspensionHydraulics +
                      static_cast<int32>(
                          (static_cast<float>(
                               pad->GetCarGunUpDown(false, this,
                                                    0.0f, false)) /
                           128.0f) *
                          mult * CTimer::ms_fTimeStep);
        m_nSuspensionHydraulics = static_cast<uint16>(Clamp(
            static_cast<float>(value), 0.0f,
            static_cast<float>(DEFAULT_COLLISION_EXTENDLIMIT)));
    } else {
        m_nSuspensionHydraulics = static_cast<uint16>(
            angle * DEFAULT_COLLISION_EXTENDLIMIT);
    }
    CMatrix rotation;
    RwFrame* node = nullptr;
    if (m_nModelIndex == 443) {
        node = m_aCarNodes[20];
        if (node)
            rotation.SetRotateX(m_nSuspensionHydraulics * 0.0002f);
    } else if (m_nModelIndex == 406 &&
               m_nAutomobileFlags.bIsMonsterTruck) {
        node = m_aCarNodes[22];
        if (node)
            rotation.SetRotateX(m_nSuspensionHydraulics *
                                DumperColAngleMult);
    } else if (m_nModelIndex == 592) {
        node = m_aCarNodes[24];
        if (node)
            rotation.SetRotateX(m_nSuspensionHydraulics *
                                AndromColAngleMult);
    } else if (m_nModelIndex == 530) {
        node = m_aCarNodes[20];
        if (node)
            rotation.SetTranslate(
                0.0f, 0.0f, m_nSuspensionHydraulics * 0.0006f);
    } else if (m_nModelIndex == 486) {
        node = m_aCarNodes[20];
        if (node)
            rotation.SetRotateX(m_nSuspensionHydraulics * -0.0001f);
    }
    CVector componentPos(0.0f, 0.0f, 0.0f);
    if (node && m_nModelIndex != 530) {
        componentPos = CVector(node->modelling.pos.x,
                               node->modelling.pos.y,
                               node->modelling.pos.z);
    }
    float minZ = 1000.0f, maxZ = -1000.0f;
    for (int32 i = 0; i < specialData->m_nNoOfTriangles; ++i) {
        auto& specialTri = specialData->m_pTriangleArray[i];
        if (specialTri.m_nSurfaceType != 0x3D)
            continue;
        auto& tri = colData->m_pTriangleArray[i];
        for (int32 v = 0; v < 3; ++v) {
            int32 vertexIndex = v == 0 ? tri.m_nIndex1
                                       : (v == 1 ? tri.m_nIndex2
                                                 : tri.m_nIndex3);
            CVector vertex = At<CVector>(
                colData->m_pTriCompressedVectorArray,
                vertexIndex * sizeof(CVector));
            CVector distance(vertex.x - componentPos.x,
                             vertex.y - componentPos.y,
                             vertex.z - componentPos.z);
            vertex = rotation * distance;
            vertex.x += componentPos.x;
            vertex.y += componentPos.y;
            vertex.z += componentPos.z;
            int32 specialIndex =
                v == 0 ? specialTri.m_nIndex1
                       : (v == 1 ? specialTri.m_nIndex2
                                 : specialTri.m_nIndex3);
            At<CVector>(specialData->m_pTriCompressedVectorArray,
                        specialIndex * sizeof(CVector)) = vertex;
            if (vertex.z > maxZ)
                maxZ = vertex.z;
            else if (vertex.z < minZ)
                minZ = vertex.z;
        }
    }
    if (specialData->m_pTrianglePlaneArray) {
        for (int32 i = 0; i < specialData->m_nNoOfTriangles; ++i)
            specialData->m_pTrianglePlaneArray[i].Set(
                reinterpret_cast<CVector*>(
                    specialData->m_pTriCompressedVectorArray),
                specialData->m_pTriangleArray[i]);
    }
    for (int32 i = 0; i < specialData->m_nNoOfSpheres; ++i) {
        CColSphere& specialSphere = specialData->m_pSphereArray[i];
        if (specialSphere.m_data.m_nSurfaceType != 0x3D)
            continue;
        CColSphere& sphere = colData->m_pSphereArray[i];
        CVector distance(sphere.m_vecCentre.x - componentPos.x,
                         sphere.m_vecCentre.y - componentPos.y,
                         sphere.m_vecCentre.z - componentPos.z);
        specialSphere.m_vecCentre = rotation * distance;
        specialSphere.m_vecCentre.x += componentPos.x;
        specialSphere.m_vecCentre.y += componentPos.y;
        specialSphere.m_vecCentre.z += componentPos.z;
        float sphereMax =
            specialSphere.m_vecCentre.z + specialSphere.m_fRadius;
        float sphereMin =
            specialSphere.m_vecCentre.z - specialSphere.m_fRadius;
        if (sphereMax > maxZ)
            maxZ = sphereMax;
        else if (sphereMin < minZ)
            minZ = sphereMin;
    }
    if (modelCol.m_boxBound.m_vecMax.z < maxZ)
        special.m_boxBound.m_vecMax.z = maxZ;
    if (modelCol.m_boxBound.m_vecMin.z > minZ)
        special.m_boxBound.m_vecMin.z = minZ;
    return true;
}

// 0x67CCFC
void CAutomobile::ProcessControlInputs(uint8 playerNum) {
    CPad* pad = CPad::GetPad(playerNum);
    bool autoHandbrake = false;
    if (pDriver) {
        void* taskManager = At<void*>(pDriver, 0x2A0);
        if (!TaskManagerFindActive(taskManager, 0x17) &&
            !TaskManagerFindActive(taskManager, 0x18)) {
            if (pad->GetExitVehicle() ||
                At<uint8>(pDriver, 0x5C) == 0x39 ||
                TaskManagerFindActive(taskManager, 0x2C) ||
                TaskManagerFindActive(taskManager, 0x2D))
                autoHandbrake = true;
        }
    }
    At<uint8>(this, 0x56B) =
        (At<uint8>(this, 0x56B) & ~0x20) |
        ((autoHandbrake || pad->GetHandBrake()) ? 0x20 : 0);
    float rawSteer = At<float>(this, 0x5F4);
    rawSteer += (-static_cast<float>(pad->GetSteeringLeftRight()) /
                     128.0f -
                 rawSteer) /
                5.0f * CTimer::ms_fTimeStep;
    At<float>(this, 0x5F4) = Clamp(rawSteer, -1.0f, 1.0f);
    const CMatrix& mat = GetMatrix();
    float forwardSpeed = m_vecMoveSpeed.x * mat.xy +
                         m_vecMoveSpeed.y * mat.yy +
                         m_vecMoveSpeed.z * mat.zy;
    if (autoHandbrake) {
        m_fGasPedal = 0.0f;
        m_fBrakePedal = 1.0f;
    } else {
        int32 value = pad->GetAccelerate() - pad->GetBrake();
        if (!value && pDriver) {
            void* taskManager = At<void*>(pDriver, 0x2A0);
            void* task = TaskManagerSimplest(taskManager);
            if (task && At<uint16>(&TheCamera, 0x2B8) == 0x35)
                value = At<uint8>(pad, 0x11) - At<uint8>(pad, 0x10);
        }
        float gasInput = static_cast<float>(value) / 255.0f;
        if (value < 0 && m_nModelIndex == 539)
            gasInput = static_cast<float>(value) * 0.3f / 255.0f;
        if (m_nVehicleFlags.bEngineOn &&
            ((At<uint64>(this, 0x568) >> 40) & 1))
            gasInput = 0.0f;
        if (std::fabs(forwardSpeed) < 0.01f) {
            if (pad->GetAccelerate() > 150 && pad->GetBrake() > 150) {
                nBrakesOn = 1;
                m_fGasPedal = pad->GetAccelerate() / 255.0f;
                m_fBrakePedal = pad->GetBrake() / 255.0f;
            } else {
                m_fGasPedal = gasInput;
                m_fBrakePedal = 0.0f;
            }
        } else if (forwardSpeed >= 0.0f) {
            if (gasInput < 0.0f) {
                m_fGasPedal = 0.0f;
                m_fBrakePedal = -gasInput;
            } else {
                m_fGasPedal = gasInput;
                m_fBrakePedal = 0.0f;
            }
        } else if (gasInput >= 0.0f &&
                   (m_fGasPedal <= 0.5f || forwardSpeed <= -0.15f)) {
            m_fGasPedal = 0.0f;
            m_fBrakePedal = gasInput;
        } else {
            m_fGasPedal = gasInput;
            m_fBrakePedal = 0.0f;
        }
    }
    if (m_fGasPedal != 0.0f && pDriver) {
        CVector direction(mat.xy, mat.yy, mat.zy);
        if (m_fGasPedal < 0.0f) {
            direction.x = -direction.x;
            direction.y = -direction.y;
            direction.z = -direction.z;
        }
        if (!CGameLogic::IsPlayerAllowedToGoInThisDirection(
                static_cast<CPlayerPed*>(pDriver), direction, 0.0f))
            m_fGasPedal = 0.0f;
    }
    float raw = At<float>(this, 0x5F4);
    m_fSteerAngle = pHandling->fSteeringLock * raw * std::fabs(raw) *
                    0.017453292f;
    if (pHandling->hFlags & 0x2000) {
        float second = At<float>(this, 0x604);
        At<float>(this, 0x604) =
            (At<uint8>(this, 0x56B) & 0x20)
                ? second + (-m_fSteerAngle - second) * 0.9f
                : second * 0.9f;
    }
    if (At<uint8>(this, 0x56C) & 0x10) {
        int32 random = RandomInRange(10.0f);
        uint8 state = At<uint8>(this, 0x5ED);
        if (state) {
            m_fSteerAngle += state == 1 ? 0.05f : -0.05f;
            if (random < 2)
                At<uint8>(this, 0x5ED) = 0;
        } else {
            At<uint8>(this, 0x5ED) =
                random < 2 ? 1 : (random < 4 ? 2 : 0);
        }
    }
    CPad* pad0 = CPad::GetPad(0);
    if ((At<uint8>(pad0, 0x1A0) && CGameLogic::SkipState != 2) ||
        At<uint8>(pad0, 0x1A1)) {
        At<uint8>(this, 0x56B) |= 0x20;
        m_fGasPedal = 0.0f;
        m_fBrakePedal = 1.0f;
        static_cast<CPlayerPed*>(FindPlayerPed(-1))->KeepAreaAroundPlayerClear();
        float speedSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                        m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                        m_vecMoveSpeed.z * m_vecMoveSpeed.z;
        if (speedSq >= 0.0784f) {
            float scale = 0.28f / std::sqrt(speedSq);
            m_vecMoveSpeed.x *= scale;
            m_vecMoveSpeed.y *= scale;
            m_vecMoveSpeed.z *= scale;
        }
    }
    if (At<uint8>(this, 0x56A) & 0x40) {
        At<uint8>(this, 0x56B) &= ~0x20;
        m_fBrakePedal = 0.05f;
        m_fGasPedal = 0.0f;
    }
}

// 0x68036C
void CAutomobile::ProcessSuspension() {
    float springLength[4];
    float dampingLimits[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    for (int32 i = 0; i < 4; ++i)
        springLength[i] = m_aWheelRatios[i];
    const CMatrix& mat = GetMatrix();
    float forwardSpeed = std::fabs(m_vecMoveSpeed.x * mat.xy +
                                   m_vecMoveSpeed.y * mat.yy +
                                   m_vecMoveSpeed.z * mat.zy);
    int32 loops = m_nModelIndex == 432 ? 3 : 1;
    CVector contactPoints[4], directions[4];
    for (int32 loop = 0; loop < loops; ++loop) {
        CVector pos = GetPosition();
        for (int32 i = 0; i < 4; ++i) {
            directions[i] = CVector(-mat.xz, -mat.yz, -mat.zz);
            if (springLength[i] < 1.0f) {
                CVector point = m_aWheelColPoints[i].m_vecPosition;
                contactPoints[i] = CVector(point.x - pos.x,
                                           point.y - pos.y,
                                           point.z - pos.z);
            } else {
                contactPoints[i] = CVector(0.0f, 0.0f, 0.0f);
            }
        }
        for (int32 i = 0; i < 4; ++i) {
            if (springLength[i] >= 1.0f)
                continue;
            float bias = pHandling->fSuspensionBias;
            if (i == 1 || i == 3)
                bias = 1.0f - bias;
            float force = pHandling->fSuspensionForce;
            if ((hFlagsLocal & 0x40000) && (hFlagsLocal & 0x20000)) {
                if ((hFlagsLocal & 0x800000) && GetStatus() == 4)
                    bias = 0.5f;
                if (forwardSpeed < 0.15f)
                    force *= 1.5f;
            }
            if (m_nModelIndex == 539)
                force *= std::fabs(At<float>(this, 0xBE4)) * 0.25f +
                         1.0f;
            if (CCheat::m_aCheatsActive[56] || m_nModelIndex == 539)
                ApplySpringCollision(force, directions[i],
                                     contactPoints[i], springLength[i],
                                     bias, dampingLimits[i]);
            else
                ApplySpringCollisionAlt(
                    force, directions[i], contactPoints[i],
                    springLength[i], bias,
                    m_aWheelColPoints[i].m_vecNormal,
                    dampingLimits[i]);
        }
        CVector contactSpeeds[4];
        for (int32 i = 0; i < 4; ++i) {
            contactSpeeds[i] = GetSpeed(contactPoints[i]);
            if (m_aGroundPhysicalPtrs[i]) {
                CVector other =
                    m_aGroundPhysicalPtrs[i]->GetSpeed(
                        m_aGroundOffsets[i]);
                contactSpeeds[i].x -= other.x;
                contactSpeeds[i].y -= other.y;
                contactSpeeds[i].z -= other.z;
            }
            if (m_aWheelRatios[i] < 1.0f &&
                m_aWheelColPoints[i].m_vecNormal.z > 0.35f) {
                CVector normal = m_aWheelColPoints[i].m_vecNormal;
                directions[i] =
                    CVector(-normal.x, -normal.y, -normal.z);
            }
        }
        for (int32 i = 0; i < 4; ++i) {
            float damping = pHandling->fSuspensionDamping;
            if ((hFlagsLocal & 0x20000) && damping > 0.1f &&
                forwardSpeed < 0.15f)
                damping = 0.1f;
            if (springLength[i] < 1.0f &&
                !m_nAutomobileFlags.bIsMonsterTruck)
                ApplySpringDampening(damping, dampingLimits[i],
                                     directions[i], contactPoints[i],
                                     contactSpeeds[i]);
        }
        if (m_nModelIndex != 432 || loops <= 1 || loop > 1)
            break;
        float dummy1, dummy2;
        int32 lineIndices[4];
        if (loop == 0) {
            lineIndices[0] = 4;
            lineIndices[1] = 7;
            lineIndices[2] = 8;
            lineIndices[3] = 11;
            springLength[0] = Door[4].m_fOpenAngle;
            dummy1 = Door[4].m_fClosedAngle;
            dummy2 = Door[4].m_fAngle;
            springLength[1] = Door[4].m_fPrevAngle;
            springLength[2] = Door[5].m_fOpenAngle;
            springLength[3] = Door[5].m_fPrevAngle;
        } else {
            dummy1 = Door[4].m_fOpenAngle;
            springLength[0] = Door[4].m_fClosedAngle;
            springLength[1] = Door[4].m_fAngle;
            dummy2 = Door[4].m_fPrevAngle;
            springLength[2] = Door[5].m_fClosedAngle;
            springLength[3] = Door[5].m_fAngle;
            lineIndices[0] = 5;
            lineIndices[1] = 6;
            lineIndices[2] = 9;
            lineIndices[3] = 10;
        }
        CCollisionData* colData = GetColModel().m_pColData;
        for (int32 i = 0; i < 4; ++i) {
            CVector point =
                colData->m_pLineArray[lineIndices[i]].m_vecStart;
            point.z -= m_fLineLength[i] * springLength[i];
            contactPoints[i] = CVector(
                mat.xx * point.x + mat.xy * point.y + mat.xz * point.z,
                mat.yx * point.x + mat.yy * point.y + mat.yz * point.z,
                mat.zx * point.x + mat.zy * point.y + mat.zz * point.z);
            float tension =
                1.0f - m_fSuspensionLength[i] / m_fLineLength[i];
            springLength[i] =
                (springLength[i] - tension) / (1.0f - tension);
        }
    }
    float speedThreshold = 0.02f;
    float rollForce = ROLL_ONTO_WHEELS_FORCE;
    if (GetStatus() != 0 && GetStatus() != 8) {
        speedThreshold *= 2.0f;
        rollForce *= 2.0f;
    }
    if (forwardSpeed >= speedThreshold)
        return;
    float direction = 0.0f;
    if (m_aWheelRatios[0] == 1.0f && m_aWheelRatios[1] == 1.0f &&
        (m_aWheelRatios[2] < 1.0f || m_aWheelRatios[3] < 1.0f))
        direction = 1.0f;
    else if (m_aWheelRatios[2] == 1.0f && m_aWheelRatios[3] == 1.0f &&
             (m_aWheelRatios[0] < 1.0f || m_aWheelRatios[1] < 1.0f))
        direction = -1.0f;
    if (direction == 0.0f)
        return;
    CVector right = CrossProduct(CVector(mat.xy, mat.yy, mat.zy),
                                 CVector(0.0f, 0.0f, 1.0f));
    if (std::fabs(right.x * mat.xx + right.y * mat.yx +
                  right.z * mat.zx) >= 0.6f)
        return;
    float maxX = ModelInfo(this)->GetColModel().m_boxBound.m_vecMax.x;
    ApplyTurnForce(CVector(mat.xz * direction * rollForce * m_fTurnMass,
                           mat.yz * direction * rollForce * m_fTurnMass,
                           mat.zz * direction * rollForce * m_fTurnMass),
                   CVector(mat.xx * maxX, mat.yx * maxX, mat.zx * maxX));
    ApplyMoveForce(CVector(-right.x * rollForce * m_fMass * direction,
                           -right.y * rollForce * m_fMass * direction,
                           -right.z * rollForce * m_fMass * direction));
}

// 0x67C60C
int32 CAutomobile::ProcessEntityCollision(CEntity* entity,
                                          CColPoint* outColPoints) {
    if (GetStatus() != 1)
        At<uint8>(this, 0x56C) |= 0x20;
    CCollisionData* colData = GetColModel().m_pColData;
    CCollisionData* otherData = entity->GetColModel().m_pColData;
    float touchDists[12];
    float originalRatios[4];
    for (int32 i = 0; i < 4; ++i) {
        touchDists[i] = m_aWheelRatios[i];
        originalRatios[i] = m_aWheelRatios[i];
    }
    auto extraRatio = [this](int32 index) -> float& {
        CDoor& door = Door[4 + index / 4];
        switch (index % 4) {
        case 0: return door.m_fOpenAngle;
        case 1: return door.m_fClosedAngle;
        case 2: return door.m_fAngle;
        default: return door.m_fPrevAngle;
        }
    };
    if (m_nModelIndex == 432)
        for (int32 i = 0; i < 8; ++i)
            touchDists[4 + i] = extraRatio(i);
    int8 savedLines = colData->m_nNoOfLines;
    uint32 physicalFlags = At<uint32>(this, 0x64);
    if ((physicalFlags & 0x1000) || (physicalFlags & 0x8000) ||
        entity->GetType() == 3 ||
        (m_nModelIndex == 539 && entity->GetType() == 2))
        colData->m_nNoOfLines = 0;
    bool hideTriangles = m_pTowingVehicle == entity ||
                         m_pVehicleBeingTowed == entity;
    int16 savedTriangles = colData->m_nNoOfTriangles;
    int16 savedOtherTriangles = otherData->m_nNoOfTriangles;
    if (hideTriangles)
        colData->m_nNoOfTriangles = otherData->m_nNoOfTriangles = 0;
    if (!m_pMat)
        AllocateMatrix();
    int32 numColPoints = 0;
    if (GetStatus() != 9) {
        numColPoints = CCollision::ProcessColModels(
            GetMatrix(), GetColModel(), entity->GetMatrix(),
            entity->GetColModel(), outColPoints, aAutomobileColPoints,
            touchDists, false);
    }
    if (hideTriangles) {
        colData->m_nNoOfTriangles = savedTriangles;
        otherData->m_nNoOfTriangles = savedOtherTriangles;
    }
    int32 processedWheels = 0;
    if (colData->m_nNoOfLines) {
        for (int32 i = 0; i < 4; ++i) {
            if (touchDists[i] >= 1.0f ||
                touchDists[i] >= m_aWheelRatios[i])
                continue;
            ++processedWheels;
            m_aWheelRatios[i] = touchDists[i];
            m_aWheelColPoints[i] = aAutomobileColPoints[i];
            At<uint8>(this, 0x640 + i) =
                aAutomobileColPoints[i].m_dataB.m_lighting;
            At<uint8>(this, 0x5F4 + 0x10) =
                aAutomobileColPoints[i].m_dataB.m_nSurfaceType;
            if (entity->GetType() == 2 || entity->GetType() == 4) {
                if (m_aGroundPhysicalPtrs[i] != entity) {
                    if (m_aGroundPhysicalPtrs[i])
                        CleanUpOldReference(
                            reinterpret_cast<CEntity**>(
                                &m_aGroundPhysicalPtrs[i]));
                    m_aGroundPhysicalPtrs[i] =
                        static_cast<CPhysical*>(entity);
                    entity->RegisterReference(
                        reinterpret_cast<CEntity**>(
                            &m_aGroundPhysicalPtrs[i]));
                }
                CVector entityPos = entity->GetPosition();
                CVector point = aAutomobileColPoints[i].m_vecPosition;
                m_aGroundOffsets[i] = CVector(point.x - entityPos.x,
                                              point.y - entityPos.y,
                                              point.z - entityPos.z);
                if (entity->GetType() == 2)
                    At<uint8>(this, 0x640 + i) =
                        At<uint8>(entity, 0x640 + i);
            } else if (entity->GetType() == 1) {
                At<CEntity*>(this, 0x5F0) = entity;
                At<uint8>(this, 0x4C) = At<uint8>(entity, 0x4C);
            }
        }
        if (m_nModelIndex == 432) {
            for (int32 i = 0; i < 8; ++i) {
                float& ratio = extraRatio(i);
                if (touchDists[4 + i] < ratio)
                    ratio = touchDists[4 + i];
            }
        }
    } else {
        colData->m_nNoOfLines = savedLines;
    }
    if (m_nModelIndex == 530 && entity->GetType() == 4 &&
        !m_nSuspensionHydraulics && !m_nOldSuspensionHydraulics) {
        int32 kept = 0;
        for (int32 i = 0; i < numColPoints; ++i) {
            if (aAutomobileColPoints[i].m_dataA.m_nSurfaceType != 0x3D)
                aAutomobileColPoints[kept++] = aAutomobileColPoints[i];
        }
        numColPoints = kept;
    }
    if (numColPoints <= 0 && processedWheels <= 0)
        return numColPoints;
    AddCollisionRecord(entity);
    if (entity->GetType() != 1)
        static_cast<CPhysical*>(entity)->AddCollisionRecord(this);
    if (numColPoints > 0 &&
        (entity->GetType() == 1 ||
         (entity->GetType() == 4 &&
          (At<uint32>(entity, 0x64) & 0x200000))))
        At<uint8>(this, 0x66) |= 0x20;
    if (processedWheels > 0 && entity->GetType() == 1 &&
        pHandling->fSuspensionHighSpdComDamp > 0.0f) {
        const CMatrix& mat = GetMatrix();
        float forwardSpeed = std::fabs(m_vecMoveSpeed.x * mat.xy +
                                       m_vecMoveSpeed.y * mat.yy +
                                       m_vecMoveSpeed.z * mat.zy);
        for (int32 i = 0; i < 4; ++i) {
            if (Damage.GetWheelStatus(i) != 0)
                continue;
            float historyRatio =
                m_aRatioHistory[i] +
                (1.0f - m_aRatioHistory[i]) *
                    (1.0f - m_fSuspensionLength[i] / m_fLineLength[i]);
            float compressionNow = originalRatios[i] < historyRatio
                                       ? originalRatios[i]
                                       : historyRatio;
            float delta = (compressionNow - m_aWheelRatios[i]) *
                          m_fLineLength[i];
            if (delta <= 0.1f)
                continue;
            const CColPoint& wheelPoint = m_aWheelColPoints[i];
            if (g_surfaceInfos.GetAdhesionGroup(
                    wheelPoint.m_dataB.m_nSurfaceType) == 3 ||
                wheelPoint.m_dataB.m_nSurfaceType == 15)
                continue;
            CColPoint& out = outColPoints[numColPoints];
            out = wheelPoint;
            float normalDot = std::fabs(wheelPoint.m_vecNormal.x * mat.xz +
                                        wheelPoint.m_vecNormal.y * mat.yz +
                                        wheelPoint.m_vecNormal.z * mat.zz);
            float speedFactor = forwardSpeed < 0.3f ? forwardSpeed : 0.3f;
            float deltaFactor = delta < 0.2f ? delta : 0.2f;
            out.m_fDepth = normalDot * speedFactor * deltaFactor *
                           pHandling->fSuspensionHighSpdComDamp / 0.3f;
            out.m_dataA.m_nPieceType = static_cast<uint8>(13 + i);
            out.m_dataA.m_nSurfaceType = 0x41;
            out.m_dataB.m_nSurfaceType = 0x41;
            if (numColPoints + 1 < 32)
                ++numColPoints;
        }
    }
    return numColPoints;
}

extern bool BikeDamageKnockOffRider(CVehicle* v, float intensity,
                             uint16 piece, CEntity* damager,
                             CVector& pos, CVector& dir)
    asm("_ZN5CBike19DamageKnockOffRiderEP8CVehicleftP7CEntityR7CVectorS5_");
extern void EventVehicleDamageCtor(void* e, CVehicle* v, CEntity* damager,
                            int32 weapon)
    asm("_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType");
extern void EventVehicleDamageDtor(void* e)
    asm("_ZN19CEventVehicleDamageD1Ev");

namespace {
extern void* EventVehicleDamageCollisionVtable
    asm("_ZTV28CEventVehicleDamageCollision");
} // namespace

// 0x671888
void CAutomobile::VehicleDamage(float damageIntensity,
                                uint16 collisionComponent,
                                CEntity* damager,
                                CVector* collisionCoors,
                                CVector* collisionDirection,
                                eWeaponType weapon) {
    if (!(At<uint8>(this, 0x56A) & 0x20)) // bCanBeDamaged bit 5 (batch50)
        return;
    float minIntensity = 25.0f;
    float collForceMult = 0.333f;
    float calcIntensity = damageIntensity;
    const CMatrix& mat = GetMatrix();
    if (damageIntensity == 0.0f) {
        collisionDirection = &m_vecDamageNormal;
        collisionCoors = &m_vecDamagePos;
        damager = m_pDamageEntity;
        collisionComponent = m_nDamagedPieceType;
        collForceMult = 1.0f;
        minIntensity = m_fMass / 1500.0f * 25.0f;
        calcIntensity = CumulativeDamage;
        if (mat.zz < 0.0f && this != FindPlayerVehicle(-1, false)) {
            if (m_nAutomobileFlags.bDoesNotGetDamagedUpsideDown)
                return;
            if (GetStatus() == 8) {
                if (At<uint32>(this, 0x64) & 0x800000)
                    return;
            } else if (GetStatus() != 5) {
                m_nHealth -= CTimer::ms_fTimeStep * 4.0f;
                if (m_nHealth < 0.0f)
                    m_nHealth = 0.0f;
            }
        }
        if (CumulativeDamage == 0.0f ||
            (At<uint32>(this, 0x64) & 0x4000000))
            return;
        if (m_vehicleType == 2 &&
            BikeDamageKnockOffRider(this, CumulativeDamage,
                                    m_nDamagedPieceType,
                                    m_pDamageEntity, m_vecDamagePos,
                                    m_vecDamageNormal))
            return;
        float impactDotForward = mat.xy * m_vecDamageNormal.x +
                                 mat.yy * m_vecDamageNormal.y +
                                 mat.zy * m_vecDamageNormal.z;
        if (GetStatus() == 4 && VehicleCreatedBy != 2 &&
            impactDotForward < -0.4f &&
            CumulativeDamage / m_fMass > 0.1f) {
            At<int32>(&AutoPilot, 0x2C) = 0x18;
            At<uint32>(&AutoPilot, 0x30) =
                CTimer::m_snTimeInMilliseconds + 4000;
        }
        if (m_pDamageEntity) {
            if (m_pDamageEntity->GetType() == 2) {
                if (At<int32>(&CGame::currArea, 0) != 0 &&
                    std::fabs(impactDotForward) > 0.4f)
                    calcIntensity /= 3.0f;
            } else if (m_pDamageEntity->GetType() == 3) {
                CPed* ped = static_cast<CPed*>(m_pDamageEntity);
                if (At<uint8>(ped, 0x5D) & 1) {
                    const CMatrix& pedMat = ped->GetMatrix();
                    float shift = At<float>(ped, 0x3A4);
                    float impactDir =
                        (pedMat.xy * shift) * m_vecDamageNormal.x +
                        (pedMat.yy * shift) * m_vecDamageNormal.y +
                        (pedMat.zy * shift) * m_vecDamageNormal.z;
                    if (impactDir < 0.0f) {
                        calcIntensity += impactDir * ped->m_fMass;
                        if (calcIntensity < 0.0f)
                            calcIntensity = 0.0f;
                    }
                }
            }
        }
    } else {
        uint8 unused = 0;
        if (!CanVehicleBeDamaged(damager, weapon, &unused))
            return;
        collForceMult = 1.0f;
    }
    if (damager && damager->GetType() == 1 &&
        collisionDirection->x * mat.xz +
                collisionDirection->y * mat.yz +
                collisionDirection->z * mat.zz >
            0.6f)
        return;
    if (GetStatus() == 0) {
        ReduceVehicleDamage(calcIntensity);
    } else if ((At<uint32>(this, 0x64) & 0x2000000) && damager &&
               damager != FindPlayerPed(-1) &&
               damager != FindPlayerVehicle(-1, false)) {
        return;
    }
    if (damager &&
        (damager == m_pTowingVehicle ||
         damager == m_pVehicleBeingTowed))
        return;
    if (calcIntensity <= minIntensity || GetStatus() == 5)
        goto engineStatus;
    {
        if (At<uint8>(this, 0x56C) & 0x40) {
            CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
            if (playerVehicle && damager == playerVehicle &&
                GetStatus() != 3) {
                float playerSpeedSq =
                    playerVehicle->m_vecMoveSpeed.x *
                        playerVehicle->m_vecMoveSpeed.x +
                    playerVehicle->m_vecMoveSpeed.y *
                        playerVehicle->m_vecMoveSpeed.y +
                    playerVehicle->m_vecMoveSpeed.z *
                        playerVehicle->m_vecMoveSpeed.z;
                float speedSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                                m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                                m_vecMoveSpeed.z * m_vecMoveSpeed.z;
                if (playerSpeedSq >= speedSq && playerSpeedSq > 0.01f)
                    static_cast<CPlayerPed*>(FindPlayerPed(-1))
                        ->SetWantedLevelNoDrop(1);
            }
        }
        if (GetStatus() == 0 && calcIntensity > 50.0f) {
            float intensity = calcIntensity / m_fMass * 800.0f + 100.0f;
            if (intensity > 250.0f)
                intensity = 250.0f;
            CPad::GetPad(0)->StartShake(
                static_cast<int16>(40000 /
                                   static_cast<uint8>(intensity)),
                static_cast<uint8>(intensity), 2000);
        }
        if (damager && damager->GetType() == 2) {
            LastDamagedWeaponType = 49;
            if (pLastDamageEntity != damager) {
                if (pLastDamageEntity)
                    CleanUpOldReference(
                        reinterpret_cast<CEntity**>(
                            &pLastDamageEntity));
                pLastDamageEntity = damager;
                damager->RegisterReference(
                    reinterpret_cast<CEntity**>(&pLastDamageEntity));
            }
        }
        uint32 prevLights[4];
        for (int32 i = 0; i < 4; ++i)
            prevLights[i] =
                Damage.GetLightStatus(static_cast<eLights>(i));
        if (GetStatus() == 0) {
            uint8* playerInfo =
                CWorld::Players + CWorld::PlayerInFocus * 0x1D8;
            At<uint32>(playerInfo, 0x18C) =
                CTimer::m_snTimeInMilliseconds;
        }
        float speedSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                        m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                        m_vecMoveSpeed.z * m_vecMoveSpeed.z;
        if (speedSq > 0.0004f)
            dmgDrawCarCollidingParticles(
                *collisionCoors, calcIntensity * collForceMult,
                weapon);
        if (mat.zz > 0.0f || speedSq > 0.3f) {
            float componentDamage = calcIntensity * 4.0f;
            float multiplier = pHandling->fCollisionDamageMultiplier;
            auto apply = [this, componentDamage, multiplier](
                             int32 component) {
                Damage.ApplyDamage(
                    this, static_cast<tComponent>(component),
                    componentDamage, multiplier);
            };
            CVector pos = GetPosition();
            float localDir =
                ((collisionCoors->x - pos.x) * mat.xx +
                 (collisionCoors->y - pos.y) * mat.yx +
                 (collisionCoors->z - pos.z) * mat.zx) /
                GetColModel().m_boxBound.m_vecMax.x;
            float dirDotRight = collisionDirection->x * mat.xx +
                                collisionDirection->y * mat.yx +
                                collisionDirection->z * mat.zx;
            switch (collisionComponent) {
            case 0:
                apply(5);
                break;
            case 1:
                apply(6);
                break;
            case 2: {
                apply(11);
                if (localDir > 0.7f ||
                    (localDir > 0.5f && dirDotRight < -0.5f &&
                     m_fMass * 0.35f < calcIntensity))
                    apply(15);
                else if (localDir > -0.7f ||
                         (localDir > -0.5f && dirDotRight > 0.5f &&
                          m_fMass * 0.35f < calcIntensity))
                    apply(14);
                if ((Damage.GetPanelStatus(FRONT_BUMPER) != 0 &&
                     m_fMass * 0.2f < calcIntensity) ||
                    (weapon < 46 && (std::rand() % 3) == 0))
                    apply(5);
                if (Damage.GetPanelStatus(FRONT_BUMPER) >= 1 &&
                    m_fMass * 0.2f < calcIntensity)
                    apply(18);
                break;
            }
            case 3: {
                apply(12);
                if ((At<uint8>(this, 0x569) & 1) &&
                    m_fMass * 0.35f < calcIntensity) {
                    if (localDir > 0.1f)
                        apply(10);
                    else if (localDir < -0.1f)
                        apply(9);
                }
                if (Damage.GetPanelStatus(REAR_BUMPER) < 1)
                    apply(6);
                break;
            }
            case 4: apply(7); break;
            case 5: apply(8); break;
            case 6: apply(9); break;
            case 7: apply(10); break;
            case 8: apply(14); break;
            case 9: apply(15); break;
            case 10: apply(18); break;
            default: break;
            }
        }
        float healthLoss = (calcIntensity - minIntensity) *
                           pHandling->fCollisionDamageMultiplier *
                           0.6f * collForceMult;
        if (m_nModelIndex == 428) {
            if (m_pDamageEntity &&
                m_pDamageEntity->GetStatus() == 0)
                healthLoss *= 7.0f;
        } else if (m_nModelIndex == 464 || m_nModelIndex == 465 ||
                   m_nModelIndex == 564) {
            healthLoss *= 30.0f;
        }
        if (m_pDamageEntity && m_pDamageEntity->m_nModelIndex == 432)
            healthLoss *= 15.0f;
        if (healthLoss > 0.0f) {
            if (healthLoss > 5.0f && m_pDamageEntity) {
                if (m_pDamageEntity->GetType() == 2) {
                    CVehicle* other =
                        static_cast<CVehicle*>(m_pDamageEntity);
                    if (other->pDriver && pDriver) {
                        float dot =
                            (other->m_vecMoveSpeed.x -
                             m_vecMoveSpeed.x) *
                                m_vecDamageNormal.x +
                            (other->m_vecMoveSpeed.y -
                             m_vecMoveSpeed.y) *
                                m_vecDamageNormal.y +
                            (other->m_vecMoveSpeed.z -
                             m_vecMoveSpeed.z) *
                                m_vecDamageNormal.z;
                        alignas(8) uint8 event[0x30];
                        if (dot < 0.0f) {
                            EventVehicleDamageCtor(event, this, other,
                                                   49);
                            *reinterpret_cast<void**>(event) =
                                static_cast<char*>(
                                    EventVehicleDamageCollisionVtable) +
                                0x10;
                            EventGroupAdd(At<void*>(pDriver, 0x2B0),
                                          event, false);
                        } else {
                            EventVehicleDamageCtor(event, other, this,
                                                   49);
                            *reinterpret_cast<void**>(event) =
                                static_cast<char*>(
                                    EventVehicleDamageCollisionVtable) +
                                0x10;
                            EventGroupAdd(
                                At<void*>(other->pDriver, 0x2B0),
                                event, false);
                        }
                        EventVehicleDamageDtor(event);
                        ReactToVehicleDamage(pDriver);
                        if (other != FindPlayerVehicle(-1, false) ||
                            other->VehicleCreatedBy == 2) {
                            int32 audioType = AudioGetVehicleType(&m_VehicleAudioEntity);
                            pDriver->Say(
                                static_cast<uint16>(
                                    audioType == 1   ? 0x2A
                                    : audioType == 2 ? 0x2B
                                                     : 0x2C),
                                0, 1.0f, 0, 0, 0);
                        }
                    }
                }
                if (this == FindPlayerVehicle(-1, false)) {
                    if (CPed* passenger = PickRandomPassenger())
                        passenger->Say(
                            static_cast<uint16>(
                                m_pDamageEntity->GetType() == 3
                                    ? 0x2D
                                    : 0x2E),
                            0, 1.0f, 0, 0, 0);
                }
                g_InterestingEvents.Add(
                    static_cast<CInterestingEvents::EType>(3), this);
            }
            float prevHealth = m_nHealth;
            bool takeLess = At<uint8>(this, 0x56B) & 0x40;
            if (this == FindPlayerVehicle(-1, false))
                m_nHealth -= takeLess ? healthLoss / 6.0f
                                      : healthLoss / 2.0f;
            else if (takeLess)
                m_nHealth -= healthLoss / 12.0f;
            else if (m_pDamageEntity &&
                     m_pDamageEntity ==
                         FindPlayerVehicle(-1, false))
                m_nHealth -= healthLoss / 1.5f;
            else
                m_nHealth -= healthLoss / 4.0f;
            if (CCheat::m_aCheatsActive[40] && m_pDamageEntity &&
                m_pDamageEntity == FindPlayerVehicle(-1, false)) {
                BlowUpCar(m_pDamageEntity, false);
            } else if (m_nHealth <= 0.0f &&
                       static_cast<uint16>(prevHealth) > 0) {
                m_nHealth = 1.0f;
                if (m_pDamageEntity &&
                    m_pDamageEntity->m_nModelIndex == 432 &&
                    FindPlayerVehicle(-1, false) != this)
                    BlowUpCar(m_pDamageEntity, false);
            }
        }
        bool lightChanged = false;
        for (int32 i = 0; i < 4; ++i)
            if (prevLights[i] !=
                Damage.GetLightStatus(static_cast<eLights>(i)))
                lightChanged = true;
        if (lightChanged)
            AudioAddEvent(&m_VehicleAudioEntity, 0x5C, 0.0f);
    }
engineStatus:
    if (m_nHealth >= 250.0f) {
        if (m_nModelIndex == 424) {
            if (m_nHealth >= 400.0f) {
                if (m_nHealth < 600.0f)
                    Damage.SetEngineStatus(100);
            } else {
                Damage.SetEngineStatus(200);
            }
        }
    } else if (Damage.GetEngineStatus() < 225) {
        Damage.SetEngineStatus(225);
        m_BlowUpTimer = 0.0f;
        if (pLastDamageEntity != m_pDamageEntity) {
            if (pLastDamageEntity)
                CleanUpOldReference(
                    reinterpret_cast<CEntity**>(&pLastDamageEntity));
            pLastDamageEntity = m_pDamageEntity;
            if (pLastDamageEntity)
                pLastDamageEntity->RegisterReference(
                    reinterpret_cast<CEntity**>(&pLastDamageEntity));
        }
        if (CPed* passenger = PickRandomPassenger())
            passenger->Say(0x2F, 1500, 1.0f, 0, 0, 0);
    }
}

extern CVector FindPlayerSpeedRaw(int32 player) asm("_Z15FindPlayerSpeedi");
extern CVector FindPlayerCoorsRaw(int32 player) asm("_Z15FindPlayerCoorsi");
extern void TakeRemoteControlledCar(bool a)
    asm("_ZN7CRemote33TakeRemoteControlledCarFromPlayerEb");
extern int32 FindPlayerSlotRemote(void* vehicle)
    asm("_ZN6CWorld38FindPlayerSlotWithRemoteVehiclePointerEPv");
extern float FatMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
extern bool CameraLookingForwardFirstPerson()
    asm("_ZN7CCamera28GetLookingForwardFirstPersonEv");

namespace {
extern uint8 VehicleRecordingUseCarAI[]
    asm("_ZN17CVehicleRecording9bUseCarAIE");
extern uint8 DisableRemoteDetonation
    asm("_ZN8CVehicle24bDisableRemoteDetonationE");
extern uint8 DisableRemoteDetonationOnContact
    asm("_ZN8CVehicle33bDisableRemoteDetonationOnContactE");
} // namespace

// 0x678274
bool CAutomobile::ProcessAI(uint32& extraHandlingFlags) {
    CColModel& colModel = GetColModel();
    CCollisionData* colData = colModel.m_pColData;
    int8 recordingId = At<int8>(&AutoPilot, 0x48);
    At<uint8>(&AutoPilot, 0x4C) &= ~0xC0;
    if (recordingId >= 0 && !VehicleRecordingUseCarAI[recordingId])
        return false;
    int32 mission = AutoPilot.Mission;
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    auto magnitude = [](CVector v) {
        return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    };
    if (playerVehicle && playerVehicle != this &&
        At<uint8>(CWorld::Players + CWorld::PlayerInFocus * 0x1D8,
                  0x150) > 3 &&
        (mission == 11 || mission == 12 || mission == 13 ||
         mission == 14) &&
        magnitude(FindPlayerSpeedRaw(-1)) > 0.3f) {
        extraHandlingFlags |= 1;
        if (magnitude(FindPlayerSpeedRaw(-1)) > 0.4f &&
            magnitude(m_vecMoveSpeed) < 0.3f) {
            extraHandlingFlags |= 2;
        } else {
            CVector playerCoors = FindPlayerCoorsRaw(-1);
            CVector pos = GetPosition();
            float dx = playerCoors.x - pos.x;
            float dy = playerCoors.y - pos.y;
            float dz = playerCoors.z - pos.z;
            if (std::sqrt(dx * dx + dy * dy + dz * dz) > 50.0f)
                extraHandlingFlags |= 2;
        }
    } else if (m_nModelIndex == 441 && GetStatus() != 8) {
        extraHandlingFlags |= 1;
    }
    if ((extraHandlingFlags & 1) || CCheat::m_aCheatsActive[50]) {
        m_vecCOM.z = m_fSuspensionLength[0] * 0.3f - m_fHeightAboveRoad;
    } else if (GetStatus() == 4) {
        if (hFlagsLocal & 0x40000) {
            if (AutoPilot.Mission != 0 && colData &&
                colData->m_nNoOfLines > 0) {
                m_vecCOM.y =
                    (colData->m_pLineArray[0].m_vecStart.y +
                     colData->m_pLineArray[1].m_vecStart.y) *
                    0.5f;
                hFlagsLocal |= 0x800000;
            } else {
                m_vecCOM = pHandling->CentreOfMass;
                hFlagsLocal &= ~0x800000u;
            }
        }
        if (hFlagsLocal & 0x1000000)
            pHandling->CentreOfMass.z +=
                (colModel.m_boxBound.m_vecMin.z -
                 pHandling->CentreOfMass.z) *
                0.4f;
    } else {
        m_vecCOM = pHandling->CentreOfMass;
    }
    uint8 status = GetStatus();
    if (status != 3 && status != 5 && status != 0 && status != 8 &&
        status != 7 && (At<uint8>(this, 0x56C) & 0x40))
        ScanForCrimes();
    if ((At<uint8>(this, 0x56D) & 0x10) &&
        !(At<uint8>(this, 0x56D) & 0x20) && VehicleCreatedBy != 2 &&
        AutoPilot.Mission == 1 &&
        ((CTimer::m_FrameCounter + At<uint8>(this, 0x5E)) & 0xF) ==
            0 &&
        m_nModelIndex != 420 && m_nModelIndex != 438) {
        const CMatrix& mat = GetMatrix();
        CVector pos = GetPosition();
        CVector target(pos.x + mat.xx * 3.0f + mat.xy * 10.0f,
                       pos.y + mat.yx * 3.0f + mat.yy * 10.0f,
                       pos.z + mat.zx * 3.0f + mat.zy * 10.0f);
        CColPoint colPoint;
        CEntity* hit = nullptr;
        if (!CWorld::ProcessLineOfSight(pos, target, colPoint, hit,
                                        true, true, true, false,
                                        false, false, false, false) ||
            hit == this)
            CCarAI::GetCarToParkAtCoors(this, &target);
    }
    bool remoteByPlayer = false;
    switch (status) {
    case 1: {
        CCarAI::UpdateCarAI(this);
        CPhysical::ProcessControl();
        CCarCtrl::UpdateCarOnRails(this);
        nNoOfContactWheels = 4;
        m_nDriveWheelsOnGroundLastFrame = m_nDriveWheelsOnGround;
        m_nDriveWheelsOnGround = 4;
        float speed = AutoPilot.CruiseSpeed / 50.0f;
        Transmission(this).CalculateGearForSimpleCar(
            speed, At<uint8>(this, 0x5E4));
        const CMatrix& mat = GetMatrix();
        float wheelRot = ProcessWheelRotation(
            static_cast<tWheelState>(0), CVector(mat.xy, mat.yy, mat.zy),
            m_vecMoveSpeed, 0.35f);
        for (float& rotation : m_aWheelPitchAngles)
            rotation += wheelRot;
        PlayHornIfNecessary();
        ReduceHornCounter();
        At<uint8>(this, 0x56C) &= ~0x80;
        At<uint8>(this, 0x56C) &= ~0x20;
        return true;
    }
    case 4:
    case 9: {
        CCarAI::UpdateCarAI(this);
        CCarCtrl::SteerAICarWithPhysics(this);
        CCarCtrl::ReconsiderRoute(this);
        PlayHornIfNecessary();
        if (At<uint8>(this, 0x56B) & 0x10) {
            m_fGasPedal = 0.0f;
            m_fBrakePedal = 1.0f;
            At<uint8>(this, 0x56B) |= 0x20;
        }
        bool touchingSand = false;
        for (int32 i = 0; i < 4; ++i)
            if (m_aWheelRatios[i] < 1.0f &&
                g_surfaceInfos.GetAdhesionGroup(
                    m_aWheelColPoints[i].m_dataB.m_nSurfaceType) == 3)
                touchingSand = true;
        if (!touchingSand || m_nModelIndex == 441 ||
            m_nModelIndex == 495 || m_nModelIndex == 424)
            return false;
        m_nAutomobileFlags.bIsBoggedDownInSand = true;
        float force = m_fMass * CTimer::ms_fTimeStep * 0.005f;
        if (CWeather::WetRoads > 0.0f)
            force *= 1.0f - CWeather::WetRoads;
        ApplyMoveForce(CVector(-force * m_vecMoveSpeed.x,
                               -force * m_vecMoveSpeed.y,
                               -force * m_vecMoveSpeed.z));
        return false;
    }
    case 3: {
        for (CPhysical* ground : m_aGroundPhysicalPtrs)
            if (ground)
                At<uint8>(this, 0x56D) |= 0x40;
        float speedSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                        m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                        m_vecMoveSpeed.z * m_vecMoveSpeed.z;
        if (m_vehicleType == 3 ||
            (m_vehicleType == 4 && speedSq < 0.1f))
            m_fBrakePedal = 1.0f;
        else if (At<uint8>(this, 0x56D) & 0x40)
            m_fBrakePedal = 0.5f;
        else if (speedSq < 0.01f)
            m_fBrakePedal = 0.2f;
        else
            m_fBrakePedal = 0.0f;
        At<uint8>(this, 0x56B) &= ~0x20;
        m_fSteerAngle = 0.0f;
        m_fGasPedal = 0.0f;
        if ((At<uint8>(this, 0x56C) & 0x10))
            At<int32>(this, 0x6A4) = 0;
        if (!(At<uint8>(this, 0x56B) & 0x10))
            return false;
        At<uint8>(this, 0x56B) |= 0x20;
        m_fGasPedal = 0.0f;
        m_fBrakePedal = 1.0f;
        return false;
    }
    case 5:
        m_fBrakePedal = 0.05f;
        At<uint8>(this, 0x56B) |= 0x20;
        m_fSteerAngle = 0.0f;
        m_fGasPedal = 0.0f;
        if ((At<uint8>(this, 0x56C) & 0x10))
            At<int32>(this, 0x6A4) = 0;
        return false;
    case 8:
        if (CPad::GetPad(0)->CarGunJustDown() &&
            !DisableRemoteDetonation) {
            BlowUpCar(FindPlayerPed(-1), false);
            TakeRemoteControlledCar(true);
        }
        if (m_nModelIndex == 441 &&
            !DisableRemoteDetonationOnContact) {
            (void)FindPlayerCoorsRaw(-1);
            if (RcbanditCheckHitWheels() ||
                (At<uint32>(this, 0x64) & 0x800000)) {
                TakeRemoteControlledCar(true);
                BlowUpCar(FindPlayerPed(-1), false);
            }
        }
        if (At<CVehicle*>(
                CWorld::Players + CWorld::PlayerInFocus * 0x1D8,
                0x1C0) == this)
            remoteByPlayer = true;
        break;
    case 7: {
        float speedSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                        m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                        m_vecMoveSpeed.z * m_vecMoveSpeed.z;
        bool driverArrested = false;
        if (pDriver && pDriver->IsPlayer()) {
            void* taskManager = At<void*>(pDriver, 0x2A0);
            driverArrested =
                At<uint8>(pDriver, 0x5C) == 0x39 ||
                TaskManagerFindActive(taskManager, 0x2C) ||
                TaskManagerFindActive(taskManager, 0x2D);
        }
        if (speedSq < 0.01f || driverArrested) {
            m_fBrakePedal = 1.0f;
            m_fGasPedal = 0.0f;
            At<uint8>(this, 0x56B) |= 0x20;
        } else {
            m_fBrakePedal = 0.0f;
            At<uint8>(this, 0x56B) &= ~0x20;
        }
        m_fSteerAngle = 0.0f;
        m_fGasPedal = 0.0f;
        if ((At<uint8>(this, 0x56C) & 0x10))
            At<int32>(this, 0x6A4) = 0;
        return false;
    }
    case 6:
        At<uint8>(this, 0x56B) &= ~0x20;
        m_fBrakePedal = 0.0f;
        m_fSteerAngle = 0.0f;
        m_fGasPedal = 0.0f;
        if (!m_pTowingVehicle)
            BreakTowLink();
        return false;
    default:
        break;
    }
    if (status != 0 && status != 8)
        return false;
    bool processInput = remoteByPlayer;
    if (!processInput && pDriver) {
        uint8 pedState = At<uint8>(pDriver, 0x5C);
        if (pedState != 0x2A && pedState != 0x2B && pedState != 0x39)
            processInput = true;
    }
    if (!processInput)
        return false;
    CPad* pad = nullptr;
    if (pDriver && pDriver->IsPlayer())
        pad = static_cast<CPlayerPed*>(pDriver)->GetPadFromPlayer();
    PruneReferences();
    if (remoteByPlayer) {
        int32 slot = FindPlayerSlotRemote(this);
        if (slot >= 0)
            ProcessControlInputs(static_cast<uint8>(slot));
    } else if (pDriver->IsPlayer()) {
        ProcessControlInputs(At<uint8>(pDriver, 0x5B));
    }
    if (status == 0 && m_vehicleType != 3 &&
        (m_nModelIndex == 539 || m_vehicleType != 4) &&
        m_nModelIndex != 601 && m_nModelIndex != 432)
        DoDriveByShootings();
    uint32 counter = At<uint32>(
        CWorld::Players + CWorld::PlayerInFocus * 0x1D8, 0x190);
    m_vecCOM.z = pHandling->CentreOfMass.z;
    const CMatrix& mat = GetMatrix();
    if (counter > 500 && m_vehicleType != 3 && m_vehicleType != 4) {
        uint32 capped = counter - 500;
        if (capped > 1000)
            capped = 1000;
        float factor = static_cast<float>(capped) * 0.002f;
        float boundMaxZ = colModel.m_boxBound.m_vecMax.z;
        if (mat.zz > -0.4f && pad) {
            if (mat.zx <= 0.0f)
                factor = -factor;
            float steer = static_cast<float>(
                              pad->GetSteeringLeftRight()) /
                          128.0f;
            m_vecCOM.z += steer * CAR_BALANCE_MULT * boundMaxZ * factor;
        } else {
            m_vecCOM.z -= CAR_BALANCE_MULT * boundMaxZ * 0.5f;
        }
    }
    if (!pad || nNoOfContactWheels != 0 || m_vehicleType == 3 ||
        m_vehicleType == 4) {
        DoSoftGroundResistance(extraHandlingFlags);
        return false;
    }
    float weightMult = m_nAutomobileFlags.bIsMonsterTruck ? 0.0025f
                                                           : 0.0007f;
    if (!m_nAutomobileFlags.bIsMonsterTruck)
        weightMult *= FatMuscleModifier(2);
    float turnFactor = 3000.0f / m_fTurnMass;
    if (turnFactor > 1.0f)
        turnFactor = 1.0f;
    weightMult *= turnFactor * m_fTurnMass;
    float steerLeftRight =
        static_cast<float>(pad->GetSteeringLeftRight()) / 128.0f;
    float steerUpDown =
        static_cast<float>(pad->GetSteeringUpDown()) / 128.0f;
    if (pad->GetHandBrake()) {
        float dot = m_vecTurnSpeed.x * mat.xz +
                    m_vecTurnSpeed.y * mat.yz +
                    m_vecTurnSpeed.z * mat.zz;
        if ((dot < 0.02f && steerLeftRight < 0.0f) ||
            (dot > -0.02f && steerLeftRight > 0.0f)) {
            float force = steerLeftRight * weightMult *
                          CTimer::ms_fTimeStep;
            ApplyTurnForce(
                CVector(mat.xx * force, mat.yx * force, mat.zx * force),
                CVector(m_vecCOM.x + mat.xy, m_vecCOM.y + mat.yy,
                        m_vecCOM.z + mat.zy));
        }
    } else if (!pad->GetAccelerate()) {
        float dot = m_vecTurnSpeed.x * mat.xy +
                    m_vecTurnSpeed.y * mat.yy +
                    m_vecTurnSpeed.z * mat.zy;
        if ((dot < 0.02f && steerLeftRight < 0.0f) ||
            (dot > -0.02f && steerLeftRight > 0.0f)) {
            float force = steerLeftRight * weightMult *
                          CTimer::ms_fTimeStep;
            ApplyTurnForce(
                CVector(mat.xx * force, mat.yx * force, mat.zx * force),
                CVector(m_vecCOM.x + mat.xz, m_vecCOM.y + mat.yz,
                        m_vecCOM.z + mat.zz));
        }
    }
    if (!pad->GetAccelerate()) {
        float dot = m_vecTurnSpeed.x * mat.xx +
                    m_vecTurnSpeed.y * mat.yx +
                    m_vecTurnSpeed.z * mat.zx;
        if ((dot < 0.02f && steerUpDown < 0.0f) ||
            (dot > -0.02f && steerUpDown > 0.0f)) {
            float force =
                steerUpDown * weightMult * CTimer::ms_fTimeStep;
            ApplyTurnForce(
                CVector(mat.xz * force, mat.yz * force, mat.zz * force),
                CVector(m_vecCOM.x + mat.xy, m_vecCOM.y + mat.yy,
                        m_vecCOM.z + mat.zy));
        }
    }
    DoSoftGroundResistance(extraHandlingFlags);
    return false;
}

// 0x677260
void CAutomobile::ProcessCarWheelPair(int32 leftWheel,
                                      int32 rightWheel,
                                      float steerAngle,
                                      CVector* contactSpeeds,
                                      CVector* contactPoints,
                                      float traction,
                                      float acceleration, float brake,
                                      bool front) {
    char driveType = Transmission(this).m_nDriveType;
    bool driveWheels = front ? (driveType == 'F' || driveType == '4')
                             : (driveType == 'R' || driveType == '4');
    float suspensionBias = 2.0f * pHandling->fSuspensionBias;
    if (!front) {
        suspensionBias = 2.0f - suspensionBias;
        if (!(At<uint8>(this, 0x56B) & 0x20) ||
            (pHandling->hFlags & 0x2000)) {
            if (driveWheels && nBrakesOn) {
                brake = 0.0f;
                traction = 0.0f;
                float factor = 3000.0f / m_fTurnMass;
                if (factor > 1.0f)
                    factor = 1.0f;
                float force = factor * -0.002f * m_fTurnMass *
                              m_fSteerAngle;
                const CMatrix& mat = GetMatrix();
                ApplyTurnForce(
                    contactPoints[leftWheel],
                    CVector(mat.xx * force, mat.yx * force,
                            mat.zx * force));
            } else if (!(hFlagsLocal & 0x8000) &&
                       (driveType == 'R' || driveType == '4')) {
                traction *= m_fTyreTemp;
            }
        } else {
            brake = 20000.0f;
        }
    }
    if (m_aWheelCounts[leftWheel] > 0.0f ||
        m_aWheelCounts[rightWheel] > 0.0f) {
        bool canSteer = steerAngle > -100.0f;
        float sinSteer = canSteer ? std::sin(steerAngle) : 0.0f;
        float cosSteer = canSteer ? std::cos(steerAngle) : 0.0f;
        bool neutral = GetStatus() != 0 && GetStatus() != 8 &&
                       (hFlagsLocal & 0x800000);
        float brakeBias, tractionBias;
        if (front) {
            brakeBias = neutral ? 1.0f : 2.0f * pHandling->fBrakeBias;
            tractionBias =
                neutral ? 1.0f : 2.0f * pHandling->fTractionBias;
        } else {
            brakeBias =
                neutral ? 1.0f : 2.0f - 2.0f * pHandling->fBrakeBias;
            tractionBias =
                neutral ? 1.0f : 2.0f - 2.0f * pHandling->fTractionBias;
        }
        const CMatrix& mat = GetMatrix();
        for (int32 side = 0; side < 2; ++side) {
            int32 wheel = side == 0 ? leftWheel : rightWheel;
            if (m_aWheelCounts[wheel] <= 0.0f)
                continue;
            float thrust = driveWheels ? acceleration : 0.0f;
            CVector normal = m_aWheelColPoints[wheel].m_vecNormal;
            CVector forward(mat.xy, mat.yy, mat.zy);
            float dot = forward.x * normal.x + forward.y * normal.y +
                        forward.z * normal.z;
            CVector wheelForward(forward.x - dot * normal.x,
                                 forward.y - dot * normal.y,
                                 forward.z - dot * normal.z);
            wheelForward.Normalise();
            CVector wheelRight = CrossProduct(wheelForward, normal);
            wheelRight.Normalise();
            if (canSteer && m_nModelIndex != 520) {
                CVector tmp(cosSteer * wheelForward.x -
                                sinSteer * wheelRight.x,
                            cosSteer * wheelForward.y -
                                sinSteer * wheelRight.y,
                            cosSteer * wheelForward.z -
                                sinSteer * wheelRight.z);
                wheelRight = CVector(sinSteer * wheelForward.x +
                                         cosSteer * wheelRight.x,
                                     sinSteer * wheelForward.y +
                                         cosSteer * wheelRight.y,
                                     sinSteer * wheelForward.z +
                                         cosSteer * wheelRight.z);
                wheelForward = tmp;
            }
            m_aWheelColPoints[wheel].m_dataA.m_nSurfaceType = 0x41;
            float adhesion =
                g_surfaceInfos.GetAdhesiveLimit(
                    m_aWheelColPoints[wheel]) *
                traction;
            if (GetStatus() == 0 || GetStatus() == 8) {
                adhesion *=
                    g_surfaceInfos.GetWetMultiplier(
                        m_aWheelColPoints[wheel]
                            .m_dataB.m_nSurfaceType);
                float suspensionFactor =
                    suspensionBias * pHandling->fSuspensionForce *
                    4.0f * (1.0f - m_aWheelRatios[wheel]);
                if (suspensionFactor > 2.0f)
                    suspensionFactor = 2.0f;
                adhesion *= suspensionFactor;
                uint32 group = g_surfaceInfos.GetAdhesionGroup(
                    m_aWheelColPoints[wheel].m_dataB.m_nSurfaceType);
                if ((hFlagsLocal & 0x400000) && group > 0)
                    adhesion *= 1.4f;
                else if ((hFlagsLocal & 0x200000) && group > 0)
                    adhesion *= 1.15f;
            }
            tWheelState wheelState = m_aWheelState[wheel];
            uint32 wheelStatus = Damage.GetWheelStatus(wheel);
            float adhesionFinal = adhesion * tractionBias;
            if (wheelStatus == 1)
                adhesionFinal *= Damage.fWheelDamageEffect;
            ProcessWheel(wheelForward, wheelRight,
                         contactSpeeds[wheel], contactPoints[wheel],
                         nNoOfContactWheels, thrust, brake * brakeBias,
                         adhesionFinal, static_cast<char>(wheel),
                         &m_aWheelLongitudinalSlip[wheel], &wheelState,
                         static_cast<uint16>(wheelStatus == 1 ? 1 : 0));
            if (driveWheels && m_fGasPedal < 0.0f &&
                wheelState == static_cast<tWheelState>(1))
                m_aWheelState[wheel] = static_cast<tWheelState>(0);
            else
                m_aWheelState[wheel] = wheelState;
        }
    }
    if (!front && !(hFlagsLocal & 0x8000)) {
        if (nBrakesOn && driveWheels &&
            (m_aWheelState[1] == static_cast<tWheelState>(1) ||
             m_aWheelState[3] == static_cast<tWheelState>(1))) {
            m_fTyreTemp += CTimer::ms_fTimeStep * 0.001f;
            if (m_fTyreTemp > 3.0f)
                m_fTyreTemp = 3.0f;
        } else if (m_fTyreTemp > 1.0f) {
            m_fTyreTemp = std::pow(0.995f, CTimer::ms_fTimeStep) *
                              (m_fTyreTemp - 1.0f) +
                          1.0f;
        }
    }
    if (m_vehicleType == 3)
        return;
    for (int32 side = 0; side < 2; ++side) {
        int32 wheel = side == 0 ? leftWheel : rightWheel;
        if (m_aWheelCounts[wheel] > 0.0f)
            continue;
        if (driveWheels && acceleration != 0.0f) {
            if (acceleration > 0.0f) {
                if (m_aWheelAngularVelocity[wheel] < 1.0f)
                    m_aWheelAngularVelocity[wheel] -= 0.1f;
            } else if (m_aWheelAngularVelocity[wheel] > -1.0f) {
                m_aWheelAngularVelocity[wheel] += 0.05f;
            }
        } else {
            m_aWheelAngularVelocity[wheel] *= 0.95f;
        }
        m_aWheelPitchAngles[wheel] +=
            CTimer::ms_fTimeStep * m_aWheelAngularVelocity[wheel];
    }
}

// 0x679E00
void CAutomobile::UpdateWheelMatrix(int32 node, int32 flags) {
    RwFrame* frame = m_aCarNodes[node];
    if (!frame)
        return;
    // Orig 0x679E74 jump table (batch57 TERAMATI): node
    // 5/6/7/2/3/4 -> wheel 0/1/1/2/3/3, side sign
    // -1/-1/-1/+1/+1/+1, rear = wheel 1/3. Rev had no
    // sign/pi lane and read rear scale from +0x5A0
    // (pDriver) instead of the model-info scales.
    int32 wheel = node == 5   ? 0
                  : node == 6 || node == 7 ? 1
                  : node == 2 ? 2
                  : node == 3 || node == 4 ? 3
                              : -1;
    if (wheel < 0)
        return;
    const bool rear = wheel == 1 || wheel == 3;
    const float sign = wheel < 2 ? -1.0f : 1.0f;
    CMatrix matrix(&frame->modelling, false);
    const float savedTx = matrix.tx;
    const float savedTy = matrix.ty;
    // Steer lane (0x679ED4..0x67A004): front reads
    // m_fSteerAngle (negated on hFlags bit 5), rear reads
    // +0x604 on bit 6 / negated front steer on bit 5 /
    // zero otherwise. Zero steer (or flags bit 1) becomes
    // pi on the left side, 0 on the right; nonzero steer
    // is scaled 0.6 in the outward direction and pi is
    // added on the left.
    float steer;
    if (!rear)
        steer = (hFlagsLocal & 0x20) ? -m_fSteerAngle
                                     : m_fSteerAngle;
    else if (hFlagsLocal & 0x20)
        steer = -m_fSteerAngle;
    else if (hFlagsLocal & 0x40)
        steer = At<float>(this, 0x604);
    else
        steer = 0.0f;
    float steerZ;
    if ((flags & 2) || steer == 0.0f) {
        steerZ = sign < 0.0f ? 3.1415927f : 0.0f;
    } else {
        const bool outward =
            rear ? (sign < 0.0f ? steer > 0.0f : steer < 0.0f)
                 : (sign < 0.0f ? steer < 0.0f : steer > 0.0f);
        if (outward)
            steer *= 0.6f;
        steerZ = sign < 0.0f ? steer + 3.1415927f : steer;
    }
    if (m_nModelIndex == 513 && node == 5)
        steerZ = 0.0f;
    // Scale lane (0x67A018..0x67A200): SetScale(factor *
    // scaleY, scaleY, scaleY). Normal wheels use the
    // model-info front/rear scales (+0x70/+0x74); a
    // custom wheel (mi+0x78 == -1) uses m_wheelScale
    // (rear ratio miRear/miFront) and factor
    // miFront/(m_wheelScale*0.7). hFlags nibble
    // (front bits 8..11, rear bits 12..15) scales the
    // factor 0.65/0.8/1.1/1.25 by its lowest set bit
    // (orig 0x67A114..0x67A168: nibble 0 leaves the
    // factor, top bit alone gives 1.25; rev had the
    // 1.25 gate inverted, batch59 PreRender aux
    // node5 xx orig 1.25 rev 1.0 at nibble 8);
    // vehicleType 1..3 resets factor to 1;
    // model 571 triples it. Tank model 532 node 3/6
    // steer/height lane BELUM TERBUKTI (not modelled).
    void* mi = ModelInfo(this);
    const float miFront = At<float>(mi, 0x70);
    const float miRear = At<float>(mi, 0x74);
    float scaleY;
    float factor;
    if (At<int16>(mi, 0x78) == -1) {
        scaleY = rear ? m_wheelScale * (miRear / miFront)
                      : m_wheelScale;
        factor = miFront / (m_wheelScale * 0.7f);
    } else {
        scaleY = rear ? miRear : miFront;
        factor = 1.0f;
    }
    if (m_vehicleType >= 1 && m_vehicleType <= 3) {
        factor = 1.0f;
    } else {
        const uint32 nibble =
            rear ? (hFlagsLocal >> 12) & 0xF
                 : (hFlagsLocal >> 8) & 0xF;
        if (nibble & 1)
            factor *= 0.65f;
        else if (nibble & 2)
            factor *= 0.8f;
        else if (nibble & 4)
            factor *= 1.1f;
        else if (nibble & 8)
            factor *= 1.25f;
    }
    if (m_nModelIndex == 571)
        factor *= 3.0f;
    matrix.SetScale(scaleY * factor, scaleY, scaleY);
    // Pitch lane (0x67A204..0x67A274): pitch is signed
    // by side; burst status 1 adds sin(pitch)*0.3 to
    // the z rotation (not to pitch). VehicleType 3
    // rotates z only.
    if (m_vehicleType == 3) {
        matrix.Rotate(0.0f, 0.0f, steerZ);
    } else {
        const float pitch = sign * m_aWheelPitchAngles[wheel];
        float z = steerZ;
        if (Damage.GetWheelStatus(wheel) == 1)
            z += std::sin(pitch) * 0.3f;
        matrix.Rotate(pitch, 0.0f, z);
    }
    // Camber/spray tail (0x67A278..0x67A5FC, batch58
    // disasm TERAMATI; rev had none, PreRender aux
    // node2 xx diff). Front = wheel 0/2, rear = 1/3.
    {
        const bool front = !rear;
        const uint32 mf = pHandling->mFlags;
        if (m_nAutomobileFlags.bIsMonsterTruck ||
            (hFlagsLocal & (1u << 17)) ||
            ((mf & (1u << 17)) && front) ||
            ((mf & (1u << 21)) && rear)) {
            const int32 other = wheel <= 1 ? wheel + 2
                                           : wheel - 2;
            matrix.RotateY(std::atan2(
                -sign * (m_aWheelSuspensionHeights[wheel] -
                         m_aWheelSuspensionHeights[other]),
                2.0f * std::fabs(savedTy)));
        } else if ((CCheat::m_aCheatsActive[41] ||
                    m_nModelIndex == 539) &&
                   m_aRatioHistory[wheel] < 1.0f &&
                   !(At<uint8>(this, 0x56B) & 0x40)) {
            if (!(flags & 4))
                matrix.RotateY(sign * -1.5707964f);
        } else if (!(flags & 1) &&
                   !((mf & (1u << 16)) && front) &&
                   !((mf & (1u << 20)) && rear)) {
            const float v =
                m_fHeightAboveRoad +
                m_aWheelSuspensionHeights[wheel] -
                0.5f * (front ? miFront : miRear);
            float a = -sign * v;
            if (a > 1.0f)
                a = 1.0f;
            else if (a < -1.0f)
                a = -1.0f;
            a = std::asin(a);
            if (((mf & (1u << 19)) && front) ||
                ((mf & (1u << 23)) && rear))
                a = -a;
            matrix.RotateY(a);
        }
    }
    matrix.tx = savedTx;
    matrix.ty = savedTy;
    matrix.tz = m_aWheelSuspensionHeights[wheel];
    matrix.UpdateRW();
    // Wheel spray particles (mobile tail).
    if (m_aWheelRatios[wheel] < 1.0f &&
        (CTimer::m_FrameCounter & 1) == 0) {
        uint32 surface =
            m_aWheelColPoints[wheel].m_dataB.m_nSurfaceType;
        if (g_surfaceInfos.IsWater(surface) ||
            g_surfaceInfos.IsSand(surface)) {
            CVector pos = m_aWheelColPoints[wheel].m_vecPosition;
            CVector velocity(m_vecMoveSpeed.x * 0.5f,
                             m_vecMoveSpeed.y * 0.5f, 0.2f);
            FxPrtMult_c mult(0.6f, 0.6f, 0.6f, 0.35f, 0.5f, 1.0f,
                             1.0f);
            At<FxSystem_c*>(&g_fx, 0x10)
                ->AddParticle(reinterpret_cast<RwV3d*>(&pos),
                              reinterpret_cast<RwV3d*>(&velocity), 0.0f,
                              &mult, 1.0f, 1.0f, 1.0f, 1);
        }
    }
}

// 0x67C21C. Batch57 TERAMATI orig structure: render
// state 30 (not 9), DontUseSmallerRemovalRange =
// time+3000, cheat 34 renders wheel nodes 4/7/2/5
// (+3/6 when present) instead of CVehicle::Render,
// tank model 432 track loop (BELUM TERBUKTI, not
// modelled), then headlight beams gated on model
// -2/432/441, flag +0x56C bit 7, appearance 3 and
// light bits +0x720. Rev previously rendered misc
// nodes 19..24, a tow-wire lane and appearance 5.
void CAutomobile::Render() {
    int32 savedState = 1;
    RwRenderStateGet(30, &savedState);
    RwRenderStateSet(30, reinterpret_cast<void*>(1));
    DontUseSmallerRemovalRange =
        CTimer::m_snTimeInMilliseconds + 3000;
    if (CCheat::m_aCheatsActive[34]) {
        const int32 nodes[6] = {4, 7, 2, 5, 3, 6};
        for (int32 i = 0; i < 6; ++i) {
            RwFrame* frame = m_aCarNodes[nodes[i]];
            if (!frame)
                continue;
            void* object = GetFirstObject(frame);
            if (object)
                At<void (*)(void*)>(object, 0x70)(object);
        }
    } else {
        CVehicle::Render();
    }
    RwRenderStateSet(30,
                     reinterpret_cast<void*>(
                         static_cast<intptr_t>(savedState)));
    if (m_nModelIndex == -2 || m_nModelIndex == 432 ||
        m_nModelIndex == 441)
        return;
    if (At<uint8>(this, 0x56C) & 0x80)
        return;
    if (GetVehicleAppearance() == APR_HELI)
        return;
    CMatrix& matrix = GetMatrix();
    if (At<uint8>(this, 0x720) & 1)
        DoHeadLightBeam(0, matrix, 1);
    if (At<uint8>(this, 0x720) & 2)
        DoHeadLightBeam(0, matrix, 0);
}

// 0x67459C
void CAutomobile::ProcessControl() {
    uint32 extraFlags = 0;
    if (At<uint8>(this, 0x56D) & 0x80)
        extraFlags |= 1;
    CCollisionData* colData = GetColModel().m_pColData;
    nBrakesOn = 0;
    m_nAutomobileFlags.bIsBoggedDownInSand = false;
    At<uint8>(this, 0x56B) &= ~0x80;
    At<uint8>(this, 0x56D) &= ~0x40;
    // Batch49 TERAMATI orig 0x674600: add x0, x19, #0x198
    // -- audio entity is embedded, not the vehicle this
    // (12 Audio*(this) sites in this file fixed likewise).
    AudioService(&m_VehicleAudioEntity);
    bool explodeImmediately = false;
    if (m_vehicleType == 4 || m_vehicleType == 3) {
        int32 mission = AutoPilot.Mission;
        if ((mission == 29 || mission == 30 ||
             (GetStatus() == 0 && m_nHealth < 250.0f &&
              m_statusWhenEngineBlown == 2)) &&
            GetStatus() != 5 &&
            ((CumulativeDamage > 0.0f && m_vecDamageNormal.z > 0.0f) ||
             !IsInAir()) &&
            (m_vecMoveSpeed.z >= 0.0f ||
             (At<uint32>(this, 0x64) & 0x800000)))
            explodeImmediately = true;
    }
    if (CCheat::m_aCheatsActive[44] && GetStatus() == 0 &&
        At<uint8>(this, 0x569) & 0x10)
        extraFlags |= 4;
    if (CCheat::m_aCheatsActive[43] || (extraFlags & 4)) {
        hFlagsLocal |= 0x8000;
        m_nNitroBoosts = 101;
    }
    if (At<uint8>(this, 0x569) & 0x2)
        ProcessAutoBusDoors();
    ProcessCarAlarm();
    UpdateClumpAlpha();
    UpdatePassengerList();
    if (pDriver) {
        if (!(At<uint8>(this, 0x56B) & 0x40) &&
            At<uint8>(this, 0x61A) >> 5 == 2) {
            At<uint16>(this, 0x666) = 1000;
            CEntity* detonator = At<CEntity*>(this, 0x620);
            At<CEntity*>(this, 0x628) = detonator;
            if (detonator)
                detonator->RegisterReference(
                    reinterpret_cast<CEntity**>(
                        &At<CEntity*>(this, 0x628)));
        }
        At<uint8>(this, 0x56B) |= 0x40;
    } else {
        At<uint8>(this, 0x56B) &= ~0x40;
    }
    if (m_nNumPassengers && IsUpsideDown())
        CanPedEnterCar();
    if (ProcessAI(extraFlags))
        return;
    bool skipPhysics = false;
    if (GetStatus() == 3 || GetStatus() == 5) {
        bool idle = !(At<uint8>(this, 0x56C) & 0x20) &&
                    m_vecMoveSpeed.x == 0.0f &&
                    m_vecMoveSpeed.y == 0.0f &&
                    m_vecMoveSpeed.z == 0.0f &&
                    m_aRatioHistory[3] != 1.0f;
        float forceLimit = 0.003f, torqueLimit = 0.0009f;
        float movingLimit = 0.005f;
        if (m_vehicleType == 4) {
            forceLimit = (CumulativeDamage > 0.0f && m_pDamageEntity &&
                          m_pDamageEntity->GetType() == 2)
                             ? 0.003f
                             : 0.009f;
            torqueLimit = 0.003f;
            movingLimit = 0.1f;
        } else if (GetStatus() == 5) {
            forceLimit = 0.006f;
            torqueLimit = 0.0015f;
            movingLimit = 0.015f;
        }
        CVector& force = At<CVector>(this, 0x98);
        CVector& torque = At<CVector>(this, 0xA4);
        force = CVector((force.x + m_vecMoveSpeed.x) * 0.5f,
                        (force.y + m_vecMoveSpeed.y) * 0.5f,
                        (force.z + m_vecMoveSpeed.z) * 0.5f);
        torque = CVector((torque.x + m_vecTurnSpeed.x) * 0.5f,
                         (torque.y + m_vecTurnSpeed.y) * 0.5f,
                         (torque.z + m_vecTurnSpeed.z) * 0.5f);
        forceLimit *= CTimer::ms_fTimeStep;
        torqueLimit *= CTimer::ms_fTimeStep;
        bool resetSpeed = true;
        float forceSq = force.x * force.x + force.y * force.y +
                        force.z * force.z;
        float torqueSq = torque.x * torque.x + torque.y * torque.y +
                         torque.z * torque.z;
        if (forceSq > forceLimit * forceLimit ||
            torqueSq > torqueLimit * torqueLimit ||
            At<float>(this, 0x120) >= movingLimit ||
            (CumulativeDamage > 0.0f && m_pDamageEntity &&
             m_pDamageEntity->GetType() == 3))
            resetSpeed = false;
        else if (At<uint32>(this, 0x64) & 0x800000) {
            CVector camPos = At<CVector>(&TheCamera, 0x30);
            CVector pos = GetPosition();
            float dx = camPos.x - pos.x, dy = camPos.y - pos.y,
                  dz = camPos.z - pos.z;
            if (dx * dx + dy * dy + dz * dz < 2500.0f)
                resetSpeed = false;
        }
        // Static-frame counter is CPhysical +0xE8
        // (orig ldrb/strb [x19,#0xE8] 0x674F5C/0x674BE4);
        // rev wrote +0x1B8, inside the embedded audio
        // entity (batch53 ProcessControl @440 rev=01).
        if (!resetSpeed && !idle) {
            m_nNoOfStaticFrames = 0;
        } else {
            uint8& fake = m_nNoOfStaticFrames;
            ++fake;
            if (fake > 10 || idle) {
                if (!idle || fake > 10)
                    fake = 10;
                m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
                skipPhysics = true;
            }
        }
        bool shallowWater = false;
        for (int32 i = 0; i < 4; ++i)
            if (m_aWheelRatios[i] < 1.0f &&
                g_surfaceInfos.IsWater(
                    m_aWheelColPoints[i].m_dataB.m_nSurfaceType))
                shallowWater = true;
        if ((m_vehicleType == 3 && m_aWheelAngularVelocity[1] > 0.0f) ||
            ((m_nModelIndex == 447 || m_nModelIndex == 417) &&
             nNoOfContactWheels == 0 && CumulativeDamage <= 0.0f) ||
            m_nModelIndex == 539 ||
            (CCheat::m_aCheatsActive[56] && shallowWater)) {
            skipPhysics = false;
            m_nNoOfStaticFrames = 0;
        }
    }
    for (CPhysical* ground : m_aGroundPhysicalPtrs) {
        if (ground) {
            At<uint8>(this, 0x56D) |= 0x40;
            if (!CWorld::bForceProcessControl &&
                (At<uint8>(ground, 0x66) & 0x20)) {
                At<uint8>(this, 0x66) |= 0x40;
                return;
            }
        }
    }
    if (At<uint8>(this, 0x56D) & 0x40) {
        skipPhysics = false;
        m_nNoOfStaticFrames = 0;
    }
    VehicleDamage(0.0f, 11, nullptr, nullptr, nullptr,
                  static_cast<eWeaponType>(49));
    if (GetStatus() == 0 &&
        (m_nModelIndex == 407 || m_nModelIndex == 601)) {
        FireTruckControl(nullptr);
    } else if (m_nModelIndex == 432 || m_nModelIndex == 564) {
        TankControl();
    } else if (m_nModelIndex == 486 || m_nModelIndex == 443 ||
               m_nModelIndex == 406 || m_nModelIndex == 524 ||
               m_nModelIndex == 592 || m_nModelIndex == 530) {
        if (UpdateMovingCollision(-1.0f))
            skipPhysics = false;
    } else if (m_nModelIndex == 531 || m_nModelIndex == 525) {
        TowTruckControl();
    } else if (hFlagsLocal & 0x20000) {
        HydraulicControl();
    } else if ((CCheat::m_aCheatsActive[50] || (extraFlags & 4)) &&
               GetStatus() == 0) {
        float speedSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                        m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                        m_vecMoveSpeed.z * m_vecMoveSpeed.z;
        if (speedSq > 0.04f)
            BoostJumpControl();
    }
    if (hFlagsLocal & 0x8000)
        NitrousControl(0);
    else
        StopNitroEffect();
    if (FindPlayerVehicle(-1, false) == this &&
        CPad::GetPad(0)->UseBomb())
        ActivateBomb();
    if (skipPhysics) {
        PhysicalSkipPhysics(this);
        At<uint8>(this, 0x56C) &= ~0xA0;
        m_fTyreTemp = 1.0f;
    } else {
        if (!(At<uint8>(this, 0x56C) & 0x20))
            ProcessControlCollisionCheck(true);
        bool wasSubmerged = At<uint32>(this, 0x64) & 0x800000;
        bool postCollision = CumulativeDamage > 0.0f &&
                             m_vecDamageNormal.z > 0.1f;
        CPhysical::ProcessControl();
        if (m_nModelIndex == 460) {
            void* boatHandling = mod_HandlingManager.GetBoatPointer(
                ModelInfo(this)->m_handlingId);
            ProcessBoatControl(
                static_cast<tBoatHandlingData*>(boatHandling),
                GunOrientation, At<uint8>(this, 0x66) & 0x20,
                postCollision);
            if (At<uint32>(this, 0x64) & 0x800000)
                At<uint32>(this, 0x64) |= 0x400000;
            else
                At<uint32>(this, 0x64) &= ~0x400000u;
        } else {
            ProcessBuoyancy();
        }
        if (!wasSubmerged && (At<uint32>(this, 0x64) & 0x800000)) {
            if (pDriver && pDriver->IsPlayer()) {
                static_cast<CPlayerPed*>(pDriver)->ResetPlayerBreath();
            } else {
                for (CPed* passenger : pPassengers)
                    if (passenger && passenger->IsPlayer())
                        static_cast<CPlayerPed*>(passenger)
                            ->ResetPlayerBreath();
            }
        }
        if (m_nModelIndex == 464)
            ProcessFlyingCarStuff();
        if (!m_nAutomobileFlags.bIsMonsterTruck) {
            for (int32 i = 0; i < 4; ++i) {
                float tension =
                    1.0f - m_fSuspensionLength[i] / m_fLineLength[i];
                m_aWheelRatios[i] =
                    (m_aWheelRatios[i] - tension) / (1.0f - tension);
            }
        }
        ProcessSuspension();
        CVector contactPoints[4], contactSpeeds[4];
        const CMatrix& mat = GetMatrix();
        CVector pos = GetPosition();
        for (int32 i = 0; i < 4; ++i) {
            if (m_aWheelRatios[i] >= 1.0f) {
                CVector end = colData->m_pLineArray[i].m_vecEnd;
                contactPoints[i] = CVector(
                    mat.xx * end.x + mat.xy * end.y + mat.xz * end.z,
                    mat.yx * end.x + mat.yy * end.y + mat.yz * end.z,
                    mat.zx * end.x + mat.zy * end.y + mat.zz * end.z);
            } else {
                bMoreSkidMarks[i] = false;
                aWheelSkidmarkType[i] =
                    g_surfaceInfos.GetSkidmarkType(
                        m_aWheelColPoints[i].m_dataB.m_nSurfaceType);
                if (aWheelSkidmarkType[i] ==
                    static_cast<eSkidmarkType>(2))
                    bMoreSkidMarks[i] = true;
                CVector point = m_aWheelColPoints[i].m_vecPosition;
                contactPoints[i] = CVector(point.x - pos.x,
                                           point.y - pos.y,
                                           point.z - pos.z);
            }
        }
        for (int32 i = 0; i < 4; ++i) {
            contactSpeeds[i] = GetSpeed(contactPoints[i]);
            if (m_aGroundPhysicalPtrs[i]) {
                CVector other = m_aGroundPhysicalPtrs[i]->GetSpeed(
                    m_aGroundOffsets[i]);
                contactSpeeds[i].x -= other.x;
                contactSpeeds[i].y -= other.y;
                contactSpeeds[i].z -= other.z;
                m_aGroundPhysicalPtrs[i] = nullptr;
            }
        }
        float speedForward = m_vecMoveSpeed.x * mat.xy +
                             m_vecMoveSpeed.y * mat.yy +
                             m_vecMoveSpeed.z * mat.zy;
        if ((At<uint8>(this, 0x56C) & 0x80) && m_fGasPedal > 0.4f &&
            m_fBrakePedal < 0.1f && speedForward > 0.15f &&
            this == FindPlayerVehicle(-1, false) &&
            At<uint16>(&TheCamera, 0x2B8) != 0x34) {
            if (GetStatus() == 0 && !(pHandling->mFlags & 0x2)) {
                if (m_nBusDoorTimer) {
                    uint32 step = static_cast<uint32>(
                        CTimer::ms_fTimeStep * 20.0f);
                    m_nBusDoorTimer =
                        m_nBusDoorTimer <= step ? 0
                                                : m_nBusDoorTimer - step;
                } else {
                    m_nBusDoorTimer = 1000;
                }
            }
            bool frontTouching = m_aWheelRatios[0] < 1.0f ||
                                 m_aWheelRatios[2] < 1.0f;
            bool rearTouching = m_aWheelRatios[1] < 1.0f ||
                                m_aWheelRatios[3] < 1.0f;
            if (frontTouching && rearTouching) {
                float force =
                    (m_fTurnMass < 2500.0f ? m_fTurnMass : 2500.0f) *
                    -0.008f;
                ApplyTurnForce(
                    CVector(mat.xz * force, mat.yz * force,
                            mat.zz * force),
                    CVector(-mat.xy, -mat.yy, -mat.zy));
            }
        }
        float brake = pHandling->fBrakeDeceleration * m_fBrakePedal *
                      CTimer::ms_fTimeStep;
        m_nDriveWheelsOnGroundLastFrame = m_nDriveWheelsOnGround;
        nNoOfContactWheels = 0;
        m_nDriveWheelsOnGround = 0;
        char driveType = Transmission(this).m_nDriveType;
        for (int32 i = 0; i < 4; ++i) {
            if (m_aWheelRatios[i] >= 1.0f) {
                m_aWheelCounts[i] -= CTimer::ms_fTimeStep;
                if (m_aWheelCounts[i] < 0.0f)
                    m_aWheelCounts[i] = 0.0f;
                if (m_aWheelCounts[i] <= 0.0f)
                    continue;
            } else {
                m_aWheelCounts[i] = 4.0f;
            }
            ++nNoOfContactWheels;
            if (driveType == '4' ||
                (driveType == 'F' && (i == 0 || i == 2)) ||
                (driveType == 'R' && (i == 1 || i == 3)))
                ++m_nDriveWheelsOnGround;
        }
        uint8 cheatType = 0;
        if ((hFlagsLocal & 0x8000) && m_fTyreTemp < 0.0f)
            cheatType = 2;
        else if ((extraFlags & 1) || CCheat::m_aCheatsActive[50])
            cheatType = 1;
        float acceleration = 0.0f;
        if (m_nVehicleFlags.bEngineOn &&
            !(pHandling->mFlags & 0x400000) &&
            !(pHandling->mFlags & 0x200000)) {
            acceleration =
                Transmission(this).CalculateDriveAcceleration(
                    m_fGasPedal, At<uint8>(this, 0x5E4),
                    At<float>(this, 0x5E0), speedForward,
                    &m_fEngineRevs, &m_fEngineForce,
                    m_nDriveWheelsOnGround, cheatType);
            acceleration /= At<float>(this, 0x5DC);
        }
        float traction = At<float>(pHandling, 0xA4) / 250.0f;
        if (GetStatus() == 4)
            traction = m_fExtraTractionMult *
                       At<float>(pHandling, 0xA4) / 250.0f;
        traction *= 0.25f / At<float>(this, 0x5DC);
        if (CCheat::m_aCheatsActive[50] ||
            (m_nModelIndex == 539 && At<float>(this, 0xBE4) == 0.0f))
            traction *= 4.0f;
        if (this != FindPlayerVehicle(-1, false) &&
            ((extraFlags & 1) || CCheat::m_aCheatsActive[50])) {
            traction *= 1.2f;
            acceleration *= 1.4f;
            if ((extraFlags & 2) || CCheat::m_aCheatsActive[50]) {
                traction *= 1.3f;
                acceleration *= 1.4f;
            }
        }
        float steerFactor = 1.0f;
        if (speedForward > 0.01f &&
            (m_aWheelCounts[0] > 0.0f || m_aWheelCounts[1] > 0.0f) &&
            GetStatus() == 0) {
            CColPoint colPoint;
            colPoint.m_dataA.m_nSurfaceType = 0x41;
            colPoint.m_dataB.m_nSurfaceType = 0x0D;
            float adhesive = g_surfaceInfos.GetAdhesiveLimit(colPoint);
            steerFactor = adhesive * traction * 16.0f /
                          (speedForward * speedForward);
            if (steerFactor > 1.0f)
                steerFactor = 1.0f;
            steerFactor =
                std::asin(steerFactor) /
                (pHandling->fSteeringLock * 0.017453292f);
            float speedRight = m_vecMoveSpeed.x * mat.xx +
                               m_vecMoveSpeed.y * mat.yx +
                               m_vecMoveSpeed.z * mat.zx;
            if ((m_fSteerAngle < 0.0f && speedRight > 0.05f) ||
                (m_fSteerAngle > 0.0f && speedRight < -0.05f) ||
                (At<uint8>(this, 0x56B) & 0x20) || steerFactor > 1.0f)
                steerFactor = 1.0f;
        }
        m_fSteerAngle *= steerFactor;
        auto frontPair = [this, &contactSpeeds, &contactPoints,
                          traction, acceleration, brake]() {
            float angle = (pHandling->hFlags & 0x4000)
                              ? -999.0f
                              : m_fSteerAngle;
            ProcessCarWheelPair(0, 2, angle, contactSpeeds,
                                contactPoints, traction, acceleration,
                                brake, true);
        };
        if (!(pHandling->hFlags & 0x8000))
            frontPair();
        float rearAngle = -999.0f;
        if (pHandling->hFlags & 0x4000)
            rearAngle = -m_fSteerAngle;
        else if (pHandling->hFlags & 0x2000)
            rearAngle = At<float>(this, 0x604);
        ProcessCarWheelPair(1, 3, rearAngle, contactSpeeds,
                            contactPoints, traction, acceleration,
                            brake, false);
        if (pHandling->hFlags & 0x8000)
            frontPair();
        if (GetStatus() != 0) {
            if (At<uint8>(this, 0x56C) & 0x10)
                ReduceHornCounter();
        } else {
            ProcessSirenAndHorn(
                !((hFlagsLocal & 0x20000) ||
                  CCheat::m_aCheatsActive[50] || (extraFlags & 4)));
        }
        if (m_nModelIndex != 464)
            ProcessFlyingCarStuff();
    }
    ProcessCarOnFireAndExplode(explodeImmediately);
    if ((At<uint8>(this, 0x56B) & 0x8) &&
        (CTimer::m_FrameCounter & 7) == 5 && UsesSiren() &&
        m_nModelIndex != 423 &&
        FindPlayerVehicle(-1, false) == this)
        CCarAI::MakeWayForCarWithSiren(this);
    float suspensionShake = 0.0f, roughnessShake = 0.0f;
    float wheelSpinRate = 0.0f;
    float speedSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                    m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                    m_vecMoveSpeed.z * m_vecMoveSpeed.z;
    for (int32 i = 0; i < 4; ++i) {
        float change = m_aRatioHistory[i] - m_aWheelRatios[i];
        if (change > 0.3f && !(extraFlags & 8) && speedSq > 0.04f) {
            (void)Damage.GetWheelStatus(i);
            if (change > suspensionShake)
                suspensionShake = change;
        }
        if (m_aWheelRatios[i] < 1.0f && GetStatus() == 0) {
            float roughness =
                static_cast<float>(g_surfaceInfos.GetRoughness(
                    m_aWheelColPoints[i].m_dataB.m_nSurfaceType)) *
                0.1f;
            if (roughness > roughnessShake)
                roughnessShake = roughness;
        }
        char driveType = Transmission(this).m_nDriveType;
        if (m_aWheelCounts[i] <= 0.0f &&
            (m_fGasPedal > 0.5f || m_fGasPedal < -0.5f) &&
            (((i == 0 || i == 2) && driveType != 'R') ||
             ((i == 1 || i == 3) && driveType != 'F')))
            wheelSpinRate += WHEELSPIN_INAIR_TARGET_RATE;
        else if (m_aWheelState[i] == static_cast<tWheelState>(1))
            wheelSpinRate += WHEELSPIN_TARGET_RATE;
        m_aRatioHistory[i] = m_aWheelRatios[i];
        m_aWheelRatios[i] = 1.0f;
    }
    wheelSpinRate *= Transmission(this).m_nDriveType == '4' ? 0.25f
                                                             : 0.5f;
    float rate = wheelSpinRate >= m_fGasPedalAudioRevs
                     ? WHEELSPIN_RISE_RATE
                     : WHEELSPIN_FALL_RATE;
    rate = std::pow(rate, CTimer::ms_fTimeStep);
    m_fGasPedalAudioRevs =
        m_fGasPedalAudioRevs * rate + (1.0f - rate) * wheelSpinRate;
    if ((CTimer::m_snTimeInMilliseconds & 2047) > 800) {
        if (roughnessShake >= 0.29f)
            suspensionShake = 0.0f;
        roughnessShake = 0.0f;
    }
    if (!(extraFlags & 8) &&
        (suspensionShake > 0.0f || roughnessShake > 0.0f) &&
        GetStatus() == 0 && speedSq > 0.01f) {
        float speed = std::sqrt(speedSq);
        if (suspensionShake > 0.0f) {
            float frequency =
                200.0f * suspensionShake * speed * 2000.0f / m_fMass +
                100.0f;
            if (frequency > 250.0f)
                frequency = 250.0f;
            CPad::GetPad(0)->StartShake(
                static_cast<int16>(CTimer::ms_fTimeStep * 20000.0f /
                                   frequency),
                static_cast<uint8>(frequency), 0);
        } else {
            float frequency =
                200.0f * roughnessShake * speed * 2000.0f / m_fMass +
                40.0f;
            if (frequency > 150.0f)
                frequency = 150.0f;
            CPad::GetPad(0)->StartShake(
                static_cast<int16>(CTimer::ms_fTimeStep * 5000.0f /
                                   frequency),
                static_cast<uint8>(frequency), 0);
        }
    }
    At<uint8>(this, 0x56C) &= ~0xA0;
    if (!(At<uint8>(this, 0x56B) & 0x80))
        CCarCtrl::ScanForPedDanger(this);
    if ((hFlagsLocal & 0x20000) &&
        std::sqrt(speedSq) < 0.2f) {
        bool active = false;
        if (GetStatus() == 4 && m_nSpecialColModel >= 0) {
            auto& hydraulic = m_aSpecialHydraulicData[m_nSpecialColModel];
            active =
                (hydraulic.aScriptControl[0] > 0.5f &&
                 hydraulic.aScriptControl[1] > 0.5f) ||
                (hydraulic.aScriptControl[2] > 0.5f &&
                 hydraulic.aScriptControl[3] > 0.5f);
        } else if (GetStatus() == 0 && pDriver && pDriver->IsPlayer()) {
            CPad* pad =
                static_cast<CPlayerPed*>(pDriver)->GetPadFromPlayer();
            active =
                std::fabs(static_cast<float>(
                    pad->GetCarGunLeftRight(false, false))) > 50.0f &&
                std::fabs(static_cast<float>(pad->GetCarGunUpDown(
                    false, this, 0.0f, false))) < 50.0f;
        }
        if (active) {
            const CMatrix& mat = GetMatrix();
            float turnForward = m_vecTurnSpeed.x * mat.xy +
                                m_vecTurnSpeed.y * mat.yy +
                                m_vecTurnSpeed.z * mat.zy;
            float factor = std::pow(0.985f, CTimer::ms_fTimeStep) /
                           (turnForward * turnForward * 5.0f + 1.0f);
            float speed = std::pow(factor, CTimer::ms_fTimeStep) *
                              turnForward -
                          turnForward;
            float force = speed * -m_fTurnMass;
            CVector point(mat.xx + mat.xx * m_vecCOM.x +
                              mat.xy * m_vecCOM.y + mat.xz * m_vecCOM.z,
                          mat.yx + mat.yx * m_vecCOM.x +
                              mat.yy * m_vecCOM.y + mat.yz * m_vecCOM.z,
                          mat.zx + mat.zx * m_vecCOM.x +
                              mat.zy * m_vecCOM.y + mat.zz * m_vecCOM.z);
            ApplyTurnForce(
                CVector(mat.xz * force, mat.yz * force, mat.zz * force),
                point);
        }
    }
    if (m_pTowingVehicle) {
        if (GetStatus() == 6) {
            bool update = false;
            CVehicle* towing =
                static_cast<CVehicle*>(m_pTowingVehicle);
            if (towing->m_vecMoveSpeed.x != 0.0f ||
                towing->m_vecMoveSpeed.y != 0.0f ||
                towing->m_vecMoveSpeed.z != 0.0f || speedSq > 0.01f) {
                update = true;
                towing->UpdateTractorLink(false, false);
            }
            UpdateTrailerLink(false, false);
            if (m_pTowingVehicle && GetStatus() == 6) {
                if (update)
                    towing->UpdateTractorLink(false, true);
                UpdateTrailerLink(false, true);
            }
        } else {
            BreakTowLink();
        }
    } else if (m_pVehicleBeingTowed) {
        if (m_pVehicleBeingTowed->GetStatus() == 6) {
            if (static_cast<CVehicle*>(m_pVehicleBeingTowed)
                    ->m_pTowingVehicle == this) {
                PhysicalRemoveFromMovingList(this);
                PhysicalAddToMovingList(this);
            }
        } else {
            CleanUpOldReference(
                reinterpret_cast<CEntity**>(&m_pVehicleBeingTowed));
            m_pVehicleBeingTowed = nullptr;
        }
    }
    if ((At<uint32>(this, 0x64) & 0x200000) &&
        (At<uint32>(this, 0x64) & 0x1)) {
        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
        At<CVector>(this, 0xB0) = CVector(0.0f, 0.0f, 0.0f);
    } else if (!skipPhysics &&
               (m_fGasPedal == 0.0f || GetStatus() == 5) &&
               std::fabs(m_vecMoveSpeed.x) < 0.0045f &&
               std::fabs(m_vecMoveSpeed.y) < 0.0045f &&
               std::fabs(m_vecMoveSpeed.z) < 0.0045f &&
               (CumulativeDamage <= 0.0f ||
                m_pDamageEntity != FindPlayerPed(-1))) {
        bool planeStopped =
            m_vehicleType != 4 || At<float>(this, 0xBE4) == 0.0f;
        bool heliStopped =
            m_vehicleType != 3 || At<float>(this, 0xBD8) == 0.0f;
        if (planeStopped && heliStopped &&
            (m_nSuspensionHydraulics == 0 ||
             m_nSuspensionHydraulics == m_nOldSuspensionHydraulics) &&
            !(At<uint32>(this, 0x64) & 0x800000)) {
            bool towingStill =
                !m_pTowingVehicle ||
                (static_cast<CVehicle*>(m_pTowingVehicle)
                         ->m_vecMoveSpeed.x == 0.0f &&
                 static_cast<CVehicle*>(m_pTowingVehicle)
                         ->m_vecMoveSpeed.y == 0.0f &&
                 static_cast<CVehicle*>(m_pTowingVehicle)
                         ->m_vecMoveSpeed.z == 0.0f);
            bool touchedPrev = false;
            for (float ratio : m_aRatioHistory)
                if (ratio < 1.0f)
                    touchedPrev = true;
            if (towingStill && touchedPrev) {
                if (m_nModelIndex == 539 ||
                    CCheat::m_aCheatsActive[56])
                    m_nNoOfStaticFrames = 0;
                else {
                    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                    m_vecTurnSpeed.z = 0.0f;
                }
            }
        }
    }
    if (CWeather::Earthquake > 0.0f && m_pMat)
        m_pMat->tz = static_cast<float>(std::rand()) *
                     4.6566129e-10f * CWeather::Earthquake * 0.5f;
    if (m_nModelIndex == 532)
        ProcessHarvester();
    if (m_nModelIndex == 432 &&
        (m_vecMoveSpeed.x != 0.0f || m_vecMoveSpeed.y != 0.0f ||
         m_vecMoveSpeed.z != 0.0f || m_vecTurnSpeed.x != 0.0f ||
         m_vecTurnSpeed.y != 0.0f || m_vecTurnSpeed.z != 0.0f)) {
        Door[4].m_fOpenAngle = Door[4].m_fClosedAngle = 1.0f;
        Door[4].m_fAngle = Door[4].m_fPrevAngle = 1.0f;
        Door[5].m_fOpenAngle = Door[5].m_fClosedAngle = 1.0f;
        Door[5].m_fAngle = Door[5].m_fPrevAngle = 1.0f;
    }
}

// 0x67A600
void CAutomobile::PreRender() {
    CVehicle::PreRender();
    if (!m_pRwObject)
        return;
    // Suspension-height smoothing, same shape as
    // CHeli/CPlane::PreRender (batch54 aux @7704:
    // node2 tz orig low byte 0xcd = target
    // wheelPos.z+upperLimit 3.2, rev retained the
    // seeded height 0.3 -- rev lacked this block).
    // Gate flag as in Heli/Plane; whether orig gates
    // on it is BELUM TERBUKTI (batch54 af flag byte
    // was 0 yet orig moved tz).
    if (m_nVehicleFlags.bVehicleColProcessed) {
        DoBurstAndSoftGroundRatios();
        CVehicleModelInfo* modelInfo = ModelInfo(this);
        for (int32 i = 0; i < 4; ++i) {
            float suspension = m_fSuspensionLength[i];
            float line = m_fLineLength[i];
            float ratio =
                (m_aWheelRatios[i] - (1.0f - suspension / line)) /
                (suspension / line);
            CVector wheelPos;
            modelInfo->GetWheelPosn(i, wheelPos, true);
            float height =
                wheelPos.z + pHandling->fSuspensionUpperLimit;
            if (ratio > 0.0f)
                height -= ratio * suspension;
            if (height > m_aWheelSuspensionHeights[i]) {
                m_aWheelSuspensionHeights[i] = height;
            } else if (!(m_nPhysicalFlags.bUsingSpecialColModel &&
                         (hFlagsLocal & 0x20000))) {
                m_aWheelSuspensionHeights[i] +=
                    (height - m_aWheelSuspensionHeights[i]) * 0.75f;
            } else {
                m_aWheelSuspensionHeights[i] = height;
            }
        }
    }
    // Wheel particles.
    for (int32 i = 0; i < 4; ++i) {
        if (m_aWheelCounts[i] <= 0.0f)
            continue;
        bool bloody = bWheelBloody[i];
        AddSingleWheelParticles(
            m_aWheelState[i], Damage.GetWheelStatus(i),
            m_aWheelAngularVelocity[i], m_aWheelLongitudinalSlip[i],
            &m_aWheelColPoints[i], nullptr, m_wheelScale, i, 0,
            &bloody, 0);
        bWheelBloody[i] = bloody;
    }
    if (!CCullZones::CamNoRain() && !CCullZones::PlayerNoRain())
        AddWaterSplashParticles();
    AddExhaustParticles();
    AddDamagedVehicleParticles();
    // Lights / coronas.
    {
        CMatrix matrix = GetMatrix();
        DoVehicleLights(matrix, GetVehicleAppearance());
    }
    if (this != FindPlayerVehicle(-1, false) ||
        !CameraLookingForwardFirstPerson())
        CShadows::StoreShadowForVehicle(this, static_cast<VEH_SHD_TYPE>(0));
    // Wheels. Orig 0x67B4D8..0x67B554 (batch59
    // disasm): nodes 2/5/4/7 with flags 7 on the tank
    // (model 432), 0 otherwise (rev passed 1/0/1/0,
    // wrongly gating the asin-camber lane), then
    // nodes 3/6 whenever present (rev only on the
    // tank; batch59 monster aux node3 tz orig
    // height[3] rev retained seeded 3.0).
    {
        const int32 wheelFlags = m_nModelIndex == 432 ? 7 : 0;
        UpdateWheelMatrix(2, wheelFlags);
        UpdateWheelMatrix(5, wheelFlags);
        UpdateWheelMatrix(4, wheelFlags);
        UpdateWheelMatrix(7, wheelFlags);
        if (m_aCarNodes[3])
            UpdateWheelMatrix(3, wheelFlags);
        if (m_aCarNodes[6])
            UpdateWheelMatrix(6, wheelFlags);
    }
    // Doors.
    ProcessSwingingDoor(16, BONNET);
    ProcessSwingingDoor(17, BOOT);
    ProcessSwingingDoor(10, FRONT_LEFT_DOOR);
    ProcessSwingingDoor(8, FRONT_RIGHT_DOOR);
    ProcessSwingingDoor(11, REAR_LEFT_DOOR);
    ProcessSwingingDoor(9, REAR_RIGHT_DOOR);
    // Bouncing panels + chassis.
    const CMatrix& mat = GetMatrix();
    CVector moveForce = m_vecOldMoveSpeed;
    CVector turnForce = m_vecOldTurnSpeed;
    for (int32 i = 0; i < 3; ++i) {
        int32 node = BouncingPanels[i].m_nComponentIndex;
        if (node >= 0 && m_aCarNodes[node])
            BouncingPanels[i].ProcessPanel(
                this, m_aCarNodes[node], moveForce, turnForce,
                DoorRotation[i], 1.0f);
    }
    if (m_aCarNodes[18] && Damage.GetDoorStatus(BONNET) == 1) {
        CMatrix frameMatrix(&m_aCarNodes[18]->modelling, false);
        CVector framePos(frameMatrix.tx, frameMatrix.ty,
                         frameMatrix.tz);
        CVector impact(mat.xx * framePos.x + mat.xy * framePos.y +
                           mat.xz * framePos.z,
                       mat.yx * framePos.x + mat.yy * framePos.y +
                           mat.yz * framePos.z,
                       mat.zx * framePos.x + mat.zy * framePos.y +
                           mat.zz * framePos.z);
        ChassisDoor.Process(this, moveForce, turnForce, impact);
        frameMatrix.SetRotate(0.0f, 0.0f, ChassisDoor.m_fAngle);
        frameMatrix.tx = framePos.x;
        frameMatrix.ty = framePos.y;
        frameMatrix.tz = framePos.z;
        frameMatrix.UpdateRW();
    }
    // Orig 0x67B7AC: old speeds snapshot after panels/
    // chassis, before misc components. Rev never wrote
    // them (batch52 PreRender @2770 orig=00 rev=80,
    // seeded oldMoveSpeed.x=1.0 vs orig move+friction=0).
    m_vecOldMoveSpeed = CVector(
        m_vecMoveSpeed.x + m_vecMoveFriction.x,
        m_vecMoveSpeed.y + m_vecMoveFriction.y,
        m_vecMoveSpeed.z + m_vecMoveFriction.z);
    m_vecOldTurnSpeed = CVector(
        m_vecTurnSpeed.x + m_vecTurnFriction.x,
        m_vecTurnSpeed.y + m_vecTurnFriction.y,
        m_vecTurnSpeed.z + m_vecTurnFriction.z);
    // Misc components (towtruck/forklift/packer/dozer/dumper/androm).
    if (m_aCarNodes[20])
        SetComponentRotation(m_aCarNodes[20], 0,
                             m_nSuspensionHydraulics * 0.0002f, false);
    if (m_aCarNodes[21])
        SetComponentRotation(m_aCarNodes[21], 0,
                             m_nSuspensionHydraulics * -0.0001f, false);
    if (m_aCarNodes[22])
        SetComponentRotation(m_aCarNodes[22], 0, GunOrientation,
                             false);
    if (m_aCarNodes[23])
        SetComponentRotation(m_aCarNodes[23], 1, GunElevation,
                             false);
    if (m_aCarNodes[24])
        SetComponentRotation(m_aCarNodes[24], 0,
                             m_nSuspensionHydraulics * 0.0006f, false);
    // Propeller / rotor.
    if (m_aCarNodes[19])
        SetComponentRotation(m_aCarNodes[19], 2, PropRotate, false);
}
