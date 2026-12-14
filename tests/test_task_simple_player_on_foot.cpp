// Host tests for CTaskSimplePlayerOnFoot
// (source/game/Task/TaskSimplePlayerOnFoot.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong
// and live only here. No libc/libm/std::/global new/delete
// stubs; the base class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimplePlayerOnFoot.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_intelligence, g_playerData, g_padRaw, g_matrix, g_clump;
Raw g_weaponInfo, g_animBuffer, g_groupAnim1, g_groupAnim2;
Raw g_fightRaw, g_useGunRaw, g_useGunTarget, g_secondaryRaw;
Raw g_duckRaw, g_targetRaw, g_targetMatrix, g_holdRaw;
void* g_pad = nullptr;
void* g_fight = nullptr;
void* g_useGun = nullptr;
void* g_secondary = nullptr;
void* g_duckTask = nullptr;
void* g_hold = nullptr;
void* g_throwTask = nullptr;
void* g_firstAssoc = nullptr;
void* g_assoc = nullptr;
void* g_findTask = nullptr;
void* g_activeTask = nullptr;
void* g_climbEnt = nullptr;
void* g_ikEntity = nullptr;
void* g_lockOnSet = nullptr;
int g_animBlockIndex = 3;
int g_walkLR = 0, g_walkUD = 0, g_inputType = 1;
int g_meleeJust = 0;
bool g_padTarget = false, g_sprint = false, g_block = false;
bool g_duckButton = false, g_getWeapon = false;
bool g_weaponJust = false, g_meleeAttack = false;
bool g_duckJust = false, g_jumpJust = false;
bool g_exitVehicle = false, g_enterTargeting = false;
bool g_weaponUsesTargeting = false, g_shiftLeft = false;
bool g_shiftRight = false, g_1stPerson = false;
bool g_targetingActive = false, g_2player = false;
bool g_allowed = true, g_coop = false, g_kicking = false;
bool g_stealth = false, g_affects = false, g_pistolWhip = false;
bool g_canDuck = true, g_isMelee = true, g_cantSprint = false;
bool g_hid = false, g_lockOnMode = false, g_breakTarget = false;
bool g_vehicleWise = false, g_ikLooking = false;
bool g_throwFlag = false;
float g_stat = 0.0f, g_sprintButton = 0.0f, g_aimLR = 0.0f;
float g_gunMove[2] = {0, 0}, g_duckMove[2] = {0, 0};
int g_blend = 0, g_blendGroup = -1, g_blendAnim = -1;
int g_setTask = 0, g_setTaskSecondary = 0;
int g_moveState = -1, g_setMoveState = 0, g_pedState = -1;
int g_say = 0, g_fire = 0, g_clearWeaponMode = 0;
int g_weaponMode = -1, g_updateAiming = 0, g_clearCrossHair = 0;
int g_requestModel = -1, g_deletable = -1, g_handsUp = 0;
int g_dataFence = 0, g_serializeError[2] = {-1, -1};
int g_clearWeaponTarget = 0, g_clear3rd = 0, g_compute3rd = 0;
int g_nextLockOn = 0, g_findLockOn = 0, g_meleeTargeting = 0;
int g_justAttacked = 0, g_realMoveAnim = 0;
int g_fightCtor = 0, g_fightCommand = -99, g_controlFight = 0;
int g_useGunCtor = 0, g_useGunCommand = -99;
int g_gunCommand = -99, g_controlGun = 0, g_controlGunMove = 0;
int g_passiveGun = 0, g_abortIK = 0;
int g_controlDuckMove = 0, g_testClimb = 0, g_jumpCtor = 0;
int g_gogglesCtor = 0, g_stealthCtor = 0, g_throwCtor = 0;
int g_controlThrow = 0, g_damageCalc = 0, g_computeDamage = 0;
int g_eventDamage = 0, g_eventGroupAdd = 0, g_crime = 0;
int g_audioEvent = 0, g_abortLookAt = 0, g_lookAt = 0;
int g_duckSecondary = 0, g_clearDuck = 0;
std::vector<int> g_taskNewSizes, g_assocIds;
std::vector<char> g_saved;
struct Vec3 { float x, y, z; };

void ResetCounts() {
    g_blend = g_setTask = g_setTaskSecondary = 0;
    g_setMoveState = g_say = g_fire = g_clearWeaponMode = 0;
    g_updateAiming = g_clearCrossHair = g_handsUp = 0;
    g_dataFence = g_clearWeaponTarget = g_clear3rd = 0;
    g_compute3rd = g_nextLockOn = g_findLockOn = 0;
    g_meleeTargeting = g_justAttacked = g_realMoveAnim = 0;
    g_fightCtor = g_controlFight = g_useGunCtor = 0;
    g_controlGun = g_controlGunMove = g_passiveGun = 0;
    g_abortIK = g_controlDuckMove = g_testClimb = 0;
    g_jumpCtor = g_gogglesCtor = g_stealthCtor = g_throwCtor = 0;
    g_controlThrow = g_damageCalc = g_computeDamage = 0;
    g_eventDamage = g_eventGroupAdd = g_crime = 0;
    g_audioEvent = g_abortLookAt = g_lookAt = 0;
    g_duckSecondary = g_clearDuck = 0;
    g_taskNewSizes.clear();
    g_assocIds.clear();
    g_saved.clear();
    g_serializeError[0] = g_serializeError[1] = -1;
}

void MakePed(Raw& ped) {
    std::memset(ped.b, 0, sizeof(ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<float>(g_matrix.b, 0x00, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x28, 1.0f);
    Put<void*>(ped.b, 0x18, g_matrix.b);
    Put<void*>(ped.b, 0x20, g_clump.b);
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    Put<void*>(ped.b, 0x538, g_intelligence.b);
    std::memset(g_playerData.b, 0, sizeof(g_playerData.b));
    Put<void*>(ped.b, 0x540, g_playerData.b);
    Put<int32>(ped.b, 0x630, 54);
    Put<int8>(ped.b, 0x8DC, 0);
    std::memset(g_padRaw.b, 0, sizeof(g_padRaw.b));
    g_pad = g_padRaw.b;
    std::memset(g_weaponInfo.b, 0, sizeof(g_weaponInfo.b));
    std::memset(g_animBuffer.b, 0, sizeof(g_animBuffer.b));
    g_fight = g_useGun = g_secondary = g_duckTask = nullptr;
    g_hold = g_throwTask = g_firstAssoc = g_assoc = nullptr;
    g_findTask = g_activeTask = g_climbEnt = nullptr;
    g_ikEntity = nullptr;
    g_walkLR = g_walkUD = 0;
    g_inputType = 1;
    g_meleeJust = 0;
    g_padTarget = g_sprint = g_block = g_duckButton = false;
    g_getWeapon = g_weaponJust = g_meleeAttack = false;
    g_duckJust = g_jumpJust = g_exitVehicle = false;
    g_enterTargeting = g_weaponUsesTargeting = false;
    g_shiftLeft = g_shiftRight = g_1stPerson = false;
    g_targetingActive = g_2player = g_coop = false;
    g_allowed = true;
    g_kicking = g_stealth = g_affects = g_pistolWhip = false;
    g_canDuck = true;
    g_isMelee = true;
    g_cantSprint = g_hid = g_lockOnMode = false;
    g_breakTarget = g_vehicleWise = g_ikLooking = false;
    g_stat = g_sprintButton = g_aimLR = 0.0f;
    ResetCounts();
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char theCamera[0x3000] asm("TheCamera");
uint32 frameCounter asm("_ZN6CTimer14m_FrameCounterE") = 100;
uint32 timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
float timeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
char players[0x400] asm("_ZN6CWorld7PlayersE");
char animBlocksBuf[0x2000];
void* animBlocks asm("_ZN12CAnimManager14ms_aAnimBlocksE") =
    animBlocksBuf;
char animationsBuf[0x10000];
void* animations asm("_ZN12CAnimManager14ms_aAnimationsE") =
    animationsBuf;
char assocGroupsBuf[0x2000];
void* assocGroups asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE") =
    assocGroupsBuf;
int32 drawCrossHair asm("_ZN11CTheScripts14bDrawCrossHairE") = 0;
char surfaceInfos[0x100] asm("g_surfaceInfos");
char mobileSettings[0x600] asm("_ZN14MobileSettings8settingsE");
int32 playerControlsCrane
    asm("_ZN6CRopes19PlayerControlsCraneE") = 0;
int32 currArea asm("_ZN5CGame8currAreaE") = 0;
char ikChainMan[0x100] asm("g_ikChainMan");
float extinguisherAimAngle
    asm("_ZN7CWeapon24ms_fExtinguisherAimAngleE") = 0.3f;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
__attribute__((weak)) Vec3 StubMatrixMultiply(const void*, const float* vec)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) Vec3 StubMatrixMultiply(const void*, const float* vec) {
    return {vec[0], vec[1], vec[2]};
}
} // extern "C"

// --- stubs (weak = already reversed) ----------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {  }
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {  }
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*) asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {  }
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { g_taskNewSizes.push_back((int)size); return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
__attribute__((weak)) int32 StubGetAnimBlockIndex(const char*) asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
int32 StubGetAnimBlockIndex(const char*) { return g_animBlockIndex; }
__attribute__((weak)) void* StubBlendAnimation(void*, int32 group, int32 anim, float) asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* StubBlendAnimation(void*, int32 group, int32 anim, float) { ++g_blend; g_blendGroup=group; g_blendAnim=anim; return g_animBuffer.b; }
__attribute__((weak)) void* StubGetAnimation(void*, uint32 anim) asm("_ZN20CAnimBlendAssocGroup12GetAnimationEj");
void* StubGetAnimation(void*, uint32 anim) { return anim==1?g_groupAnim1.b:g_groupAnim2.b; }
__attribute__((weak)) void* StubGetTaskSecondary(const void*, int32 slot) asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* StubGetTaskSecondary(const void*, int32 slot) { return slot==1?g_duckTask:g_secondary; }
__attribute__((weak)) void StubSetTask(void*, void*, int32, bool) asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void StubSetTask(void*, void*, int32, bool) { ++g_setTask; }
__attribute__((weak)) void StubSetTaskSecondary(void*, void*, int32) asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void StubSetTaskSecondary(void*, void*, int32) { ++g_setTaskSecondary; }
__attribute__((weak)) void* StubFindTaskByType(const void*, int32, int32) asm("_ZNK12CTaskManager14FindTaskByTypeEii");
void* StubFindTaskByType(const void*, int32, int32) { return g_findTask; }
__attribute__((weak)) void* StubFindActiveTaskByType(const void*, int32) asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* StubFindActiveTaskByType(const void*, int32) { return g_activeTask; }
__attribute__((weak)) void* StubGetActiveTask(const void*) asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* StubGetActiveTask(const void*) { return g_activeTask; }
__attribute__((weak)) void* StubGetPadFromPlayer(void*) asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void* StubGetPadFromPlayer(void*) { return g_pad; }
__attribute__((weak)) void* StubGetTaskFighting(const void*) asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
void* StubGetTaskFighting(const void*) { return g_fight; }
__attribute__((weak)) void* StubGetTaskUseGun(const void*) asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void* StubGetTaskUseGun(const void*) { return g_useGun; }
__attribute__((weak)) void* StubGetTaskHold(const void*, bool) asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
void* StubGetTaskHold(const void*, bool) { return g_hold; }
__attribute__((weak)) void* StubGetTaskThrow(const void*) asm("_ZNK16CPedIntelligence12GetTaskThrowEv");
void* StubGetTaskThrow(const void*) { return g_throwTask; }
__attribute__((weak)) void* StubGetTaskDuck(const void*, bool) asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* StubGetTaskDuck(const void*, bool) { return g_duckTask; }
__attribute__((weak)) bool StubTestForStealthKill(void*, void*, bool) asm("_ZN16CPedIntelligence18TestForStealthKillEP4CPedb");
bool StubTestForStealthKill(void*, void*, bool) { return g_stealth; }
__attribute__((weak)) void StubSetTaskDuckSecondary(void*, uint16) asm("_ZN16CPedIntelligence20SetTaskDuckSecondaryEt");
void StubSetTaskDuckSecondary(void*, uint16) { ++g_duckSecondary; }
__attribute__((weak)) void StubClearTaskDuckSecondary(void*) asm("_ZN16CPedIntelligence22ClearTaskDuckSecondaryEv");
void StubClearTaskDuckSecondary(void*) { ++g_clearDuck; }
__attribute__((weak)) void StubSetMoveState(void*, int32 state) asm("_ZN4CPed12SetMoveStateE10eMoveState");
void StubSetMoveState(void*, int32 state) { g_moveState=state; ++g_setMoveState; }
__attribute__((weak)) void StubSetPedState(void*, int32 state) asm("_ZN4CPed11SetPedStateE9ePedState");
void StubSetPedState(void*, int32 state) { g_pedState=state; }
__attribute__((weak)) int32 StubGetWeaponSkill(void*) asm("_ZN4CPed14GetWeaponSkillEv");
int32 StubGetWeaponSkill(void*) { return 1; }
__attribute__((weak)) void StubSetWeaponLockOnTarget(void*, void* ent) asm("_ZN4CPed21SetWeaponLockOnTargetEP7CEntity");
void StubSetWeaponLockOnTarget(void*, void* ent) { g_lockOnSet=ent; }
__attribute__((weak)) void StubSay(void*, uint16, uint32, float, uint8, uint8, uint8) asm("_ZN4CPed3SayEtjfhhh");
void StubSay(void*, uint16, uint32, float, uint8, uint8, uint8) { ++g_say; }
__attribute__((weak)) void* StubGetWeaponInfo(int32, int8) asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32, int8) { return g_weaponInfo.b; }
bool StubWeaponIsTypeMelee(const void*) asm("_ZNK7CWeapon11IsTypeMeleeEv");
bool StubWeaponIsTypeMelee(const void*) { return g_isMelee; }
bool StubWeaponFire(void*, void*, const float*, const float*, void*, void*, void*) asm("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_");
bool StubWeaponFire(void*, void*, const float*, const float*, void*, void*, void*) { ++g_fire; return true; }
__attribute__((weak)) void StubClearPlayerWeaponMode(void*) asm("_ZN7CCamera21ClearPlayerWeaponModeEv");
void StubClearPlayerWeaponMode(void*) { ++g_clearWeaponMode; }
__attribute__((weak)) bool StubUsing1stPerson(void*) asm("_ZN7CCamera24Using1stPersonWeaponModeEv");
bool StubUsing1stPerson(void*) { return g_1stPerson; }
__attribute__((weak)) bool StubIsTargetingActive(void*) asm("_ZN7CCamera17IsTargetingActiveEv");
bool StubIsTargetingActive(void*) { return g_targetingActive; }
__attribute__((weak)) bool StubIsTargetingActivePed(void*, void*) asm("_ZN7CCamera17IsTargetingActiveEP10CPlayerPed");
bool StubIsTargetingActivePed(void*, void*) { return g_targetingActive; }
__attribute__((weak)) void StubSetNewPlayerWeaponMode(void*, int16 mode, int16, int16) asm("_ZN7CCamera22SetNewPlayerWeaponModeEsss");
void StubSetNewPlayerWeaponMode(void*, int16 mode, int16, int16) { g_weaponMode=mode; }
__attribute__((weak)) void StubUpdateAimingCoors(void*, const float*) asm("_ZN7CCamera17UpdateAimingCoorsERK7CVector");
void StubUpdateAimingCoors(void*, const float*) { ++g_updateAiming; }
void StubClearCrossHair(int32) asm("_ZN14CWeaponEffects14ClearCrossHairEi");
void StubClearCrossHair(int32) { ++g_clearCrossHair; }
int32 StubGetInputType() asm("_ZN4CHID12GetInputTypeEv");
int32 StubGetInputType() { return g_inputType; }
bool StubHIDIsPressed(int32, float*) asm("_ZN4CHID9IsPressedE10HIDMappingPf");
bool StubHIDIsPressed(int32, float*) { return g_hid; }
bool StubIsLockOnMode() asm("_ZN14MobileSettings12IsLockOnModeEv");
bool StubIsLockOnMode() { return g_lockOnMode; }
__attribute__((weak)) bool StubIsCoop() asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
bool StubIsCoop() { return g_coop; }
__attribute__((weak)) bool StubUse2PlayerControls(void*) asm("_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed");
bool StubUse2PlayerControls(void*) { return g_2player; }
__attribute__((weak)) bool StubAllowedDirection(void*, float, float, float, float) asm("_ZN10CGameLogic34IsPlayerAllowedToGoInThisDirectionEP10CPlayerPed7CVectorf");
bool StubAllowedDirection(void*, float, float, float, float) { return g_allowed; }
__attribute__((weak)) float StubGetRadianAngle(float x1, float y1, float x2, float y2) asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float StubGetRadianAngle(float x1, float y1, float x2, float y2) { return std::atan2(-(x2-x1), y2-y1); }
__attribute__((weak)) float StubLimitRadianAngle(float a) asm("_ZN8CGeneral16LimitRadianAngleEf");
float StubLimitRadianAngle(float a) { while(a>3.14159265f)a-=6.2831853f; while(a<-3.14159265f)a+=6.2831853f; return a; }
bool StubCantSprintOn(void*, uint32) asm("_ZN14SurfaceInfos_c12CantSprintOnEj");
bool StubCantSprintOn(void*, uint32) { return g_cantSprint; }
__attribute__((weak)) float StubGetStatValue(uint16) asm("_ZN6CStats12GetStatValueEt");
float StubGetStatValue(uint16) { return g_stat; }
__attribute__((weak)) void StubRequestModel(int32 model, int32) asm("_ZN10CStreaming12RequestModelEii");
void StubRequestModel(int32 model, int32) { g_requestModel=model; }
__attribute__((weak)) void StubSetModelIsDeletable(int32 model) asm("_ZN10CStreaming19SetModelIsDeletableEi");
void StubSetModelIsDeletable(int32 model) { g_deletable=model; }
__attribute__((weak)) void* StubGetFirstAssociation(void*) asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump");
void* StubGetFirstAssociation(void*) { return g_firstAssoc; }
__attribute__((weak)) void* StubGetNextAssociation(void*) asm("_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation");
void* StubGetNextAssociation(void*) { return nullptr; }
__attribute__((weak)) void* StubGetAssociation(void*, uint32 anim) asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* StubGetAssociation(void*, uint32 anim) { g_assocIds.push_back((int)anim); return g_assoc; }
__attribute__((weak)) bool StubKickingWhenDown() asm("_ZN13CLocalisation15KickingWhenDownEv");
bool StubKickingWhenDown() { return g_kicking; }
void StubCheckHandsUp(void*, void*) asm("_Z26CheckForTargetToPutHandsUpP10CPlayerPedP4CPed");
void StubCheckHandsUp(void*, void*) { ++g_handsUp; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_dataFence; }
__attribute__((weak)) void StubSaveData(void* data, int32 size) asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSaveData(void* data, int32 size) { g_saved.insert(g_saved.end(),(char*)data,(char*)data+size); }
void StubClassSerializeError(int32 a, int32 b) asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 a, int32 b) { g_serializeError[0]=a; g_serializeError[1]=b; }
__attribute__((weak)) int32 StubPadWalkLeftRight(void*) asm("_ZN4CPad19GetPedWalkLeftRightEv");
int32 StubPadWalkLeftRight(void*) { return g_walkLR; }
__attribute__((weak)) int32 StubPadWalkUpDown(void*) asm("_ZN4CPad16GetPedWalkUpDownEv");
int32 StubPadWalkUpDown(void*) { return g_walkUD; }
__attribute__((weak)) bool StubPadGetTarget(void*, bool) asm("_ZN4CPad9GetTargetEb");
bool StubPadGetTarget(void*, bool) { return g_padTarget; }
__attribute__((weak)) bool StubPadGetSprint(void*, int32) asm("_ZN4CPad9GetSprintEi");
bool StubPadGetSprint(void*, int32) { return g_sprint; }
__attribute__((weak)) bool StubPadGetBlock(void*) asm("_ZN4CPad8GetBlockEv");
bool StubPadGetBlock(void*) { return g_block; }
__attribute__((weak)) bool StubPadGetDuck(void*) asm("_ZN4CPad7GetDuckEv");
bool StubPadGetDuck(void*) { return g_duckButton; }
__attribute__((weak)) bool StubPadGetWeapon(void*, void*, bool) asm("_ZN4CPad9GetWeaponEP4CPedb");
bool StubPadGetWeapon(void*, void*, bool) { return g_getWeapon; }
__attribute__((weak)) bool StubPadWeaponJustDown(void*, void*, bool, bool) asm("_ZN4CPad14WeaponJustDownEP4CPedbb");
bool StubPadWeaponJustDown(void*, void*, bool, bool) { return g_weaponJust; }
__attribute__((weak)) bool StubPadMeleeAttackJustDown(void*) asm("_ZN4CPad19MeleeAttackJustDownEv");
bool StubPadMeleeAttackJustDown(void*) { return g_meleeJust; }
__attribute__((weak)) bool StubPadGetMeleeAttack(void*) asm("_ZN4CPad14GetMeleeAttackEv");
bool StubPadGetMeleeAttack(void*) { return g_meleeAttack; }
__attribute__((weak)) bool StubPadDuckJustDown(void*, void*) asm("_ZN4CPad12DuckJustDownEP4CPed");
bool StubPadDuckJustDown(void*, void*) { return g_duckJust; }
__attribute__((weak)) bool StubPadJumpJustDown(void*) asm("_ZN4CPad12JumpJustDownEv");
bool StubPadJumpJustDown(void*) { return g_jumpJust; }
__attribute__((weak)) bool StubPadExitVehicleJustDown(void*, bool, void*, bool, const float*) asm("_ZN4CPad19ExitVehicleJustDownEbP8CVehiclebRK7CVector");
bool StubPadExitVehicleJustDown(void*, bool, void*, bool, const float*) { return g_exitVehicle; }
__attribute__((weak)) bool StubPadGetEnterTargeting(void*) asm("_ZN4CPad17GetEnterTargetingEv");
bool StubPadGetEnterTargeting(void*) { return g_enterTargeting; }
__attribute__((weak)) bool StubPadWeaponUsesTargeting(void*) asm("_ZN4CPad25WeaponUsesTargetingButtonEv");
bool StubPadWeaponUsesTargeting(void*) { return g_weaponUsesTargeting; }
__attribute__((weak)) float StubPadAimWeaponLeftRight(void*, void*, bool*) asm("_ZN4CPad18AimWeaponLeftRightEP4CPedPb");
float StubPadAimWeaponLeftRight(void*, void*, bool*) { return g_aimLR; }
__attribute__((weak)) bool StubPadShiftLeft(void*) asm("_ZN4CPad23ShiftTargetLeftJustDownEv");
bool StubPadShiftLeft(void*) { return g_shiftLeft; }
__attribute__((weak)) bool StubPadShiftRight(void*) asm("_ZN4CPad24ShiftTargetRightJustDownEv");
bool StubPadShiftRight(void*) { return g_shiftRight; }
__attribute__((weak)) void StubClearWeaponTarget(void*) asm("_ZN10CPlayerPed17ClearWeaponTargetEv");
void StubClearWeaponTarget(void*) { ++g_clearWeaponTarget; }
__attribute__((weak)) void StubClear3rdPersonMouseTarget(void*) asm("_ZN10CPlayerPed25Clear3rdPersonMouseTargetEv");
void StubClear3rdPersonMouseTarget(void*) { ++g_clear3rd; }
__attribute__((weak)) void StubCompute3rdPersonMouseTarget(void*, bool) asm("_ZN10CPlayerPed27Compute3rdPersonMouseTargetEb");
void StubCompute3rdPersonMouseTarget(void*, bool) { ++g_compute3rd; }
__attribute__((weak)) float StubControlButtonSprint(void*, int32) asm("_ZN10CPlayerPed19ControlButtonSprintE11eSprintType");
float StubControlButtonSprint(void*, int32) { return g_sprintButton; }
__attribute__((weak)) bool StubDoesTargetHaveToBeBroken(void*, void*, void*) asm("_ZN10CPlayerPed24DoesTargetHaveToBeBrokenEP7CEntityP7CWeapon");
bool StubDoesTargetHaveToBeBroken(void*, void*, void*) { return g_breakTarget; }
__attribute__((weak)) void StubFindNextWeaponLockOnTarget(void*, void*, bool) asm("_ZN10CPlayerPed26FindNextWeaponLockOnTargetEP7CEntityb");
void StubFindNextWeaponLockOnTarget(void*, void*, bool) { ++g_nextLockOn; }
__attribute__((weak)) void StubFindWeaponLockOnTarget(void*) asm("_ZN10CPlayerPed22FindWeaponLockOnTargetEv");
void StubFindWeaponLockOnTarget(void*) { ++g_findLockOn; }
__attribute__((weak)) void StubHandleMeleeTargeting(void*) asm("_ZN10CPlayerPed20HandleMeleeTargetingEv");
void StubHandleMeleeTargeting(void*) { ++g_meleeTargeting; }
__attribute__((weak)) bool StubPedCanBeTargettedVehicleWise(void*) asm("_ZN10CPlayerPed28PedCanBeTargettedVehicleWiseEP4CPed");
bool StubPedCanBeTargettedVehicleWise(void*) { return g_vehicleWise; }
__attribute__((weak)) void StubPlayerHasJustAttacked(void*) asm("_ZN10CPlayerPed28PlayerHasJustAttackedSomeoneEv");
void StubPlayerHasJustAttacked(void*) { ++g_justAttacked; }
__attribute__((weak)) void StubSetRealMoveAnim(void*) asm("_ZN10CPlayerPed15SetRealMoveAnimEv");
void StubSetRealMoveAnim(void*) { ++g_realMoveAnim; }
__attribute__((weak)) void StubFightCtor(void*, void*, int32, uint32) asm("_ZN16CTaskSimpleFightC2EP7CEntityij");
void StubFightCtor(void*, void*, int32, uint32) { ++g_fightCtor; }
__attribute__((weak)) bool StubControlFight(void*, void*, int8 command) asm("_ZN16CTaskSimpleFight12ControlFightEP7CEntitya");
bool StubControlFight(void*, void*, int8 command) { g_fightCommand=command; ++g_controlFight; return true; }
__attribute__((weak)) void StubUseGunCtor(void*, void*, float, float, float, int8 command, int16, uint8) asm("_ZN17CTaskSimpleUseGunC2EP7CEntity7CVectorash");
void StubUseGunCtor(void*, void*, float, float, float, int8 command, int16, uint8) { g_useGunCommand=command; ++g_useGunCtor; }
__attribute__((weak)) void StubControlGun(void*, void*, void*, int8 command) asm("_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya");
void StubControlGun(void*, void*, void*, int8 command) { g_gunCommand=command; ++g_controlGun; }
__attribute__((weak)) void StubControlGunMove(void*, float* move) asm("_ZN17CTaskSimpleUseGun14ControlGunMoveEP9CVector2D");
void StubControlGunMove(void*, float* move) { g_gunMove[0]=move[0]; g_gunMove[1]=move[1]; ++g_controlGunMove; }
__attribute__((weak)) void StubPlayerPassiveControlGun(void*) asm("_ZN17CTaskSimpleUseGun23PlayerPassiveControlGunEv");
void StubPlayerPassiveControlGun(void*) { ++g_passiveGun; }
__attribute__((weak)) void StubAbortIK(void*, void*) asm("_ZN17CTaskSimpleUseGun7AbortIKEP4CPed");
void StubAbortIK(void*, void*) { ++g_abortIK; }
__attribute__((weak)) bool StubRequirePistolWhip(void*, void*) asm("_ZN17CTaskSimpleUseGun17RequirePistolWhipEP4CPedP7CEntity");
bool StubRequirePistolWhip(void*, void*) { return g_pistolWhip; }
__attribute__((weak)) bool StubCanPedDuck(void*) asm("_ZN15CTaskSimpleDuck10CanPedDuckEP4CPed");
bool StubCanPedDuck(void*) { return g_canDuck; }
__attribute__((weak)) void StubControlDuckMove(void*, float x, float y) asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
void StubControlDuckMove(void*, float x, float y) { g_duckMove[0]=x; g_duckMove[1]=y; ++g_controlDuckMove; }
__attribute__((weak)) void* StubTestForClimb(void*, float* edge, float* heading, uint8* surface, bool) asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb");
void* StubTestForClimb(void*, float* edge, float* heading, uint8* surface, bool) { edge[0]=1; edge[1]=2; edge[2]=3; *heading=0.0f; *surface=7; ++g_testClimb; return g_climbEnt; }
void StubJumpCtor(void*, int32) asm("_ZN16CTaskComplexJumpC2Ei");
void StubJumpCtor(void*, int32) { ++g_jumpCtor; }
void StubGogglesCtor(void*) asm("_ZN22CTaskComplexUseGogglesC2Ev");
void StubGogglesCtor(void*) { ++g_gogglesCtor; }
void StubStealthKillCtor(void*, bool, void*, int32) asm("_ZN22CTaskSimpleStealthKillC2EbP4CPed12AssocGroupId");
void StubStealthKillCtor(void*, bool, void*, int32) { ++g_stealthCtor; }
void StubThrowCtor(void*, void*, float, float, float) asm("_ZN26CTaskSimpleThrowProjectileC2EP7CEntity7CVector");
void StubThrowCtor(void*, void*, float, float, float) { ++g_throwCtor; }
void StubControlThrow(void*, bool flag, void*, float*) asm("_ZN26CTaskSimpleThrowProjectile12ControlThrowEbP7CEntityP7CVector");
void StubControlThrow(void*, bool flag, void*, float*) { g_throwFlag=flag; ++g_controlThrow; }
void StubDamageCalcCtor(void*, const void*, float, int32, int32, bool) asm("_ZN28CPedDamageResponseCalculatorC2EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void StubDamageCalcCtor(void*, const void*, float, int32, int32, bool) { ++g_damageCalc; }
void StubDamageCalcDtor(void*) asm("_ZN28CPedDamageResponseCalculatorD2Ev");
void StubDamageCalcDtor(void*) {  }
void StubComputeDamageResponse(void*, void*, void*, bool) asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void StubComputeDamageResponse(void*, void*, void*, bool) { ++g_computeDamage; }
void StubEventDamageCtor(void*, void*, uint32, int32, int32, uint8, bool, bool) asm("_ZN12CEventDamageC2EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
void StubEventDamageCtor(void*, void*, uint32, int32, int32, uint8, bool, bool) { ++g_eventDamage; }
void StubEventDamageDtor(void*) asm("_ZN12CEventDamageD2Ev");
void StubEventDamageDtor(void*) {  }
bool StubEventDamageAffectsPed(const void*, void*) asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
bool StubEventDamageAffectsPed(const void*, void*) { return g_affects; }
void StubEventGroupAdd(void*, void*, bool) asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventGroupAdd(void*, void*, bool) { ++g_eventGroupAdd; }
void StubReportCrime(int32, void*, void*) asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void StubReportCrime(int32, void*, void*) { ++g_crime; }
void StubAddAudioEvent(void*, int32) asm("_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi");
void StubAddAudioEvent(void*, int32) { ++g_audioEvent; }
__attribute__((weak)) bool StubIKIsLooking(void*, void*) asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
bool StubIKIsLooking(void*, void*) { return g_ikLooking; }
__attribute__((weak)) void* StubIKGetLookAtEntity(void*, void*) asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
void* StubIKGetLookAtEntity(void*, void*) { return g_ikEntity; }
__attribute__((weak)) void StubIKAbortLookAt(void*, void*, int32) asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void StubIKAbortLookAt(void*, void*, int32) { ++g_abortLookAt; }
__attribute__((weak)) void StubIKLookAt(void*, const char*, void*, void*, int32, int32, void*, uint8, float, int32, int32, uint8) asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void StubIKLookAt(void*, const char*, void*, void*, int32, int32, void*, uint8, float, int32, int32, uint8) { ++g_lookAt; }
} // extern "C"

int main() {
    Raw ped;
    // Ctor / statics / Clone / Serialize.
    {
        MakePed(ped);
        frameCounter = 1234;
        alignas(8) char storage[sizeof(CTaskSimplePlayerOnFoot)];
        std::memset(storage, 0xAB, sizeof(storage));
        auto* task = ::new (storage) CTaskSimplePlayerOnFoot();
        assert(task->m_nPlayerIdlesAnimBlock == 3);
        assert(task->m_nLastFrameProcessed == 1234);
        assert(task->m_nFightIdleMoveCount == 0);
        assert(task->m_fControlSprint == 0.0f);
        assert(task->m_lastLookAtEntity == nullptr);
        // Ctor leaves 0x10..0x2F untouched (quirk).
        assert(static_cast<uint8>(storage[0x10]) == 0xAB);
        assert(static_cast<uint8>(storage[0x28]) == 0xAB);
        assert(task->GetTaskType() == 0);
        assert(Near(CTaskSimplePlayerOnFoot::
                        FIGHTER_HEADING_CHANGE_RATE,
                    -0.05f));
        assert(Near(CTaskSimplePlayerOnFoot::SPRINT_MAX, 11.0f));
        assert(Near(CTaskSimplePlayerOnFoot::SPRINT_HOLDSUB,
                    0.7f));
        CTask* clone = task->Clone();
        assert(clone != task);
        assert(reinterpret_cast<CTaskSimplePlayerOnFoot*>(clone)
                   ->m_nLastFrameProcessed == 1234);
        delete clone;
        task->Serialize();
        assert(g_saved.size() == 4);
        assert(Get<int32>(g_saved.data(), 0) == 0);
        assert(g_serializeError[0] == -1);
        task->~CTaskSimplePlayerOnFoot();
    }
    CTaskSimplePlayerOnFoot task;
    auto* player = reinterpret_cast<CPlayerPed*>(ped.b);
    auto* pedPtr = reinterpret_cast<CPed*>(ped.b);

    // MakeAbortable.
    {
        MakePed(ped);
        assert(!task.MakeAbortable(pedPtr, 0, nullptr));
        assert(task.MakeAbortable(pedPtr, 2, nullptr));
        assert(g_blend == 1 && g_blendAnim == 3);
        assert(Get<int32>(g_playerData.b, 0x20) == 0);
        MakePed(ped);
        assert(task.MakeAbortable(pedPtr, 1, nullptr));
        // Lock-on + event type 9 clears the target.
        MakePed(ped);
        Put<void*>(ped.b, 0x8E0, g_targetRaw.b);
        Raw event;
        void* vtable[8] = {};
        auto type9 = +[](const void*) { return 9; };
        auto prio = +[](const void*) { return 100; };
        vtable[2] = reinterpret_cast<void*>(type9);
        vtable[3] = reinterpret_cast<void*>(prio);
        Put<void*>(event.b, 0, vtable);
        Put<int32>(event.b, 0x24, 50);
        assert(task.MakeAbortable(
            pedPtr, 1, reinterpret_cast<const CEvent*>(event.b)));
        assert(g_clearWeaponMode == 1);
        assert(g_lockOnSet == nullptr);
    }

    // ProcessPed dispatch.
    {
        MakePed(ped);
        g_pad = nullptr;
        frameCounter = 55;
        assert(!task.ProcessPed(pedPtr));
        assert(task.m_nLastFrameProcessed == 55);
        // Ducked path (ped flags byte 0x587 bit2).
        MakePed(ped);
        Put<uint8>(ped.b, 0x587, 4);
        g_duckTask = g_duckRaw.b;
        std::memset(g_duckRaw.b, 0, sizeof(g_duckRaw.b));
        assert(!task.ProcessPed(pedPtr));
        assert(g_controlDuckMove == 1);
        // Fighter path (fight task, no duck, state <= 3).
        MakePed(ped);
        Put<int32>(ped.b, 0x730, 9);
        g_fight = g_fightRaw.b;
        std::memset(g_fightRaw.b, 0, sizeof(g_fightRaw.b));
        g_sprint = true;
        Put<void*>(ped.b, 0x8E0, g_targetRaw.b);
        drawCrossHair = 2; // isolate from ProcessPlayerWeapon
        assert(!task.ProcessPed(pedPtr));
        drawCrossHair = 0;
        assert(g_controlFight == 1 && g_fightCommand == 17);
        // Zelda path.
        MakePed(ped);
        std::memset(players, 0, sizeof(players));
        Put<void*>(players, 0, ped.b);
        Put<void*>(players, 0x1D8, ped.b); // idle returns early
        g_walkLR = 60;
        assert(!task.ProcessPed(pedPtr));
        assert(g_realMoveAnim == 1);
        assert(Get<int32>(ped.b, 0x698) & 8);
    }

    // PlayIdleAnimations.
    {
        MakePed(ped);
        std::memset(players, 0, sizeof(players));
        Put<void*>(players, 0, ped.b);
        Put<void*>(players, 0x1D8, ped.b);
        task.PlayIdleAnimations(player); // two-player: no-op
        assert(g_blend == 0 && g_requestModel == -1);
        // Short elapsed: model deletable, assoc blend delta.
        MakePed(ped);
        std::memset(players, 0, sizeof(players));
        std::memset(animBlocksBuf, 0, sizeof(animBlocksBuf));
        Put<uint8>(animBlocksBuf + 3 * 0x20, 0x10, 1);
        timeMs = 1000;
        Put<uint32>(g_padRaw.b, 0x134, 900);
        Raw assoc;
        Put<uint8>(assoc.b, 0x47, 2);
        g_firstAssoc = assoc.b;
        task.PlayIdleAnimations(player);
        assert(g_deletable == 3 + 0x63E7);
        assert(Near(Get<float>(assoc.b, 0x34), -0.5f));
        // Long elapsed: play an idle anim.
        MakePed(ped);
        std::memset(players, 0, sizeof(players));
        std::memset(animBlocksBuf, 0, sizeof(animBlocksBuf));
        Put<uint8>(animBlocksBuf + 3 * 0x20, 0x10, 1);
        Put<int32>(animBlocksBuf + 3 * 0x20, 0x14, 1000);
        Put<int32>(animBlocksBuf + 3 * 0x20, 0x18, 10);
        timeMs = 100000;
        Put<uint32>(g_padRaw.b, 0x134, 0);
        std::srand(42);
        task.PlayIdleAnimations(player);
        assert(g_requestModel == 3 + 0x63E7);
        assert(g_blend == 1 && g_blendGroup == 49);
        assert(g_blendAnim >= 261 && g_blendAnim <= 264);
        assert(Get<uint16>(g_animBuffer.b, 0x46) & 0x200);
    }

    // PlayerControlFighter: no-target idle counter + duck.
    {
        MakePed(ped);
        g_fight = g_fightRaw.b;
        std::memset(g_fightRaw.b, 0, sizeof(g_fightRaw.b));
        task.m_nFightIdleMoveCount = 0;
        timeStep = 1.0f;
        task.PlayerControlFighter(player);
        // Stick centred, weapon info type 0, no sprint/duck:
        // idle counter grows, then directional path with zero
        // fight movement returns without a command.
        assert(task.m_nFightIdleMoveCount == 20);
        assert(g_controlFight == 0);
        MakePed(ped);
        g_fight = g_fightRaw.b;
        g_sprint = true;
        g_walkUD = -128;
        g_duckJust = true;
        task.PlayerControlFighter(player);
        assert(g_duckSecondary == 1);
        assert(g_fightCommand == 18);
    }

    // PlayerControlZeldaWeapon.
    {
        MakePed(ped);
        g_useGun = g_useGunRaw.b;
        std::memset(g_useGunRaw.b, 0, sizeof(g_useGunRaw.b));
        std::memset(g_useGunTarget.b, 0, sizeof(g_useGunTarget.b));
        Put<void*>(g_useGunRaw.b, 0x48, g_useGunTarget.b);
        g_walkLR = 128;
        g_walkUD = 0;
        task.PlayerControlZeldaWeapon(player);
        assert(g_controlGunMove == 1);
        assert(Near(g_gunMove[0], 1.0f));
        assert(Near(g_gunMove[1], 0.0f));
    }

    // PlayerControlDucked.
    {
        MakePed(ped);
        g_duckTask = g_duckRaw.b;
        std::memset(g_duckRaw.b, 0, sizeof(g_duckRaw.b));
        g_walkUD = -64;
        task.PlayerControlDucked(player);
        assert(g_controlDuckMove == 1);
        assert(Near(g_duckMove[1], -0.5f));
        assert(Near(Get<float>(g_playerData.b, 0x20), 0.5f));
        // Clear duck with sprint: run anim, move state 6.
        MakePed(ped);
        g_duckTask = g_duckRaw.b;
        std::memset(g_duckRaw.b, 0, sizeof(g_duckRaw.b));
        g_duckJust = true;
        g_sprint = true;
        g_walkUD = -128;
        task.PlayerControlDucked(player);
        assert(g_clearDuck == 1);
        assert(g_blend == 1 && g_blendAnim == 1);
        assert(g_moveState == 6);
        assert(Near(Get<float>(g_playerData.b, 0x20), 1.5f));
    }

    // PlayerControlZelda: blend smoothing + sprint button.
    {
        MakePed(ped);
        std::memset(players, 0, sizeof(players));
        Put<void*>(players, 0, ped.b);
        Put<void*>(players, 0x1D8, ped.b);
        g_walkLR = 60;
        timeStep = 1.0f;
        task.PlayerControlZelda(player, false);
        assert(Near(Get<float>(g_playerData.b, 0x20), 0.07f));
        MakePed(ped);
        std::memset(players, 0, sizeof(players));
        Put<void*>(players, 0, ped.b);
        Put<void*>(players, 0x1D8, ped.b);
        Put<uint8>(g_playerData.b, 0xA0, 1);
        g_sprint = true;
        task.PlayerControlZelda(player, false);
        assert(g_moveState == 6);
        // Climb test fills the edge fields and jumps.
        MakePed(ped);
        std::memset(players, 0, sizeof(players));
        Put<void*>(players, 0, ped.b);
        Put<void*>(players, 0x1D8, ped.b);
        Put<uint8>(g_playerData.b, 0xA0, 1);
        g_sprint = true;
        currArea = 0;
        Put<int32>(mobileSettings, 0x588, 1);
        g_climbEnt = g_targetRaw.b;
        task.PlayerControlZelda(player, false);
        assert(g_testClimb == 1);
        assert(task.m_nEdgeSurfaceType == 7);
        assert(task.m_pClimbEnt ==
               reinterpret_cast<CEntity*>(g_targetRaw.b));
        assert(g_jumpCtor == 1 && g_setTask == 1);
        currArea = 0;
        Put<int32>(mobileSettings, 0x588, 0);
    }

    // ProcessPlayerWeapon.
    {
        MakePed(ped);
        drawCrossHair = 2;
        task.ProcessPlayerWeapon(player);
        assert(g_blend == 0 && g_controlFight == 0);
        drawCrossHair = 0;
        // Melee weapon, attack just down: create fight task.
        MakePed(ped);
        Put<int32>(g_weaponInfo.b, 0, 0);
        g_meleeJust = 1;
        task.ProcessPlayerWeapon(player);
        assert(g_fightCtor == 1);
        assert(g_setTaskSecondary == 1);
        assert(Get<uint8>(ped.b, 0x8DE) == 0x64);
        // Gun weapon held: control gun command 1 path.
        MakePed(ped);
        Put<int32>(ped.b, 0x730, 22);
        Put<int32>(g_weaponInfo.b, 0, 1);
        Put<uint8>(g_playerData.b, 0x2C, 0);
        g_getWeapon = true;
        g_pistolWhip = true;
        g_secondary = g_secondaryRaw.b;
        std::memset(g_secondaryRaw.b, 0,
                    sizeof(g_secondaryRaw.b));
        void* vtable[8] = {};
        auto typeGun = +[](const void*) { return 0x3F9; };
        vtable[5] = reinterpret_cast<void*>(typeGun);
        Put<void*>(g_secondaryRaw.b, 0, vtable);
        g_useGun = g_useGunRaw.b;
        task.ProcessPlayerWeapon(player);
        assert(g_controlGun >= 1);
        assert(g_gunCommand == 5);
        // Look-at: lock-on in front, weapon flag bit1.
        MakePed(ped);
        Put<int32>(g_weaponInfo.b, 0, 1);
        Put<int32>(g_weaponInfo.b, 0x18, 3);
        std::memset(g_targetRaw.b, 0, sizeof(g_targetRaw.b));
        Put<uint8>(g_targetRaw.b, 0x5A, 3);
        std::memset(g_targetMatrix.b, 0,
                    sizeof(g_targetMatrix.b));
        Put<float>(g_targetMatrix.b, 0x34, 5.0f);
        Put<void*>(g_targetRaw.b, 0x18, g_targetMatrix.b);
        Put<void*>(ped.b, 0x8E0, g_targetRaw.b);
        Put<uint8>(g_playerData.b, 0x2C, 0);
        task.m_lastLookAtEntity = nullptr;
        task.ProcessPlayerWeapon(player);
        assert(g_lookAt == 1);
        assert(task.m_lastLookAtEntity ==
               reinterpret_cast<CEntity*>(g_targetRaw.b));
        // Quirk: the bit comes from the lock-on pointer's low
        // bit, so an aligned target always clears it.
        assert(!(Get<uint16>(g_playerData.b, 0x48) & 4));
    }

    std::printf("test_task_simple_player_on_foot: OK\n");
    return 0;
}
