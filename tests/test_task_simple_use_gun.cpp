// Host tests for CTaskSimpleUseGun
// (source/game/Task/TaskSimpleUseGun.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the rest are strong and live only here.
// No libc/libm/std::/global new/delete stubs. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleUseGun.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_target, g_weaponInfo, g_playerData, g_matrix,
    g_targetMatrix, g_hierarchy, g_duck, g_intelligence,
    g_pad;
Raw g_anims[32];
int g_animCount = 0;
void* g_assoc[0x40];

int g_registerRef, g_cleanUpRef, g_blendAnim, g_addAnim,
    g_deleteCb, g_finishCb, g_setCurrentTime, g_animStart,
    g_moveState, g_lastMoveState, g_say, g_gunFlash, g_fire,
    g_lookAt, g_pointArm, g_abortArm, g_abortLook, g_pointGunPos,
    g_pointGunDir, g_rotateTorso, g_forceStopMove, g_fightStrike;
int g_lastBlendGroup, g_lastBlendId, g_lastAddId;
float g_lastBlendDelta, g_lastSetTime;
bool g_isPlayer, g_isAlive, g_armPointing, g_looking,
    g_facingTarget;
int16 g_walkUpDown, g_walkLeftRight;
void* g_weaponInfoPtr;
CVector g_bonePos, g_gasTankPos, g_fireDst, g_fireSrc;
void* g_fireTarget;
bool g_fireCoordsNull;
std::vector<uint8> g_saveBytes;
std::vector<uint8> g_loadBytes;
std::size_t g_loadPos;
int g_addFence, g_serializeError;
int32 g_poolRef;
void* g_poolEntity;
void* g_useGunTask;
void* g_simplestTask;

void* NewAnim() {
    Raw& anim = g_anims[g_animCount++ % 32];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<void*>(anim.b, 0x28, g_hierarchy.b);
    Put<float>(g_hierarchy.b, 0x18, 10.0f);
    Put<float>(anim.b, 0x30, 1.0f);
    return anim.b;
}

void ResetAll() {
    g_registerRef = g_cleanUpRef = g_blendAnim = g_addAnim = 0;
    g_deleteCb = g_finishCb = g_setCurrentTime = g_animStart = 0;
    g_moveState = g_say = g_gunFlash = g_fire = 0;
    g_lookAt = g_pointArm = g_abortArm = g_abortLook = 0;
    g_pointGunPos = g_pointGunDir = g_rotateTorso = 0;
    g_forceStopMove = g_fightStrike = 0;
    g_lastMoveState = -1;
    g_lastBlendGroup = g_lastBlendId = g_lastAddId = -1;
    g_isPlayer = false;
    g_isAlive = true;
    g_armPointing = g_looking = g_facingTarget = false;
    g_walkUpDown = g_walkLeftRight = 0;
    g_animCount = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_target.b, 0, sizeof(g_target.b));
    std::memset(g_weaponInfo.b, 0, sizeof(g_weaponInfo.b));
    std::memset(g_playerData.b, 0, sizeof(g_playerData.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_targetMatrix.b, 0, sizeof(g_targetMatrix.b));
    std::memset(g_duck.b, 0, sizeof(g_duck.b));
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    std::memset(g_assoc, 0, sizeof(g_assoc));
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x20, g_ped.b); // clump (any non-null)
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<int32>(g_ped.b, 0x630, 55);
    Put<int8>(g_ped.b, 0x8DC, 1);
    Put<int32>(g_ped.b, 0x730 + 0x20, 22); // weapon type
    Put<int32>(g_weaponInfo.b, 0x0, 22);
    Put<int32>(g_weaponInfo.b, 0x1C, 60);
    Put<float>(g_weaponInfo.b, 0x3C, 2.0f);
    Put<float>(g_weaponInfo.b, 0x40, 0.2f);
    Put<float>(g_weaponInfo.b, 0x44, 0.4f);
    Put<float>(g_weaponInfo.b, 0x48, 0.6f);
    Put<float>(g_weaponInfo.b, 0x58, 0.9f);
    g_weaponInfoPtr = g_weaponInfo.b;
    g_bonePos = CVector(0, 0, 0);
    g_saveBytes.clear();
    g_loadBytes.clear();
    g_loadPos = 0;
    g_addFence = g_serializeError = 0;
    g_poolRef = 7;
    g_poolEntity = g_target.b;
    g_useGunTask = nullptr;
    g_simplestTask = nullptr;
    g_fireCoordsNull = false;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Target() {
    return reinterpret_cast<CEntity*>(g_target.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
void* ikChainMan asm("g_ikChainMan") = nullptr;
char theCamera[0x400] asm("TheCamera");
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
float armIkAimRate asm("ARM_IK_AIM_RATE") = 0.5f;
int32 armIkAimBlendTime asm("ARM_IK_AIM_BLEND_TIME") = 300;
float pistolWhipRange asm("USE_GUN_REQ_PISTOL_WHIP_RANGE") =
    2.0f;
float pistolWhipAngleTan
    asm("USE_GUN_REQ_PISTOL_WHIP_ANGLE_TAN") = 0.5f;
void* tappedGasTank asm("_ZN8CVehicle23m_pTappedGasTankVehicleE") =
    nullptr;
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubNormalise(CVector* v)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* v) {
    const float mag =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0.0f) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    } else {
        v->x = 1.0f;
    }
}
__attribute__((weak)) void StubFightCtor(void*, void*, int32,
                                         uint32)
    asm("_ZN16CTaskSimpleFightC1EP7CEntityij");
__attribute__((weak)) void StubFightCtor(void* self, void* target,
                                         int32, uint32) {
    std::memset(self, 0, 0x40);
    Put<void*>(self, 0x20, target);
}
__attribute__((weak)) void StubFightDtor(void*)
    asm("_ZN16CTaskSimpleFightD1Ev");
__attribute__((weak)) void StubFightDtor(void*) {}
__attribute__((weak)) uint8 StubFightStrike(void*, void*,
                                             CVector&)
    asm("_ZN16CTaskSimpleFight11FightStrikeEP4CPedR7CVector");
__attribute__((weak)) uint8 StubFightStrike(void*, void*,
                                             CVector&) {
    ++g_fightStrike;
    return 0;
}
__attribute__((weak)) tMeleeComboSet comboData[13]
    asm("_ZN16CTaskSimpleFight12m_aComboDataE");
__attribute__((weak)) CVector hitOffset[7]
    asm("_ZN16CTaskSimpleFight12m_aHitOffsetE");
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubRegisterRef(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void StubRegisterRef(void*, void**) { ++g_registerRef; }
void StubCleanUpRef(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void StubCleanUpRef(void*, void**) { ++g_cleanUpRef; }
bool StubIsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
bool StubIsPlayer(const void*) { return g_isPlayer; }
bool StubIsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
bool StubIsAlive(const void*) { return g_isAlive; }
void StubSetMoveState(void*, int32)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void StubSetMoveState(void*, int32 state) {
    ++g_moveState;
    g_lastMoveState = state;
}
void StubGetBonePos(void*, CVector& out, uint32, bool)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void StubGetBonePos(void*, CVector& out, uint32, bool) {
    out = g_bonePos;
}
void StubGetTransformedBonePos(void*, CVector& out, uint32, bool)
    asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb");
void StubGetTransformedBonePos(void*, CVector& out, uint32,
                               bool) {
    out = g_bonePos;
}
void StubSay(void*, uint16, uint32, float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
void StubSay(void*, uint16, uint32, float, uint8, uint8, uint8) {
    ++g_say;
}
void StubDoGunFlash(void*, int32, bool)
    asm("_ZN4CPed10DoGunFlashEib");
void StubDoGunFlash(void*, int32, bool) { ++g_gunFlash; }
void* StubGetPad(void*) asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void* StubGetPad(void*) { return g_pad.b; }
int16 StubWalkUpDown(void*) asm("_ZN4CPad16GetPedWalkUpDownEv");
int16 StubWalkUpDown(void*) { return g_walkUpDown; }
int16 StubWalkLeftRight(void*)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int16 StubWalkLeftRight(void*) { return g_walkLeftRight; }
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
void StubSetDeleteCb(void*, void*, void*)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void StubSetDeleteCb(void*, void*, void*) { ++g_deleteCb; }
void StubSetFinishCb(void*, void*, void*)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void StubSetFinishCb(void*, void*, void*) { ++g_finishCb; }
void StubSetCurrentTime(void*, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void StubSetCurrentTime(void*, float time) {
    ++g_setCurrentTime;
    g_lastSetTime = time;
}
void StubAnimStart(void*, float)
    asm("_ZN21CAnimBlendAssociation5StartEf");
void StubAnimStart(void*, float) { ++g_animStart; }
void* StubAddAnimation(void*, int32, int32 id)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
void* StubAddAnimation(void*, int32, int32 id) {
    ++g_addAnim;
    g_lastAddId = id;
    return NewAnim();
}
void* StubBlendAnimation(void*, int32 group, int32 id,
                         float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* StubBlendAnimation(void*, int32 group, int32 id,
                         float delta) {
    ++g_blendAnim;
    g_lastBlendGroup = group;
    g_lastBlendId = id;
    g_lastBlendDelta = delta;
    return NewAnim();
}
void* StubGetAssociation(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* StubGetAssociation(void*, uint32 id) {
    return id < 0x40 ? g_assoc[id] : nullptr;
}
void* StubGetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32, int8) { return g_weaponInfoPtr; }
int8 StubGetWeaponSkill(void*) asm("_ZN4CPed14GetWeaponSkillEv");
int8 StubGetWeaponSkill(void*) { return 1; }
bool StubIsArmPointing(void*, int32, void*)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
bool StubIsArmPointing(void*, int32, void*) {
    return g_armPointing;
}
void StubAbortPointArm(void*, int32, void*, int32)
    asm("_ZN16IKChainManager_c13AbortPointArmEiP4CPedi");
void StubAbortPointArm(void*, int32, void*, int32) {
    ++g_abortArm;
}
bool StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
bool StubIsLooking(void*, void*) { return g_looking; }
void StubAbortLookAt(void*, void*, int32)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void StubAbortLookAt(void*, void*, int32) { ++g_abortLook; }
void StubLookAt(void*, const char*, void*, void*, int32, int32,
                CVector*, uint16, float, int32, int32, uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void StubLookAt(void*, const char*, void*, void*, int32, int32,
                CVector*, uint16, float, int32, int32, uint8) {
    ++g_lookAt;
}
void StubPointArm(void*, const char*, int32, void*, void*,
                  int32, CVector*, float, int32, float)
    asm("_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntityiP5RwV3dfif");
void StubPointArm(void*, const char*, int32, void*, void*,
                  int32, CVector*, float, int32, float) {
    ++g_pointArm;
}
bool StubIsFacingTarget(void*, void*, int32)
    asm("_ZN16IKChainManager_c14IsFacingTargetEP4CPedi");
bool StubIsFacingTarget(void*, void*, int32) {
    return g_facingTarget;
}
void StubPointGunAtPosition(void*, const CVector&, float)
    asm("_ZN6CPedIK18PointGunAtPositionERK7CVectorf");
void StubPointGunAtPosition(void*, const CVector&, float) {
    ++g_pointGunPos;
}
void StubPointGunInDirection(void*, float, float, bool, float)
    asm("_ZN6CPedIK19PointGunInDirectionEffbf");
void StubPointGunInDirection(void*, float, float, bool, float) {
    ++g_pointGunDir;
}
void StubRotateTorsoForArm(void*, const CVector&)
    asm("_ZN6CPedIK17RotateTorsoForArmERK7CVector");
void StubRotateTorsoForArm(void*, const CVector&) {
    ++g_rotateTorso;
}
void* StubGetTaskDuck(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* StubGetTaskDuck(const void*, bool) { return g_duck.b; }
void StubForceStopMove(void*)
    asm("_ZN15CTaskSimpleDuck13ForceStopMoveEv");
void StubForceStopMove(void*) { ++g_forceStopMove; }
void* StubGetTaskUseGun(const void*)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void* StubGetTaskUseGun(const void*) { return g_useGunTask; }
void* StubGetSimplestActiveTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void* StubGetSimplestActiveTask(const void*) {
    return g_simplestTask;
}
void StubFind3rdPerson(void*, float, CVector, CVector& out1,
                       CVector& out2)
    asm("_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_");
void StubFind3rdPerson(void*, float, CVector, CVector& out1,
                       CVector& out2) {
    out1 = CVector(1, 2, 3);
    out2 = CVector(4, 5, 6);
}
CVector StubMatrixTimesVector(const void*, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
CVector StubMatrixTimesVector(const void*, const CVector& vec) {
    return vec;
}
CVector StubGetGasTankPosition(const void*)
    asm("_ZN8CVehicle18GetGasTankPositionEv");
CVector StubGetGasTankPosition(const void*) {
    return g_gasTankPos;
}
void StubWeaponFire(void*, void*, CVector* dst, CVector* src,
                    void* target, CVector* coords, CVector*)
    asm("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_");
void StubWeaponFire(void*, void*, CVector* dst, CVector* src,
                    void* target, CVector* coords, CVector*) {
    ++g_fire;
    g_fireDst = *dst;
    g_fireSrc = *src;
    g_fireTarget = target;
    g_fireCoordsNull = coords == nullptr;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_addFence; }
void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSaveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saveBytes.insert(g_saveBytes.end(), bytes, bytes + size);
}
void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_loadBytes.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
void StubClassSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32, int32) {
    ++g_serializeError;
}
int32 StubGetPoolPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPoolPedRef(void*) { return g_poolRef; }
int32 StubGetPoolVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetPoolVehicleRef(void*) { return g_poolRef; }
int32 StubGetPoolObjRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubGetPoolObjRef(void*) { return g_poolRef; }
void* StubPoolsGetPed(int32) asm("_ZN6CPools6GetPedEi");
void* StubPoolsGetPed(int32) { return g_poolEntity; }
void* StubPoolsGetVehicle(int32) asm("_ZN6CPools10GetVehicleEi");
void* StubPoolsGetVehicle(int32) { return g_poolEntity; }
void* StubPoolsGetObject(int32) asm("_ZN6CPools9GetObjectEi");
void* StubPoolsGetObject(int32) { return g_poolEntity; }
} // extern "C"

namespace {

void TestCtorResetControl() {
    ResetAll();
    CTaskSimpleUseGun task(Target(), CVector(1, 2, 3), 2, 5, 1);
    assert(!task.m_bIsFinished && task.m_bIsInControl);
    assert(task.m_nNextCommand == 2 && task.m_nLastCommand == -1);
    assert(task.m_nCountDownFrames == 0xFF);
    assert(task.m_nBurstLength == 5 && task.m_nBurstShots == 0);
    assert(task.m_bAimImmediate == 1);
    assert(g_registerRef == 1);
    assert(task.GetTaskType() == 1017);
    // Reset ignores its command argument (quirk).
    task.m_nNextCommand = 4;
    task.m_armIkInUse = 1;
    g_armPointing = true;
    task.Reset(Ped(), nullptr, CVector(7, 8, 9), 3, 9);
    assert(task.m_nNextCommand == 4);
    assert(task.m_vecCoords.x == 7 && task.m_nBurstLength == 9);
    assert(task.m_armIkInUse == 0 && g_abortArm == 2);
    assert(g_cleanUpRef == 1 && task.m_pTargetEntity == nullptr);
    // ControlGun only raises the command.
    assert(task.ControlGun(Ped(), Target(), 2));
    assert(task.m_nNextCommand == 4 && task.m_bIsInControl);
    assert(task.ControlGun(Ped(), Target(), 6));
    assert(task.m_nNextCommand == 6);
    // PlayerPassiveControlGun.
    task.m_nNextCommand = 0;
    task.m_nLastCommand = 1;
    assert(task.PlayerPassiveControlGun());
    assert(task.m_nNextCommand == 6);
    task.m_nLastCommand = 2;
    assert(!task.PlayerPassiveControlGun());
    // ControlGunMove clamps by timeStep * 0.07.
    CVector2D move(1.0f, -1.0f);
    assert(task.ControlGunMove(&move));
    assert(std::fabs(task.m_vecMoveCommand.x - 0.07f) < 1e-6f);
    assert(std::fabs(task.m_vecMoveCommand.y + 0.07f) < 1e-6f);
    assert(task.m_bMoveControl);
    // StartCountDown.
    task.m_bFiredGun = true;
    task.StartCountDown(10, false);
    assert(task.m_nCountDownFrames == 10 && !task.m_bFiredGun);
    task.StartCountDown(20, true);
    assert(task.m_nCountDownFrames == 10);
    task.StartCountDown(3, true);
    assert(task.m_nCountDownFrames == 3);
}

void TestMakeAbortableAndStance() {
    ResetAll();
    CTaskSimpleUseGun task(nullptr, CVector(), 2, 3, 0);
    assert(!task.MakeAbortable(Ped(), 0, nullptr));
    assert(task.m_nNextCommand == 6);
    void* anim = NewAnim();
    task.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(anim);
    Put<void*>(g_ped.b, 0x540, g_playerData.b);
    Put<float>(g_playerData.b, 0x38, 1.0f);
    assert(task.MakeAbortable(Ped(), 2, nullptr));
    assert(task.m_bIsFinished && task.m_pAnim == nullptr);
    assert(Get<float>(anim, 0x34) == -1000.0f);
    assert(g_lastBlendId == 3 && g_lastBlendDelta == 1000.0f);
    assert(Get<float>(g_playerData.b, 0x38) == 0.0f);
    // RemoveStanceAnims: no stance anims found -> move state 1.
    ResetAll();
    CTaskSimpleUseGun task2(nullptr, CVector(), 0, 3, 0);
    task2.RemoveStanceAnims(Ped(), 0.0f);
    assert(g_lastMoveState == 1 && g_blendAnim == 0);
    // Stance anim present, player walking -> move anim.
    ResetAll();
    g_isPlayer = true;
    g_walkUpDown = 100;
    g_assoc[0x31] = NewAnim();
    CTaskSimpleUseGun task3(nullptr, CVector(), 0, 3, 0);
    task3.RemoveStanceAnims(Ped(), 0.0f);
    assert(Get<uint16>(g_assoc[0x31], 0x46) & 0x4);
    assert(g_lastMoveState == 4 && g_lastBlendId == 0);
    // Idle player, next=6, group outside 57..59 -> extra blend.
    ResetAll();
    g_isPlayer = true;
    g_assoc[0x32] = NewAnim();
    CTaskSimpleUseGun task4(nullptr, CVector(), 6, 3, 0);
    task4.RemoveStanceAnims(Ped(), 0.0f);
    assert(g_blendAnim == 2 && g_lastBlendId == 0x36);
}

void TestStartAnim() {
    ResetAll();
    CTaskSimpleUseGun task(nullptr, CVector(), 2, 4, 0);
    task.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task.StartAnim(Ped());
    assert(g_lastBlendGroup == 60 && g_lastBlendId == 0xE0);
    assert(task.m_pAnim && g_finishCb == 1);
    assert(task.m_nLastCommand == 2 && task.m_nNextCommand == 0);
    // Fire command from aim: burst = flag bit + 1, then --.
    task.m_nNextCommand = 4;
    task.StartAnim(Ped());
    assert(g_lastBlendId == 0xE2 && g_animStart == 1);
    assert(task.m_nBurstShots == 0);
    assert(task.m_nLastCommand == 4);
    // Finish command.
    task.m_nNextCommand = 6;
    task.StartAnim(Ped());
    assert(task.m_bIsFinished && task.m_nLastCommand == 6);
    // Duck blocks aim/fire starts, command kept.
    ResetAll();
    Put<uint8>(g_ped.b, 0x587, 0x4);
    Put<float>(g_duck.b, 0x2C, 1.0f);
    CTaskSimpleUseGun task2(nullptr, CVector(), 3, 4, 0);
    task2.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task2.StartAnim(Ped());
    assert(!task2.m_pAnim && task2.m_nNextCommand == 3);
    // Pistol whip anim id carries the ped flag bit.
    ResetAll();
    // Flag word bit26 is byte 0x587 bit2, so the duck task is
    // fetched too; make it non-blocking.
    Put<uint64>(g_ped.b, 0x584, 0x4000000);
    Put<void*>(g_duck.b, 0x18, g_hierarchy.b);
    Put<float>(g_hierarchy.b, 0x30, 1.0f);
    comboData[12].nAnimGroup = 77;
    CTaskSimpleUseGun task3(nullptr, CVector(), 5, 4, 0);
    task3.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task3.StartAnim(Ped());
    assert(g_lastBlendGroup == 77 && g_lastBlendId == 0xD7);
}

void TestSetMoveAnim() {
    ResetAll();
    CTaskSimpleUseGun task(nullptr, CVector(), 0, 3, 0);
    task.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task.m_bMoveControl = true;
    task.m_vecMoveCommand = CVector2D(0.0f, 0.0f);
    task.SetMoveAnim(Ped());
    assert(g_lastBlendId == 0x31);
    assert(!task.m_bMoveControl);
    // Directional anim (weapon flag bit1): command not cleared.
    ResetAll();
    Put<uint8>(g_weaponInfo.b, 0x18, 0x2);
    CTaskSimpleUseGun task2(nullptr, CVector(), 0, 3, 0);
    task2.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task2.m_bMoveControl = true;
    task2.m_vecMoveCommand = CVector2D(1.0f, 0.0f);
    task2.SetMoveAnim(Ped());
    assert(g_lastBlendId == 0x35 && g_lastMoveState == 0);
    assert(task2.m_bMoveControl);
    assert(task2.m_vecMoveCommand.x == 1.0f);
    // Strafe blending adds the side anim.
    ResetAll();
    CTaskSimpleUseGun task3(nullptr, CVector(), 0, 3, 0);
    task3.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task3.m_bMoveControl = true;
    task3.m_vecMoveCommand = CVector2D(0.5f, 0.5f);
    task3.SetMoveAnim(Ped());
    assert(g_addAnim == 2);
    assert(!task3.m_bMoveControl);
    // Ducking forces stop move.
    ResetAll();
    Put<uint8>(g_ped.b, 0x587, 0x4);
    CTaskSimpleUseGun task4(nullptr, CVector(), 0, 3, 0);
    task4.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task4.m_nLastCommand = 3;
    task4.SetMoveAnim(Ped());
    assert(g_forceStopMove == 1);
}

void TestFireAndSetPedPosition() {
    ResetAll();
    Put<CVector>(g_weaponInfo.b, 0x24, CVector(0.1f, 0.2f, 0.3f));
    Put<CVector>(g_matrix.b, 0x30, CVector(1, 2, 3));
    CTaskSimpleUseGun task(Target(), CVector(0, 0, 5), 2, 3, 0);
    task.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task.FireGun(Ped(), false);
    assert(g_fire == 1 && g_fireTarget == g_target.b);
    assert(g_fireCoordsNull); // coords x/y zero
    assert(std::fabs(g_fireDst.z - 3.7f) < 1e-6f);
    assert(g_fireSrc.x == g_fireDst.x);
    // SetPedPosition fires per frame bits, always false.
    Put<int32>(g_ped.b, 0x734 + 0x20, 1); // weapon state
    task.m_nFireGunThisFrame = 0x3;
    assert(!task.SetPedPosition(Ped()));
    assert(g_fire == 3 && g_gunFlash == 2);
    assert(task.m_nFireGunThisFrame == 0);
}

void TestAimGun() {
    ResetAll();
    Put<uint8>(g_target.b, 0x5A, 3);
    Put<void*>(g_target.b, 0x18, g_targetMatrix.b);
    Put<CVector>(g_targetMatrix.b, 0x30, CVector(5, 5, 1));
    CTaskSimpleUseGun task(Target(), CVector(), 2, 3, 0);
    task.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    task.AimGun(Ped());
    assert(g_say == 1 && g_pointGunPos == 1);
    assert(Get<int32>(g_ped.b, 0x698) & 0x10);
    // Weapon flag bit1 -> IK point arm at coords.
    ResetAll();
    Put<uint8>(g_weaponInfo.b, 0x18, 0x2);
    CTaskSimpleUseGun task2(nullptr, CVector(3, 4, 1), 2, 3, 0);
    task2.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task2.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    task2.AimGun(Ped());
    assert(g_lookAt == 1 && g_pointArm == 1);
    assert(task2.m_armIkInUse == 1);
    assert(task2.m_lookIkInUse == 0); // quirk: not set here
    assert(Get<int32>(g_ped.b, 0x698) & 0x4);
    // No target/coords, not player -> point in direction.
    ResetAll();
    CTaskSimpleUseGun task3(nullptr, CVector(), 2, 3, 0);
    task3.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task3.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    task3.AimGun(Ped());
    assert(g_pointGunDir == 1);
}

void TestProcessPed() {
    // Acquires weapon info; with no anim and last=-1 the aim
    // command is consumed as blocked LOS (TERAMATI quirk).
    ResetAll();
    CTaskSimpleUseGun task(nullptr, CVector(1, 1, 0), 2, 3, 0);
    assert(!task.ProcessPed(Ped()));
    assert(task.m_pWeaponInfo != nullptr);
    assert(task.m_bBlockedLOS && task.m_nNextCommand == 0);
    assert(!task.m_bIsInControl);
    // Finished task returns true.
    ResetAll();
    CTaskSimpleUseGun task2(nullptr, CVector(), 2, 3, 0);
    task2.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task2.m_bIsFinished = true;
    assert(task2.ProcessPed(Ped()));
    // Not in control: countdown, then finish at zero.
    ResetAll();
    CTaskSimpleUseGun task3(nullptr, CVector(), 2, 3, 0);
    task3.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task3.m_bIsInControl = false;
    task3.m_nCountDownFrames = 2;
    assert(!task3.ProcessPed(Ped()));
    assert(task3.m_nCountDownFrames == 1);
    task3.m_nCountDownFrames = 0;
    assert(task3.ProcessPed(Ped()));
    assert(task3.m_bIsFinished && !task3.m_pWeaponInfo);
    // Blocked LOS path: next command not aim/fire.
    ResetAll();
    CTaskSimpleUseGun task4(nullptr, CVector(), 0, 3, 0);
    task4.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task4.m_nLastCommand = 3;
    task4.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    assert(!task4.ProcessPed(Ped()));
    assert(task4.m_bBlockedLOS && task4.m_nLastCommand == 1);
    assert(Get<float>(task4.m_pAnim, 0x34) == -4.0f);
    // Pistol whip (last=5): strike at the combo fire time and
    // face the target. (The aim/fire timing block for
    // last=1..3 is not reachable from the ProcessPed entry
    // branches in the original; see report.)
    ResetAll();
    Put<void*>(g_target.b, 0x18, g_targetMatrix.b);
    Put<CVector>(g_targetMatrix.b, 0x30, CVector(0, 5, 0));
    comboData[12].aFireTime[0] = 0.3f;
    comboData[12].aHitLevel[0] = 0;
    CTaskSimpleUseGun task5(Target(), CVector(1, 1, 0), 0, 3,
                            0);
    task5.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task5.m_nLastCommand = 5;
    void* anim = NewAnim();
    Put<float>(anim, 0x38, 0.35f);
    Put<float>(anim, 0x40, 0.1f);
    task5.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(anim);
    assert(!task5.ProcessPed(Ped()));
    assert(g_fightStrike == 1);
    assert(std::fabs(Get<float>(g_ped.b, 0x6C8)) < 1e-6f);
}

void TestRequirePistolWhipAndCallback() {
    ResetAll();
    Put<uint8>(g_target.b, 0x5A, 3);
    Put<void*>(g_target.b, 0x18, g_targetMatrix.b);
    Put<CVector>(g_targetMatrix.b, 0x30, CVector(0, 1, 0));
    Put<CVector>(g_matrix.b, 0x10, CVector(0, 1, 0)); // up
    Put<CVector>(g_matrix.b, 0x0, CVector(1, 0, 0));  // right
    g_bonePos = CVector(0, 1, 1);
    assert(CTaskSimpleUseGun::RequirePistolWhip(Ped(),
                                                Target()));
    g_bonePos = CVector(0, 1, 0); // too low
    assert(!CTaskSimpleUseGun::RequirePistolWhip(Ped(),
                                                 Target()));
    // FinishGunAnimCB re-queues fire and clears the anim.
    ResetAll();
    CTaskSimpleUseGun task(nullptr, CVector(), 0, 3, 0);
    void* anim = NewAnim();
    Put<int16>(anim, 0x44, 0xE2);
    task.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(anim);
    task.m_nLastCommand = 4;
    task.m_nBurstShots = 1;
    CTaskSimpleUseGun::FinishGunAnimCB(task.m_pAnim, &task);
    assert(task.m_nNextCommand == 4 && task.m_pAnim == nullptr);
    // ClearAnim.
    task.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    task.ClearAnim(Ped());
    assert(task.m_pAnim == nullptr && task.m_nLastCommand == 0);
}

void TestCloneSerializeCreate() {
    ResetAll();
    CTaskSimpleUseGun task(Target(), CVector(1, 2, 3), 2, 5, 1);
    task.m_nLastCommand = 3;
    CTask* clone = task.Clone();
    CTaskSimpleUseGun* cloneGun =
        static_cast<CTaskSimpleUseGun*>(clone);
    assert(cloneGun->m_nNextCommand == 3); // quirk
    assert(cloneGun->m_nBurstLength == 5);
    assert(cloneGun->m_bAimImmediate == 1);
    delete cloneGun;
    // Serialize: type, target type, ref, coords, command byte
    // (low byte of float bits), burst, aimImmediate.
    ResetAll();
    Put<uint8>(g_target.b, 0x5A, 3);
    CTaskSimpleUseGun task2(Target(), CVector(1, 2, 3), 4, 5,
                            1);
    task2.Serialize();
    assert(g_saveBytes.size() == 4 + 4 + 4 + 12 + 1 + 2 + 1);
    assert(Get<int32>(g_saveBytes.data(), 0) == 1017);
    assert(Get<int32>(g_saveBytes.data(), 4) == 3);
    assert(Get<int32>(g_saveBytes.data(), 8) == 7);
    assert(g_saveBytes[24] == 0); // float(4)=0x40800000
    assert(Get<int16>(g_saveBytes.data(), 25) == 5);
    assert(g_saveBytes[27] == 1);
    // CreateTask loads the same layout.
    ResetAll();
    auto append = [](const void* p, std::size_t n) {
        const uint8* b = static_cast<const uint8*>(p);
        g_loadBytes.insert(g_loadBytes.end(), b, b + n);
    };
    int32 type = 3, ref = 7;
    CVector coords(9, 8, 7);
    int8 command = 2;
    int16 burst = 6;
    uint8 aim = 1;
    append(&type, 4);
    append(&ref, 4);
    append(&coords, 12);
    append(&command, 1);
    append(&burst, 2);
    append(&aim, 1);
    CTask* created = CTaskSimpleUseGun::CreateTask();
    CTaskSimpleUseGun* createdGun =
        static_cast<CTaskSimpleUseGun*>(created);
    assert(createdGun->m_pTargetEntity == Target());
    assert(createdGun->m_vecCoords.x == 9);
    assert(createdGun->m_nNextCommand == 2);
    assert(createdGun->m_nBurstLength == 6);
    delete createdGun;
}

} // namespace

int main() {
    TestCtorResetControl();
    TestMakeAbortableAndStance();
    TestStartAnim();
    TestSetMoveAnim();
    TestFireAndSetPedPosition();
    TestAimGun();
    TestProcessPed();
    TestRequirePistolWhipAndCallback();
    TestCloneSerializeCreate();
    std::printf("test_task_simple_use_gun: OK\n");
    return 0;
}
