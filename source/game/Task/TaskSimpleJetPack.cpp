// CTaskSimpleJetPack — see TaskSimpleJetPack.h. Bodies
// reimplemented from the arm64 disassembly at 0x58B2E0
// (CreateTask), 0x64A9E8..0x64C3D4 and 0x64DB7C..0x64DE54
// (Clone/GetTaskType/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CPed/CEntity: +0x08 position (when no matrix), +0x18
//     matrix* (rows at +0x00/+0x10/+0x20, position +0x30),
//     +0x20 clump, +0x5A entity type byte (low 3 bits:
//     2 vehicle, 3 ped, 4 object), +0x64 physical flags
//     (byte +0x65 bit 0 = in water), +0x68 move speed,
//     +0xB0 mass, +0x198 ped audio entity, +0x538
//     intelligence* (task at +0x28 inside it), +0x540 player
//     data* (move blend ratio at +0x20), +0x584 ped flags
//     (uint64s; bit 0 gates most input/anim paths), +0x5D0/
//     +0x5D8 leg frame data* (quat at +0x10), +0x630 motion
//     anim group, +0x6AC health, +0x6C4 current heading,
//     +0x6C8 desired heading, +0x730 weapon slots (stride
//     0x20, type int32 first), +0x8DC current weapon slot
//     (int8), +0x8E0 lock-on target entity*.
//   CEvent: vtable slot 2 = type, slot 3 = priority
//     (names INFERENSI). CWeaponInfo: +0x00 type int32,
//     +0x18 flag byte (bit 1). TheCamera: +0x5F active cam,
//     cams stride 0x228 with +0x2E0/+0x2E4 front vector
//     (INFERENSI), +0x154 heading float (INFERENSI).
//   RpClump: +0x08 frame* (modelling matrix at frame+0x20,
//     position at frame+0x50). RpAtomic: +0x30 geometry*.
//   CStreaming info: stride 20, state byte at +16
//     (INFERENSI from 370*20+16 = 0x1CF8).

#include "TaskSimpleJetPack.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetClumpModelInfo(void* clump)
    asm("_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump");
void ExtAddRef(void* modelInfo) asm("_ZN14CBaseModelInfo6AddRefEv");
void ExtRemoveRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo9RemoveRefEv");
void* ExtGetFirstAtomic(void* clump) asm("_Z14GetFirstAtomicP7RpClump");
void* ExtRpSkinGeometryGetSkin(void* geometry)
    asm("RpSkinGeometryGetSkin");
void ExtAtomicRemoveAnimFromSkinCB(void* atomic, void* data)
    asm("_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv");
void* ExtRpClumpForAllAtomics(void* clump, void* cb, void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
void ExtRpClumpDestroy(void* clump) asm("_Z14RpClumpDestroyP7RpClump");
void ExtRpClumpRender(void* clump) asm("_Z13RpClumpRenderP7RpClump");
void ExtFxKill(void* fx) asm("_ZN10FxSystem_c4KillEv");
void ExtFxPlay(void* fx) asm("_ZN10FxSystem_c4PlayEv");
void ExtFxSetLocalParticles(void* fx, uint8 local)
    asm("_ZN10FxSystem_c17SetLocalParticlesEh");
void ExtFxCopyParentMatrix(void* fx)
    asm("_ZN10FxSystem_c16CopyParentMatrixEv");
void ExtFxSetMatrix(void* fx, void* matrix)
    asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag");
void ExtFxSetOffsetPos(void* fx, void* pos)
    asm("_ZN10FxSystem_c12SetOffsetPosEP5RwV3d");
void ExtFxSetConstTime(void* fx, uint8 enable, float time)
    asm("_ZN10FxSystem_c12SetConstTimeEhf");
void* ExtCreateFxSystem(void* manager, char* name, void* pos,
                        void* matrix, uint8 parent)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtReplaceWeapon(void* ped)
    asm("_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv");
void ExtRemoveWeapon(void* ped, int32 arg)
    asm("_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
int32 ExtGetWeaponSkill(void* ped) asm("_ZN4CPed14GetWeaponSkillEv");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void ExtProcessPlayerWeapon(void* task, void* ped)
    asm("_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void ExtSetRealMoveAnim(void* ped)
    asm("_ZN10CPlayerPed15SetRealMoveAnimEv");
void ExtAudioTurnOn(void* audio)
    asm("_ZN17CAEPedAudioEntity13TurnOnJetPackEv");
void ExtAudioTurnOff(void* audio)
    asm("_ZN17CAEPedAudioEntity14TurnOffJetPackEv");
void ExtAudioUpdate(void* audio, float thrust, float angle)
    asm("_ZN17CAEPedAudioEntity13UpdateJetPackEff");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void ExtApplyMoveForce(void* ped, float x, float y, float z)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
float ExtCalculateGroundHeight(void* camera, uint32 arg)
    asm("_ZN7CCamera21CalculateGroundHeightEj");
int32 ExtGetLookDirection(void* camera)
    asm("_ZN7CCamera16GetLookDirectionEv");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
int32 ExtGetInputType() asm("_ZN4CHID12GetInputTypeEv");
bool ExtHIDIsPressed(int32 mapping, float* value)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
bool ExtPadGetTarget(void* pad, bool arg)
    asm("_ZN4CPad9GetTargetEb");
int32 ExtPadGetBrake(void* pad) asm("_ZN4CPad8GetBrakeEv");
int32 ExtPadGetAccelerate(void* pad) asm("_ZN4CPad13GetAccelerateEv");
int32 ExtPadWalkLeftRight(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int32 ExtPadWalkUpDown(void* pad) asm("_ZN4CPad16GetPedWalkUpDownEv");
bool ExtPadLookLeft(void* pad, bool arg)
    asm("_ZN4CPad11GetLookLeftEb");
bool ExtPadLookRight(void* pad, bool arg)
    asm("_ZN4CPad12GetLookRightEb");
bool ExtPadJetpackHover(void* pad) asm("_ZN4CPad15GetJetpackHoverEv");
void ExtCreatePickupCoors(float x, float y, float z, float* outX,
                          float* outY, float* outZ)
    asm("_ZN8CPickups29CreatePickupCoorsCloseToCoorsEfffPfS0_S0_");
void ExtGenerateNewOne(float x, float y, float z, uint32 model,
                       uint8 type, uint32 a, uint32 b, bool c,
                       char* name)
    asm("_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc");
void ExtRtQuatRotate(void* quat, const void* axis, float angle,
                     int32 combine)
    asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
void* ExtGetFrameFromName(void* clump, const char* name)
    asm("_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc");
void* ExtGetAnimHierarchy(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* ExtGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void ExtRwMatrixTranslate(void* matrix, const void* offset,
                          int32 combine)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
void ExtRwMatrixRotate(void* matrix, const void* axis, float angle,
                       int32 combine)
    asm("_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType");
void ExtRwFrameUpdateObjects(void* frame)
    asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void* ExtRwFrameGetLTM(void* frame) asm("_Z13RwFrameGetLTMP7RwFrame");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetObjectRef(void* object) asm("_Z14GettPoolObjRefP7CObject");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char theCamera[] asm("TheCamera");
extern void* gFxMan asm("g_fxMan");
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char streamingInfo[] asm("_ZN10CStreaming16ms_aInfoForModelE");
extern float xAxisIK[3] asm("_ZN6CPedIK7XaxisIKE");
extern float yAxisIK[3] asm("_ZN6CPedIK7YaxisIKE");
extern float zAxisIK[3] asm("_ZN6CPedIK7ZaxisIKE");
extern float jetpackPosOffset[3] asm("JETPACK_POS_OFFSET");
extern float jetpackRotAxis[3] asm("JETPACK_ROT_AXIS");
} // extern "C"

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

constexpr int32 kJetpackModel = 370;
constexpr float kPi = 3.1415927410125732f;
constexpr float kTwoPi = 6.2831854820251465f;

CVector& EntityPos(void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}
float* PedMatrix(CPed* ped) { return At<float*>(ped, 0x18); }
bool PedFlag0(const void* ped) { return At<uint8>(ped, 0x584) & 1; }

void ApplyForce(void* ped, float x, float y, float z) {
    ExtApplyMoveForce(ped, x, y, z);
}

} // namespace

float CTaskSimpleJetPack::THRUST_NOMINAL = 0.8f;
float CTaskSimpleJetPack::THRUST_FULL = 0.6f;
float CTaskSimpleJetPack::THRUST_STRAFE = 0.3f;
float CTaskSimpleJetPack::THRUST_STOP = 0.5f;
float CTaskSimpleJetPack::THRUST_MAX_ANGLE = 1.308997f;
float CTaskSimpleJetPack::THRUST_MOVE_DAMPING = 0.02f;
float CTaskSimpleJetPack::JETPACK_TURN_RATE = -0.05f;
float CTaskSimpleJetPack::JETPACK_ANGLE_RATE = 0.9f;
float CTaskSimpleJetPack::LEG_SWING_MAX_ANGLE = 0.7853982f;
float CTaskSimpleJetPack::LEG_SWING_DELTA_V_MULT = -0.2f;
float CTaskSimpleJetPack::LEG_SWING_GRAVITY_MULT = 0.01f;
float CTaskSimpleJetPack::LEG_SWING_DAMP_FRAC = 0.98f;

CTaskSimpleJetPack::CTaskSimpleJetPack(const CVector* targetPos,
                                       float cruiseHeight,
                                       int32 hoverTime,
                                       CEntity* targetEnt)
    : m_bIsFinished(false), m_bAddedIdleAnim(false),
      m_bAnimsReferenced(false), m_bAttackButtonPressed(false),
      m_bSwitchedWeapons(false), m_nThrustStop(0), m_nThrustFwd(0),
      m_fThrustStrafe(0.0f), m_fThrustAngle(0.0f),
      m_fLegSwingFwd(0.0f), m_fLegSwingSide(0.0f),
      m_fLegTwist(0.0f), m_fLegSwingFwdSpeed(0.0f),
      m_fLegSwingSideSpeed(0.0f), m_fLegTwistSpeed(0.0f),
      m_fOldHeading(0.0f), m_pJetPackClump(nullptr), m_pAnim(nullptr),
      m_fCruiseHeight(cruiseHeight), m_nHoverTime(hoverTime),
      m_nStartHover(0), m_pTargetEnt(targetEnt), m_pFxSysL(nullptr),
      m_pFxSysR(nullptr) {
    // m_fxKeyTime deliberately left indeterminate (quirk).
    if (m_pTargetEnt)
        ExtRegisterReference(
            m_pTargetEnt,
            reinterpret_cast<void**>(&m_pTargetEnt));
    if (targetPos)
        m_vecTargetPos = *targetPos;
}

CTaskSimpleJetPack::~CTaskSimpleJetPack() {
    if (m_pJetPackClump) {
        ExtRemoveRef(ExtGetClumpModelInfo(m_pJetPackClump));
        void* atomic = ExtGetFirstAtomic(m_pJetPackClump);
        if (atomic && ExtRpSkinGeometryGetSkin(At<void*>(atomic, 0x30)))
            ExtRpClumpForAllAtomics(
                m_pJetPackClump,
                reinterpret_cast<void*>(&ExtAtomicRemoveAnimFromSkinCB),
                nullptr);
        ExtRpClumpDestroy(m_pJetPackClump);
        m_pJetPackClump = nullptr;
    }
    StopJetPackEffect();
    if (m_pTargetEnt)
        ExtCleanUpOldReference(
            m_pTargetEnt,
            reinterpret_cast<void**>(&m_pTargetEnt));
}

void CTaskSimpleJetPack::StopJetPackEffect() {
    if (m_pFxSysL) {
        ExtFxKill(m_pFxSysL);
        m_pFxSysL = nullptr;
    }
    if (m_pFxSysR) {
        ExtFxKill(m_pFxSysR);
        m_pFxSysR = nullptr;
    }
}

CTask* CTaskSimpleJetPack::Clone() const {
    return new CTaskSimpleJetPack(&m_vecTargetPos, m_fCruiseHeight,
                                  m_nHoverTime, m_pTargetEnt);
}

int32 CTaskSimpleJetPack::GetTaskType() const { return 1303; }

void CTaskSimpleJetPack::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1303) {
        ExtClassSerializeError(1303, GetTaskType());
        return;
    }
    SaveValue<CVector>(m_vecTargetPos);
    SaveValue<float>(m_fCruiseHeight);
    SaveValue<int32>(m_nHoverTime);
    if (!m_pTargetEnt) {
        SaveValue<int32>(0);
        return;
    }
    const int32 type = At<uint8>(m_pTargetEnt, 0x5A) & 7;
    SaveValue<int32>(type);
    int32 ref;
    if (type == 2)
        ref = ExtGetVehicleRef(m_pTargetEnt);
    else if (type == 4)
        ref = ExtGetObjectRef(m_pTargetEnt);
    else if (type == 3)
        ref = ExtGetPedRef(m_pTargetEnt);
    else
        return; // type saved, no ref (quirk)
    SaveValue<int32>(ref);
}

CTask* CTaskSimpleJetPack::CreateTask() {
    const CVector targetPos = LoadValue<CVector>();
    const float cruiseHeight = LoadValue<float>();
    const int32 hoverTime = LoadValue<int32>();
    const int32 type = LoadValue<int32>();
    CEntity* targetEnt = nullptr;
    if (type == 2 || type == 4 || type == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            void* ent = type == 2   ? ExtGetVehicle(ref)
                        : type == 4 ? ExtGetObject(ref)
                                    : ExtGetPed(ref);
            targetEnt = static_cast<CEntity*>(ent);
        }
    }
    return new CTaskSimpleJetPack(&targetPos, cruiseHeight, hoverTime,
                                  targetEnt);
}

bool CTaskSimpleJetPack::MakeAbortable(CPed* ped, int32 /*priority*/,
                                       const CEvent* event) {
    if (event) {
        if (VCall<int32>(event, 2) == 9) {
            if (At<float>(ped, 0x6AC) > 0.0f)
                return false;
            if (!PedFlag0(ped) && !(At<uint8>(ped, 0x65) & 1))
                return false;
        }
        if (ExtIsPlayer(ped) && VCall<int32>(event, 2) == 58)
            return true; // no cleanup (quirk)
        if (VCall<int32>(event, 3) < 63)
            return false;
    }
    if (m_bSwitchedWeapons && ExtIsPlayer(ped)) {
        ExtReplaceWeapon(ped);
        m_bSwitchedWeapons = false;
    }
    m_bIsFinished = true;
    StopJetPackEffect();
    ExtAudioTurnOff(static_cast<char*>(static_cast<void*>(ped)) +
                    0x198);
    return true;
}

bool CTaskSimpleJetPack::ProcessPed(CPed* ped) {
    if (m_bIsFinished) {
        if (m_bSwitchedWeapons && ExtIsPlayer(ped))
            ExtReplaceWeapon(ped);
        StopJetPackEffect();
        return true;
    }
    if (!m_bSwitchedWeapons) {
        if (ExtIsPlayer(ped))
            ExtRemoveWeapon(ped, 1);
        m_bSwitchedWeapons = true;
    }
    At<uint64>(ped, 0x58C) |= uint64(1) << 40;
    if (!ProcessAnims(ped))
        return false;
    if (At<float>(ped, 0x6AC) < 1.0f) {
        m_nThrustStop = 0;
        m_nThrustFwd = 0;
        m_fThrustAngle = 0.0f;
        m_fThrustStrafe += (std::rand() & 1) ? 1.0f : -1.0f;
        if (m_fThrustStrafe > 3.0f)
            m_fThrustStrafe = 3.0f;
        else if (m_fThrustStrafe < -3.0f)
            m_fThrustStrafe = -3.0f;
        float& desired = At<float>(ped, 0x6C8);
        desired += timerTimeStep *
                   (JETPACK_TURN_RATE *
                    std::sin(static_cast<float>(timerMs) *
                             1.5707964f / 1000.0f) *
                    (static_cast<float>(std::rand()) *
                     4.6566129e-10f));
        if (void* playerData = At<void*>(ped, 0x540))
            At<float>(playerData, 0x20) = 0.0f;
    } else if (ExtIsPlayer(ped)) {
        ProcessControlInput(reinterpret_cast<CPlayerPed*>(ped));
    }
    ProcessThrust(ped);
    if (m_nThrustFwd > 0 || std::fabs(m_fThrustStrafe) > 0.1f)
        At<uint64>(ped, 0x584) &= ~uint64(1);
    return false;
}

bool CTaskSimpleJetPack::ProcessAnims(CPed* ped) {
    const uint8 state =
        At<uint8>(streamingInfo, kJetpackModel * 20 + 16);
    if (state != 1) {
        ExtRequestModel(kJetpackModel, 8);
        if (!m_pJetPackClump)
            return false;
    } else if (!m_pJetPackClump) {
        void* modelInfo = modelInfoPtrs[kJetpackModel];
        m_pJetPackClump = static_cast<RpClump*>(
            VCall<void*>(modelInfo, 11));
        ExtAddRef(modelInfo);
        if (!m_pJetPackClump)
            return false;
    }
    if (!PedFlag0(ped)) {
        ExtBlendAnimation(At<void*>(ped, 0x20),
                          At<int32>(ped, 0x630), 3, 4.0f);
        ExtSetMoveState(ped, 1);
    } else if (ExtIsPlayer(ped)) {
        ExtSetRealMoveAnim(ped);
    }
    return true;
}

void CTaskSimpleJetPack::ProcessControlAI(CPed* /*ped*/) {}

void CTaskSimpleJetPack::ProcessControlInput(CPlayerPed* ped) {
    void* pad = ExtGetPadFromPlayer(ped);
    {
        const int8 slot = At<int8>(ped, 0x8DC);
        const int32 weaponType = At<int32>(ped, 0x730 + slot * 0x20);
        void* info = ExtGetWeaponInfo(
            weaponType, static_cast<int8>(ExtGetWeaponSkill(ped)));
        if (At<int32>(info, 0) == 1 && (At<uint8>(info, 0x18) & 2)) {
            void* task = At<void*>(At<void*>(ped, 0x538), 0x28);
            if (task && VCall<int32>(task, 5) == 0)
                ExtProcessPlayerWeapon(task, ped);
        }
    }
    const float leftRight =
        static_cast<float>(static_cast<int16>(ExtPadWalkLeftRight(pad)));
    const float upDown =
        static_cast<float>(static_cast<int16>(ExtPadWalkUpDown(pad)));
    const float moveMag =
        std::sqrt(upDown * upDown + leftRight * leftRight) / 60.0f;
    void* lockOn = At<void*>(ped, 0x8E0);

    if (ExtGetInputType() == 2 && !PedFlag0(ped)) {
        const uint8 activeCam = At<uint8>(theCamera, 0x5F);
        const float frontX =
            At<float>(theCamera, activeCam * 0x228 + 0x2E0);
        const float frontY =
            At<float>(theCamera, activeCam * 0x228 + 0x2E4);
        const float strafeInput = leftRight * 0.0078125f;
        const float angleInput = upDown * 0.0078125f;
        const bool look3 = ExtGetLookDirection(theCamera) == 3;
        At<float>(ped, 0x6C8) =
            std::atan2(-(look3 ? frontX : -frontX),
                       look3 ? frontY : -frontY);
        const float powRate =
            std::pow(JETPACK_ANGLE_RATE, timerTimeStep);
        m_fThrustAngle = powRate * m_fThrustAngle +
                         (angleInput - powRate * angleInput) *
                             THRUST_MAX_ANGLE;
        if (strafeInput < 0.0f)
            m_fThrustStrafe =
                std::fmax(m_fThrustStrafe - timerTimeStep * 0.1f,
                          -1.0f);
        else if (strafeInput > 0.0f)
            m_fThrustStrafe =
                std::fmin(m_fThrustStrafe + timerTimeStep * 0.1f, 1.0f);
        else if (m_fThrustStrafe > 0.0f)
            m_fThrustStrafe =
                std::fmax(m_fThrustStrafe - timerTimeStep * 0.05f,
                          0.0f);
        else if (m_fThrustStrafe < 0.0f)
            m_fThrustStrafe =
                std::fmin(m_fThrustStrafe + timerTimeStep * 0.05f,
                          0.0f);
        if (lockOn)
            goto targetForce;
        goto hover;
    }
    if (!lockOn && !PedFlag0(ped) && !ExtPadGetTarget(pad, false)) {
        // Manual turn/angle.
        const float turnInput = leftRight * 0.0078125f;
        const float angleInput = upDown * 0.0078125f;
        if (turnInput != 0.0f) {
            float& desired = At<float>(ped, 0x6C8);
            desired += turnInput * JETPACK_TURN_RATE * timerTimeStep;
            if (desired > kPi)
                desired -= kTwoPi;
            else if (desired < -kPi)
                desired += kTwoPi;
        }
        const float powRate =
            std::pow(JETPACK_ANGLE_RATE, timerTimeStep);
        m_fThrustAngle = powRate * m_fThrustAngle +
                         (angleInput - powRate * angleInput) *
                             THRUST_MAX_ANGLE;
        if (lockOn && !PedFlag0(ped))
            goto targetForce;
        goto hover;
    }
    if (moveMag > 0.0f) {
        At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
            ExtGetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight,
                                           upDown) -
            At<float>(theCamera, 0x154));
        m_fThrustAngle =
            moveMag * (THRUST_MAX_ANGLE * -0.75f) * 0.46875f;
        if (lockOn && !PedFlag0(ped))
            goto targetForce;
        goto hover;
    }
    At<float>(At<void*>(ped, 0x540), 0x20) = 0.0f;
    if (lockOn)
        goto targetForce;
    goto hover;

targetForce: {
    const CVector& pedPos = EntityPos(ped);
    const CVector& targetPos = EntityPos(lockOn);
    const float dx = pedPos.x - targetPos.x;
    const float dy = pedPos.y - targetPos.y;
    const float radius =
        3.0f + std::fabs(pedPos.z - targetPos.z) * 0.2f;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (dist < radius) {
        const float scale = 3.0f - dist / radius * 3.0f;
        const float inv = 1.0f / std::fmax(dist, 0.1f);
        const float mass = At<float>(ped, 0xB0);
        ApplyForce(ped,
                   dx * inv * scale * 0.008f * THRUST_FULL * mass *
                       timerTimeStep,
                   dy * inv * scale * 0.008f * THRUST_FULL * mass *
                       timerTimeStep,
                   0.0f);
    }
}
hover:
    if (ExtGetInputType() == 2 && !PedFlag0(ped)) {
        m_nThrustStop = 0;
        if (ExtPadGetBrake(pad) & 0xFFFF)
            m_nThrustFwd = -1;
        else
            m_nThrustFwd =
                (ExtPadGetAccelerate(pad) & 0xFFFF) || upDown != 0.0f
                    ? 1
                    : 0;
        if (ExtPadJetpackHover(pad))
            goto hoverOn;
        if (m_fThrustStrafe > 0.0f)
            m_fThrustStrafe =
                std::fmax(m_fThrustStrafe - timerTimeStep * 0.05f,
                          0.0f);
        else if (m_fThrustStrafe < 0.0f)
            m_fThrustStrafe =
                std::fmin(m_fThrustStrafe + timerTimeStep * 0.05f,
                          0.0f);
    } else if (ExtPadJetpackHover(pad)) {
        goto hoverOn;
    } else {
        m_nThrustStop = 0;
        m_nThrustFwd = 0;
    }
    goto afterHover;
hoverOn:
    m_nThrustStop = 1;
    m_nThrustFwd = 0;
    m_fThrustStrafe = 0.0f;
afterHover:
    if (ExtPadGetAccelerate(pad) & 0xFFFF)
        m_nThrustFwd = 1;
    if (ExtPadGetBrake(pad) & 0xFFFF)
        m_nThrustFwd = -1;
    {
        const int32 walkUpDown = ExtPadWalkUpDown(pad);
        int32 walkLeftRight = ExtPadWalkLeftRight(pad);
        if (ExtGetInputType() == 2) {
            if (ExtHIDIsPressed(0x56, nullptr))
                m_nThrustFwd = 1;
            if (ExtHIDIsPressed(0x57, nullptr))
                m_nThrustFwd = -1;
            if (ExtHIDIsPressed(0x56, nullptr) &&
                ExtHIDIsPressed(0x57, nullptr))
                m_nThrustFwd = 0;
        }
        if (m_nThrustFwd == 0 && PedFlag0(ped))
            walkLeftRight = 0;
        else if (std::abs(static_cast<int32>(
                     static_cast<int16>(walkUpDown))) > 64)
            walkLeftRight = 0;
        else if (std::abs(static_cast<int32>(
                     static_cast<int16>(walkLeftRight))) >= 65)
            m_nThrustFwd = 0;

        auto decayStrafe = [this]() {
            if (m_fThrustStrafe > 0.0f)
                m_fThrustStrafe =
                    std::fmax(m_fThrustStrafe - timerTimeStep * 0.05f,
                              0.0f);
            else if (m_fThrustStrafe < 0.0f)
                m_fThrustStrafe =
                    std::fmin(m_fThrustStrafe + timerTimeStep * 0.05f,
                              0.0f);
        };
        if (ExtPadLookLeft(pad, true) || walkLeftRight < 0) {
            if (!ExtPadGetTarget(pad, false))
                m_fThrustStrafe = std::fmax(
                    m_fThrustStrafe - timerTimeStep * 0.1f, -1.0f);
            else
                decayStrafe();
        } else if (ExtPadLookRight(pad, true) || walkLeftRight > 0) {
            if (!ExtPadGetTarget(pad, false))
                m_fThrustStrafe = std::fmin(
                    m_fThrustStrafe + timerTimeStep * 0.1f, 1.0f);
            else
                decayStrafe();
        } else {
            decayStrafe();
        }
    }
    {
        float& blend = At<float>(At<void*>(ped, 0x540), 0x20);
        if (moveMag > 0.0f) {
            const float step = timerTimeStep * 0.07f;
            blend = moveMag - blend > step ? blend + step : moveMag;
        } else {
            blend = 0.0f;
        }
    }
}

void CTaskSimpleJetPack::ProcessThrust(CPed* ped) {
    const CVector entrySpeed = At<CVector>(ped, 0x68);
    float* matrix = PedMatrix(ped);
    const float mass = At<float>(ped, 0xB0);
    if (m_nThrustStop) {
        ApplyForce(ped,
                   matrix[8] * 0.008f * mass * timerTimeStep,
                   matrix[9] * 0.008f * mass * timerTimeStep,
                   matrix[10] * 0.008f * mass * timerTimeStep);
        CVector& speed = At<CVector>(ped, 0x68);
        const float lenSq = speed.x * speed.x + speed.y * speed.y +
                            speed.z * speed.z;
        float stop = THRUST_STOP * 0.008f * timerTimeStep;
        if (stop * stop > lenSq)
            stop *= 0.75f;
        if (stop * stop > lenSq) {
            speed = CVector(0.0f, 0.0f, 0.0f);
        } else {
            const float inv = 1.0f / std::sqrt(lenSq);
            ApplyForce(ped, -speed.x * inv * stop * mass,
                       -speed.y * inv * stop * mass,
                       -speed.z * inv * stop * mass);
        }
    } else {
        const float thrust = m_nThrustFwd < 0
                                 ? THRUST_NOMINAL * 0.5f
                                 : THRUST_NOMINAL;
        ApplyForce(ped,
                   matrix[8] * 0.008f * thrust * mass * timerTimeStep,
                   matrix[9] * 0.008f * thrust * mass * timerTimeStep,
                   matrix[10] * 0.008f * thrust * mass *
                       timerTimeStep);
        if (m_nThrustFwd >= 1) {
            const float sinA = std::sin(m_fThrustAngle);
            const float cosA = std::cos(m_fThrustAngle);
            float dirX = matrix[4] * sinA - cosA * matrix[8];
            float dirY = matrix[5] * sinA - cosA * matrix[9];
            float dirZ = std::fmin(
                matrix[6] * sinA - cosA * matrix[10], 0.75f);
            float factor = 1.0f;
            const float ground =
                ExtCalculateGroundHeight(theCamera, 2) + 100.0f;
            const float posZ = EntityPos(ped).z;
            if (posZ > ground) {
                const float ground2 =
                    ExtCalculateGroundHeight(theCamera, 2) + 100.0f;
                factor = std::fmax(1.0f + (posZ - ground2) / -20.0f,
                                   0.0f);
            }
            ApplyForce(ped,
                       dirX * 0.008f * factor * THRUST_FULL * mass *
                           timerTimeStep,
                       dirY * 0.008f * factor * THRUST_FULL * mass *
                           timerTimeStep,
                       dirZ * 0.008f * factor * THRUST_FULL * mass *
                           timerTimeStep);
        }
        if (m_fThrustStrafe != 0.0f) {
            ApplyForce(
                ped,
                m_fThrustStrafe * matrix[0] * 0.008f * THRUST_STRAFE *
                    mass * timerTimeStep,
                m_fThrustStrafe * matrix[1] * 0.008f * THRUST_STRAFE *
                    mass * timerTimeStep,
                m_fThrustStrafe * matrix[2] * 0.008f * THRUST_STRAFE *
                    mass * timerTimeStep);
        }
    }

    // Leg swing from the speed change this frame.
    const CVector& speed = At<CVector>(ped, 0x68);
    const float sumX = (speed.x - entrySpeed.x) +
                       (speed.x - m_vecOldSpeed.x);
    const float sumY = (speed.y - entrySpeed.y) +
                       (speed.y - m_vecOldSpeed.y);
    const float sumZ = (speed.z - entrySpeed.z) +
                       (speed.z - m_vecOldSpeed.z);
    const float dampPow = std::pow(LEG_SWING_DAMP_FRAC, timerTimeStep);
    const bool grounded = At<uint64>(ped, 0x584) & 3;
    auto swing = [dampPow, grounded](float dot, float& angle,
                                           float& angleSpeed) {
        if (grounded)
            dot = 0.0f;
        angleSpeed =
            dampPow * (angleSpeed - LEG_SWING_DELTA_V_MULT * dot -
                       std::sin(angle) * LEG_SWING_GRAVITY_MULT *
                           timerTimeStep);
        angle += timerTimeStep * angleSpeed;
        if (angle > LEG_SWING_MAX_ANGLE)
            angle = LEG_SWING_MAX_ANGLE;
        else if (angle < -LEG_SWING_MAX_ANGLE)
            angle = -LEG_SWING_MAX_ANGLE;
    };
    swing(sumX * matrix[4] + sumY * matrix[5] + sumZ * matrix[6],
          m_fLegSwingFwd, m_fLegSwingFwdSpeed);
    swing(sumX * matrix[0] + sumY * matrix[1] + sumZ * matrix[2],
          m_fLegSwingSide, m_fLegSwingSideSpeed);
    m_fLegTwist *= dampPow;

    CVector& moveSpeed = At<CVector>(ped, 0x68);
    const float len = std::sqrt(moveSpeed.x * moveSpeed.x +
                                moveSpeed.y * moveSpeed.y +
                                moveSpeed.z * moveSpeed.z);
    const float damp =
        std::pow(1.0f - THRUST_MOVE_DAMPING * len, timerTimeStep);
    moveSpeed.x *= damp;
    moveSpeed.y *= damp;
    moveSpeed.z *= damp;
    m_vecOldSpeed = moveSpeed;

    if (!m_bIsFinished) {
        void* audio =
            static_cast<char*>(static_cast<void*>(ped)) + 0x198;
        ExtAudioTurnOn(audio);
        ExtAudioUpdate(audio, static_cast<float>(m_nThrustFwd),
                       m_fThrustAngle);
    }
}

void CTaskSimpleJetPack::DropJetPack(CPed* ped) {
    if (!m_bIsFinished) {
        const CVector& pos = EntityPos(ped);
        CVector out;
        ExtCreatePickupCoors(pos.x, pos.y, pos.z, &out.x, &out.y,
                             &out.z);
        ExtGenerateNewOne(out.x, out.y, out.z, kJetpackModel, 5, 0, 0,
                          true, nullptr);
    }
    VCall<bool>(this, 7, ped, 1, static_cast<const CEvent*>(nullptr));
    m_nThrustStop = 0;
    m_nThrustFwd = 0;
    m_fThrustStrafe = 0.0f;
}

void CTaskSimpleJetPack::ApplyRollAndPitch(CPed* ped) {
    if (At<uint8>(ped, 0x584) & 3)
        return;
    const float fwdDeg = m_fLegSwingFwd * 180.0f / kPi;
    const float sideDeg = m_fLegSwingSide * 180.0f / kPi;
    for (int32 i = 0; i < 2; ++i) {
        void* frameData = At<void*>(ped, 0x5D0 + i * 8);
        void* quat = static_cast<char*>(frameData) + 0x10;
        ExtRtQuatRotate(quat, zAxisIK, fwdDeg, 2);
        ExtRtQuatRotate(quat, yAxisIK, sideDeg, 2);
    }
    At<uint64>(ped, 0x584) |= uint64(1) << 46;
}

void CTaskSimpleJetPack::RenderJetPack(CPed* ped) {
    if (!m_pJetPackClump || m_bIsFinished) {
        StopJetPackEffect();
    } else {
        void* matrices = ExtGetMatrixArray(
            ExtGetAnimHierarchy(At<void*>(ped, 0x20)));
        void* frame = At<void*>(m_pJetPackClump, 0x8);
        char* frameMatrix = static_cast<char*>(frame) + 0x20;
        std::memcpy(frameMatrix,
                    static_cast<char*>(matrices) + 0xC0, 0x40);
        ExtRwMatrixTranslate(frameMatrix, jetpackPosOffset, 1);
        ExtRwMatrixRotate(frameMatrix, jetpackRotAxis, 90.0f, 1);

        float desired = At<float>(ped, 0x6C8);
        if (desired > m_fOldHeading + kPi)
            desired -= kTwoPi;
        else if (desired < m_fOldHeading - kPi)
            desired += kTwoPi;
        const float diff = desired - m_fOldHeading;
        // Sign only: +0.2 unless diff < -0.2 (quirk).
        const float headingTerm = diff < -0.2f ? -0.2f : 0.2f;
        const float roll = headingTerm * 180.0f / kPi * 10.0f;
        const float angleDeg = m_fThrustAngle * 180.0f / kPi;

        auto jetball = [this, roll, angleDeg](const char* name,
                                               float rollSign,
                                               float strafeSign) {
            void* ballFrame = ExtGetFrameFromName(m_pJetPackClump,
                                                  name);
            if (!ballFrame)
                return;
            char* pos = static_cast<char*>(ballFrame) + 0x50;
            char saved[12];
            std::memcpy(saved, pos, sizeof(saved));
            float rotX, rotY;
            if (m_nThrustStop) {
                const float t =
                    static_cast<float>(timerMs) / 79.577469f;
                rotX = std::sin(t) * 45.0f * rollSign;
                rotY = std::cos(t) * 45.0f;
            } else {
                rotX = std::fmax(
                    std::fmin(angleDeg + rollSign * roll, 90.0f),
                    -90.0f);
                rotY = strafeSign > 0.0f
                           ? std::fmax(m_fThrustStrafe * 45.0f, 0.0f)
                           : std::fmin(m_fThrustStrafe * 45.0f, 0.0f);
            }
            char* matrix = static_cast<char*>(ballFrame) + 0x20;
            ExtRwMatrixRotate(matrix, xAxisIK, rotX, 0);
            ExtRwMatrixRotate(matrix, yAxisIK, rotY, 1);
            std::memcpy(pos, saved, sizeof(saved));
        };
        jetball("jetball1", 1.0f, 1.0f);
        jetball("jetball2", -1.0f, -1.0f);

        ExtRwFrameUpdateObjects(frame);
        ExtRpClumpRender(m_pJetPackClump);
        DoJetPackEffect(ped);
    }
    m_fOldHeading = At<float>(ped, 0x6C4);
}

void CTaskSimpleJetPack::DoJetPackEffect(CPed* ped) {
    if (void* pedClump = At<void*>(ped, 0x20)) {
        void* parentMatrix =
            static_cast<char*>(At<void*>(pedClump, 0x8)) + 0x20;
        auto create = [this, parentMatrix](FxSystem_c*& slot) {
            if (slot)
                return;
            CVector zero(0.0f, 0.0f, 0.0f);
            slot = static_cast<FxSystem_c*>(ExtCreateFxSystem(
                gFxMan, const_cast<char*>("jetpack"), &zero,
                parentMatrix, 0));
            if (!slot)
                return;
            ExtFxPlay(slot);
            ExtFxSetLocalParticles(slot, 1);
            ExtFxCopyParentMatrix(slot);
            m_fxKeyTime = 0.0f;
        };
        create(m_pFxSysL);
        create(m_pFxSysR);
    }
    static CVector offset(0.0f, 0.0f, -0.15f);
    auto attach = [this](FxSystem_c* fx, const char* name) {
        if (!fx)
            return;
        ExtFxSetMatrix(
            fx, ExtRwFrameGetLTM(
                    ExtGetFrameFromName(m_pJetPackClump, name)));
        ExtFxSetOffsetPos(fx, &offset);
    };
    attach(m_pFxSysL, "jetball1");
    attach(m_pFxSysR, "jetball2");

    const float target =
        (m_nThrustFwd != 0 || m_fThrustStrafe != 0.0f) ? 1.0f : 0.0f;
    if (m_fxKeyTime < target)
        m_fxKeyTime = std::fmin(m_fxKeyTime + 0.1f, 1.0f);
    else if (m_fxKeyTime > target)
        m_fxKeyTime = std::fmax(m_fxKeyTime - 0.1f, 0.0f);
    if (m_pFxSysL)
        ExtFxSetConstTime(m_pFxSysL, 1, m_fxKeyTime);
    if (m_pFxSysR)
        ExtFxSetConstTime(m_pFxSysR, 1, m_fxKeyTime);
}
