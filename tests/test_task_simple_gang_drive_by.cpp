// Host tests for CTaskSimpleGangDriveBy
// (source/game/Task/TaskSimpleGangDriveBy.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the rest are strong and live only here. No
// libc/libm/std::/global new/delete stubs; rand() is the
// real one, seeded per case. The base typeinfo
// (_ZTI11CTaskSimple) is a foreign stand-in, as in the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleGangDriveBy.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_target, g_vehicle, g_weaponInfo, g_playerData,
    g_playerInfo, g_pedMatrix, g_vehicleMatrix, g_targetMatrix,
    g_hierarchy, g_pad, g_bonePtr, g_modelInfo, g_event;
Raw g_anims[16];
int g_animCount = 0;
float g_bounds[8];
void* g_eventVtable[4];

int g_registerRef, g_cleanUpRef, g_blendAnim, g_deleteCb,
    g_setCurrentTime, g_say, g_lastSayId, g_gunFlash, g_fire,
    g_weaponUpdate, g_requestModel, g_lastRequestModel,
    g_addBlockRef, g_removeBlockRef, g_lastBlockRef,
    g_setWindow, g_lastWindow, g_addWeaponModel, g_pointGun,
    g_losClear, g_allocateMatrix, g_updateMatrix;
bool g_isPlayer, g_canLeanOut, g_coop, g_losResult;
int16 g_padWeapon;
void* g_weaponInfoPtr;
CVector g_bonePos, g_fireSrc, g_fireExtra, g_twoPlayerVec;
void* g_fireTarget;
bool g_fireCoordsNull;
float g_pointAngle, g_pointPitch, g_pointBlend;
bool g_pointFlag;
std::vector<uint8> g_saveBytes;
std::vector<uint8> g_loadBytes;
std::size_t g_loadPos;
int g_addFence, g_serializeError;
int32 g_poolRef;
void* g_poolEntity;
int32 g_eventType;

void* NewAnim(int32 id) {
    Raw& anim = g_anims[g_animCount++ % 16];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<void*>(anim.b, 0x28, g_hierarchy.b);
    Put<float>(g_hierarchy.b, 0x18, 10.0f);
    Put<float>(anim.b, 0x30, 1.0f); // blend amount
    Put<int16>(anim.b, 0x44, static_cast<int16>(id));
    return anim.b;
}

void ResetAll() {
    g_registerRef = g_cleanUpRef = g_blendAnim = g_deleteCb = 0;
    g_setCurrentTime = g_say = g_gunFlash = g_fire = 0;
    g_weaponUpdate = g_requestModel = g_addBlockRef = 0;
    g_removeBlockRef = g_setWindow = g_addWeaponModel = 0;
    g_pointGun = g_losClear = g_allocateMatrix = 0;
    g_updateMatrix = 0;
    g_lastSayId = g_lastRequestModel = g_lastBlockRef = -1;
    g_lastWindow = -1;
    g_isPlayer = false;
    g_canLeanOut = true;
    g_coop = false;
    g_losResult = true;
    g_padWeapon = 0;
    g_animCount = 0;
    for (Raw* raw : {&g_ped, &g_target, &g_vehicle,
                     &g_weaponInfo, &g_playerData, &g_playerInfo,
                     &g_pedMatrix, &g_vehicleMatrix,
                     &g_targetMatrix, &g_pad, &g_bonePtr,
                     &g_modelInfo, &g_event})
        std::memset(raw->b, 0, sizeof(raw->b));
    // Ped in a vehicle, weapon slot 1 type 22.
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<void*>(g_ped.b, 0x20, g_ped.b); // clump
    Put<void*>(g_ped.b, 0x540, g_playerData.b);
    Put<void*>(g_ped.b, 0x5C8, g_bonePtr.b);
    Put<int32>(g_bonePtr.b, 0x18, 7);
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<float>(g_ped.b, 0x6AC, 100.0f);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<int8>(g_ped.b, 0x8DC, 1);
    Put<int32>(g_ped.b, 0x730 + 0x20, 22);
    Put<int32>(g_weaponInfo.b, 0x0, 22);
    Put<float>(g_weaponInfo.b, 0x8, 20.0f); // range
    Put<int32>(g_weaponInfo.b, 0xC, 346);   // model
    Put<int16>(g_weaponInfo.b, 0x20, 10);   // burst
    Put<CVector>(g_weaponInfo.b, 0x24, CVector(0.1f, 0.2f, 0.3f));
    g_weaponInfoPtr = g_weaponInfo.b;
    // Vehicle matrix: right +x, up +y, at +z.
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<CVector>(g_vehicleMatrix.b, 0x00, CVector(1, 0, 0));
    Put<CVector>(g_vehicleMatrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_vehicleMatrix.b, 0x20, CVector(0, 0, 1));
    Put<int16>(g_vehicle.b, 0x32, 400); // model index
    Put<void*>(g_modelInfo.b, 0x30, g_bounds);
    for (int i = 0; i < 8; ++i)
        g_bounds[i] = static_cast<float>(i) - 2.0f;
    // Target ped at (-10,0,0), alive.
    Put<void*>(g_target.b, 0x18, g_targetMatrix.b);
    Put<CVector>(g_targetMatrix.b, 0x30, CVector(-10, 0, 0));
    Put<uint8>(g_target.b, 0x5A, 3);
    Put<float>(g_target.b, 0x6AC, 100.0f);
    g_bonePos = CVector(0, 0, 1);
    g_twoPlayerVec = CVector(0, 1, 0);
    g_saveBytes.clear();
    g_loadBytes.clear();
    g_loadPos = 0;
    g_addFence = g_serializeError = 0;
    g_poolRef = 7;
    g_poolEntity = g_target.b;
    g_eventType = 9;
    g_eventVtable[2] = reinterpret_cast<void*>(
        +[](const void*) -> int32 { return g_eventType; });
    Put<void*>(g_event.b, 0, g_eventVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Target() {
    return reinterpret_cast<CEntity*>(g_target.b);
}

// Peek at the next rand() fraction, then rewind the seed so
// the code under test sees the same value.
float PeekRandFraction(unsigned seed) {
    std::srand(seed);
    const float value =
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f;
    std::srand(seed);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
__attribute__((weak)) char theCamera[0x1000] asm("TheCamera");
__attribute__((weak)) void* animAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE") = nullptr;
__attribute__((weak)) char animBlocks[0x20 * 16]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
__attribute__((weak)) void* modelInfoPtrs[512]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) float timerTimeStep
    asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
__attribute__((weak)) uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) void* worldIgnoreEntity
    asm("_ZN6CWorld13pIgnoreEntityE") = nullptr;
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegisterRef(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegisterRef(void*, void**) {
    ++g_registerRef;
}
__attribute__((weak)) void StubCleanUpRef(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUpRef(void*, void**) {
    ++g_cleanUpRef;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubGetPlayerInfo(void*)
    asm("_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv");
__attribute__((weak)) void* StubGetPlayerInfo(void*) {
    return g_playerInfo.b;
}
__attribute__((weak)) int8 StubGetWeaponSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int8 StubGetWeaponSkill(void*) {
    return 1;
}
__attribute__((weak)) void StubAddWeaponModel(void*, int32)
    asm("_ZN4CPed14AddWeaponModelEi");
__attribute__((weak)) void StubAddWeaponModel(void*, int32) {
    ++g_addWeaponModel;
}
__attribute__((weak)) void StubSay(void*, uint16 id, uint32,
                                   float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32,
                                   float, uint8, uint8, uint8) {
    ++g_say;
    g_lastSayId = id;
}
__attribute__((weak)) void StubDoGunFlash(void*, int32, bool)
    asm("_ZN4CPed10DoGunFlashEib");
__attribute__((weak)) void StubDoGunFlash(void*, int32, bool) {
    ++g_gunFlash;
}
__attribute__((weak)) void StubGetBonePos(void*, CVector& out,
                                          uint32, bool)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
__attribute__((weak)) void StubGetBonePos(void*, CVector& out,
                                          uint32, bool) {
    out = g_bonePos;
}
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void*) { return g_pad.b; }
__attribute__((weak)) int16 StubPadGetWeapon(void*, void*, bool)
    asm("_ZN4CPad9GetWeaponEP4CPedb");
__attribute__((weak)) int16 StubPadGetWeapon(void*, void*,
                                             bool) {
    return g_padWeapon;
}
__attribute__((weak)) bool StubCanLeanOut(const void*, void*)
    asm("_ZNK8CVehicle13CanPedLeanOutEP4CPed");
__attribute__((weak)) bool StubCanLeanOut(const void*, void*) {
    return g_canLeanOut;
}
__attribute__((weak)) void StubSetWindow(void*, uint8 window)
    asm("_ZN8CVehicle17SetWindowOpenFlagEh");
__attribute__((weak)) void StubSetWindow(void*, uint8 window) {
    ++g_setWindow;
    g_lastWindow = window;
}
__attribute__((weak)) void StubWeaponFire(void*, void*,
                                          CVector* dst,
                                          CVector*, void* target,
                                          CVector* coords,
                                          CVector* extra)
    asm("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_");
__attribute__((weak)) void StubWeaponFire(void*, void*,
                                          CVector* dst, CVector*,
                                          void* target,
                                          CVector* coords,
                                          CVector* extra) {
    ++g_fire;
    g_fireSrc = *dst;
    g_fireExtra = *extra;
    g_fireTarget = target;
    g_fireCoordsNull = coords == nullptr;
}
__attribute__((weak)) void StubWeaponUpdate(void*, void*)
    asm("_ZN7CWeapon6UpdateEP4CPed");
__attribute__((weak)) void StubWeaponUpdate(void*, void*) {
    ++g_weaponUpdate;
}
__attribute__((weak)) void StubRequestModel(int32 model, int32)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model, int32) {
    ++g_requestModel;
    g_lastRequestModel = model;
}
__attribute__((weak)) void StubAllocateMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void* entity) {
    ++g_allocateMatrix;
    Put<void*>(entity, 0x18, g_targetMatrix.b);
}
__attribute__((weak)) void StubUpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubUpdateMatrix(const void*, void*) {
    ++g_updateMatrix;
}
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
__attribute__((weak)) void StubSetDeleteCb(void*, void*, void*)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCb(void*, void*, void*) {
    ++g_deleteCb;
}
__attribute__((weak)) void StubSetCurrentTime(void*, float)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
__attribute__((weak)) void StubSetCurrentTime(void*, float) {
    ++g_setCurrentTime;
}
__attribute__((weak)) void* StubBlendAnimation(void*, int32,
                                               int32 id, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void*, int32,
                                               int32 id, float) {
    ++g_blendAnim;
    return NewAnim(id);
}
__attribute__((weak)) const char* StubGetAnimBlockName(int32)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
__attribute__((weak)) const char* StubGetAnimBlockName(int32) {
    return "block";
}
__attribute__((weak)) void* StubGetAnimationBlock(const char*)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubGetAnimationBlock(const char*) {
    return animBlocks + 2 * 0x20;
}
__attribute__((weak)) void StubAddBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddBlockRef(int32 block) {
    ++g_addBlockRef;
    g_lastBlockRef = block;
}
__attribute__((weak)) void StubRemoveBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveBlockRef(int32 block) {
    ++g_removeBlockRef;
    g_lastBlockRef = block;
}
__attribute__((weak)) void StubTwoPlayerAim(void*, CVector& out)
    asm("_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector");
__attribute__((weak)) void StubTwoPlayerAim(void*,
                                            CVector& out) {
    out = g_twoPlayerVec;
}
__attribute__((weak)) bool StubIsCoop()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
__attribute__((weak)) bool StubIsCoop() { return g_coop; }
__attribute__((weak)) void StubSetWeaponMode(void*, int16,
                                             int16, int16)
    asm("_ZN7CCamera22SetNewPlayerWeaponModeEsss");
__attribute__((weak)) void StubSetWeaponMode(void*, int16,
                                             int16, int16) {}
__attribute__((weak)) void StubFind3rdPerson(void*, float,
                                             CVector,
                                             CVector& out1,
                                             CVector& out2)
    asm("_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_");
__attribute__((weak)) void StubFind3rdPerson(void*, float,
                                             CVector,
                                             CVector& out1,
                                             CVector& out2) {
    out1 = CVector(1, 2, 3);
    out2 = CVector(4, 5, 6);
}
__attribute__((weak)) bool StubLosClear(const CVector&,
                                        const CVector&, bool,
                                        bool, bool, bool, bool,
                                        bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool StubLosClear(const CVector&,
                                        const CVector&, bool,
                                        bool, bool, bool, bool,
                                        bool, bool) {
    ++g_losClear;
    return g_losResult;
}
__attribute__((weak)) float StubRadianAngle(float x1, float y1,
                                            float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadianAngle(float x1, float y1,
                                            float x2, float y2) {
    return std::atan2(x2 - x1, y2 - y1);
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saveBytes.insert(g_saveBytes.end(), bytes, bytes + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_loadBytes.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
__attribute__((weak)) void* StubPoolsGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubPoolsGetPed(int32) {
    return g_poolEntity;
}
__attribute__((weak)) void* StubPoolsGetVehicle(int32)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubPoolsGetVehicle(int32) {
    return g_poolEntity;
}
__attribute__((weak)) CVector StubMatrixTimesVector(
    const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMatrixTimesVector(
    const void* matrix, const CVector& vec) {
    const CVector& pos = Get<CVector>(matrix, 0x30);
    return CVector(pos.x + vec.x, pos.y + vec.y, pos.z + vec.z);
}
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
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
void* StubGetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32, int8) { return g_weaponInfoPtr; }
void* StubGetHierarchy(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* StubGetHierarchy(void*) { return g_hierarchy.b; }
int32 StubHAnimIndex(void*, int32)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 StubHAnimIndex(void*, int32) { return 1; }
void* StubHAnimMatrices(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* StubHAnimMatrices(void*) { return g_hierarchy.b; }
void StubTransformPoints(CVector* out, const CVector* in,
                         int32, const void*)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void StubTransformPoints(CVector* out, const CVector* in, int32,
                         const void*) {
    *out = *in;
}
void StubPointGun(void*, float angle, float pitch, bool flag,
                  float blend)
    asm("_ZN6CPedIK19PointGunInDirectionEffbf");
void StubPointGun(void*, float angle, float pitch, bool flag,
                  float blend) {
    ++g_pointGun;
    g_pointAngle = angle;
    g_pointPitch = pitch;
    g_pointFlag = flag;
    g_pointBlend = blend;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_addFence; }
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
} // extern "C"

namespace {

void SetupAnimGroups(int32 group, int32 blockIndex,
                     bool loaded) {
    static Raw groups;
    std::memset(groups.b, 0, sizeof(groups.b));
    std::memset(animBlocks, 0, sizeof(animBlocks));
    animAssocGroups = groups.b;
    Put<void*>(groups.b, group * 0x20,
               animBlocks + blockIndex * 0x20);
    animBlocks[blockIndex * 0x20 + 0x10] = loaded ? 1 : 0;
}

void TestCtorDtorClone() {
    ResetAll();
    const CVector coords(1, 2, 3);
    {
        CTaskSimpleGangDriveBy task(Target(), &coords, 30.0f,
                                    50, 2, true);
        assert(g_registerRef == 1);
        assert(!task.m_bIsFinished && !task.m_bAnimsReferenced);
        assert(task.m_bSeatRHS && task.m_bLOSBlocked);
        assert(task.m_nNextCommand == 1);
        assert(task.m_nLastCommand == 0);
        assert(task.m_nBurstShots == -1);
        assert(task.m_nDrivebyStyle == 2);
        assert(task.m_nFrequencyPercentage == 50);
        assert(task.m_nFakeShootDirn == -1);
        assert(task.m_nAttackTimer == -1);
        assert(task.m_nRequiredAnim == 0xBF);
        assert(task.m_nRequiredAnimGroup == 0);
        assert(Near(task.m_fAbortRange, 30.0f));
        assert(Near(task.m_vecCoords.x, 1.0f));
        assert(task.GetTaskType() == 1022);
        task.m_bFromScriptCommand = true;
        CTask* clone = task.Clone();
        auto* copy =
            static_cast<CTaskSimpleGangDriveBy*>(clone);
        assert(copy->m_bFromScriptCommand);
        assert(copy->m_nDrivebyStyle == 2);
        assert(copy->m_pTargetEntity == Target());
        delete clone;
    }
    assert(g_cleanUpRef == 2);
    // Null coords/target.
    CTaskSimpleGangDriveBy task(nullptr, nullptr, 5.0f, 0, 0,
                                false);
    assert(Near(task.m_vecCoords.x, 0.0f));
    // Finish callback only clears a matching anim.
    void* anim = NewAnim(0xE7);
    task.m_pAnim =
        static_cast<CAnimBlendAssociation*>(anim);
    CTaskSimpleGangDriveBy::FinishAnimGangDriveByCB(
        reinterpret_cast<CAnimBlendAssociation*>(g_hierarchy.b),
        &task);
    assert(task.m_pAnim != nullptr);
    CTaskSimpleGangDriveBy::FinishAnimGangDriveByCB(
        task.m_pAnim, &task);
    assert(task.m_pAnim == nullptr);
    // Destructor removes the anim block ref.
    SetupAnimGroups(0x48, 3, true);
    task.m_nRequiredAnimGroup =
        static_cast<AssocGroupId>(0x48);
    task.m_bAnimsReferenced = true;
    task.m_pAnim =
        static_cast<CAnimBlendAssociation*>(anim);
    task.~CTaskSimpleGangDriveBy();
    assert(g_removeBlockRef == 1 && g_lastBlockRef == 3);
    assert(g_deleteCb == 1);
    // Placement-new back so the implicit dtor is harmless.
    ::new (&task) CTaskSimpleGangDriveBy(nullptr, nullptr, 0.0f,
                                       0, 0, false);
}

void TestMakeAbortable() {
    ResetAll();
    CTaskSimpleGangDriveBy task(Target(), nullptr, 30.0f, 50,
                                0, false);
    assert(!task.MakeAbortable(Ped(), 0, nullptr));
    assert(task.m_nNextCommand == 6);
    assert(!task.MakeAbortable(Ped(), 3, nullptr));
    // Damage event with a zero field blocks the abort.
    const CEvent* event =
        reinterpret_cast<const CEvent*>(g_event.b);
    assert(!task.MakeAbortable(Ped(), 1, event));
    Put<uint8>(g_event.b, 0x48, 1);
    Put<uint8>(g_event.b, 0xD, 1);
    SetupAnimGroups(0x48, 2, true);
    task.m_nRequiredAnimGroup =
        static_cast<AssocGroupId>(0x48);
    task.m_nRequiredAnim = static_cast<AnimationId>(0xE7);
    task.m_pAnim = static_cast<CAnimBlendAssociation*>(
        NewAnim(0xE7));
    g_isPlayer = true;
    assert(task.MakeAbortable(Ped(), 1, event));
    assert(task.m_bIsFinished);
    assert(task.m_nNextCommand == 7);
    assert(task.m_nLastCommand == 7);
    assert(task.m_pAnim == nullptr);
    assert(Get<uint16>(g_playerData.b, 0x48) & 8);
    assert(Get<uint8>(g_playerInfo.b, 0x18F) == 1);
    // Priority 2 slams the blend delta to -1000.
    ResetAll();
    SetupAnimGroups(0x48, 2, true);
    CTaskSimpleGangDriveBy task2(Target(), nullptr, 30.0f, 50,
                                 0, false);
    task2.m_nRequiredAnimGroup =
        static_cast<AssocGroupId>(0x48);
    task2.m_nRequiredAnim = static_cast<AnimationId>(0xE7);
    void* anim = NewAnim(0xE7);
    Put<uint16>(anim, 0x46, 1); // playing: delta kept
    task2.m_pAnim =
        static_cast<CAnimBlendAssociation*>(anim);
    assert(task2.MakeAbortable(Ped(), 2, nullptr));
    assert(Near(Get<float>(anim, 0x34), -1000.0f));
}

void TestManageAnim() {
    ResetAll();
    SetupAnimGroups(0x48, 2, false);
    CTaskSimpleGangDriveBy task(Target(), nullptr, 30.0f, 50,
                                0, false);
    task.m_nRequiredAnimGroup =
        static_cast<AssocGroupId>(0x48);
    assert(!task.ManageAnim(Ped()));
    assert(g_requestModel == 1);
    assert(g_lastRequestModel == 2 + 0x63E7);
    // Loaded, but no required anim and no anim: the quirk
    // return is the block index as a bool.
    SetupAnimGroups(0x48, 2, true);
    assert(task.ManageAnim(Ped()));
    assert(g_addBlockRef == 1 && task.m_bAnimsReferenced);
    // Blend a fresh anim; burst shots seeded by rand().
    task.m_nRequiredAnim = static_cast<AnimationId>(0xE7);
    task.m_bInWeaponRange = true;
    task.m_nNextCommand = 3;
    task.m_nBurstShots = 0;
    task.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    const float fraction = PeekRandFraction(42);
    assert(task.ManageAnim(Ped()));
    assert(g_blendAnim == 1);
    assert(task.m_nLastCommand == 3);
    assert(task.m_nNextCommand == 0);
    assert(task.m_nBurstShots ==
           static_cast<int8>(
               static_cast<int32>(fraction * 8.0f) + 2));
    // Blend amount at/below 0.9 reports not ready.
    Put<float>(task.m_pAnim, 0x30, 0.5f);
    assert(!task.ManageAnim(Ped()));
}

void TestPlayerTarget() {
    ResetAll();
    std::memset(theCamera, 0, 0x1000);
    Put<uint16>(theCamera, 0x186, 0x37);
    Put<CVector>(theCamera, 0x2E0, CVector(0, 1, 0));
    CTaskSimpleGangDriveBy task(Target(), nullptr, 30.0f, 50,
                                0, false);
    task.PlayerTarget(Ped());
    assert(task.m_bInRangeToShoot && task.m_bInWeaponRange);
    // atan2(0,1)=0, vehicle angle 0, quadrant 0 -> 0xE9.
    assert(task.m_nRequiredAnim == 0xE9);
    // Other cam mode: not in range, still weapon range.
    Put<uint16>(theCamera, 0x186, 0x10);
    task.PlayerTarget(Ped());
    assert(!task.m_bInRangeToShoot && task.m_bInWeaponRange);
}

void TestLookForTargetAndLos() {
    ResetAll();
    CTaskSimpleGangDriveBy task(Target(), nullptr, 30.0f, 50,
                                0, false);
    task.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    timerMs = 1000;
    task.m_nLOSCheckTime = 0;
    const float fraction = PeekRandFraction(7);
    task.LookForTarget(Ped());
    // Target 10m to the left: diff pi/2, style 0 -> fake 1.
    assert(task.m_nRequiredAnim == 0xE7);
    assert(task.m_bInRangeToShoot);
    assert(task.m_bInWeaponRange);
    assert(task.m_bReachedAbortRange);
    assert(task.m_nLOSCheckTime ==
           1000 + static_cast<uint32>(static_cast<int32>(
                      fraction * 500.0f)) +
               0x6D6);
    // Blocked LOS on the next check.
    g_losResult = false;
    timerMs = task.m_nLOSCheckTime + 1;
    task.LookForTarget(Ped());
    assert(!task.m_bInRangeToShoot);
    assert(task.m_bLOSBlocked);
    // Dead target aborts.
    ResetAll();
    Put<float>(g_target.b, 0x6AC, 0.0f);
    CTaskSimpleGangDriveBy task2(Target(), nullptr, 30.0f, 50,
                                 0, false);
    task2.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task2.LookForTarget(Ped());
    assert(task2.m_nNextCommand == 7);
}

void TestFireAndAim() {
    ResetAll();
    modelInfoPtrs[400] = g_modelInfo.b;
    const CVector coords(1, 0, 0);
    CTaskSimpleGangDriveBy task(Target(), &coords, 30.0f, 50,
                                0, false);
    task.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task.m_pAnim = static_cast<CAnimBlendAssociation*>(
        NewAnim(0xE7));
    task.FireGun(Ped());
    assert(g_fire == 1 && g_gunFlash == 1);
    assert(g_fireTarget == g_target.b);
    assert(!g_fireCoordsNull);
    assert(Get<int32>(g_ped.b, 0x698) & 1);
    // Player in a non-aim cam mode does not fire.
    ResetAll();
    modelInfoPtrs[400] = g_modelInfo.b;
    std::memset(theCamera, 0, 0x1000);
    Put<uint16>(theCamera, 0x186, 0x10);
    g_isPlayer = true;
    CTaskSimpleGangDriveBy task2(Target(), nullptr, 30.0f, 50,
                                 0, false);
    task2.m_pWeaponInfo =
        reinterpret_cast<CWeaponInfo*>(g_weaponInfo.b);
    task2.FireGun(Ped());
    assert(g_fire == 0);
    // Aim: anim 0xE7 rotates by -pi/2 and sets the flag.
    ResetAll();
    CTaskSimpleGangDriveBy task3(Target(), nullptr, 30.0f, 50,
                                 0, false);
    task3.m_pAnim = static_cast<CAnimBlendAssociation*>(
        NewAnim(0xE7));
    task3.AimGun(Ped());
    assert(g_pointGun == 1);
    assert(g_pointFlag);
    assert(Near(g_pointBlend, -1.0f));
    assert(!(Get<int32>(g_ped.b, 0x698) & 4));
}

void TestProcessPed() {
    ResetAll();
    SetupAnimGroups(0x48, 2, true);
    // Passenger in the front-right seat slot.
    Put<int32>(g_weaponInfo.b, 0, 1); // gate field (TERAMATI)
    Put<void*>(g_vehicle.b, 0x5A8, g_ped.b);
    Put<float>(g_vehicle.b, 0x68, 1.0f); // moving: Say 31
    CTaskSimpleGangDriveBy task(Target(), nullptr, 30.0f, 50,
                                0, false);
    timerMs = 5000;
    task.m_nLOSCheckTime = 1; // due: LOS check runs clear
    std::srand(3);
    assert(!task.ProcessPed(Ped()));
    assert(task.m_nRequiredAnimGroup == 0x48);
    assert(task.m_bSeatRHS);
    assert(g_setWindow == 1 && g_lastWindow == 8);
    assert(g_addWeaponModel == 1);
    assert(g_blendAnim == 1);
    assert(task.m_nLastCommand == 1);
    assert(task.m_nNextCommand == 3); // in range, freq != 0
    assert(g_pointGun == 1);          // AimGun ran
    assert(g_say == 1 && g_lastSayId == 31);
    assert(Get<uint64>(g_ped.b, 0x58C) &
           0x10000000000000ull);
    // Weapon info type 1 + finished -> done.
    ResetAll();
    Put<int32>(g_weaponInfo.b, 0, 1);
    CTaskSimpleGangDriveBy task2(Target(), nullptr, 30.0f, 50,
                                 0, false);
    task2.m_bIsFinished = true;
    assert(task2.ProcessPed(Ped()));
    // Other weapon types finish immediately too.
    Put<int32>(g_weaponInfo.b, 0, 22);
    CTaskSimpleGangDriveBy task3(Target(), nullptr, 30.0f, 50,
                                 0, false);
    assert(task3.ProcessPed(Ped()));
}

void TestSerializeCreate() {
    ResetAll();
    const CVector coords(1, 2, 3);
    CTaskSimpleGangDriveBy task(Target(), &coords, 30.0f, 50,
                                2, true);
    useDataFence = 1;
    task.Serialize();
    assert(g_addFence > 0);
    // Feed the saved bytes back, skipping fence markers the
    // way the loader does (2 bytes before each value).
    g_loadBytes.clear();
    // CreateTask does not load the task type (the caller
    // consumed it, TERAMATI), so skip those 4 saved bytes.
    std::size_t pos = 4;
    auto pushValue = [&](std::size_t size) {
        g_loadBytes.push_back(0);
        g_loadBytes.push_back(0);
        for (std::size_t i = 0; i < size; ++i)
            g_loadBytes.push_back(g_saveBytes[pos++]);
    };
    pushValue(4);  // target type
    pushValue(4);  // pool ref
    pushValue(12); // coords
    pushValue(4);  // abort range
    pushValue(1);  // frequency
    pushValue(1);  // style
    pushValue(1);  // seat RHS
    assert(pos == g_saveBytes.size());
    CTask* created = CTaskSimpleGangDriveBy::CreateTask();
    auto* copy = static_cast<CTaskSimpleGangDriveBy*>(created);
    assert(copy->m_pTargetEntity == Target());
    assert(Near(copy->m_vecCoords.y, 2.0f));
    assert(Near(copy->m_fAbortRange, 30.0f));
    assert(copy->m_nFrequencyPercentage == 50);
    assert(copy->m_nDrivebyStyle == 2);
    assert(copy->m_bSeatRHS);
    delete created;
    useDataFence = 0;
}

} // namespace

int main() {
    TestCtorDtorClone();
    TestMakeAbortable();
    TestManageAnim();
    TestPlayerTarget();
    TestLookForTargetAndLos();
    TestFireAndAim();
    TestProcessPed();
    TestSerializeCreate();
    std::printf("test_task_simple_gang_drive_by: ok\n");
    return 0;
}
