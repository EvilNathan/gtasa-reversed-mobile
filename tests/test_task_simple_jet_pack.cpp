// Host tests for CTaskSimpleJetPack
// (source/game/Task/TaskSimpleJetPack.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), the rest are strong and live
// only here. No libc/libm/std::/global new/delete stubs; the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleJetPack.h"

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
int g_register = 0, g_cleanup = 0, g_addRef = 0, g_removeRef = 0;
int g_fxKill = 0, g_fxPlay = 0, g_fxLocal = 0, g_fxCopy = 0;
int g_fxCreate = 0, g_fxSetMatrix = 0, g_fxSetOffset = 0;
float g_fxConstTime = -1.0f;
void* g_fxCreateResult[4] = {};
Raw g_fxRaw[4];
bool g_isPlayer = true;
int g_replaceWeapon = 0, g_removeWeapon = 0, g_removeWeaponArg = -1;
int g_setMoveState = -1, g_realMoveAnim = 0, g_processWeapon = 0;
int g_audioOn = 0, g_audioOff = 0;
float g_audioThrust = 99.0f, g_audioAngle = 99.0f;
int g_blend = 0, g_blendId = -1, g_requestModel = 0;
struct Force { float x, y, z; };
std::vector<Force> g_forces;
float g_groundHeight = 0.0f;
int g_groundCalls = 0, g_lookDirection = 0, g_inputType = 1;
bool g_hid[128] = {};
bool g_padTarget = false, g_padHover = false;
bool g_lookLeft = false, g_lookRight = false;
int g_brake = 0, g_accelerate = 0, g_walkLR = 0, g_walkUD = 0;
int g_pickupCoors = 0, g_generate = 0;
int g_generateModel = -1, g_generateType = -1;
struct Rotate { void* matrix; const void* axis; float angle; int combine; };
std::vector<Rotate> g_rotates;
std::vector<Rotate> g_quatRotates;
int g_translate = 0, g_clumpRender = 0, g_frameUpdate = 0;
int g_clumpDestroy = 0, g_forAllAtomics = 0;
void* g_firstAtomic = nullptr;
void* g_skin = nullptr;
void* g_createClump = nullptr;
Raw g_matrices, g_ballFrame1, g_ballFrame2, g_ltm;
int g_poolRef = 42;
void* g_poolEntity = nullptr;
int g_serializeError[2] = {-1, -1};
std::vector<char> g_saved, g_load;
std::size_t g_loadPos = 0;
Raw g_intelligence, g_playerData, g_pedClump, g_pedFrame, g_matrix;
Raw g_weaponInfo, g_modelInfo, g_targetEnt, g_lockOn, g_lockMatrix;
void* g_modelInfoVtable[16] = {};
void* CreateClumpStub(const void*) { return g_createClump; }

void ResetCounts() {
    g_register = g_cleanup = g_addRef = g_removeRef = 0;
    g_fxKill = g_fxPlay = g_fxLocal = g_fxCopy = g_fxCreate = 0;
    g_fxSetMatrix = g_fxSetOffset = 0;
    g_replaceWeapon = g_removeWeapon = g_realMoveAnim = 0;
    g_processWeapon = g_audioOn = g_audioOff = 0;
    g_blend = g_requestModel = g_groundCalls = 0;
    g_pickupCoors = g_generate = 0;
    g_translate = g_clumpRender = g_frameUpdate = 0;
    g_clumpDestroy = g_forAllAtomics = 0;
    g_forces.clear();
    g_rotates.clear();
    g_quatRotates.clear();
    g_saved.clear();
    g_loadPos = 0;
    g_isPlayer = true;
    g_inputType = 1;
    g_padTarget = g_padHover = g_lookLeft = g_lookRight = false;
    g_brake = g_accelerate = g_walkLR = g_walkUD = 0;
    std::memset(g_hid, 0, sizeof(g_hid));
}

void MakePed(Raw& ped) {
    std::memset(ped.b, 0, sizeof(ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<float>(g_matrix.b, 0x00, 1.0f); // row 0
    Put<float>(g_matrix.b, 0x14, 1.0f); // row 1
    Put<float>(g_matrix.b, 0x28, 1.0f); // row 2
    Put<float>(g_matrix.b, 0x38, 10.0f); // pos z
    Put<void*>(ped.b, 0x18, g_matrix.b);
    Put<void*>(ped.b, 0x20, g_pedClump.b);
    Put<void*>(g_pedClump.b, 0x8, g_pedFrame.b);
    Put<float>(ped.b, 0xB0, 100.0f); // mass
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    Put<void*>(ped.b, 0x538, g_intelligence.b);
    std::memset(g_playerData.b, 0, sizeof(g_playerData.b));
    Put<void*>(ped.b, 0x540, g_playerData.b);
    Put<float>(ped.b, 0x6AC, 100.0f); // health
    Put<int8>(ped.b, 0x8DC, 0);
    std::memset(g_weaponInfo.b, 0, sizeof(g_weaponInfo.b));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
char theCamera[0x2000] asm("TheCamera");
void* gFxMan asm("g_fxMan") = nullptr;
void* modelInfoPtrs[512] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
char streamingInfo[370 * 20 + 64]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
float xAxisIK[3] asm("_ZN6CPedIK7XaxisIKE") = {1.0f, 0.0f, 0.0f};
float yAxisIK[3] asm("_ZN6CPedIK7YaxisIKE") = {0.0f, 1.0f, 0.0f};
float zAxisIK[3] asm("_ZN6CPedIK7ZaxisIKE") = {0.0f, 0.0f, 1.0f};
float jetpackPosOffset[3] asm("JETPACK_POS_OFFSET") = {0.1f, 0.08f,
                                                        0.0f};
float jetpackRotAxis[3] asm("JETPACK_ROT_AXIS") = {0.0f, 1.0f, 0.0f};
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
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
void* StubGetFirstAtomic(void*) asm("_Z14GetFirstAtomicP7RpClump");
void* StubGetFirstAtomic(void*) { return g_firstAtomic; }
void* StubRpSkin(void*) asm("RpSkinGeometryGetSkin");
void* StubRpSkin(void*) { return g_skin; }
void StubAtomicRemoveCb(void*, void*)
    asm("_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv");
void StubAtomicRemoveCb(void*, void*) {}
void* StubForAllAtomics(void*, void*, void*)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
void* StubForAllAtomics(void* clump, void*, void*) {
    ++g_forAllAtomics;
    return clump;
}
void StubClumpDestroy(void*) asm("_Z14RpClumpDestroyP7RpClump");
void StubClumpDestroy(void*) { ++g_clumpDestroy; }
void StubClumpRender(void*) asm("_Z13RpClumpRenderP7RpClump");
void StubClumpRender(void*) { ++g_clumpRender; }
void* StubGetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32, int8) { return g_weaponInfo.b; }
void StubProcessPlayerWeapon(void*, void*)
    asm("_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed");
void StubProcessPlayerWeapon(void*, void*) { ++g_processWeapon; }
void StubRtQuatRotate(void* quat, const void* axis, float angle,
                      int32 combine)
    asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
void StubRtQuatRotate(void* quat, const void* axis, float angle,
                      int32 combine) {
    g_quatRotates.push_back({quat, axis, angle, combine});
}
void* StubGetAnimHierarchy(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* StubGetAnimHierarchy(void* clump) { return clump; }
void* StubGetMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* StubGetMatrixArray(void*) { return g_matrices.b; }
void StubRwMatrixTranslate(void*, const void*, int32)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
void StubRwMatrixTranslate(void*, const void*, int32) {
    ++g_translate;
}
void StubRwMatrixRotate(void* matrix, const void* axis, float angle,
                        int32 combine)
    asm("_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType");
void StubRwMatrixRotate(void* matrix, const void* axis, float angle,
                        int32 combine) {
    g_rotates.push_back({matrix, axis, angle, combine});
}
void StubRwFrameUpdateObjects(void*) asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void StubRwFrameUpdateObjects(void*) { ++g_frameUpdate; }
void* StubRwFrameGetLTM(void*) asm("_Z13RwFrameGetLTMP7RwFrame");
void* StubRwFrameGetLTM(void*) { return g_ltm.b; }
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return g_poolRef; }
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return g_poolRef; }
int32 StubGetObjectRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubGetObjectRef(void*) { return g_poolRef; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void**) { ++g_register; }
__attribute__((weak)) void StubCleanup(void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void**) { ++g_cleanup; }
__attribute__((weak)) void* StubGetClumpModelInfo(void*)
    asm("_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump");
__attribute__((weak)) void* StubGetClumpModelInfo(void*) {
    return g_modelInfo.b;
}
__attribute__((weak)) void StubAddRef(void*)
    asm("_ZN14CBaseModelInfo6AddRefEv");
__attribute__((weak)) void StubAddRef(void*) { ++g_addRef; }
__attribute__((weak)) void StubRemoveRef(void*)
    asm("_ZN14CBaseModelInfo9RemoveRefEv");
__attribute__((weak)) void StubRemoveRef(void*) { ++g_removeRef; }
__attribute__((weak)) void StubFxKill(void*)
    asm("_ZN10FxSystem_c4KillEv");
__attribute__((weak)) void StubFxKill(void*) { ++g_fxKill; }
__attribute__((weak)) void StubFxPlay(void*)
    asm("_ZN10FxSystem_c4PlayEv");
__attribute__((weak)) void StubFxPlay(void*) { ++g_fxPlay; }
__attribute__((weak)) void StubFxLocal(void*, uint8)
    asm("_ZN10FxSystem_c17SetLocalParticlesEh");
__attribute__((weak)) void StubFxLocal(void*, uint8) { ++g_fxLocal; }
__attribute__((weak)) void StubFxCopy(void*)
    asm("_ZN10FxSystem_c16CopyParentMatrixEv");
__attribute__((weak)) void StubFxCopy(void*) { ++g_fxCopy; }
__attribute__((weak)) void StubFxSetMatrix(void*, void*)
    asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag");
__attribute__((weak)) void StubFxSetMatrix(void*, void*) {
    ++g_fxSetMatrix;
}
__attribute__((weak)) void StubFxSetOffset(void*, void*)
    asm("_ZN10FxSystem_c12SetOffsetPosEP5RwV3d");
__attribute__((weak)) void StubFxSetOffset(void*, void*) {
    ++g_fxSetOffset;
}
__attribute__((weak)) void StubFxConstTime(void*, uint8, float time)
    asm("_ZN10FxSystem_c12SetConstTimeEhf");
__attribute__((weak)) void StubFxConstTime(void*, uint8, float time) {
    g_fxConstTime = time;
}
__attribute__((weak)) void* StubCreateFx(void*, char*, void*, void*,
                                          uint8)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
__attribute__((weak)) void* StubCreateFx(void*, char*, void*, void*,
                                          uint8) {
    return g_fxCreateResult[g_fxCreate++ % 4];
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void StubReplaceWeapon(void*)
    asm("_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv");
__attribute__((weak)) void StubReplaceWeapon(void*) {
    ++g_replaceWeapon;
}
__attribute__((weak)) void StubRemoveWeapon(void*, int32 arg)
    asm("_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi");
__attribute__((weak)) void StubRemoveWeapon(void*, int32 arg) {
    ++g_removeWeapon;
    g_removeWeaponArg = arg;
}
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    g_setMoveState = state;
}
__attribute__((weak)) int32 StubGetWeaponSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int32 StubGetWeaponSkill(void*) { return 1; }
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void* ped) { return ped; }
__attribute__((weak)) void StubSetRealMoveAnim(void*)
    asm("_ZN10CPlayerPed15SetRealMoveAnimEv");
__attribute__((weak)) void StubSetRealMoveAnim(void*) {
    ++g_realMoveAnim;
}
__attribute__((weak)) void StubAudioOn(void*)
    asm("_ZN17CAEPedAudioEntity13TurnOnJetPackEv");
__attribute__((weak)) void StubAudioOn(void*) { ++g_audioOn; }
__attribute__((weak)) void StubAudioOff(void*)
    asm("_ZN17CAEPedAudioEntity14TurnOffJetPackEv");
__attribute__((weak)) void StubAudioOff(void*) { ++g_audioOff; }
__attribute__((weak)) void StubAudioUpdate(void*, float thrust,
                                           float angle)
    asm("_ZN17CAEPedAudioEntity13UpdateJetPackEff");
__attribute__((weak)) void StubAudioUpdate(void*, float thrust,
                                           float angle) {
    g_audioThrust = thrust;
    g_audioAngle = angle;
}
__attribute__((weak)) void* StubBlend(void*, int32, int32 anim, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int32, int32 anim,
                                       float) {
    ++g_blend;
    g_blendId = anim;
    return nullptr;
}
__attribute__((weak)) void StubRequestModel(int32, int32)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32, int32) {
    ++g_requestModel;
}
__attribute__((weak)) void StubApplyMoveForce(void*, float x, float y,
                                              float z)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubApplyMoveForce(void*, float x, float y,
                                              float z) {
    g_forces.push_back({x, y, z});
}
__attribute__((weak)) float StubGroundHeight(void*, uint32)
    asm("_ZN7CCamera21CalculateGroundHeightEj");
__attribute__((weak)) float StubGroundHeight(void*, uint32) {
    ++g_groundCalls;
    return g_groundHeight;
}
__attribute__((weak)) int32 StubLookDirection(void*)
    asm("_ZN7CCamera16GetLookDirectionEv");
__attribute__((weak)) int32 StubLookDirection(void*) {
    return g_lookDirection;
}
__attribute__((weak)) float StubLimitRadian(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitRadian(float angle) {
    return angle;
}
__attribute__((weak)) float StubAngleBetween(float, float, float x,
                                              float y)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngleBetween(float, float, float x,
                                              float y) {
    return std::atan2(x, y);
}
__attribute__((weak)) int32 StubInputType()
    asm("_ZN4CHID12GetInputTypeEv");
__attribute__((weak)) int32 StubInputType() { return g_inputType; }
__attribute__((weak)) bool StubHIDPressed(int32 mapping, float*)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
__attribute__((weak)) bool StubHIDPressed(int32 mapping, float*) {
    return mapping >= 0 && mapping < 128 && g_hid[mapping];
}
__attribute__((weak)) bool StubPadTarget(void*, bool)
    asm("_ZN4CPad9GetTargetEb");
__attribute__((weak)) bool StubPadTarget(void*, bool) {
    return g_padTarget;
}
__attribute__((weak)) int32 StubPadBrake(void*)
    asm("_ZN4CPad8GetBrakeEv");
__attribute__((weak)) int32 StubPadBrake(void*) { return g_brake; }
__attribute__((weak)) int32 StubPadAccelerate(void*)
    asm("_ZN4CPad13GetAccelerateEv");
__attribute__((weak)) int32 StubPadAccelerate(void*) {
    return g_accelerate;
}
__attribute__((weak)) int32 StubPadWalkLR(void*)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
__attribute__((weak)) int32 StubPadWalkLR(void*) { return g_walkLR; }
__attribute__((weak)) int32 StubPadWalkUD(void*)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
__attribute__((weak)) int32 StubPadWalkUD(void*) { return g_walkUD; }
__attribute__((weak)) bool StubPadLookLeft(void*, bool)
    asm("_ZN4CPad11GetLookLeftEb");
__attribute__((weak)) bool StubPadLookLeft(void*, bool) {
    return g_lookLeft;
}
__attribute__((weak)) bool StubPadLookRight(void*, bool)
    asm("_ZN4CPad12GetLookRightEb");
__attribute__((weak)) bool StubPadLookRight(void*, bool) {
    return g_lookRight;
}
__attribute__((weak)) bool StubPadHover(void*)
    asm("_ZN4CPad15GetJetpackHoverEv");
__attribute__((weak)) bool StubPadHover(void*) { return g_padHover; }
__attribute__((weak)) void StubPickupCoors(float x, float y, float z,
                                           float* outX, float* outY,
                                           float* outZ)
    asm("_ZN8CPickups29CreatePickupCoorsCloseToCoorsEfffPfS0_S0_");
__attribute__((weak)) void StubPickupCoors(float x, float y, float z,
                                           float* outX, float* outY,
                                           float* outZ) {
    ++g_pickupCoors;
    *outX = x + 1.0f;
    *outY = y;
    *outZ = z;
}
__attribute__((weak)) void StubGenerate(float, float, float,
                                        uint32 model, uint8 type,
                                        uint32, uint32, bool, char*)
    asm("_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc");
__attribute__((weak)) void StubGenerate(float, float, float,
                                        uint32 model, uint8 type,
                                        uint32, uint32, bool, char*) {
    ++g_generate;
    g_generateModel = static_cast<int>(model);
    g_generateType = type;
}
__attribute__((weak)) void* StubGetFrameFromName(void*,
                                                  const char* name)
    asm("_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc");
__attribute__((weak)) void* StubGetFrameFromName(void*,
                                                  const char* name) {
    return std::strcmp(name, "jetball1") == 0
               ? static_cast<void*>(g_ballFrame1.b)
               : static_cast<void*>(g_ballFrame2.b);
}
__attribute__((weak)) void* StubGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32) {
    return g_poolEntity;
}
__attribute__((weak)) void* StubGetVehicle(int32)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32) {
    return g_poolEntity;
}
__attribute__((weak)) void* StubGetObject(int32)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32) {
    return g_poolEntity;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

namespace {
// Fake CEvent with vtable slots 2 (type) and 3 (priority).
int32 g_eventType = 0, g_eventPriority = 0;
int32 EventType(const void*) { return g_eventType; }
int32 EventPriority(const void*) { return g_eventPriority; }
void* g_eventVtable[8] = {};
Raw g_event;
const CEvent* MakeEvent(int32 type, int32 priority) {
    std::memset(g_event.b, 0, sizeof(g_event.b));
    g_eventVtable[2] = reinterpret_cast<void*>(&EventType);
    g_eventVtable[3] = reinterpret_cast<void*>(&EventPriority);
    Put<void*>(g_event.b, 0, g_eventVtable);
    g_eventType = type;
    g_eventPriority = priority;
    return reinterpret_cast<const CEvent*>(g_event.b);
}
} // namespace

int main() {
    Raw ped;
    MakePed(ped);
    CPed* p = reinterpret_cast<CPed*>(ped.b);
    CPlayerPed* pp = reinterpret_cast<CPlayerPed*>(ped.b);
    timerTimeStep = 1.0f;

    // Statics + ctor defaults.
    assert(Near(CTaskSimpleJetPack::THRUST_NOMINAL, 0.8f));
    assert(Near(CTaskSimpleJetPack::THRUST_FULL, 0.6f));
    assert(Near(CTaskSimpleJetPack::LEG_SWING_DAMP_FRAC, 0.98f));
    ResetCounts();
    CTaskSimpleJetPack task(nullptr, 12.5f, 3000, nullptr);
    task.m_fxKeyTime = 0.0f;
    assert(task.GetTaskType() == 1303);
    assert(!task.m_bIsFinished && !task.m_bSwitchedWeapons);
    assert(task.m_nThrustStop == 0 && task.m_nThrustFwd == 0);
    assert(task.m_fThrustStrafe == 0.0f && task.m_fThrustAngle == 0.0f);
    assert(task.m_vecTargetPos.x == 0.0f);
    assert(task.m_fCruiseHeight == 12.5f && task.m_nHoverTime == 3000);
    assert(task.m_nStartHover == 0 && !task.m_pTargetEnt);
    assert(!task.m_pJetPackClump && !task.m_pAnim);
    assert(!task.m_pFxSysL && !task.m_pFxSysR);
    assert(g_register == 0);

    // Ctor with target pos/ent registers the reference.
    CVector targetPos(1.0f, 2.0f, 3.0f);
    std::memset(g_targetEnt.b, 0, sizeof(g_targetEnt.b));
    Put<uint8>(g_targetEnt.b, 0x5A, 3); // ped type
    {
        CTaskSimpleJetPack withTarget(
            &targetPos, 5.0f, 100,
            reinterpret_cast<CEntity*>(g_targetEnt.b));
        assert(g_register == 1);
        assert(withTarget.m_vecTargetPos.y == 2.0f);
        CTask* clone = withTarget.Clone();
        CTaskSimpleJetPack* cloneTask =
            static_cast<CTaskSimpleJetPack*>(clone);
        assert(cloneTask->m_vecTargetPos.z == 3.0f);
        assert(cloneTask->m_fCruiseHeight == 5.0f);
        assert(cloneTask->m_nHoverTime == 100);
        assert(cloneTask->m_pTargetEnt ==
               reinterpret_cast<CEntity*>(g_targetEnt.b));
        assert(g_register == 2);
        delete clone;
        assert(g_cleanup == 1);
    }
    assert(g_cleanup == 2);

    // StopJetPackEffect.
    ResetCounts();
    task.m_pFxSysL = reinterpret_cast<FxSystem_c*>(g_fxRaw[0].b);
    task.m_pFxSysR = reinterpret_cast<FxSystem_c*>(g_fxRaw[1].b);
    task.StopJetPackEffect();
    assert(g_fxKill == 2 && !task.m_pFxSysL && !task.m_pFxSysR);
    task.ProcessControlAI(p); // bare ret

    // MakeAbortable event gates.
    ResetCounts();
    MakePed(ped);
    assert(!task.MakeAbortable(p, 0, MakeEvent(9, 100)));
    Put<float>(ped.b, 0x6AC, 0.0f); // dead, no flags: still false
    assert(!task.MakeAbortable(p, 0, MakeEvent(9, 100)));
    Put<uint8>(ped.b, 0x65, 1); // in water: falls through
    assert(task.MakeAbortable(p, 0, MakeEvent(58, 0)));
    assert(!task.m_bIsFinished && g_audioOff == 0); // no cleanup
    assert(!task.MakeAbortable(p, 0, MakeEvent(1, 62)));
    task.m_bSwitchedWeapons = true;
    assert(task.MakeAbortable(p, 0, MakeEvent(1, 63)));
    assert(task.m_bIsFinished && !task.m_bSwitchedWeapons);
    assert(g_replaceWeapon == 1 && g_audioOff == 1);
    task.m_bIsFinished = false;
    // Non-player: switched flag stays (quirk).
    g_isPlayer = false;
    task.m_bSwitchedWeapons = true;
    assert(task.MakeAbortable(p, 0, nullptr));
    assert(task.m_bSwitchedWeapons && g_replaceWeapon == 1);
    task.m_bIsFinished = false;
    task.m_bSwitchedWeapons = false;
    g_isPlayer = true;

    // ProcessAnims: streaming not ready, no clump.
    ResetCounts();
    MakePed(ped);
    std::memset(streamingInfo, 0, sizeof(streamingInfo));
    task.m_pJetPackClump = nullptr;
    assert(!task.ProcessAnims(p));
    assert(g_requestModel == 1);
    // Ready: creates clump, AddRef, blend + move state.
    streamingInfo[370 * 20 + 16] = 1;
    Raw clump;
    g_createClump = clump.b;
    g_modelInfoVtable[11] =
        reinterpret_cast<void*>(&CreateClumpStub);
    std::memset(g_modelInfo.b, 0, sizeof(g_modelInfo.b));
    Put<void*>(g_modelInfo.b, 0, g_modelInfoVtable);
    modelInfoPtrs[370] = g_modelInfo.b;
    Put<int32>(ped.b, 0x630, 7);
    assert(task.ProcessAnims(p));
    assert(task.m_pJetPackClump ==
           reinterpret_cast<RpClump*>(clump.b));
    assert(g_addRef == 1 && g_blend == 1 && g_blendId == 3);
    assert(g_setMoveState == 1 && !task.m_pAnim);
    // Flag set + player: real move anim instead.
    Put<uint8>(ped.b, 0x584, 1);
    assert(task.ProcessAnims(p));
    assert(g_realMoveAnim == 1 && g_blend == 1);
    task.m_pJetPackClump = nullptr;

    // ProcessPed finished path.
    ResetCounts();
    MakePed(ped);
    task.m_bIsFinished = true;
    task.m_bSwitchedWeapons = true;
    task.m_pFxSysL = reinterpret_cast<FxSystem_c*>(g_fxRaw[0].b);
    assert(task.ProcessPed(p));
    assert(g_replaceWeapon == 1 && g_fxKill == 1);
    assert(task.m_bSwitchedWeapons); // never cleared here (quirk)
    task.m_bIsFinished = false;
    task.m_bSwitchedWeapons = false;

    // ProcessPed normal player pass.
    ResetCounts();
    MakePed(ped);
    Put<uint8>(ped.b, 0x584, 1);
    task.m_pJetPackClump = reinterpret_cast<RpClump*>(clump.b);
    task.m_fThrustStrafe = 0.0f;
    assert(!task.ProcessPed(p));
    assert(task.m_bSwitchedWeapons && g_removeWeapon == 1);
    assert(g_removeWeaponArg == 1);
    assert(Get<uint64>(ped.b, 0x58C) & (uint64(1) << 40));
    assert(g_realMoveAnim == 1);
    assert(g_audioOn == 1 && g_audioThrust == 0.0f);
    assert(Get<uint8>(ped.b, 0x584) & 1); // strafe/fwd zero: kept
    task.m_pJetPackClump = nullptr;

    // ProcessPed dead: thrust zeroed, strafe clamped to +-3.
    ResetCounts();
    MakePed(ped);
    Put<float>(ped.b, 0x6AC, 0.0f);
    task.m_bSwitchedWeapons = true;
    task.m_pJetPackClump = reinterpret_cast<RpClump*>(clump.b);
    task.m_fThrustStrafe = 2.5f;
    task.m_nThrustFwd = 1;
    std::srand(7);
    assert(!task.ProcessPed(p));
    assert(task.m_nThrustFwd == 0 && task.m_fThrustAngle == 0.0f);
    assert(task.m_fThrustStrafe >= -3.0f &&
           task.m_fThrustStrafe <= 3.0f);
    assert(!(Get<uint8>(ped.b, 0x584) & 1) ||
           std::fabs(task.m_fThrustStrafe) <= 0.1f);
    task.m_pJetPackClump = nullptr;
    task.m_fThrustStrafe = 0.0f;

    // ProcessControlInput manual turn (input 1, no target).
    ResetCounts();
    MakePed(ped);
    g_walkLR = 64;
    task.m_fThrustStrafe = 0.0f;
    task.ProcessControlInput(pp);
    assert(Near(Get<float>(ped.b, 0x6C8), -0.025f));
    assert(Near(task.m_fThrustStrafe, 0.1f)); // look-right via walk
    assert(Near(Get<float>(g_playerData.b, 0x20), 0.07f));

    // Input type 2 camera-relative branch.
    ResetCounts();
    MakePed(ped);
    g_inputType = 2;
    std::memset(theCamera, 0, sizeof(theCamera));
    Put<float>(theCamera, 0x2E4, 1.0f); // front y
    g_walkUD = 128;
    g_walkLR = -128;
    task.m_fThrustAngle = 0.0f;
    task.m_fThrustStrafe = 0.0f;
    task.ProcessControlInput(pp);
    assert(Near(Get<float>(ped.b, 0x6C8), 3.1415927f));
    assert(Near(task.m_fThrustAngle,
                0.1f * CTaskSimpleJetPack::THRUST_MAX_ANGLE));
    assert(task.m_nThrustFwd == 1); // upDown != 0, no brake
    assert(Near(task.m_fThrustStrafe, 0.0f)); // decayed twice

    // Hover (input 1, target held so no manual branch).
    ResetCounts();
    MakePed(ped);
    g_padTarget = true;
    g_padHover = true;
    task.m_fThrustStrafe = 0.5f;
    task.ProcessControlInput(pp);
    assert(task.m_nThrustStop == 1 && task.m_nThrustFwd == 0);
    assert(task.m_fThrustStrafe == 0.0f);
    // Accelerate overrides hover thrustFwd (quirk).
    g_accelerate = 1;
    task.ProcessControlInput(pp);
    assert(task.m_nThrustStop == 1 && task.m_nThrustFwd == 1);
    task.m_nThrustStop = 0;
    task.m_nThrustFwd = 0;

    // Lock-on target force.
    ResetCounts();
    MakePed(ped);
    std::memset(g_lockOn.b, 0, sizeof(g_lockOn.b));
    std::memset(g_lockMatrix.b, 0, sizeof(g_lockMatrix.b));
    Put<float>(g_lockMatrix.b, 0x30, 2.0f);
    Put<float>(g_lockMatrix.b, 0x38, 10.0f);
    Put<void*>(g_lockOn.b, 0x18, g_lockMatrix.b);
    Put<void*>(ped.b, 0x8E0, g_lockOn.b);
    task.ProcessControlInput(pp);
    assert(g_forces.size() == 1);
    assert(Near(g_forces[0].x, -0.48f) && Near(g_forces[0].z, 0.0f));

    // Weapon process gate: info type 1 + flag + task type 0.
    ResetCounts();
    MakePed(ped);
    Put<int32>(g_weaponInfo.b, 0, 1);
    Put<uint8>(g_weaponInfo.b, 0x18, 2);
    Raw weaponTask;
    void* taskVtable[8] = {};
    taskVtable[5] = reinterpret_cast<void*>(&EventType);
    g_eventType = 0;
    Put<void*>(weaponTask.b, 0, taskVtable);
    Put<void*>(g_intelligence.b, 0x28, weaponTask.b);
    g_padTarget = true;
    task.ProcessControlInput(pp);
    assert(g_processWeapon == 1);

    // ProcessThrust nominal (identity matrix, mass 100).
    ResetCounts();
    MakePed(ped);
    task.m_nThrustStop = 0;
    task.m_nThrustFwd = 0;
    task.m_fThrustStrafe = 0.0f;
    task.m_vecOldSpeed = CVector(0.0f, 0.0f, 0.0f);
    task.ProcessThrust(p);
    assert(g_forces.size() == 1 && Near(g_forces[0].z, 0.64f));
    assert(g_audioOn == 1);
    // Forward thrust at angle 0, ground far below pos+100.
    ResetCounts();
    MakePed(ped);
    g_groundHeight = 0.0f;
    task.m_nThrustFwd = 1;
    task.m_fThrustAngle = 0.0f;
    task.ProcessThrust(p);
    assert(g_forces.size() == 2);
    assert(Near(g_forces[1].z, -0.48f) && g_groundCalls == 1);
    // Strafe force along row 0.
    ResetCounts();
    MakePed(ped);
    task.m_nThrustFwd = 0;
    task.m_fThrustStrafe = 1.0f;
    task.ProcessThrust(p);
    assert(g_forces.size() == 2 && Near(g_forces[1].x, 0.24f));
    task.m_fThrustStrafe = 0.0f;
    // Hover stop: up force + braking force.
    ResetCounts();
    MakePed(ped);
    Put<float>(ped.b, 0x68, 1.0f); // move speed x
    task.m_nThrustStop = 1;
    task.m_vecOldSpeed = CVector(1.0f, 0.0f, 0.0f);
    task.ProcessThrust(p);
    assert(g_forces.size() == 2);
    assert(Near(g_forces[0].z, 0.8f));
    assert(Near(g_forces[1].x, -0.4f));
    task.m_nThrustStop = 0;
    // Leg swing side from speed delta.
    ResetCounts();
    MakePed(ped);
    Put<float>(ped.b, 0x68, 0.1f);
    task.m_vecOldSpeed = CVector(0.0f, 0.0f, 0.0f);
    task.m_fLegSwingSide = 0.0f;
    task.m_fLegSwingSideSpeed = 0.0f;
    task.m_fLegTwist = 1.0f;
    task.ProcessThrust(p);
    assert(Near(task.m_fLegSwingSideSpeed, 0.0196f));
    assert(Near(task.m_fLegSwingSide, 0.0196f));
    assert(Near(task.m_fLegTwist, 0.98f));
    assert(Near(task.m_vecOldSpeed.x,
                Get<float>(ped.b, 0x68)));

    // DropJetPack.
    ResetCounts();
    MakePed(ped);
    task.m_bIsFinished = false;
    task.m_nThrustFwd = 1;
    task.m_fThrustStrafe = 0.5f;
    task.DropJetPack(p);
    assert(g_pickupCoors == 1 && g_generate == 1);
    assert(g_generateModel == 370 && g_generateType == 5);
    assert(task.m_bIsFinished && task.m_nThrustFwd == 0);
    assert(task.m_fThrustStrafe == 0.0f && g_audioOff == 1);
    task.DropJetPack(p); // finished: no second pickup
    assert(g_generate == 1);
    task.m_bIsFinished = false;

    // ApplyRollAndPitch.
    ResetCounts();
    MakePed(ped);
    Raw leg1, leg2;
    Put<void*>(ped.b, 0x5D0, leg1.b);
    Put<void*>(ped.b, 0x5D8, leg2.b);
    task.m_fLegSwingFwd = 0.5f;
    task.m_fLegSwingSide = -0.25f;
    task.ApplyRollAndPitch(p);
    assert(g_quatRotates.size() == 4);
    assert(g_quatRotates[0].axis == zAxisIK);
    assert(Near(g_quatRotates[0].angle, 0.5f * 180.0f / 3.1415927f));
    assert(g_quatRotates[1].axis == yAxisIK);
    assert(Get<uint64>(ped.b, 0x584) & (uint64(1) << 46));
    Put<uint8>(ped.b, 0x584, 1); // gated
    task.ApplyRollAndPitch(p);
    assert(g_quatRotates.size() == 4);

    // RenderJetPack without clump: fx killed, heading updated.
    ResetCounts();
    MakePed(ped);
    Put<float>(ped.b, 0x6C4, 1.25f);
    task.m_pJetPackClump = nullptr;
    task.m_pFxSysL = reinterpret_cast<FxSystem_c*>(g_fxRaw[0].b);
    task.RenderJetPack(p);
    assert(g_fxKill == 1 && Near(task.m_fOldHeading, 1.25f));

    // DoJetPackEffect create + attach + key time.
    ResetCounts();
    MakePed(ped);
    Raw jetClump;
    task.m_pJetPackClump = reinterpret_cast<RpClump*>(jetClump.b);
    g_fxCreateResult[0] = g_fxRaw[0].b;
    g_fxCreateResult[1] = g_fxRaw[1].b;
    task.m_pFxSysL = task.m_pFxSysR = nullptr;
    task.m_nThrustFwd = 1;
    task.m_fxKeyTime = 0.9f;
    task.DoJetPackEffect(p);
    assert(g_fxCreate == 2 && g_fxPlay == 2 && g_fxLocal == 2);
    assert(g_fxCopy == 2 && g_fxSetMatrix == 2);
    assert(g_fxSetOffset == 2);
    assert(Near(task.m_fxKeyTime, 0.1f)); // reset on create, +0.1
    assert(Near(g_fxConstTime, 0.1f));
    task.DoJetPackEffect(p); // no recreate, key time rises
    assert(g_fxCreate == 2 && Near(task.m_fxKeyTime, 0.2f));
    task.m_nThrustFwd = 0;
    task.m_fThrustStrafe = 0.0f;
    task.DoJetPackEffect(p); // decays toward 0
    assert(Near(task.m_fxKeyTime, 0.1f));
    task.m_pFxSysL = task.m_pFxSysR = nullptr;

    // RenderJetPack full path.
    ResetCounts();
    MakePed(ped);
    Raw renderClump, renderFrame;
    Put<void*>(renderClump.b, 0x8, renderFrame.b);
    task.m_pJetPackClump =
        reinterpret_cast<RpClump*>(renderClump.b);
    std::memset(g_matrices.b, 0, sizeof(g_matrices.b));
    Put<float>(g_matrices.b, 0xC0, 9.0f);
    std::memset(g_ballFrame1.b, 0, sizeof(g_ballFrame1.b));
    std::memset(g_ballFrame2.b, 0, sizeof(g_ballFrame2.b));
    Put<float>(g_ballFrame1.b, 0x50, 7.0f);
    task.m_bIsFinished = false;
    task.m_nThrustStop = 0;
    task.m_nThrustFwd = 1;
    task.m_fThrustAngle = 0.0f;
    task.m_fThrustStrafe = 0.5f;
    task.m_fOldHeading = 0.0f;
    Put<float>(ped.b, 0x6C8, 0.0f); // diff 0 -> +0.2 sign term
    Put<float>(ped.b, 0x6C4, 0.5f);
    g_fxCreateResult[0] = g_fxRaw[0].b;
    g_fxCreateResult[1] = g_fxRaw[1].b;
    task.RenderJetPack(p);
    assert(Near(Get<float>(renderFrame.b, 0x20), 9.0f));
    assert(g_translate == 1 && g_frameUpdate == 1);
    assert(g_clumpRender == 1);
    assert(g_rotates.size() == 5); // clump 90 + 2 per jetball
    assert(Near(g_rotates[0].angle, 90.0f));
    // jetball1 x = clamp(0 + 0.2*180/pi*10) = 114.59 -> 90
    assert(Near(g_rotates[1].angle, 90.0f));
    assert(Near(g_rotates[2].angle, 22.5f)); // strafe 0.5*45
    assert(Near(g_rotates[3].angle, -90.0f));
    assert(Near(g_rotates[4].angle, 0.0f)); // min(strafe*45,0)
    assert(Near(Get<float>(g_ballFrame1.b, 0x50), 7.0f));
    assert(Near(task.m_fOldHeading, 0.5f));
    assert(g_fxCreate == 2); // via DoJetPackEffect
    task.m_pFxSysL = task.m_pFxSysR = nullptr;
    task.m_pJetPackClump = nullptr;
    task.m_nThrustFwd = 0;
    task.m_fThrustStrafe = 0.0f;

    // Serialize / CreateTask round trip (ped target).
    ResetCounts();
    task.m_vecTargetPos = CVector(1.0f, 2.0f, 3.0f);
    task.m_fCruiseHeight = 8.0f;
    task.m_nHoverTime = 55;
    task.m_pTargetEnt = reinterpret_cast<CEntity*>(g_targetEnt.b);
    Put<uint8>(g_targetEnt.b, 0x5A, 3);
    g_poolRef = 42;
    g_poolEntity = g_targetEnt.b;
    task.Serialize();
    assert(g_saved.size() == 4 + 12 + 4 + 4 + 4 + 4);
    assert(Get<int32>(g_saved.data(), 0) == 1303);
    g_load.assign(g_saved.begin() + 4, g_saved.end());
    g_loadPos = 0;
    CTask* created = CTaskSimpleJetPack::CreateTask();
    CTaskSimpleJetPack* createdTask =
        static_cast<CTaskSimpleJetPack*>(created);
    assert(Near(createdTask->m_vecTargetPos.y, 2.0f));
    assert(createdTask->m_fCruiseHeight == 8.0f);
    assert(createdTask->m_nHoverTime == 55);
    assert(createdTask->m_pTargetEnt ==
           reinterpret_cast<CEntity*>(g_targetEnt.b));
    delete created;
    // Unknown target type: type saved, no ref (quirk).
    ResetCounts();
    Put<uint8>(g_targetEnt.b, 0x5A, 7);
    task.Serialize();
    assert(g_saved.size() == 4 + 12 + 4 + 4 + 4);
    g_load.assign(g_saved.begin() + 4, g_saved.end());
    g_loadPos = 0;
    created = CTaskSimpleJetPack::CreateTask();
    assert(!static_cast<CTaskSimpleJetPack*>(created)->m_pTargetEnt);
    delete created;
    // Null target.
    ResetCounts();
    task.m_pTargetEnt = nullptr;
    task.Serialize();
    assert(g_saved.size() == 4 + 12 + 4 + 4 + 4);
    assert(Get<int32>(g_saved.data(), 24) == 0);

    // Destructor: clump teardown + fx + target cleanup.
    ResetCounts();
    {
        CTaskSimpleJetPack scoped(
            nullptr, 0.0f, 0,
            reinterpret_cast<CEntity*>(g_targetEnt.b));
        Raw scopedClump, atomic;
        Put<void*>(atomic.b, 0x30, atomic.b); // geometry
        g_firstAtomic = atomic.b;
        g_skin = atomic.b;
        scoped.m_pJetPackClump =
            reinterpret_cast<RpClump*>(scopedClump.b);
        scoped.m_pFxSysL =
            reinterpret_cast<FxSystem_c*>(g_fxRaw[0].b);
    }
    assert(g_removeRef == 1 && g_forAllAtomics == 1);
    assert(g_clumpDestroy == 1 && g_fxKill == 1 && g_cleanup == 1);

    std::printf("test_task_simple_jet_pack: OK\n");
    return 0;
}
