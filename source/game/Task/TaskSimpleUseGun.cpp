// CTaskSimpleUseGun — see TaskSimpleUseGun.h. Bodies
// reimplemented from the arm64 disassembly at 0x58AAB4
// (CreateTask), 0x5DD83C..0x5E0228 (the rest) and
// 0x5EDE64..0x5EE168 (Clone/GetTaskType/Serialize) of the
// locked target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CEntity/CPed: +0x08 simple-transform position, +0x18
//     matrix*, +0x20 clump, +0x5A type byte (& 7; 2 vehicle,
//     3 ped, 4 object), +0x538 ped intelligence*, +0x540
//     player data*, +0x584/+0x58C flag words (uint64; 0x584
//     bit26, byte+3 bit2 = ducking, byte+0xA bit1; 0x58C
//     bit15 set by ProcessPed, bit16/18 tested), +0x587 flag
//     byte (bit2), +0x58D flag byte (bit2), +0x58E flag byte
//     (bit1, bit4), +0x630 anim group (int32), +0x678 CPedIK,
//     +0x698 flag word (int32; bits 0/2/4), +0x6A4 int32
//     (move-state mirror), +0x6AC float (health), +0x6C4
//     heading, +0x6C8 desired heading, +0x720 int32 (model
//     index), weapon slots at +0x730 + slot*0x20 (type int32
//     at slot base, state int32 at +4; slot int8 at +0x8DC),
//     +0x918 float (aim direction).
//   Player data (ped+0x540): +0x20 float, +0x2C weapon slot
//     byte, +0x38 float (re-aim), +0x48 flag byte (bit3),
//     +0x68 float, +0x8C bone id (int32), +0x90 CVector.
//   CAnimBlendAssociation: +0x28 hierarchy* (-> +0x18 total
//     time), +0x30 blend amount, +0x34 blend delta, +0x38
//     current time, +0x3C speed, +0x40 float, +0x44 anim id
//     (int16), +0x46 flags (uint16; bit0 playing, bit2),
//     +0x47 flags high byte (bit2).
//   CWeaponInfo: +0x00 type (int32), +0x18/+0x19/+0x1A flag
//     bytes, +0x1C anim group (int32), +0x24 CVector, +0x3C
//     float (move-anim speed scale), fire times at
//     +0x40/+0x44/+0x48 and +0x4C/+0x50/+0x54 (selected by
//     ped flag 0x584 bit26), +0x58 float.
//   CMatrix: right +0x00, up +0x10, at +0x20, pos +0x30.
//   Duck task: +0x16 int16, +0x18 ptr (-> +0x30 float),
//     +0x29 byte, +0x2C/+0x30 floats. Ped intelligence:
//     task manager at +0x8, candidate peds at +0x228[16].

#include "TaskSimpleUseGun.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

float CTaskSimpleUseGun::WEAPON_RE_AIM_RATE = 0.96f;

// C++ linkage (asm labels still name the original symbols) so
// returning CVector by value stays warning-free.
CVector ExtMatrixTimesVector(const void* matrix,
                             const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
CVector ExtGetGasTankPosition(const void* vehicle)
    asm("_ZN8CVehicle18GetGasTankPositionEv");

namespace {

// --- raw-offset accessors --------------------------------------
template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(p) +
                                 offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

const CVector& EntityPos(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}

int32 WeaponSlotType(const void* ped, int32 slot) {
    return At<int32>(ped, slot * 0x20 + 0x730);
}
int32 WeaponState(const void* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return At<int32>(ped, slot * 0x20 + 0x734);
}

// --- externals (asm labels, original mangled names) ------------
using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtGetBonePosition(void* ped, CVector& out, uint32 bone,
                        bool update)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void ExtGetTransformedBonePosition(void* ped, CVector& out,
                                   uint32 bone, bool update)
    asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb");
void ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
            uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtDoGunFlash(void* ped, int32 time, bool left)
    asm("_ZN4CPed10DoGunFlashEib");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
int16 ExtGetPedWalkUpDown(void* pad)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
int16 ExtGetPedWalkLeftRight(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetDeleteCallback(void* anim, AnimCallback cb,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void ExtSetFinishCallback(void* anim, AnimCallback cb,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void ExtAnimStart(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation5StartEf");
void* ExtAddAnimation(void* clump, int32 group, int32 anim)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
int8 ExtGetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv");
bool ExtIsArmPointing(void* man, int32 arm, void* ped)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
void ExtAbortPointArm(void* man, int32 arm, void* ped,
                      int32 time)
    asm("_ZN16IKChainManager_c13AbortPointArmEiP4CPedi");
bool ExtIsLooking(void* man, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* man, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void ExtLookAt(void* man, const char* name, void* ped,
               void* entity, int32 bone, int32 time,
               CVector* pos, uint16 a, float b, int32 c,
               int32 d, uint8 e)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void ExtPointArm(void* man, const char* name, int32 arm,
                 void* ped, void* entity, int32 bone,
                 CVector* pos, float rate, int32 blendTime,
                 float c)
    asm("_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntityiP5RwV3dfif");
bool ExtIsFacingTarget(void* man, void* ped, int32 arm)
    asm("_ZN16IKChainManager_c14IsFacingTargetEP4CPedi");
void ExtPointGunAtPosition(void* pedIk, const CVector& pos,
                           float blend)
    asm("_ZN6CPedIK18PointGunAtPositionERK7CVectorf");
void ExtPointGunInDirection(void* pedIk, float a, float b,
                            bool c, float blend)
    asm("_ZN6CPedIK19PointGunInDirectionEffbf");
void ExtRotateTorsoForArm(void* pedIk, const CVector& pos)
    asm("_ZN6CPedIK17RotateTorsoForArmERK7CVector");
void* ExtGetTaskDuck(const void* intelligence, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void ExtForceStopMove(void* duck)
    asm("_ZN15CTaskSimpleDuck13ForceStopMoveEv");
void* ExtGetTaskUseGun(const void* intelligence)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void* ExtGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void ExtFind3rdPersonCamTargetVector(void* camera, float dist,
                                     CVector pos, CVector& out1,
                                     CVector& out2)
    asm("_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_");
void ExtWeaponFire(void* weapon, void* ped, CVector* dst,
                   CVector* src, void* target, CVector* coords,
                   CVector* extra)
    asm("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGetPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
void* ExtPoolsGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");

extern void* g_ikChainMan asm("g_ikChainMan");
extern char theCamera[] asm("TheCamera");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern float armIkAimRate asm("ARM_IK_AIM_RATE");
extern int32 armIkAimBlendTime asm("ARM_IK_AIM_BLEND_TIME");
extern float pistolWhipRange
    asm("USE_GUN_REQ_PISTOL_WHIP_RANGE");
extern float pistolWhipAngleTan
    asm("USE_GUN_REQ_PISTOL_WHIP_ANGLE_TAN");
extern void* tappedGasTankVehicle
    asm("_ZN8CVehicle23m_pTappedGasTankVehicleE");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

void Retarget(CEntity*& slot, CEntity* target) {
    if (slot == target)
        return;
    if (slot)
        ExtCleanUpOldReference(slot,
                               reinterpret_cast<void**>(&slot));
    slot = target;
    if (slot)
        ExtRegisterReference(slot,
                             reinterpret_cast<void**>(&slot));
}

void ClearAnimCallback(CAnimBlendAssociation* anim) {
    if (anim)
        ExtSetDeleteCallback(anim, ExtDefaultAnimCB, nullptr);
}

// Duck task when the ped flag byte says ducking, else nullptr
// (TERAMATI in StartAnim/SetMoveAnim).
void* DuckTask(CPed* ped) {
    if (!(At<uint8>(ped, 0x587) & 0x4))
        return nullptr;
    return ExtGetTaskDuck(At<void*>(ped, 0x538), true);
}
bool DuckBlocks(void* duck, bool checkSecondFloat) {
    if (!duck)
        return false;
    if (At<float>(duck, 0x2C) != 0.0f)
        return true;
    if (checkSecondFloat && At<float>(duck, 0x30) != 0.0f)
        return true;
    void* ptr = At<void*>(duck, 0x18);
    if (!ptr || At<float>(ptr, 0x30) < 1.0f)
        return true;
    if (At<uint8>(duck, 0x29))
        return true;
    return At<int16>(duck, 0x16) > 0;
}

} // namespace

CTaskSimpleUseGun::CTaskSimpleUseGun(CEntity* target,
                                     CVector coords,
                                     int8 command,
                                     int16 burstLength,
                                     bool8 aimImmediate)
    : m_bIsFinished(false),
      m_bIsInControl(true),
      m_bMoveControl(false),
      m_bFiredGun(false),
      m_bBlockedLOS(false),
      m_nFireGunThisFrame(0),
      m_bSkipAim(0),
      m_nNextCommand(command),
      m_nLastCommand(-1),
      m_pad19{0, 0, 0},
      m_vecMoveCommand(0.0f, 0.0f),
      m_pad24{0, 0, 0, 0},
      m_pTargetEntity(target),
      m_vecCoords(coords),
      m_pAnim(nullptr),
      m_pWeaponInfo(nullptr),
      m_nBurstLength(burstLength),
      m_nBurstShots(0),
      m_nCountDownFrames(0xFF),
      m_armIkInUse(0),
      m_lookIkInUse(0),
      m_bAimImmediate(aimImmediate) {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTaskSimpleUseGun::~CTaskSimpleUseGun() {
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
    ClearAnimCallback(m_pAnim);
}

void CTaskSimpleUseGun::Reset(CPed* ped, CEntity* target,
                              CVector coords, int8 /*command*/,
                              int16 burstLength) {
    m_vecCoords = coords;
    m_nBurstLength = burstLength;
    m_nBurstShots = 0;
    m_nCountDownFrames = 0xFF;
    m_bBlockedLOS = false;
    AbortIK(ped);
    m_armIkInUse = 0;
    m_lookIkInUse = 0;
    Retarget(m_pTargetEntity, target);
}

void CTaskSimpleUseGun::AbortIK(CPed* ped) {
    if (m_armIkInUse) {
        for (int32 arm = 0; arm < 2; arm++) {
            if (ExtIsArmPointing(g_ikChainMan, arm, ped))
                ExtAbortPointArm(g_ikChainMan, arm, ped, 250);
        }
        m_armIkInUse = 0;
    }
    if (m_lookIkInUse) {
        if (ExtIsLooking(g_ikChainMan, ped))
            ExtAbortLookAt(g_ikChainMan, ped, 250);
        m_lookIkInUse = 0;
    }
    At<int32>(ped, 0x698) &= ~0x10;
}

bool CTaskSimpleUseGun::MakeAbortable(CPed* ped, int32 priority,
                                      const CEvent* /*event*/) {
    if (static_cast<uint32>(priority - 1) > 1) {
        m_nNextCommand = 6;
        return false;
    }
    RemoveStanceAnims(ped, 0.0f); // float arg unused (quirk)
    if (priority == 2) {
        ExtBlendAnimation(At<void*>(ped, 0x20),
                          At<int32>(ped, 0x630), 3, 1000.0f);
    }
    if (m_pAnim) {
        if (priority == 2)
            At<float>(m_pAnim, 0x34) = -1000.0f;
        ClearAnimCallback(m_pAnim);
        m_pAnim = nullptr;
    }
    m_bIsFinished = true;
    AbortIK(ped);
    if (void* playerData = At<void*>(ped, 0x540))
        At<int32>(playerData, 0x38) = 0;
    return true;
}

void CTaskSimpleUseGun::RemoveStanceAnims(CPed* ped,
                                          float /*blendDelta*/) {
    if (m_pAnim && !(At<uint16>(m_pAnim, 0x46) & 0x1)) {
        const float currentTime = At<float>(m_pAnim, 0x38);
        const float totalTime =
            At<float>(At<void*>(m_pAnim, 0x28), 0x18);
        if (currentTime < totalTime) {
            if (m_pWeaponInfo &&
                At<float>(m_pWeaponInfo, 0x40) == currentTime) {
                ExtSetCurrentTime(
                    m_pAnim, At<float>(m_pWeaponInfo, 0x44));
            }
            At<uint16>(m_pAnim, 0x46) |= 0x1;
        }
    }
    bool found = false;
    for (uint32 animId = 0x31; animId <= 0x35; animId++) {
        void* assoc =
            ExtGetAssociation(At<void*>(ped, 0x20), animId);
        if (assoc) {
            At<uint16>(assoc, 0x46) |= 0x4;
            found = true;
        }
    }
    ExtSetMoveState(ped, 1);
    At<int32>(ped, 0x6A4) = 1;
    if (!found)
        return;
    if (ExtIsPlayer(ped)) {
        if (void* pad = ExtGetPadFromPlayer(ped)) {
            // Walk thresholds; left is -51, the rest 50
            // (asymmetry quirk, TERAMATI).
            if (ExtGetPedWalkUpDown(pad) > 50 ||
                ExtGetPedWalkUpDown(pad) < -50 ||
                ExtGetPedWalkLeftRight(pad) > 50 ||
                ExtGetPedWalkLeftRight(pad) <= -51) {
                void* anim = ExtBlendAnimation(
                    At<void*>(ped, 0x20), At<int32>(ped, 0x630),
                    0, 8.0f);
                At<uint16>(anim, 0x46) |= 0x1;
                ExtSetMoveState(ped, 4);
                At<int32>(ped, 0x6A4) = 4;
                if (void* playerData = At<void*>(ped, 0x540))
                    At<float>(playerData, 0x20) = 1.0f;
                return;
            }
        }
    }
    void* anim = ExtBlendAnimation(At<void*>(ped, 0x20),
                                   At<int32>(ped, 0x630), 3,
                                   8.0f);
    At<uint16>(anim, 0x46) |= 0x1;
    const int32 animGroup = At<int32>(ped, 0x630);
    if (m_nNextCommand == 6 &&
        static_cast<uint32>(animGroup - 0x39) >= 3) {
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x36, 8.0f);
    }
}

bool CTaskSimpleUseGun::ProcessPed(CPed* ped) {
    if (m_lookIkInUse && !ExtIsLooking(g_ikChainMan, ped))
        m_lookIkInUse = 0;
    if (m_armIkInUse && !ExtIsArmPointing(g_ikChainMan, 0, ped))
        m_armIkInUse = 0;
    m_nFireGunThisFrame = 0;
    if (!m_pWeaponInfo) {
        void* playerData = At<void*>(ped, 0x540);
        int32 slot;
        if (playerData) {
            if (At<uint8>(playerData, 0x2C) !=
                At<uint8>(ped, 0x8DC))
                return false;
            slot = static_cast<int8>(At<uint8>(playerData, 0x2C));
        } else {
            slot = At<int8>(ped, 0x8DC);
        }
        m_pWeaponInfo = static_cast<CWeaponInfo*>(ExtGetWeaponInfo(
            WeaponSlotType(ped, slot), ExtGetWeaponSkill(ped)));
        if (At<int32>(m_pWeaponInfo, 0x0) == 0 ||
            (At<uint8>(m_pWeaponInfo, 0x19) & 0x1)) {
            m_bIsFinished = true;
            m_pWeaponInfo = nullptr;
            AbortIK(ped);
            if (void* pd = At<void*>(ped, 0x540))
                At<int32>(pd, 0x38) = 0;
            return true;
        }
        m_vecMoveCommand = CVector2D(0.0f, 0.0f);
    } else {
        void* current = ExtGetWeaponInfo(
            WeaponSlotType(ped, At<int8>(ped, 0x8DC)),
            ExtGetWeaponSkill(ped));
        if (current != m_pWeaponInfo)
            MakeAbortable(ped, 1, nullptr);
    }
    if ((At<uint8>(m_pWeaponInfo, 0x18) & 0x4) &&
        At<void*>(ped, 0x540)) {
        if (m_bIsFinished)
            goto finished;
    } else {
        At<uint64>(ped, 0x58C) |= 0x8000;
        if (m_bIsFinished)
            goto finished;
    }
    if (void* playerData = At<void*>(ped, 0x540)) {
        float& reAim = At<float>(playerData, 0x38);
        if (reAim > 0.0f)
            reAim *= std::pow(WEAPON_RE_AIM_RATE, timerTimeStep);
    }
    if (!m_bIsInControl) {
        const uint8 countDown = m_nCountDownFrames;
        m_bFiredGun = false;
        m_vecMoveCommand = CVector2D(0.0f, 0.0f);
        m_nCountDownFrames =
            static_cast<uint8>(countDown - 1);
        if (countDown != 0)
            return false;
        m_bIsFinished = true;
        RemoveStanceAnims(ped, 0.0f);
        m_pWeaponInfo = nullptr;
        AbortIK(ped);
        if (void* pd = At<void*>(ped, 0x540))
            At<int32>(pd, 0x38) = 0;
        return true;
    }
    m_nCountDownFrames = 0xFF;
    {
        const uint64 flags584 = At<uint64>(ped, 0x584);
        const uint64 flags58C = At<uint64>(ped, 0x58C);
        const bool neitherFlag = !(flags584 & 0x4000000) &&
                                 !(flags58C & 0x40000);
        if (!neitherFlag &&
            ((flags584 & 0x4000000) || !(flags58C & 0x10000) ||
             (At<uint8>(m_pWeaponInfo, 0x18) & 0x2))) {
            // Gun control regained while aiming/firing.
            if (m_nNextCommand != 5 || m_nLastCommand > 3)
                goto animLogic;
            ClearAnimCallback(m_pAnim);
            m_pAnim = nullptr;
            AbortIK(ped);
            if (!m_pAnim)
                goto startAnim;
            goto animPresent;
        }
    }
    if (m_nLastCommand == 5)
        goto animLogic;
    if (m_nNextCommand != 5 && !m_pAnim &&
        static_cast<uint32>(m_nNextCommand - 1) >= 4)
        goto animLogic;
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -4.0f;
        At<uint16>(m_pAnim, 0x46) &= ~0x1;
        At<uint16>(m_pAnim, 0x46) |= 0x4;
    }
    AbortIK(ped);
    m_bBlockedLOS = true;
    if (m_nLastCommand == 3)
        m_nLastCommand = 1;
    goto tail;

finished:
    RemoveStanceAnims(ped, 0.0f);
    AbortIK(ped);
    if (void* pd = At<void*>(ped, 0x540))
        At<int32>(pd, 0x38) = 0;
    return true;

animLogic:
    if (!m_pAnim) {
    startAnim:
        StartAnim(ped);
        if (!m_pAnim) {
            AbortIK(ped);
            goto tail;
        }
        goto tail;
    }
animPresent:
    if (m_nLastCommand == 5) {
        // Pistol whip: strike at the fire time.
        if (At<float>(m_pAnim, 0x30) > 0.9f &&
            At<float>(m_pAnim, 0x34) >= 0.0f) {
            const int32 bit =
                static_cast<int32>((At<uint64>(ped, 0x584) >> 26) &
                                   0x1);
            tMeleeComboSet& combo =
                CTaskSimpleFight::m_aComboData[12];
            const float fireTime = combo.aFireTime[bit];
            const float currentTime = At<float>(m_pAnim, 0x38);
            if (currentTime > fireTime &&
                currentTime - At<float>(m_pAnim, 0x40) <
                    fireTime) {
                CVector pos = ExtMatrixTimesVector(
                    At<void*>(ped, 0x18),
                    CTaskSimpleFight::m_aHitOffset
                        [combo.aHitLevel[bit]]);
                CTaskSimpleFight fight(m_pTargetEntity, 11,
                                       0x4E20);
                fight.m_nComboSet = 16;
                fight.m_nCurrentMove = static_cast<int8>(bit);
                fight.m_nNextCommand = 0;
                fight.m_nLastCommand = 11;
                fight.m_pAnim = m_pAnim;
                fight.FightStrike(ped, pos);
                fight.m_pAnim = nullptr;
            }
        }
        if (m_pTargetEntity) {
            const CVector& targetPos = EntityPos(m_pTargetEntity);
            const CVector& pedPos = EntityPos(ped);
            At<float>(ped, 0x6C8) =
                std::atan2(-(targetPos.x - pedPos.x),
                           targetPos.y - pedPos.y);
        }
        goto skipAimCalc;
    }
    if (m_nLastCommand == 4) {
        if ((At<int16>(m_pAnim, 0x44) & ~0x1) != 0xE2 &&
            At<float>(m_pAnim, 0x34) >= 0.0f)
            At<float>(m_pAnim, 0x34) = -4.0f;
        goto skipAimCalc;
    }
    if (static_cast<uint32>(m_nLastCommand - 1) > 2) {
        if (m_nLastCommand == 0 &&
            At<float>(m_pAnim, 0x30) > 0.0f &&
            At<float>(m_pAnim, 0x34) >= 0.0f)
            At<float>(m_pAnim, 0x34) = -4.0f;
        goto skipAimCalc;
    }
    {
        // Last command 1..3: aim/fire anim timing.
        if (At<float>(m_pAnim, 0x34) < 0.0f)
            goto skipAimCalc;
        const int32 timeBase =
            (At<uint64>(ped, 0x584) & 0x4000000) ? 0x4C : 0x40;
        const float aimTime = At<float>(m_pWeaponInfo, timeBase);
        const float fireTime =
            At<float>(m_pWeaponInfo, timeBase + 4);
        const float reloadTime =
            At<float>(m_pWeaponInfo, timeBase + 8);
        const float currentTime = At<float>(m_pAnim, 0x38);
        const float speed = At<float>(m_pAnim, 0x40);
        if ((m_nLastCommand & ~0x1) == 2) {
            if (At<float>(m_pAnim, 0x30) < 0.99f ||
                WeaponState(ped) == 2) {
                if ((At<uint16>(m_pAnim, 0x46) & 0x1) &&
                    currentTime >= aimTime &&
                    currentTime - speed < aimTime) {
                    At<uint16>(m_pAnim, 0x46) &= ~0x1;
                    ExtSetCurrentTime(m_pAnim, aimTime);
                }
            } else if (!(At<uint16>(m_pAnim, 0x46) & 0x1) &&
                       currentTime == aimTime) {
                At<uint16>(m_pAnim, 0x46) |= 0x1;
            }
        }
        if (At<uint8>(m_pWeaponInfo, 0x19) & 0x4) {
            if ((m_nLastCommand & ~0x1) == 2 &&
                currentTime > aimTime &&
                currentTime < fireTime &&
                (At<uint16>(m_pAnim, 0x46) & 0x1)) {
                const bool canFire =
                    !m_bFiredGun ||
                    (m_nLastCommand == 3 && m_nBurstShots > 0) ||
                    (m_nNextCommand & ~0x1) == 2;
                if (!canFire) {
                    At<uint16>(m_pAnim, 0x46) &= ~0x1;
                    At<float>(m_pAnim, 0x34) = -4.0f;
                } else {
                    m_bFiredGun = true;
                    m_nFireGunThisFrame |= 0x1;
                    if (m_nNextCommand > m_nLastCommand)
                        m_nLastCommand = m_nNextCommand;
                    m_nNextCommand = 0;
                    if (m_nLastCommand == 3 &&
                        m_nBurstShots >= 1)
                        m_nBurstShots--;
                    else
                        m_nBurstShots = 0;
                }
            }
        } else if ((At<uint8>(m_pAnim, 0x46) & 0x1) &&
                   (m_nLastCommand & ~0x1) == 2) {
            const float t = reloadTime + 0.01f;
            if (currentTime > t && currentTime - speed <= t) {
                m_bFiredGun = true;
                m_nFireGunThisFrame |= 0x1;
                if (m_nBurstShots >= 1)
                    m_nBurstShots--;
            }
            if ((At<uint8>(m_pWeaponInfo, 0x19) & 0x8) &&
                !(At<uint8>(ped, 0x58E) & 0x2)) {
                const float t2 =
                    (fireTime - aimTime) * 0.5f + t;
                if (currentTime > t2 &&
                    currentTime - speed <= t2) {
                    m_bFiredGun = true;
                    m_nFireGunThisFrame |= 0x2;
                    if (m_nBurstShots >= 1)
                        m_nBurstShots--;
                }
            }
        }
        // Anim loop / promotion handling.
        const uint16 animFlags = At<uint16>(m_pAnim, 0x46);
        bool promoted = false;
        if (!(animFlags & 0x1)) {
            if (m_nLastCommand == 1 && m_nNextCommand < 2) {
                // fall through to fire-time check
            } else if (At<float>(m_pAnim, 0x38) <
                           At<float>(At<void*>(m_pAnim, 0x28),
                                     0x18) &&
                       At<float>(m_pAnim, 0x34) >= 0.0f) {
                if (m_nLastCommand <= 4 &&
                    m_nNextCommand < 5) {
                    if (At<float>(m_pAnim, 0x30) > 0.0f &&
                        At<float>(m_pAnim, 0x34) >= 0.0f &&
                        WeaponState(ped) != 2)
                        At<uint16>(m_pAnim, 0x46) |= 0x1;
                } else if (At<uint8>(m_pWeaponInfo, 0x1A) &
                           0x4) {
                    At<uint16>(m_pAnim, 0x46) |= 0x1;
                    if (At<float>(m_pAnim, 0x38) <= aimTime)
                        ExtSetCurrentTime(m_pAnim, fireTime);
                } else {
                    At<float>(m_pAnim, 0x34) = -4.0f;
                }
                if ((m_nNextCommand & ~0x1) == 2) {
                    m_nLastCommand = m_nNextCommand;
                    m_nNextCommand = 0;
                    if (m_nLastCommand == 3)
                        m_nBurstShots = m_nBurstLength;
                } else if (m_nNextCommand != 1 &&
                           m_nLastCommand == 1) {
                    m_nLastCommand = 0;
                }
                promoted = true;
            }
        }
        if (!promoted && m_nLastCommand == 1 &&
            (animFlags & 0x1)) {
            const float ct = At<float>(m_pAnim, 0x38);
            const float sp = At<float>(m_pAnim, 0x40);
            if ((ct >= aimTime && ct - sp < aimTime) ||
                ct + sp >= aimTime) {
                At<uint16>(m_pAnim, 0x46) &= ~0x1;
                ExtSetCurrentTime(m_pAnim, aimTime);
            }
        }
        {
            const float ct = At<float>(m_pAnim, 0x38);
            if (ct > fireTime &&
                ct - At<float>(m_pAnim, 0x40) <= fireTime) {
                if ((m_nNextCommand & ~0x1) == 2 ||
                    (m_nLastCommand == 3 &&
                     m_nNextCommand != 4 &&
                     m_nBurstShots >= 1)) {
                    ExtSetCurrentTime(m_pAnim, aimTime);
                    if (WeaponState(ped) == 2)
                        At<uint16>(m_pAnim, 0x46) &= ~0x1;
                    else
                        At<uint16>(m_pAnim, 0x46) |= 0x1;
                    if ((m_nNextCommand & ~0x1) == 2) {
                        if (m_nNextCommand > m_nLastCommand)
                            m_nLastCommand = m_nNextCommand;
                        if (m_nNextCommand == 3 &&
                            m_nBurstShots == 0)
                            m_nBurstShots = m_nBurstLength;
                        m_nNextCommand = 0;
                    }
                } else if (m_nNextCommand == 1) {
                    ExtSetCurrentTime(m_pAnim, aimTime);
                    At<uint16>(m_pAnim, 0x46) &= ~0x1;
                    m_nNextCommand = 0;
                    m_nLastCommand = 1;
                }
            }
        }
        if (At<float>(m_pAnim, 0x38) >
                At<float>(m_pWeaponInfo, 0x58) &&
            m_nNextCommand == 7) {
            m_bIsFinished = true;
            At<float>(m_pAnim, 0x34) =
                (At<uint8>(m_pAnim, 0x47) & 0x4) ? -1.0f
                                                  : -4.0f;
        }
    }

skipAimCalc:
    m_bSkipAim = 0;
    if (At<uint8>(ped, 0x698) & 0x4) {
        CVector pos;
        int32 dead = 0;
        if (m_pTargetEntity) {
            if ((At<uint8>(m_pTargetEntity, 0x5A) & 0x7) == 3) {
                ExtGetBonePosition(m_pTargetEntity, pos, 3,
                                   false);
                dead = At<float>(m_pTargetEntity, 0x6AC) <= 0.0f
                           ? 1
                           : 0;
            } else {
                pos = EntityPos(m_pTargetEntity);
            }
        } else if (ExtIsPlayer(ped) &&
                   At<uint16>(theCamera, 0x186) == 0x35) {
            CVector pedPos = EntityPos(ped);
            pedPos.z += 0.7f;
            CVector extra;
            ExtFind3rdPersonCamTargetVector(theCamera, 20.0f,
                                            pedPos, pos, extra);
        } else {
            pos = m_vecCoords;
        }
        if (pos.x != 0.0f || pos.y != 0.0f) {
            CVector dir = pos;
            const CVector& pedPos = EntityPos(ped);
            dir.x -= pedPos.x;
            dir.y -= pedPos.y;
            dir.z -= pedPos.z;
            dir.Normalise();
            float angle = std::atan2(-dir.x, dir.y) -
                          At<float>(ped, 0x6C4);
            if (angle > 3.1415927f)
                angle -= 6.2831855f;
            else if (angle < -3.1415927f)
                angle += 6.2831855f;
            const float deadAngle = dead * 0.6981317f;
            if (angle > 2.0071287f - deadAngle ||
                angle < deadAngle - 2.268928f)
                m_bSkipAim = 1;
            CVector at(0.0f, 0.0f, 1.0f);
            if (const void* matrix = At<void*>(ped, 0x18))
                at = At<CVector>(matrix, 0x20);
            const float dot =
                at.x * dir.x + at.y * dir.y + at.z * dir.z;
            if (dot < -0.8f && dead == 1)
                m_bSkipAim = 1;
        }
        if (!(At<uint64>(ped, 0x584) & 0x4000000) &&
            !(At<uint64>(ped, 0x58C) & 0x10000))
            m_bSkipAim = 1;
    }
    if (m_nLastCommand >= 1 && m_nLastCommand <= 3 &&
        !m_bSkipAim)
        AimGun(ped);
    else
        AbortIK(ped);

tail:
    if (!((At<uint8>(m_pWeaponInfo, 0x18) & 0x2) &&
          !(At<uint8>(ped, 0x587) & 0x4) && !m_bMoveControl))
        SetMoveAnim(ped);
    if (m_nNextCommand <= 5 &&
        !(m_nNextCommand == 4 &&
          (m_nLastCommand & ~0x1) == 2))
        m_nNextCommand = 0;
    m_bIsInControl = false;
    return false;
}

void CTaskSimpleUseGun::StartAnim(CPed* ped) {
    void* duck = DuckTask(ped);
    if (m_pAnim) {
        if (m_nNextCommand == 7 &&
            At<float>(m_pAnim, 0x34) > -8.0f &&
            At<float>(m_pAnim, 0x30) > 0.0f &&
            m_nLastCommand <= 3)
            At<float>(m_pAnim, 0x34) = -8.0f;
        ClearAnimCallback(m_pAnim);
        m_pAnim = nullptr;
    }
    const int8 command = m_nNextCommand;
    switch (command) {
    case 0:
    case 6:
    case 7:
        RemoveStanceAnims(ped, 0.0f);
        m_bIsFinished = true;
        break;
    case 1:
    case 2:
    case 3: {
        if (command == 1) {
            const bool moveZero = m_vecMoveCommand.x == 0.0f &&
                                  m_vecMoveCommand.y == 0.0f;
            bool aimAnim = false;
            if (moveZero ||
                (At<uint8>(m_pWeaponInfo, 0x18) & 0x20)) {
                if (!duck) {
                    aimAnim = true;
                } else if (At<float>(duck, 0x2C) == 0.0f &&
                           At<float>(duck, 0x30) == 0.0f) {
                    void* ptr = At<void*>(duck, 0x18);
                    aimAnim = ptr &&
                              At<float>(ptr, 0x30) >= 1.0f &&
                              !At<uint8>(duck, 0x29) &&
                              At<int16>(duck, 0x16) < 1;
                }
            }
            if (!aimAnim) {
                if ((m_nLastCommand & ~0x1) == 2)
                    m_nLastCommand = 1;
                return; // next command kept (quirk)
            }
        } else {
            if (DuckBlocks(duck, false))
                return;
            if (command == 3)
                m_nBurstShots = m_nBurstLength;
        }
        const int32 animId =
            ((At<uint8>(ped, 0x587) & 0x4) &&
             (At<uint8>(m_pWeaponInfo, 0x19) & 0x20))
                ? 0xE1
                : 0xE0;
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20),
                              At<int32>(m_pWeaponInfo, 0x1C),
                              animId, 8.0f));
        if (m_nLastCommand == 4 &&
            (At<uint8>(m_pWeaponInfo, 0x19) & 0x40)) {
            const int32 offset =
                (At<uint64>(ped, 0x584) & 0x4000000) ? 0x4C
                                                      : 0x40;
            ExtSetCurrentTime(
                m_pAnim, At<float>(m_pWeaponInfo, offset));
            At<uint16>(m_pAnim, 0x46) &= ~0x1;
        }
        ExtSetFinishCallback(m_pAnim, FinishGunAnimCB, this);
        break;
    }
    case 4: {
        if (DuckBlocks(duck, false))
            return;
        if (m_nLastCommand == 4) {
            if (m_nBurstShots < 1) {
                m_nNextCommand = 0;
                m_nLastCommand = 0;
                return;
            }
        } else {
            m_nBurstShots = static_cast<int16>(
                ((At<uint32>(m_pWeaponInfo, 0x18) >> 11) & 0x1) +
                1);
        }
        const int32 animId =
            ((At<uint8>(ped, 0x587) & 0x4) &&
             (At<uint8>(m_pWeaponInfo, 0x19) & 0x20))
                ? 0xE3
                : 0xE2;
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20),
                              At<int32>(m_pWeaponInfo, 0x1C),
                              animId, 8.0f));
        ExtAnimStart(m_pAnim, 0.0f);
        ExtSetFinishCallback(m_pAnim, FinishGunAnimCB, this);
        m_nBurstShots--;
        break;
    }
    case 5: {
        if (DuckBlocks(duck, true))
            return;
        const int32 bit = static_cast<int32>(
            (At<uint64>(ped, 0x584) >> 26) & 0x1);
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(
                At<void*>(ped, 0x20),
                CTaskSimpleFight::m_aComboData[12].nAnimGroup,
                0xD6 | bit, 8.0f));
        ExtSetFinishCallback(m_pAnim, FinishGunAnimCB, this);
        break;
    }
    default:
        break;
    }
    m_nLastCommand = command;
    m_nNextCommand = 0;
}

namespace {

// LookAt + PointArm pair used by AimGun (TERAMATI call shape).
void AimIk(CTaskSimpleUseGun* task, CPed* ped, void* entity,
           int32 bone, CVector* pos, float rate, int32 blendTime,
           bool setLookFlag) {
    if (At<float>(task->m_pAnim, 0x30) > 0.98f) {
        ExtLookAt(g_ikChainMan, "TaskUseGun", ped, entity, bone,
                  0x98967F, pos, 1, 0.25f, 250, 3, 0);
        if (setLookFlag)
            task->m_lookIkInUse = 1;
    }
    ExtPointArm(g_ikChainMan, "CTaskSimpleUseGun", 0, ped, entity,
                bone, pos, rate, blendTime, 100.0f);
    if ((At<uint8>(task->m_pWeaponInfo, 0x19) & 0x8) &&
        !(At<uint8>(ped, 0x58E) & 0x2)) {
        ExtPointArm(g_ikChainMan, "CTaskSimpleUseGun", 1, ped,
                    entity, bone, pos, rate, blendTime, 100.0f);
    }
    task->m_armIkInUse = 1;
}

} // namespace

void CTaskSimpleUseGun::AimGun(CPed* ped) {
    float rate;
    int32 blendTime;
    if (m_bAimImmediate) {
        blendTime = 0;
        rate = 1.0f;
        m_bAimImmediate = 0;
    } else {
        rate = armIkAimRate;
        blendTime = armIkAimBlendTime;
    }
    int32 flag;
    if (At<uint8>(ped, 0x587) & 0x4) {
        if (!(At<uint8>(ped, 0x698) & 0x10))
            AbortIK(ped);
        flag = 0x10;
    } else if (At<uint8>(m_pWeaponInfo, 0x18) & 0x2) {
        flag = 0x4;
    } else {
        if (!(At<uint8>(ped, 0x698) & 0x10))
            AbortIK(ped);
        flag = 0x10;
    }
    At<int32>(ped, 0x698) =
        (At<int32>(ped, 0x698) & ~0x14) | flag;
    void* pedIk = static_cast<char*>(static_cast<void*>(ped)) +
                  0x678;
    CVector pos; // uninitialised on some paths (quirk)
    if (m_pTargetEntity) {
        pos = EntityPos(m_pTargetEntity);
        const int32 type =
            At<uint8>(m_pTargetEntity, 0x5A) & 0x7;
        if (type == 2) {
            if (m_pTargetEntity == tappedGasTankVehicle)
                pos = ExtGetGasTankPosition(m_pTargetEntity);
        } else if (type == 3) {
            if (void* playerData = At<void*>(ped, 0x540)) {
                pos = At<CVector>(playerData, 0x90);
                ExtGetTransformedBonePosition(
                    m_pTargetEntity, pos,
                    static_cast<uint32>(
                        At<int32>(playerData, 0x8C)),
                    false);
            } else {
                ExtGetBonePosition(m_pTargetEntity, pos, 3,
                                   false);
            }
        }
        if (!ExtIsPlayer(ped))
            ExtSay(ped, 0xDC, 0, 1.0f, 0, 0, 0);
        if (!(At<uint8>(ped, 0x698) & 0x4)) {
            ExtPointGunAtPosition(pedIk, pos,
                                  At<float>(m_pAnim, 0x30));
        } else if (!(m_armIkInUse && m_lookIkInUse)) {
            int32 bone;
            if (type == 3) {
                bone = ExtIsPlayer(ped)
                           ? At<int32>(At<void*>(ped, 0x540),
                                       0x8C)
                           : 3;
            } else {
                bone = -1;
            }
            if (!m_lookIkInUse &&
                At<float>(m_pAnim, 0x30) > 0.98f) {
                ExtLookAt(g_ikChainMan, "TaskUseGun", ped,
                          m_pTargetEntity, bone, 0x98967F,
                          nullptr, 1, 0.25f, 250, 3, 0);
                m_lookIkInUse = 1;
            }
            if (!m_armIkInUse) {
                ExtPointArm(g_ikChainMan, "CTaskSimpleUseGun", 0,
                            ped, m_pTargetEntity, bone, nullptr,
                            rate, blendTime, 100.0f);
                if ((At<uint8>(m_pWeaponInfo, 0x19) & 0x8) &&
                    !(At<uint8>(ped, 0x58E) & 0x2)) {
                    ExtPointArm(g_ikChainMan,
                                "CTaskSimpleUseGun", 1, ped,
                                m_pTargetEntity, bone, nullptr,
                                rate, blendTime, 100.0f);
                }
                m_armIkInUse = 1;
            }
            ExtRotateTorsoForArm(pedIk, pos);
        } else {
            ExtRotateTorsoForArm(pedIk, pos);
        }
    } else if (flag & 0x4) {
        void* playerData = At<void*>(ped, 0x540);
        const uint16 cameraMode = At<uint16>(theCamera, 0x186);
        if (playerData && (At<uint8>(playerData, 0x48) & 0x8) &&
            m_vecCoords.x == 0.0f && m_vecCoords.y == 0.0f &&
            (cameraMode == 0x41 || cameraMode == 0x35)) {
            CVector pedPos = EntityPos(ped);
            pedPos.z += 0.7f;
            CVector camVec;
            ExtFind3rdPersonCamTargetVector(theCamera, 20.0f,
                                            pedPos, pos, camVec);
            AimIk(this, ped, nullptr, -1, &camVec, rate,
                  blendTime, true);
            ExtRotateTorsoForArm(pedIk, camVec);
        } else if (m_armIkInUse && m_lookIkInUse) {
            ExtRotateTorsoForArm(pedIk, pos);
        } else if (m_vecCoords.x != 0.0f &&
                   m_vecCoords.y != 0.0f) {
            AimIk(this, ped, nullptr, -1, &m_vecCoords, rate,
                  blendTime, false);
        } else {
            pos = CVector(0.0f, 2.0f, 0.0f);
            if (!m_lookIkInUse)
                AimIk(this, ped, ped, 0x16, &pos, rate,
                      blendTime, true);
            else {
                ExtPointArm(g_ikChainMan, "CTaskSimpleUseGun", 0,
                            ped, ped, 0x16, &pos, rate,
                            blendTime, 100.0f);
                if ((At<uint8>(m_pWeaponInfo, 0x19) & 0x8) &&
                    !(At<uint8>(ped, 0x58E) & 0x2)) {
                    ExtPointArm(g_ikChainMan,
                                "CTaskSimpleUseGun", 1, ped, ped,
                                0x16, &pos, rate, blendTime,
                                100.0f);
                }
                m_armIkInUse = 1;
            }
        }
    } else if (m_vecCoords.x == 0.0f || m_vecCoords.y == 0.0f) {
        if (ExtIsPlayer(ped)) {
            ExtPointGunInDirection(
                pedIk, At<float>(ped, 0x6C4),
                At<float>(At<void*>(ped, 0x540), 0x68), false,
                At<float>(m_pAnim, 0x30));
        } else {
            ExtPointGunInDirection(pedIk,
                                   At<float>(ped, 0x918), 0.0f,
                                   false,
                                   At<float>(m_pAnim, 0x30));
        }
    } else {
        AimIk(this, ped, nullptr, -1, &m_vecCoords, rate,
              blendTime, false);
    }
    if ((At<uint8>(m_pWeaponInfo, 0x19) & 0x8) &&
        (At<uint8>(ped, 0x58E) & 0x2) &&
        ExtIsArmPointing(g_ikChainMan, 1, ped))
        ExtAbortPointArm(g_ikChainMan, 1, ped, 250);
}

void CTaskSimpleUseGun::SetMoveAnim(CPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    void* assoc31 = ExtGetAssociation(clump, 0x31);
    void* assoc32 = ExtGetAssociation(clump, 0x32);
    void* assoc33 = ExtGetAssociation(clump, 0x33);
    void* assoc34 = ExtGetAssociation(clump, 0x34);
    void* assoc35 = ExtGetAssociation(clump, 0x35);
    if (At<uint8>(ped, 0x587) & 0x4) {
        void* duck = ExtGetTaskDuck(At<void*>(ped, 0x538), true);
        if (duck &&
            static_cast<uint32>(m_nLastCommand - 2) <= 2)
            ExtForceStopMove(duck);
        m_vecMoveCommand = CVector2D(0.0f, 0.0f);
        m_bMoveControl = false;
        return;
    }
    float speed = 0.0f;
    float sum = 0.0f;
    if (m_bMoveControl &&
        !(m_nLastCommand == 2 &&
          !(At<uint8>(m_pWeaponInfo, 0x18) & 0x20))) {
        const float x = m_vecMoveCommand.x;
        const float y = m_vecMoveCommand.y;
        speed = std::sqrt(x * x + y * y);
        sum = std::fabs(x) + std::fabs(y);
    }
    if (sum < 0.1f) {
        void* anim;
        if (At<uint8>(m_pWeaponInfo, 0x18) & 0x2) {
            ExtSetMoveState(ped, 1);
            const int32 model = At<int32>(ped, 0x720);
            if ((model >= 7 && model < 16) || model == 6)
                anim = ExtBlendAnimation(clump, 0, 0xBE, 4.0f);
            else
                anim = ExtBlendAnimation(
                    clump, At<int32>(ped, 0x630), 3, 8.0f);
        } else {
            anim = ExtBlendAnimation(clump, 0, 0x31, 8.0f);
        }
        void* assocs[4] = {assoc32, assoc33, assoc34, assoc35};
        for (void* assoc : assocs) {
            if (assoc)
                At<uint16>(assoc, 0x46) &= ~0x1;
        }
        if (anim && At<float>(anim, 0x30) > 0.95f) {
            for (void* assoc : assocs) {
                if (assoc)
                    ExtSetCurrentTime(assoc, 0.0f);
            }
        }
    } else if (At<uint8>(m_pWeaponInfo, 0x18) & 0x2) {
        int32 animId;
        if (m_vecMoveCommand.x > 0.75f)
            animId = 0x35;
        else if (m_vecMoveCommand.x < -0.75f)
            animId = 0x33;
        else if (m_vecMoveCommand.y > 0.0f)
            animId = 0x34;
        else
            animId = 0x32;
        void* anim = ExtBlendAnimation(clump, 0, animId, 8.0f);
        At<uint16>(anim, 0x46) |= 0x1;
        ExtSetMoveState(ped, 0);
        return; // move command not cleared (quirk)
    } else {
        float factor;
        if (!assoc31) {
            factor = 1.0f;
        } else {
            float amount = At<float>(assoc31, 0x30);
            float delta = At<float>(assoc31, 0x34);
            if (delta >= 0.0f) {
                At<float>(assoc31, 0x34) = 0.0f;
                amount = std::fmax(
                    amount + (-8.0f * timerTimeStep) / 50.0f,
                    0.0f);
                At<float>(assoc31, 0x30) = amount;
                delta = 0.0f;
            }
            float clamped =
                amount + delta * timerTimeStep / 50.0f;
            if (clamped > 1.0f)
                clamped = 1.0f;
            else if (clamped < 0.0f)
                clamped = 0.0f;
            factor = 1.0f - clamped;
        }
        float ratioX = factor * m_vecMoveCommand.x / sum;
        float ratioY = factor * m_vecMoveCommand.y / sum;
        void* targetX = nullptr;
        if (ratioX > 0.0f) {
            if (assoc33) {
                At<float>(assoc33, 0x30) = 0.0f;
                At<float>(assoc33, 0x34) = 0.0f;
            }
            if (!assoc35)
                assoc35 = ExtAddAnimation(clump, 0, 0x35);
            targetX = assoc35;
        } else if (ratioX < 0.0f) {
            if (assoc35) {
                At<float>(assoc35, 0x30) = 0.0f;
                At<float>(assoc35, 0x34) = 0.0f;
            }
            if (!assoc33)
                assoc33 = ExtAddAnimation(clump, 0, 0x33);
            ratioX = -ratioX;
            targetX = assoc33;
        }
        if (targetX) {
            At<float>(targetX, 0x30) = ratioX;
            At<float>(targetX, 0x34) = 0.0f;
            At<uint16>(targetX, 0x46) |= 0x1;
            At<float>(targetX, 0x3C) =
                speed * At<float>(m_pWeaponInfo, 0x3C);
        }
        void* targetY = nullptr;
        if (ratioY < 0.0f) {
            if (assoc34) {
                At<float>(assoc34, 0x30) = 0.0f;
                At<float>(assoc34, 0x34) = 0.0f;
            }
            if (!assoc32)
                assoc32 = ExtAddAnimation(clump, 0, 0x32);
            ratioY = -ratioY;
            targetY = assoc32;
        } else if (ratioY > 0.0f) {
            if (assoc32) {
                At<float>(assoc32, 0x30) = 0.0f;
                At<float>(assoc32, 0x34) = 0.0f;
            }
            if (!assoc34)
                assoc34 = ExtAddAnimation(clump, 0, 0x34);
            targetY = assoc34;
        }
        if (targetY) {
            At<float>(targetY, 0x30) = ratioY;
            At<float>(targetY, 0x34) = 0.0f;
            At<uint16>(targetY, 0x46) |= 0x1;
            At<float>(targetY, 0x3C) =
                speed * At<float>(m_pWeaponInfo, 0x3C);
        }
        if (m_nLastCommand == 1 && m_pAnim &&
            At<float>(m_pAnim, 0x30) > 0.0f &&
            At<float>(m_pAnim, 0x34) >= 0.0f &&
            !(At<uint8>(m_pWeaponInfo, 0x18) & 0x10))
            At<float>(m_pAnim, 0x34) = -4.0f;
    }
    m_vecMoveCommand = CVector2D(0.0f, 0.0f);
    m_bMoveControl = false;
}

bool CTaskSimpleUseGun::ControlGun(CPed* ped, CEntity* target,
                                   int8 command) {
    m_bIsInControl = true;
    if (m_pTargetEntity != target) {
        Retarget(m_pTargetEntity, target);
        AbortIK(ped);
        m_armIkInUse = 0;
        m_lookIkInUse = 0;
    }
    if (m_nNextCommand < command)
        m_nNextCommand = command;
    return true;
}

bool CTaskSimpleUseGun::PlayerPassiveControlGun() {
    m_bIsInControl = true;
    if (m_nLastCommand > 1 || m_nNextCommand > 1)
        return false;
    m_nNextCommand = 6;
    return true;
}

bool CTaskSimpleUseGun::ControlGunMove(CVector2D* move) {
    const float step = timerTimeStep * 0.07f;
    float y = move->y;
    const float dy = y - m_vecMoveCommand.y;
    if (dy > step)
        y = m_vecMoveCommand.y + step;
    else if (dy < -step)
        y = m_vecMoveCommand.y - step;
    m_vecMoveCommand.y = y;
    float x = move->x;
    const float dx = x - m_vecMoveCommand.x;
    if (dx > step)
        x = m_vecMoveCommand.x + step;
    else if (dx < -step)
        x = m_vecMoveCommand.x - step;
    m_vecMoveCommand.x = x;
    m_bMoveControl = true;
    return true;
}

bool CTaskSimpleUseGun::SetPedPosition(CPed* ped) {
    void* current = ExtGetWeaponInfo(
        WeaponSlotType(ped, At<int8>(ped, 0x8DC)),
        ExtGetWeaponSkill(ped));
    if (current == m_pWeaponInfo) {
        if (m_nFireGunThisFrame & 0x1)
            FireGun(ped, false);
        if (m_nFireGunThisFrame & 0x2)
            FireGun(ped, true);
        m_nFireGunThisFrame = 0;
    }
    return false;
}

void CTaskSimpleUseGun::FireGun(CPed* ped, bool leftHand) {
    CVector src = At<CVector>(m_pWeaponInfo, 0x24);
    CVector dst(0.0f, 0.0f, 0.0f);
    if (At<uint8>(ped, 0x58D) & 0x4) {
        const uint32 bone = leftHand ? 0x22 : 0x18;
        ExtGetBonePosition(ped, dst, bone, false);
        dst.z += src.z + 0.15f;
        ExtGetTransformedBonePosition(ped, src, bone, false);
        if (At<uint8>(ped, 0x698) & 0x4) {
            const bool facing = ExtIsFacingTarget(
                g_ikChainMan, ped, leftHand ? 2 : 1);
            if (facing)
                At<int32>(ped, 0x698) |= 0x1;
            else
                At<int32>(ped, 0x698) &= ~0x1;
        }
    } else {
        dst = EntityPos(ped);
        dst.z += 0.7f;
        src = dst;
        if (At<uint8>(ped, 0x698) & 0x4)
            At<int32>(ped, 0x698) |= 0x1;
    }
    CVector* coords =
        (m_vecCoords.x != 0.0f && m_vecCoords.y != 0.0f)
            ? &m_vecCoords
            : nullptr;
    void* weapon = static_cast<char*>(static_cast<void*>(ped)) +
                   At<int8>(ped, 0x8DC) * 0x20 + 0x730;
    ExtWeaponFire(weapon, ped, &dst, &src, m_pTargetEntity,
                  coords, nullptr);
    if (WeaponState(ped) == 1)
        ExtDoGunFlash(ped, 250, leftHand);
}

void CTaskSimpleUseGun::StartCountDown(uint8 frames,
                                       bool onlyIfLess) {
    if (onlyIfLess && m_nCountDownFrames < frames)
        frames = m_nCountDownFrames;
    m_nCountDownFrames = frames;
    m_bFiredGun = false;
}

void CTaskSimpleUseGun::ClearAnim(CPed* ped) {
    if (m_pAnim) {
        if (At<float>(m_pAnim, 0x30) > 0.0f &&
            At<float>(m_pAnim, 0x34) >= 0.0f)
            At<float>(m_pAnim, 0x34) = -8.0f;
        ClearAnimCallback(m_pAnim);
        m_pAnim = nullptr;
    }
    if (m_nLastCommand <= 5)
        m_nLastCommand = 0;
    AbortIK(ped);
}

bool CTaskSimpleUseGun::RequirePistolWhip(CPed* ped,
                                          CEntity* entity) {
    void* intelligence = At<void*>(ped, 0x538);
    void* target = nullptr;
    int32 index = 0;
    if (entity && (At<uint8>(entity, 0x5A) & 0x7) == 3) {
        target = entity;
        index = 15;
    }
    void* useGun = ExtGetTaskUseGun(intelligence);
    if (useGun && At<uint8>(useGun, 0x18) == 5)
        return false;
    for (;;) {
        void* candidate =
            target ? target
                   : At<void*>(intelligence,
                               0x228 + index * 8);
        if (candidate) {
            CVector bonePos;
            ExtGetBonePosition(candidate, bonePos, 5, false);
            const CVector& pedPos = EntityPos(ped);
            bool ok = ExtIsAlive(candidate) &&
                      bonePos.z > pedPos.z &&
                      bonePos.z < pedPos.z + 1.5f;
            if (ok && (At<uint8>(candidate, 0x58E) & 0x10)) {
                void* simplest = ExtGetSimplestActiveTask(
                    static_cast<char*>(intelligence) + 0x8);
                ok = reinterpret_cast<CTask*>(simplest)
                             ->GetTaskType() == 0xCD;
            }
            if (ok) {
                const CVector& candPos = EntityPos(candidate);
                const CVector delta(candPos.x - pedPos.x,
                                    candPos.y - pedPos.y,
                                    candPos.z - pedPos.z);
                const void* matrix = At<void*>(ped, 0x18);
                const CVector& right =
                    At<CVector>(matrix, 0x0);
                const CVector& up = At<CVector>(matrix, 0x10);
                const float forward = delta.x * up.x +
                                      delta.y * up.y +
                                      delta.z * up.z;
                const float dist =
                    std::sqrt(delta.x * delta.x +
                              delta.y * delta.y);
                const float side = delta.x * right.x +
                                   delta.y * right.y +
                                   delta.z * right.z;
                if (forward > 0.0f && dist < pistolWhipRange &&
                    std::fabs(side) / forward <
                        pistolWhipAngleTan)
                    return true;
            }
        }
        target = nullptr;
        if (index >= 15)
            return false;
        index++;
    }
}

void CTaskSimpleUseGun::FinishGunAnimCB(
    CAnimBlendAssociation* anim, void* data) {
    CTaskSimpleUseGun* task =
        static_cast<CTaskSimpleUseGun*>(data);
    if (task->m_nBurstShots >= 1 &&
        (At<int16>(anim, 0x44) & ~0x1) == 0xE2 &&
        task->m_nLastCommand == 4 && task->m_nNextCommand <= 5)
        task->m_nNextCommand = 4;
    if (task->m_pAnim == anim)
        task->m_pAnim = nullptr;
}

CTask* CTaskSimpleUseGun::Clone() const {
    // Next command of the clone is the source last command
    // (quirk, TERAMATI).
    return new CTaskSimpleUseGun(m_pTargetEntity, m_vecCoords,
                                 m_nLastCommand, m_nBurstLength,
                                 m_bAimImmediate);
}

int32 CTaskSimpleUseGun::GetTaskType() const {
    return 1017;
}

namespace {

// Fenced save/load of one value (TERAMATI inline pattern:
// malloc copy on save, 2-byte fence discard on load).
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

} // namespace

void CTaskSimpleUseGun::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1017) {
        ExtClassSerializeError(1017, GetTaskType());
        return;
    }
    if (!m_pTargetEntity) {
        SaveValue<int32>(0);
    } else {
        const int32 type =
            At<uint8>(m_pTargetEntity, 0x5A) & 0x7;
        SaveValue<int32>(type);
        // Other types save no reference (quirk, TERAMATI).
        if (type == 2)
            SaveValue<int32>(ExtGetPoolVehicleRef(m_pTargetEntity));
        else if (type == 4)
            SaveValue<int32>(ExtGetPoolObjRef(m_pTargetEntity));
        else if (type == 3)
            SaveValue<int32>(ExtGetPoolPedRef(m_pTargetEntity));
    }
    SaveValue<CVector>(m_vecCoords);
    // Quirk: the command byte saved is the low byte of the
    // float bits of (float)m_nNextCommand (TERAMATI).
    const float commandFloat =
        static_cast<float>(m_nNextCommand);
    uint32 commandBits;
    std::memcpy(&commandBits, &commandFloat, sizeof(commandBits));
    SaveValue<uint8>(static_cast<uint8>(commandBits));
    SaveValue<int16>(m_nBurstLength);
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bAimImmediate, 1);
}

CTask* CTaskSimpleUseGun::CreateTask() {
    const int32 type = LoadValue<int32>();
    CEntity* target = nullptr;
    if (type == 2 || type == 3 || type == 4) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            target = static_cast<CEntity*>(
                type == 2   ? ExtPoolsGetVehicle(ref)
                : type == 3 ? ExtPoolsGetPed(ref)
                            : ExtPoolsGetObject(ref));
        }
    }
    const CVector coords = LoadValue<CVector>();
    const int8 command = LoadValue<int8>();
    const int16 burstLength = LoadValue<int16>();
    const bool8 aimImmediate = LoadValue<bool8>();
    return new CTaskSimpleUseGun(target, coords, command,
                                 burstLength, aimImmediate);
}
