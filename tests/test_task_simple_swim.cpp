// Host tests for CTaskSimpleSwim
// (source/game/Task/TaskSimpleSwim.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), the
// rest are strong and live only here. No libc/libm/std::/
// global new/delete stubs; the base class typeinfo is
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleSwim.h"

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

// Recording state.
int g_register = 0, g_cleanup = 0;
int g_fxKill = 0, g_fxPlay = 0, g_fxPlayKill = 0, g_fxCopy = 0;
int g_fxCreate = 0, g_fxSetMatrix = 0, g_fxLocal = 0;
int g_addParticle = 0, g_splash = 0;
std::string g_fxName;
void* g_fxResult = nullptr;
Raw g_fxRaw, g_rwMatrix;
int g_rwCreate = 0, g_rwUpdate = 0, g_rwDestroy = 0;
bool g_isPlayer = true;
int g_moveState = -1, g_restoreHeading = 0, g_say = 0;
float g_breathMult = -1.0f;
bool g_breathUnder = false;
int g_breathCalls = 0, g_sprintEnergyCalls = 0;
float g_sprintEnergyAmount = -1.0f;
float g_sprintResult = 0.0f, g_sprintButton = 0.0f;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
float g_blendDelta = 0.0f;
std::map<int, Raw> g_assocs;
std::map<int, Raw> g_assocAnims;
bool g_assocMissing = false;
int g_setBlendDeltas = 0, g_animStart = 0;
int g_addBlockRef = 0, g_removeBlockRef = 0, g_requestModel = 0;
int g_requestModelId = -1;
Raw g_animBlock;
bool g_waterResult = false;
float g_waterLevel = 0.0f;
std::vector<int> g_audioEvents;
void* g_climbResult = nullptr;
int g_testClimb = 0;
void* g_pedsGroup = nullptr;
void* g_leader = nullptr;
void* g_taskSwim = nullptr;
int g_walkLR = 0, g_walkUD = 0;
bool g_jumpDown = false, g_diveDown = false;
bool g_twoPlayer = false, g_allowed = true;
int g_inputType = 1, g_lookDirection = 0;
float g_fatMuscle = 100.0f;
int g_statsSwim = 0;
bool g_statsUnder = false, g_statsCrawl = false;
struct Force { float x, y, z; };
std::vector<Force> g_forces;
int g_damageCalc = 0, g_eventDamage = 0, g_computeDamage = 0;
int g_eventGroupAdd = 0;
bool g_affectsPed = true;
Raw g_hierarchy, g_matrixArray;
int g_rotateTorso = 0, g_matrixCtor = 0, g_matrixDtor = 0;
int g_matrixMultiply = 0, g_updateRwFrame = 0;
float g_rotateY = 0.0f, g_rotateX = 0.0f;
float g_torsoOrient[2] = {0.0f, 0.0f};
int g_poolRef = 42;
void* g_poolPed = nullptr;
int g_serializeError[2] = {-1, -1};
std::vector<char> g_saved, g_load;
std::size_t g_loadPos = 0;
Raw g_ped, g_matrix, g_clump, g_playerData, g_intelligence;
Raw g_targetPed, g_targetMatrix, g_climbEnt, g_group;
Raw g_leaderTask;

void* AssocFor(int anim) {
    Raw& assoc = g_assocs[anim];
    Raw& animData = g_assocAnims[anim];
    Put<void*>(assoc.b, 0x28, animData.b);
    return assoc.b;
}
void Reset() {
    g_register = g_cleanup = 0;
    g_fxKill = g_fxPlay = g_fxPlayKill = g_fxCopy = 0;
    g_fxCreate = g_fxSetMatrix = g_fxLocal = 0;
    g_addParticle = g_splash = 0;
    g_fxName.clear();
    g_fxResult = g_fxRaw.b;
    g_rwCreate = g_rwUpdate = g_rwDestroy = 0;
    g_isPlayer = true;
    g_moveState = -1;
    g_restoreHeading = g_say = 0;
    g_breathMult = -1.0f;
    g_breathCalls = g_sprintEnergyCalls = 0;
    g_sprintResult = g_sprintButton = 0.0f;
    g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_assocs.clear();
    g_assocAnims.clear();
    g_assocMissing = false;
    g_setBlendDeltas = g_animStart = 0;
    g_addBlockRef = g_removeBlockRef = g_requestModel = 0;
    std::memset(g_animBlock.b, 0, sizeof(g_animBlock.b));
    Put<uint8>(g_animBlock.b, 0x10, 1);
    g_waterResult = false;
    g_waterLevel = 0.0f;
    g_audioEvents.clear();
    g_climbResult = nullptr;
    g_testClimb = 0;
    g_pedsGroup = nullptr;
    g_leader = nullptr;
    g_taskSwim = nullptr;
    g_walkLR = g_walkUD = 0;
    g_jumpDown = g_diveDown = false;
    g_twoPlayer = false;
    g_allowed = true;
    g_inputType = 1;
    g_lookDirection = 0;
    g_fatMuscle = 100.0f;
    g_statsSwim = 0;
    g_forces.clear();
    g_damageCalc = g_eventDamage = g_computeDamage = 0;
    g_eventGroupAdd = 0;
    g_affectsPed = true;
    std::memset(g_matrixArray.b, 0, sizeof(g_matrixArray.b));
    g_rotateTorso = g_matrixCtor = g_matrixDtor = 0;
    g_matrixMultiply = g_updateRwFrame = 0;
    g_saved.clear();
    g_loadPos = 0;
}
void MakePed() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<float>(g_matrix.b, 0x00, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x28, 1.0f);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<float>(g_ped.b, 0xB0, 70.0f); // mass
    std::memset(g_playerData.b, 0, sizeof(g_playerData.b));
    Put<void*>(g_ped.b, 0x540, g_playerData.b);
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<int32>(g_ped.b, 0x630, 7); // motion anim group
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPlayerPed* PlayerPed() {
    return reinterpret_cast<CPlayerPed*>(g_ped.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
uint32 timerFrameCounter asm("_ZN6CTimer14m_FrameCounterE") = 0;
char theCamera[0x2000] asm("TheCamera");
char mobileSettings[0x400] asm("_ZN14MobileSettings8settingsE");
char gFx[0x100] asm("g_fx");
void* gFxMan asm("g_fxMan") = nullptr;
char animAssocGroups[128 * 0x20]
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
char animBlocks[0x10000] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (base class / not reversed yet) ---------------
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
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_register;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanup;
}
__attribute__((weak)) void StubFxKill(void*)
    asm("_ZN10FxSystem_c4KillEv");
__attribute__((weak)) void StubFxKill(void*) { ++g_fxKill; }
__attribute__((weak)) void StubFxPlay(void*)
    asm("_ZN10FxSystem_c4PlayEv");
__attribute__((weak)) void StubFxPlay(void*) { ++g_fxPlay; }
__attribute__((weak)) void StubFxPlayKill(void*)
    asm("_ZN10FxSystem_c11PlayAndKillEv");
__attribute__((weak)) void StubFxPlayKill(void*) {
    ++g_fxPlayKill;
}
__attribute__((weak)) void StubFxCopy(void*)
    asm("_ZN10FxSystem_c16CopyParentMatrixEv");
__attribute__((weak)) void StubFxCopy(void*) { ++g_fxCopy; }
__attribute__((weak)) void StubFxSetMatrix(void*, void*)
    asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag");
__attribute__((weak)) void StubFxSetMatrix(void*, void*) {
    ++g_fxSetMatrix;
}
__attribute__((weak)) void StubFxLocal(void*, uint8)
    asm("_ZN10FxSystem_c17SetLocalParticlesEh");
__attribute__((weak)) void StubFxLocal(void*, uint8) {
    ++g_fxLocal;
}
__attribute__((weak)) void StubAddParticle(void*, void*, void*,
                                           float, void*, float,
                                           float, float, uint8)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
__attribute__((weak)) void StubAddParticle(void*, void*, void*,
                                           float, void*, float,
                                           float, float, uint8) {
    ++g_addParticle;
}
__attribute__((weak)) void* StubCreateFx(void*, const char* name,
                                         void*, void*, uint8)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
__attribute__((weak)) void* StubCreateFx(void*, const char* name,
                                         void*, void*, uint8) {
    ++g_fxCreate;
    g_fxName = name;
    return g_fxResult;
}
__attribute__((weak)) void StubFxPrtMult(void*, float, float, float,
                                         float, float, float, float)
    asm("_ZN11FxPrtMult_cC1Efffffff");
__attribute__((weak)) void StubFxPrtMult(void*, float, float, float,
                                         float, float, float,
                                         float) {}
__attribute__((weak)) void StubSplash(void*, CVector&)
    asm("_ZN4Fx_c18TriggerWaterSplashER7CVector");
__attribute__((weak)) void StubSplash(void*, CVector&) {
    ++g_splash;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    g_moveState = state;
}
__attribute__((weak)) void StubRestoreHeading(void*)
    asm("_ZN4CPed18RestoreHeadingRateEv");
__attribute__((weak)) void StubRestoreHeading(void*) {
    ++g_restoreHeading;
}
__attribute__((weak)) void StubSay(void*, uint16, uint32, float,
                                   uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16, uint32, float,
                                   uint8, uint8, uint8) {
    ++g_say;
}
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void* ped) { return ped; }
__attribute__((weak)) float StubSprintResults(void*, int32)
    asm("_ZN10CPlayerPed22GetButtonSprintResultsE11eSprintType");
__attribute__((weak)) float StubSprintResults(void*, int32) {
    return g_sprintResult;
}
__attribute__((weak)) float StubControlSprint(void*, int32)
    asm("_ZN10CPlayerPed19ControlButtonSprintE11eSprintType");
__attribute__((weak)) float StubControlSprint(void*, int32) {
    return g_sprintButton;
}
__attribute__((weak)) void StubBreath(void*, bool under, float mult)
    asm("_ZN10CPlayerPed18HandlePlayerBreathEbf");
__attribute__((weak)) void StubBreath(void*, bool under,
                                      float mult) {
    ++g_breathCalls;
    g_breathUnder = under;
    g_breathMult = mult;
}
__attribute__((weak)) void StubSprintEnergy(void*, bool, float amount)
    asm("_ZN10CPlayerPed18HandleSprintEnergyEbf");
__attribute__((weak)) void StubSprintEnergy(void*, bool,
                                            float amount) {
    ++g_sprintEnergyCalls;
    g_sprintEnergyAmount = amount;
}
__attribute__((weak)) void* StubBlend(void*, int32 group, int32 anim,
                                       float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int32 group, int32 anim,
                                       float delta) {
    ++g_blendCalls;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    return AssocFor(anim);
}
__attribute__((weak)) void* StubGetAssoc(void*, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void*, uint32 anim) {
    if (g_assocMissing)
        return nullptr;
    auto it = g_assocs.find(static_cast<int>(anim));
    return it == g_assocs.end() ? nullptr : AssocFor(anim);
}
__attribute__((weak)) void StubSetBlendDeltas(void*, uint32, float)
    asm("_Z30RpAnimBlendClumpSetBlendDeltasP7RpClumpjf");
__attribute__((weak)) void StubSetBlendDeltas(void*, uint32, float) {
    ++g_setBlendDeltas;
}
__attribute__((weak)) void StubAnimStart(void*, float)
    asm("_ZN21CAnimBlendAssociation5StartEf");
__attribute__((weak)) void StubAnimStart(void*, float) {
    ++g_animStart;
}
__attribute__((weak)) const char* StubBlockName(int32)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
__attribute__((weak)) const char* StubBlockName(int32) {
    return "swim";
}
__attribute__((weak)) void* StubGetBlock(const char*)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubGetBlock(const char*) {
    return g_animBlock.b;
}
__attribute__((weak)) void StubAddBlockRef(int32)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddBlockRef(int32) {
    ++g_addBlockRef;
}
__attribute__((weak)) void StubRemoveBlockRef(int32)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveBlockRef(int32) {
    ++g_removeBlockRef;
}
__attribute__((weak)) void StubRequestModel(int32 model, int32)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model, int32) {
    ++g_requestModel;
    g_requestModelId = model;
}
__attribute__((weak)) bool StubWaterLevel(float, float, float,
                                           float* level, bool,
                                           CVector*)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
__attribute__((weak)) bool StubWaterLevel(float, float, float,
                                           float* level, bool,
                                           CVector*) {
    *level = g_waterLevel;
    return g_waterResult;
}
__attribute__((weak)) void StubAudio(void*, int32 event, float,
                                     float, void*, uint8, int32,
                                     uint32)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
__attribute__((weak)) void StubAudio(void*, int32 event, float,
                                     float, void*, uint8, int32,
                                     uint32) {
    g_audioEvents.push_back(event);
}
__attribute__((weak)) void* StubTestClimb(void*, CVector&, float&,
                                           uint8&, bool)
    asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb");
__attribute__((weak)) void* StubTestClimb(void*, CVector& edge,
                                           float& heading,
                                           uint8& surface, bool) {
    ++g_testClimb;
    edge = {1.0f, 2.0f, 3.0f};
    heading = 0.5f;
    surface = 9;
    return g_climbResult;
}
__attribute__((weak)) void* StubGetGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetGroup(const void*) {
    return g_pedsGroup;
}
__attribute__((weak)) void* StubGetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void*) {
    return g_leader;
}
__attribute__((weak)) void* StubGetTaskSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
__attribute__((weak)) void* StubGetTaskSwim(const void*) {
    return g_taskSwim;
}
__attribute__((weak)) void StubNormalise(CVector* vec)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* vec) {
    const float mag = vec->x * vec->x + vec->y * vec->y +
                      vec->z * vec->z;
    if (mag <= 0.0f) {
        vec->x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(mag);
    vec->x *= inv;
    vec->y *= inv;
    vec->z *= inv;
}
__attribute__((weak)) int32 StubWalkLR(void*)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
__attribute__((weak)) int32 StubWalkLR(void*) { return g_walkLR; }
__attribute__((weak)) int32 StubWalkUD(void*)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
__attribute__((weak)) int32 StubWalkUD(void*) { return g_walkUD; }
__attribute__((weak)) bool StubJumpDown(void*)
    asm("_ZN4CPad16SwimJumpJustDownEv");
__attribute__((weak)) bool StubJumpDown(void*) {
    return g_jumpDown;
}
__attribute__((weak)) bool StubDiveDown(void*)
    asm("_ZN4CPad12DiveJustDownEv");
__attribute__((weak)) bool StubDiveDown(void*) {
    return g_diveDown;
}
__attribute__((weak)) bool StubTwoPlayer(void*)
    asm("_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed");
__attribute__((weak)) bool StubTwoPlayer(void*) {
    return g_twoPlayer;
}
__attribute__((weak)) bool StubAllowed(void*, CVector, float)
    asm("_ZN10CGameLogic34IsPlayerAllowedToGoInThisDirectionEP10CPlayerPed7CVectorf");
__attribute__((weak)) bool StubAllowed(void*, CVector, float) {
    return g_allowed;
}
__attribute__((weak)) float StubRadianAngle(float x1, float y1,
                                            float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadianAngle(float x1, float y1,
                                            float x2, float y2) {
    return std::atan2(-(x2 - x1), y2 - y1);
}
__attribute__((weak)) float StubLimitRadian(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitRadian(float angle) {
    while (angle >= 3.1415927410125732f)
        angle -= 6.2831854820251465f;
    while (angle < -3.1415927410125732f)
        angle += 6.2831854820251465f;
    return angle;
}
__attribute__((weak)) float StubAnglePoints(float x1, float y1,
                                             float x2, float y2)
    asm("_ZN8CGeneral21GetAngleBetweenPointsEffff");
__attribute__((weak)) float StubAnglePoints(float x1, float y1,
                                             float x2, float y2) {
    return std::atan2(-(x2 - x1), y2 - y1) * 57.295776f;
}
__attribute__((weak)) float StubLimitAngle(float angle)
    asm("_ZN8CGeneral10LimitAngleEf");
__attribute__((weak)) float StubLimitAngle(float angle) {
    while (angle >= 180.0f)
        angle -= 360.0f;
    while (angle < -180.0f)
        angle += 360.0f;
    return angle;
}
__attribute__((weak)) int32 StubInputType()
    asm("_ZN4CHID12GetInputTypeEv");
__attribute__((weak)) int32 StubInputType() {
    return g_inputType;
}
__attribute__((weak)) int32 StubLookDirection(void*)
    asm("_ZN7CCamera16GetLookDirectionEv");
__attribute__((weak)) int32 StubLookDirection(void*) {
    return g_lookDirection;
}
__attribute__((weak)) float StubFatMuscle(int32)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
__attribute__((weak)) float StubFatMuscle(int32) {
    return g_fatMuscle;
}
__attribute__((weak)) void StubStatsSwim(bool under, bool crawl)
    asm("_ZN6CStats23UpdateStatsWhenSwimmingEbb");
__attribute__((weak)) void StubStatsSwim(bool under, bool crawl) {
    ++g_statsSwim;
    g_statsUnder = under;
    g_statsCrawl = crawl;
}
__attribute__((weak)) void StubApplyForce(void*, float x, float y,
                                           float z)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubApplyForce(void*, float x, float y,
                                           float z) {
    g_forces.push_back({x, y, z});
}
__attribute__((weak)) void StubCalcCtor(void*, const void*, float,
                                         int32, int32, bool)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
__attribute__((weak)) void StubCalcCtor(void*, const void*, float,
                                         int32, int32, bool) {
    ++g_damageCalc;
}
__attribute__((weak)) void StubCalcDtor(void*)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
__attribute__((weak)) void StubCalcDtor(void*) {}
__attribute__((weak)) void StubComputeDamage(void*, void*, void*,
                                              bool)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
__attribute__((weak)) void StubComputeDamage(void*, void*, void*,
                                              bool) {
    ++g_computeDamage;
}
__attribute__((weak)) void StubEventDamageCtor(void*, void*, uint32,
                                                int32, int32, uint8,
                                                bool, bool)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
__attribute__((weak)) void StubEventDamageCtor(void*, void*, uint32,
                                                int32, int32, uint8,
                                                bool, bool) {
    ++g_eventDamage;
}
__attribute__((weak)) void StubEventDamageDtor(void*)
    asm("_ZN12CEventDamageD1Ev");
__attribute__((weak)) void StubEventDamageDtor(void*) {}
__attribute__((weak)) bool StubAffectsPed(const void*, void*)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
__attribute__((weak)) bool StubAffectsPed(const void*, void*) {
    return g_affectsPed;
}
__attribute__((weak)) void StubEventGroupAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void*, void*, bool) {
    ++g_eventGroupAdd;
}
__attribute__((weak)) void* StubRwCreate() asm("_Z14RwMatrixCreatev");
__attribute__((weak)) void* StubRwCreate() {
    ++g_rwCreate;
    return g_rwMatrix.b;
}
__attribute__((weak)) void StubRwUpdate(void*)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");
__attribute__((weak)) void StubRwUpdate(void*) { ++g_rwUpdate; }
__attribute__((weak)) void StubRwDestroy(void*)
    asm("_Z15RwMatrixDestroyP11RwMatrixTag");
__attribute__((weak)) void StubRwDestroy(void*) { ++g_rwDestroy; }
__attribute__((weak)) void* StubHierarchy(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
__attribute__((weak)) void* StubHierarchy(void*) {
    return g_hierarchy.b;
}
__attribute__((weak)) int32 StubHAnimIndex(void*, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
__attribute__((weak)) int32 StubHAnimIndex(void*, int32 id) {
    return id;
}
__attribute__((weak)) void* StubMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
__attribute__((weak)) void* StubMatrixArray(void*) {
    return g_matrixArray.b;
}
__attribute__((weak)) void StubRotateTorso(void*, void*,
                                            void* orientation, bool)
    asm("_ZN6CPedIK11RotateTorsoEP18AnimBlendFrameDataR15LimbOrientationb");
__attribute__((weak)) void StubRotateTorso(void*, void*,
                                            void* orientation,
                                            bool) {
    ++g_rotateTorso;
    std::memcpy(g_torsoOrient, orientation, sizeof(g_torsoOrient));
}
__attribute__((weak)) void StubMatrixCtor(void*, void*, bool)
    asm("_ZN7CMatrixC1EP11RwMatrixTagb");
__attribute__((weak)) void StubMatrixCtor(void*, void*, bool) {
    ++g_matrixCtor;
}
__attribute__((weak)) void StubMatrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void StubMatrixDtor(void*) {
    ++g_matrixDtor;
}
__attribute__((weak)) void StubSetTranslate(void*, float, float,
                                            float)
    asm("_ZN7CMatrix12SetTranslateEfff");
__attribute__((weak)) void StubSetTranslate(void*, float, float,
                                            float) {}
__attribute__((weak)) void StubRotateY(void*, float angle)
    asm("_ZN7CMatrix7RotateYEf");
__attribute__((weak)) void StubRotateY(void*, float angle) {
    g_rotateY = angle;
}
__attribute__((weak)) void StubRotateX(void*, float angle)
    asm("_ZN7CMatrix7RotateXEf");
__attribute__((weak)) void StubRotateX(void*, float angle) {
    g_rotateX = angle;
}
__attribute__((weak)) void StubMatrixMul(void*, const void*,
                                          const void*)
    asm("_ZmlRK7CMatrixS1_");
__attribute__((weak)) void StubMatrixMul(void*, const void*,
                                          const void*) {
    ++g_matrixMultiply;
}
__attribute__((weak)) void StubMatrixAssign(void*, const void*)
    asm("_ZN7CMatrixaSERKS_");
__attribute__((weak)) void StubMatrixAssign(void*, const void*) {}
__attribute__((weak)) void StubMatrixUpdateRW(const void*)
    asm("_ZNK7CMatrix8UpdateRWEv");
__attribute__((weak)) void StubMatrixUpdateRW(const void*) {}
__attribute__((weak)) void StubUpdateRwFrame(void*)
    asm("_ZN7CEntity13UpdateRwFrameEv");
__attribute__((weak)) void StubUpdateRwFrame(void*) {
    ++g_updateRwFrame;
}
__attribute__((weak)) void* StubGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32) {
    return g_poolPed;
}
__attribute__((weak)) int32 StubGetPedRef(void*)
    asm("_Z14GettPoolPedRefP4CPed");
__attribute__((weak)) int32 StubGetPedRef(void*) {
    return g_poolRef;
}
__attribute__((weak)) void StubAddFence() asm("_Z12AddDataFencev");
__attribute__((weak)) void StubAddFence() {}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* bytes = static_cast<const char*>(data);
    g_saved.insert(g_saved.end(), bytes, bytes + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
__attribute__((weak)) void StubSerializeError(int32 expected,
                                               int32 actual)
    asm("_Z19ClassSerializeErrorii");
__attribute__((weak)) void StubSerializeError(int32 expected,
                                               int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
} // extern "C"

namespace {
int EventType(const void*) { return 9; }
int EventPriority(const void*) { return 71; }
int EventPriorityLow(const void*) { return 10; }
} // namespace

int main() {
    std::srand(12345);
    // --- ctor / statics / clone / dtor -------------------------
    Reset();
    MakePed();
    assert(Near(CTaskSimpleSwim::SWIM_BREAST_FORCE, 0.1f));
    assert(Near(CTaskSimpleSwim::SWIM_CRAWL_FORCE, 0.3f));
    assert(Near(CTaskSimpleSwim::SWIM_STOP_TIME, 15.0f));
    assert(Near(CTaskSimpleSwim::SWIM_DIVE_UNDER_ANGLE, -35.0f));
    {
        CVector target{1.0f, 2.0f, 3.0f};
        CTaskSimpleSwim swim(&target, Ped());
        assert(swim.GetTaskType() == 1304);
        assert(!swim.m_bAddedIdleAnim && !swim.m_bAnimsReferenced);
        assert(swim.m_nSwimState == 0 && swim.m_nSwimAnim == 191);
        assert(Near(swim.m_fControlSpeed, -1.0f));
        assert(Near(swim.m_vecTargetPos.z, 3.0f));
        assert(swim.m_pTargetPed == Ped());
        assert(g_register == 1);
        swim.m_nSwimState = 4;
        swim.m_fStopTimer = 9.0f;
        CTask* clone = swim.Clone();
        auto* cloned = static_cast<CTaskSimpleSwim*>(clone);
        assert(cloned->m_nSwimState == 0); // fresh ctor (quirk)
        assert(Near(cloned->m_fStopTimer, 0.0f));
        assert(Near(cloned->m_vecTargetPos.y, 2.0f));
        delete clone;
        swim.m_bAnimsReferenced = true;
        swim.m_pClimbEnt =
            reinterpret_cast<CEntity*>(g_climbEnt.b);
    }
    assert(g_cleanup == 3); // clone target + climb + target
    assert(g_removeBlockRef == 1);

    // --- MakeAbortable ------------------------------------------
    Reset();
    MakePed();
    {
        CTaskSimpleSwim swim(nullptr, nullptr);
        swim.m_nSwimAnim = static_cast<AnimationId>(311);
        AssocFor(311);
        assert(swim.MakeAbortable(Ped(), 2, nullptr));
        assert(g_blendAnim == 3 && Near(g_blendDelta, 1000.0f));
        assert(g_moveState == 1 && g_restoreHeading == 1);
        assert(Near(Get<float>(AssocFor(311), 0x34), -1000.0f));
        assert(!swim.MakeAbortable(Ped(), 1, nullptr));
        Raw event;
        void* vtable[4] = {nullptr, nullptr,
                           reinterpret_cast<void*>(&EventType),
                           reinterpret_cast<void*>(&EventPriority)};
        Put<void*>(event.b, 0, vtable);
        swim.m_pFxSys = reinterpret_cast<FxSystem_c*>(g_fxRaw.b);
        assert(swim.MakeAbortable(
            Ped(), 1, reinterpret_cast<CEvent*>(event.b)));
        assert(g_fxKill == 1 && swim.m_pFxSys == nullptr);
        vtable[3] =
            reinterpret_cast<void*>(&EventPriorityLow);
        assert(!swim.MakeAbortable(
            Ped(), 1, reinterpret_cast<CEvent*>(event.b)));
        Put<uint8>(event.b, 0x48, 1);
        assert(!swim.MakeAbortable(
            Ped(), 1, reinterpret_cast<CEvent*>(event.b)));
        Put<uint8>(event.b, 0x0D, 1);
        assert(swim.MakeAbortable(
            Ped(), 1, reinterpret_cast<CEvent*>(event.b)));
    }

    // --- ProcessPed: climb / stop-timer finish ------------------
    Reset();
    MakePed();
    {
        CTaskSimpleSwim swim(nullptr, nullptr);
        swim.m_pClimbEnt =
            reinterpret_cast<CEntity*>(g_climbEnt.b);
        assert(swim.ProcessPed(Ped()));
        assert(g_blendAnim == 3 && Near(g_blendDelta, 8.0f));
        swim.m_pClimbEnt = nullptr;
        swim.m_fStopTimer = 16.0f;
        swim.m_nSwimAnim = static_cast<AnimationId>(312);
        AssocFor(312);
        assert(swim.ProcessPed(Ped()));
        assert(g_moveState == 6 && g_blendAnim == 1);
        assert(Near(Get<float>(AssocFor(312), 0x34), -1.0f));
    }

    // --- ProcessPed: player frame -------------------------------
    Reset();
    MakePed();
    {
        CTaskSimpleSwim swim(nullptr, nullptr);
        swim.m_bAddedIdleAnim = true;
        swim.m_bAnimsReferenced = true;
        swim.m_nSwimAnim = static_cast<AnimationId>(14);
        void* idle = AssocFor(14);
        Put<float>(idle, 0x30, 1.0f);
        Put<float>(g_playerData.b, 0x58, 10.0f); // low breath
        assert(!swim.ProcessPed(Ped()));
        assert(g_breathCalls == 1 && !g_breathUnder);
        assert(g_say == 1);
        assert(g_moveState == 0);
        assert(g_fxCreate == 1 && g_fxName == "water_ripples");
    }

    // --- ProcessPed: swim-timer AI approach ---------------------
    Reset();
    MakePed();
    {
        CVector target{0.2f, 0.0f, 0.0f};
        CTaskSimpleSwim swim(&target, nullptr);
        swim.m_nSwimTimer = 1000;
        assert(swim.ProcessPed(Ped())); // reached target
        assert(g_blendAnim == 3);
        assert(swim.m_nSwimTimer == 980);
    }

    // --- ProcessControlAI ---------------------------------------
    Reset();
    MakePed();
    std::memset(g_targetPed.b, 0, sizeof(g_targetPed.b));
    std::memset(g_targetMatrix.b, 0, sizeof(g_targetMatrix.b));
    Put<float>(g_targetMatrix.b, 0x30, 10.0f);
    Put<void*>(g_targetPed.b, 0x18, g_targetMatrix.b);
    Put<void*>(g_targetPed.b, 0x538, g_intelligence.b);
    {
        CTaskSimpleSwim swim(
            nullptr, reinterpret_cast<CPed*>(g_targetPed.b));
        swim.m_fControlSpeed = 2.0f;
        swim.ProcessControlAI(Ped());
        assert(swim.fDistanceOffset >= 1.5f &&
               swim.fDistanceOffset <= 3.0f);
        assert(swim.m_vecTargetPos.x < 10.0f);
        assert(swim.m_nSwimState == 2); // far + fast
        // Leader crawl.
        g_pedsGroup = g_group.b;
        g_leader = g_targetPed.b;
        std::memset(g_leaderTask.b, 0, sizeof(g_leaderTask.b));
        Put<int16>(g_leaderTask.b, 0x12, 2);
        g_taskSwim = g_leaderTask.b;
        swim.ProcessControlAI(Ped());
        assert(swim.m_nSwimState == 2);
        // Climb test.
        g_pedsGroup = nullptr;
        Put<uint8>(g_targetPed.b, 0x584, 1);
        timerFrameCounter = 4; // (4 + 0 + 124) & 127 == 0
        g_climbResult = g_climbEnt.b;
        swim.ProcessControlAI(Ped());
        assert(swim.m_nSwimState == 5 && g_testClimb == 1);
        assert(Near(swim.m_vecEdge.y, 2.0f));
        // Heading rates halved for slow AI.
        g_isPlayer = false;
        swim.m_pTargetPed = nullptr;
        swim.m_vecTargetPos = {0.0f, 0.0f, 0.0f};
        swim.m_fControlSpeed = -1.0f;
        Put<float>(g_ped.b, 0x634, 2.0f);
        Put<float>(g_ped.b, 0x638, 4.0f);
        swim.ProcessControlAI(Ped());
        assert(Near(Get<float>(g_ped.b, 0x634), 1.0f));
        assert(Near(Get<float>(g_ped.b, 0x638), 2.0f));
    }

    // --- ProcessControlInput ------------------------------------
    Reset();
    MakePed();
    {
        CTaskSimpleSwim swim(nullptr, nullptr);
        Put<float>(g_playerData.b, 0x20, 0.7f);
        swim.ProcessControlInput(PlayerPed());
        assert(Near(Get<float>(g_playerData.b, 0x20), 0.0f));
        swim.m_bAddedIdleAnim = true;
        swim.m_bAnimsReferenced = true;
        g_diveDown = true;
        swim.ProcessControlInput(PlayerPed());
        assert(swim.m_nSwimState == 3);
        g_diveDown = false;
        swim.m_nSwimState = 0;
        g_jumpDown = true;
        swim.ProcessControlInput(PlayerPed());
        assert(swim.m_nSwimState == 5);
        g_jumpDown = false;
        // Surface sprint -> crawl.
        swim.m_nSwimState = 1;
        g_walkUD = 128;
        g_sprintButton = 1.0f;
        swim.ProcessControlInput(PlayerPed());
        assert(swim.m_nSwimState == 2);
        // Underwater stick input.
        swim.m_nSwimState = 4;
        g_walkLR = 128;
        g_walkUD = 0;
        swim.m_fDiveAngle = 2.0f; // upper clamp applies
        swim.ProcessControlInput(PlayerPed());
        assert(swim.m_fDiveAngle <= 1.3963f);
        assert(swim.m_fRollAngle != 0.0f);
        // Underwater camera input.
        g_inputType = 2;
        std::memset(theCamera, 0, 0x2000);
        Put<float>(theCamera, 0x2E4, 1.0f); // front y
        swim.m_fDiveAngle = -2.0f; // lower clamp quirk: stays
        swim.ProcessControlInput(PlayerPed());
        assert(swim.m_fDiveAngle < -1.9f);
    }

    // --- ProcessSwimAnims ---------------------------------------
    Reset();
    MakePed();
    {
        CTaskSimpleSwim swim(nullptr, nullptr);
        swim.ProcessSwimAnims(Ped()); // blends idle, loads block
        assert(g_blendAnim == 14);
        assert(g_addBlockRef == 1 && swim.m_bAnimsReferenced);
        assert(g_setBlendDeltas == 1);
        // Block not loaded -> request model, no ref.
        Reset();
        MakePed();
        Put<uint8>(g_animBlock.b, 0x10, 0);
        CTaskSimpleSwim swim2(nullptr, nullptr);
        swim2.m_bAddedIdleAnim = true;
        swim2.ProcessSwimAnims(Ped());
        assert(g_requestModel == 1 && !swim2.m_bAnimsReferenced);
        // State 0 kills swim anims.
        Reset();
        MakePed();
        CTaskSimpleSwim swim3(nullptr, nullptr);
        swim3.m_bAddedIdleAnim = true;
        swim3.m_bAnimsReferenced = true;
        swim3.m_nSwimAnim = static_cast<AnimationId>(311);
        AssocFor(311);
        AssocFor(314);
        swim3.ProcessSwimAnims(Ped());
        assert(swim3.m_nSwimAnim == 14);
        assert(Near(Get<float>(AssocFor(311), 0x34), -4.0f));
        assert(Near(Get<float>(AssocFor(314), 0x34), -2.0f));
        // State 1/2 speeds, state 3 -> 4.
        swim3.m_nSwimState = 1;
        swim3.ProcessSwimAnims(Ped());
        assert(swim3.m_nSwimAnim == 311);
        Put<float>(g_playerData.b, 0x20, 0.6f);
        swim3.ProcessSwimAnims(Ped());
        assert(Near(Get<float>(AssocFor(311), 0x3C), 0.6f));
        swim3.m_nSwimState = 3;
        swim3.ProcessSwimAnims(Ped());
        assert(swim3.m_nSwimAnim == 313);
        void* assoc313 = AssocFor(313);
        Put<float>(g_assocAnims[313].b, 0x18, 2.0f);
        Put<float>(assoc313, 0x38, 2.0f);
        swim3.ProcessSwimAnims(Ped());
        assert(swim3.m_nSwimState == 4);
        // Dive under: blend 314 with surface speed -1, then
        // dive angle from SWIM_DIVE_UNDER_ANGLE.
        g_assocs.erase(314);
        swim3.ProcessSwimAnims(Ped());
        assert(swim3.m_nSwimAnim == 314);
        assert(Near(swim3.m_fDiveSurfaceSpeed, -1.0f));
        void* assoc314 = AssocFor(314);
        Put<float>(assoc314, 0x30, 1.0f);
        swim3.ProcessSwimAnims(Ped());
        assert(Near(swim3.m_fDiveAngle,
                    -35.0f * 3.1415927410125732f / 180.0f));
        assert(Near(swim3.m_fDiveSurfaceSpeed, 0.0f));
        // State 5 climb blend + TestForClimb register.
        swim3.m_nSwimState = 5;
        g_climbResult = g_climbEnt.b;
        swim3.ProcessSwimAnims(Ped());
        assert(swim3.m_nSwimAnim == 316);
        assert(swim3.m_pClimbEnt ==
               reinterpret_cast<CEntity*>(g_climbEnt.b));
        assert(g_register == 1);
        assert(Near(Get<float>(g_ped.b, 0x70), 8.0f / 70.0f));
    }

    // --- ProcessSwimmingResistance ------------------------------
    Reset();
    MakePed();
    {
        CTaskSimpleSwim swim(nullptr, nullptr);
        swim.m_nSwimState = 1;
        void* assoc311 = AssocFor(311);
        Put<float>(assoc311, 0x30, 1.0f);
        Put<float>(g_ped.b, 0x61C, 2.0f);
        g_waterResult = true;
        g_waterLevel = 0.4f;
        swim.ProcessSwimmingResistance(Ped());
        assert(Near(Get<float>(g_ped.b, 0x68), 2.0f));
        // resistance 0.4, water at resistance height: no adjust
        assert(Near(Get<float>(g_ped.b, 0x70), 0.0f));
        g_waterLevel = 1.4f;
        swim.ProcessSwimmingResistance(Ped());
        assert(Get<float>(g_ped.b, 0x70) > 0.0f);
        // State 5 climb force.
        swim.m_nSwimState = 5;
        void* assoc128 = AssocFor(128);
        Put<float>(g_assocAnims[128].b, 0x18, 2.0f);
        Put<float>(assoc128, 0x30, 1.0f);
        swim.ProcessSwimmingResistance(Ped());
        assert(g_forces.size() == 1);
        assert(Near(g_forces[0].z, 70.0f * 0.0024f));
        // Position clamp.
        swim.m_nSwimState = 9;
        Put<float>(g_matrix.b, 0x38, -80.0f);
        Put<float>(g_ped.b, 0x70, -1.0f);
        g_waterResult = false;
        swim.ProcessSwimmingResistance(Ped());
        assert(Near(Get<float>(g_matrix.b, 0x38), -69.0f));
        assert(Near(Get<float>(g_ped.b, 0x70), 0.0f));
    }

    // --- ProcessEffects -----------------------------------------
    Reset();
    MakePed();
    {
        CTaskSimpleSwim swim(nullptr, nullptr);
        swim.ProcessEffects(Ped()); // state 0 ripples
        assert(g_fxCreate == 1 && g_rwCreate == 1);
        assert(g_fxSetMatrix == 1 && g_fxLocal == 1);
        assert(g_rwDestroy == 1);
        swim.m_nSwimState = 3;
        swim.ProcessEffects(Ped());
        assert(g_splash == 1 && swim.m_playedDiveSplash == 1);
        assert(g_audioEvents.size() == 1 &&
               g_audioEvents[0] == 75);
        swim.ProcessEffects(Ped()); // splash only once
        assert(g_splash == 1);
        swim.m_nSwimState = 2;
        timerMs = 1000;
        swim.ProcessEffects(Ped());
        assert(swim.m_playedDiveSplash == 0);
        assert(g_addParticle == 1);
        assert(g_audioEvents.size() >= 2 &&
               g_audioEvents[1] == 76);
        // Bone splashes: bone matrices at index*0x40, z at +0x38
        // equals ped z (0) -> all four fire.
        assert(g_fxPlayKill == 4);
        swim.m_nSwimState = 4;
        timerMs = 2000;
        Put<float>(g_playerData.b, 0x58, 0.0f); // chance 33
        std::srand(1);
        swim.ProcessEffects(Ped());
        assert(g_addParticle >= 1);
    }

    // --- ApplyRollAndPitch / CreateFxSystem ---------------------
    Reset();
    MakePed();
    {
        CTaskSimpleSwim swim(nullptr, nullptr);
        swim.m_fRollTorso = 0.1f;
        swim.m_fPitchTorso = 0.2f;
        swim.m_fRollAngle = 0.3f;
        swim.m_fDiveAngle = 0.4f;
        swim.ApplyRollAndPitch(Ped());
        assert(g_rotateTorso == 1);
        assert(Near(g_torsoOrient[0], 0.1f));
        assert(Near(g_torsoOrient[1], 0.2f));
        assert(Near(g_rotateY, 0.3f) && Near(g_rotateX, 0.4f));
        assert(g_matrixMultiply == 1 && g_updateRwFrame == 1);
        swim.CreateFxSystem(Ped(), nullptr);
        assert(swim.m_pFxSys != nullptr && g_fxCopy == 1);
        assert(g_fxPlay == 1);
        swim.DestroyFxSystem();
        assert(swim.m_pFxSys == nullptr && g_fxKill == 1);
    }

    // --- Serialize / CreateTask ---------------------------------
    Reset();
    MakePed();
    {
        CVector target{4.0f, 5.0f, 6.0f};
        CTaskSimpleSwim swim(&target, Ped());
        swim.Serialize();
        // type + ref + vec; CreateTask starts after the type
        assert(g_saved.size() == 4 + 4 + 12);
        g_load.assign(g_saved.begin() + 4, g_saved.end());
        g_loadPos = 0;
        g_poolPed = g_targetPed.b;
        CTask* created = CTaskSimpleSwim::CreateTask();
        auto* createdSwim =
            static_cast<CTaskSimpleSwim*>(created);
        assert(createdSwim->m_pTargetPed ==
               reinterpret_cast<CPed*>(g_targetPed.b));
        assert(Near(createdSwim->m_vecTargetPos.x, 4.0f));
        assert(Near(createdSwim->m_vecTargetPos.z, 6.0f));
        delete created;
        // Null target ped serialises -1.
        Reset();
        MakePed();
        CTaskSimpleSwim swim2(&target, nullptr);
        swim2.Serialize();
        g_load.assign(g_saved.begin() + 4, g_saved.end());
        g_loadPos = 0;
        CTask* created2 = CTaskSimpleSwim::CreateTask();
        assert(static_cast<CTaskSimpleSwim*>(created2)
                   ->m_pTargetPed == nullptr);
        delete created2;
    }

    std::printf("test_task_simple_swim: OK\n");
    return 0;
}
