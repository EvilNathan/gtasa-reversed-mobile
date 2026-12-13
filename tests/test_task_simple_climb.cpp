// Host tests for CTaskSimpleClimb
// (source/game/Task/TaskSimpleClimb.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the rest are strong and live only
// here. No libc/libm/std::/global new/delete stubs; the base
// class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleClimb.h"

namespace {
int g_registerRef = 0;
int g_cleanUpRef = 0;
int g_condition = 0;
int g_blendAnim = 0;
int g_lastBlendGroup = -1;
int g_lastBlendId = -1;
float g_lastBlendDelta = 0.0f;
int g_deleteCb = 0;
void* g_lastDeleteCbFn = nullptr;
int g_sayId = -1;
bool g_isPlayer = false;
int g_removeVolumes = 0;
int g_allocData[8] = {};
int g_sphereSet = 0;
float g_fatModifier = 2.0f;
int g_fatAbility = -999;
int g_processColHits = 0;
int g_processColCalls = 0;
bool g_canClimb = true;
bool g_verticalHit = false;
float g_verticalZ = 0.0f;
int g_eventAdd = 0;
int g_serializeError[2] = {-1, -1};
std::vector<char> g_saved;
std::vector<char> g_load;
std::size_t g_loadPos = 0;
void* g_poolEnt = nullptr;
int g_padJump = 0;
int g_padAuto = 0;
int g_padAbort = 0;
int g_padJustDown = 0;
char g_pad[64];
char g_eventGroup[64];
void* g_modelInfos[256];
char g_modelInfo[0x40];
char g_entColModel[0x40];
char g_entColData[0x58];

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

Raw g_hierarchy;
Raw g_anims[64];
int g_animCount = 0;
void* NewAnim(int id = 0) {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<void*>(anim.b, 0x28, g_hierarchy.b);
    Put<float>(g_hierarchy.b, 0x18, 10.0f);
    Put<float>(anim.b, 0x30, 1.0f);
    Put<uint16>(anim.b, 0x46, 1);
    Put<int16>(anim.b, 0x44, static_cast<int16>(id));
    return anim.b;
}
void MakeMatrix(Raw& m, CVector pos) {
    std::memset(m.b, 0, 0x50);
    Put<CVector>(m.b, 0x00, CVector(1, 0, 0));
    Put<CVector>(m.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(m.b, 0x20, CVector(0, 0, 1));
    Put<CVector>(m.b, 0x30, pos);
}
void MakePed(Raw& ped, Raw& matrix, CVector pos) {
    std::memset(ped.b, 0, sizeof(ped.b));
    MakeMatrix(matrix, pos);
    Put<void*>(ped.b, 0x18, matrix.b);
    Put<CVector>(ped.b, 0x8, pos);
    Put<uint8>(ped.b, 0x5A, 3);
    Put<float>(ped.b, 0x6AC, 100.0f);
    static Raw intelligence;
    Put<void*>(ped.b, 0x538, intelligence.b);
}
void MakeEnt(Raw& ent, Raw& matrix, int type, CVector pos) {
    std::memset(ent.b, 0, sizeof(ent.b));
    MakeMatrix(matrix, pos);
    Put<void*>(ent.b, 0x18, matrix.b);
    Put<CVector>(ent.b, 0x8, pos);
    Put<uint8>(ent.b, 0x5A, static_cast<uint8>(type));
    Put<uint64>(ent.b, 0x28, 1);
    Put<int16>(ent.b, 0x32, 7);
}
void ResetCounts() {
    g_registerRef = g_cleanUpRef = g_condition = g_blendAnim = 0;
    g_deleteCb = g_removeVolumes = g_sphereSet = 0;
    g_sayId = -1;
    g_isPlayer = false;
    g_processColCalls = 0;
    g_eventAdd = 0;
    g_saved.clear();
    g_padJump = g_padAuto = g_padAbort = g_padJustDown = 0;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1234;
char worldSectors[120 * 120 * 16] asm("_ZN6CWorld11ms_aSectorsE");
char worldRepeatSectors[256 * 24]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
uint16 worldScanCode asm("_ZN6CWorld19ms_nCurrentScanCodeE") = 0;
char worldTempColPts[0x200] asm("_ZN6CWorld13m_aTempColPtsE");
void** modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE") =
    g_modelInfos;
char surfaceInfos[64] asm("g_surfaceInfos");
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
bool StubCondition(uint32 id)
    asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj");
bool StubCondition(uint32 id) {
    ++g_condition;
    assert(id == 0x400);
    return false;
}
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) {}
void StubEventCtor(void*) asm("_ZN22CEventEditableResponseC2Ev");
void StubEventCtor(void*) {}
void StubEventDtor(void*) asm("_ZN22CEventEditableResponseD2Ev");
void StubEventDtor(void*) {}
void* StubEventGroup() asm("_Z19GetEventGlobalGroupv");
void* StubEventGroup() { return g_eventGroup; }
void StubEventAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventAdd(void*, void*, bool) { ++g_eventAdd; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {}
void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSave(void* data, int32 size) {
    const char* p = static_cast<char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
int32 StubPoolObjRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubPoolObjRef(void*) { return 42; }
void* StubPoolsGetPed(int32) asm("_ZN6CPools6GetPedEi");
void* StubPoolsGetPed(int32) { return g_poolEnt; }
void* StubPoolsGetVehicle(int32) asm("_ZN6CPools10GetVehicleEi");
void* StubPoolsGetVehicle(int32) { return g_poolEnt; }
void* StubPoolsGetObject(int32) asm("_ZN6CPools9GetObjectEi");
void* StubPoolsGetObject(int32) { return g_poolEnt; }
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
__attribute__((weak)) void* StubGetColModel(void*)
    asm("_ZN7CEntity11GetColModelEv");
__attribute__((weak)) void* StubGetColModel(void*) {
    return g_entColModel;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void StubSetMoveState(void*, int)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int) {}
__attribute__((weak)) void StubSay(void*, uint16 id, uint32, float,
                                    uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32, float,
                                    uint8, uint8, uint8) {
    g_sayId = id;
}
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void*) { return g_pad; }
__attribute__((weak)) bool StubPadJump(void*)
    asm("_ZN4CPad7GetJumpEv");
__attribute__((weak)) bool StubPadJump(void*) { return g_padJump; }
__attribute__((weak)) bool StubPadAuto(void*)
    asm("_ZN4CPad12GetAutoClimbEv");
__attribute__((weak)) bool StubPadAuto(void*) { return g_padAuto; }
__attribute__((weak)) bool StubPadJustDown(void*)
    asm("_ZN4CPad12JumpJustDownEv");
__attribute__((weak)) bool StubPadJustDown(void*) {
    return g_padJustDown;
}
__attribute__((weak)) bool StubPadAbort(void*)
    asm("_ZN4CPad13GetAbortClimbEv");
__attribute__((weak)) bool StubPadAbort(void*) {
    return g_padAbort;
}
__attribute__((weak)) void StubSetDeleteCb(void*, void* fn, void*)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCb(void*, void* fn, void*) {
    ++g_deleteCb;
    g_lastDeleteCbFn = fn;
}
__attribute__((weak)) void* StubBlendAnimation(void*, int group,
                                                int id, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void*, int group,
                                                int id,
                                                float delta) {
    ++g_blendAnim;
    g_lastBlendGroup = group;
    g_lastBlendId = id;
    g_lastBlendDelta = delta;
    return NewAnim(id);
}
__attribute__((weak)) float StubFatModifier(int ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
__attribute__((weak)) float StubFatModifier(int ability) {
    g_fatAbility = ability;
    return g_fatModifier;
}
__attribute__((weak)) void StubAllocateMatrix(void*)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void*) {}
__attribute__((weak)) void StubUpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubUpdateMatrix(const void*, void*) {}
__attribute__((weak)) void StubMatrixAssign(void* self,
                                             const void* other)
    asm("_ZN7CMatrixaSERKS_");
__attribute__((weak)) void StubMatrixAssign(void* self,
                                             const void* other) {
    std::memcpy(self, other, 0x40);
}
__attribute__((weak)) void StubSetTranslateOnly(void* m, float x,
                                                 float y, float z)
    asm("_ZN7CMatrix16SetTranslateOnlyEfff");
__attribute__((weak)) void StubSetTranslateOnly(void* m, float x,
                                                 float y, float z) {
    Put<CVector>(m, 0x30, CVector(x, y, z));
}
__attribute__((weak)) void StubSetRotate(void* m, float, float,
                                          float)
    asm("_ZN7CMatrix9SetRotateEfff");
__attribute__((weak)) void StubSetRotate(void* m, float, float,
                                          float) {
    Put<CVector>(m, 0x30, CVector(0, 0, 0));
}
__attribute__((weak)) void StubMatrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void StubMatrixDtor(void*) {}
__attribute__((weak)) int32 StubProcessColModels(
    const void*, void*, const void*, void*, void*, void*, float*,
    bool)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
__attribute__((weak)) int32 StubProcessColModels(
    const void*, void*, const void*, void*, void*, void*, float*,
    bool) {
    ++g_processColCalls;
    return g_processColHits;
}
__attribute__((weak)) void StubColSphereSet(void*, float,
                                             const CVector&, uint8,
                                             uint8, uint8)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
__attribute__((weak)) void StubColSphereSet(void*, float,
                                             const CVector&, uint8,
                                             uint8, uint8) {
    ++g_sphereSet;
}
__attribute__((weak)) void StubSphereSet(void* s, float r,
                                          const CVector& c)
    asm("_ZN7CSphere3SetEfRK7CVector");
__attribute__((weak)) void StubSphereSet(void* s, float r,
                                          const CVector& c) {
    Put<CVector>(s, 0, c);
    Put<float>(s, 0xC, r);
}
__attribute__((weak)) void StubBoxSet(void* b, const CVector& mn,
                                       const CVector& mx)
    asm("_ZN4CBox3SetERK7CVectorS2_");
__attribute__((weak)) void StubBoxSet(void* b, const CVector& mn,
                                       const CVector& mx) {
    Put<CVector>(b, 0, mn);
    Put<CVector>(b, 0xC, mx);
}
__attribute__((weak)) void StubAllocateData(void* model, int32 n,
                                             int32, int32, int32,
                                             int32, bool)
    asm("_ZN9CColModel12AllocateDataEiiiiib");
__attribute__((weak)) void StubAllocateData(void* model, int32 n,
                                             int32, int32, int32,
                                             int32, bool) {
    g_allocData[g_removeVolumes % 8] = n;
    static char datas[8][0x58];
    static char arrays[8][0x400];
    static int idx = 0;
    char* data = datas[idx % 8];
    std::memset(data, 0, 0x58);
    Put<uint16>(data, 0, static_cast<uint16>(n));
    Put<void*>(data, 0x8, arrays[idx % 8]);
    ++idx;
    Put<void*>(model, 0x30, data);
}
__attribute__((weak)) void StubRemoveVolumes(void*)
    asm("_ZN9CColModel22RemoveCollisionVolumesEv");
__attribute__((weak)) void StubRemoveVolumes(void*) {
    ++g_removeVolumes;
}
__attribute__((weak)) void* StubGetTaskSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
__attribute__((weak)) void* StubGetTaskSwim(const void*) {
    return nullptr;
}
__attribute__((weak)) void StubApplyMoveForce(void*, CVector)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubApplyMoveForce(void*, CVector) {}
__attribute__((weak)) void StubClearScanCodes()
    asm("_ZN6CWorld14ClearScanCodesEv");
__attribute__((weak)) void StubClearScanCodes() {}
__attribute__((weak)) bool StubProcessVerticalLine(
    const CVector&, float, void* colPoint, void**, bool, bool,
    bool, bool, bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool StubProcessVerticalLine(
    const CVector&, float, void* colPoint, void**, bool, bool,
    bool, bool, bool, bool, void*) {
    Put<float>(colPoint, 0x8, g_verticalZ);
    return g_verticalHit;
}
__attribute__((weak)) bool StubCanClimb(void*, uint32)
    asm("_ZN14SurfaceInfos_c8CanClimbEj");
__attribute__((weak)) bool StubCanClimb(void*, uint32) {
    return g_canClimb;
}
__attribute__((weak)) int32 StubPoolPedRef(void*)
    asm("_Z14GettPoolPedRefP4CPed");
__attribute__((weak)) int32 StubPoolPedRef(void*) { return 11; }
__attribute__((weak)) int32 StubPoolVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
__attribute__((weak)) int32 StubPoolVehicleRef(void*) {
    return 22;
}
__attribute__((weak)) void StubColModelCtor(void*)
    asm("_ZN9CColModelC1Ev");
__attribute__((weak)) void StubColModelCtor(void* p) {
    std::memset(p, 0, 0x38);
}
__attribute__((weak)) void StubColModelDtor(void*)
    asm("_ZN9CColModelD1Ev");
__attribute__((weak)) void StubColModelDtor(void*) {}
} // extern "C"

// C++-linkage externals (asm labels in the .cpp).
CVector StubBoundCentre(const void*)
    asm("_ZNK7CEntity14GetBoundCentreEv");
__attribute__((weak)) CVector StubBoundCentre(const void* e) {
    const void* m = Get<void*>(e, 0x18);
    return m ? Get<CVector>(m, 0x30) : Get<CVector>(e, 0x8);
}
CVector StubMatrixVec(const void*, const CVector&)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMatrixVec(const void* m,
                                             const CVector& v) {
    const CVector& r = Get<CVector>(m, 0x00);
    const CVector& u = Get<CVector>(m, 0x10);
    const CVector& a = Get<CVector>(m, 0x20);
    const CVector& p = Get<CVector>(m, 0x30);
    return CVector(r.x * v.x + u.x * v.y + a.x * v.z + p.x,
                   r.y * v.x + u.y * v.y + a.y * v.z + p.y,
                   r.z * v.x + u.z * v.y + a.z * v.z + p.z);
}
CVector StubGetSpeed(void*, CVector)
    asm("_ZN9CPhysical8GetSpeedE7CVector");
__attribute__((weak)) CVector StubGetSpeed(void*, CVector v) {
    return v;
}
void* StubInvert(void*, const void*) asm("_Z6InvertRK7CMatrix");
__attribute__((weak)) void* StubInvert(void* out,
                                        const void* m) {
    std::memcpy(out, m, 0x50);
    Put<CVector>(out, 0x30, CVector(0, 0, 0));
    return out;
}

int main() {
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_entColModel, 0, sizeof(g_entColModel));
    std::memset(g_entColData, 0, sizeof(g_entColData));
    Put<void*>(g_modelInfo, 0x30, g_entColModel);
    Put<float>(g_entColModel, 0x24, 5.0f);
    Put<void*>(g_entColModel, 0x30, g_entColData);
    g_modelInfos[7] = g_modelInfo;

    Raw ped, pedMat, ent, entMat;
    MakePed(ped, pedMat, CVector(0, 0, 0));
    MakeEnt(ent, entMat, 1, CVector(0, 1, 0));

    // ctor / dtor / clone / type / speech
    ResetCounts();
    {
        CTaskSimpleClimb task(
            reinterpret_cast<CEntity*>(ent.b), CVector(1, 2, 3),
            0.5f, 9, 3, true);
        assert(g_condition == 1 && g_registerRef == 1);
        assert(!task.m_bIsFinished && task.m_bForceClimb);
        assert(task.m_nHeightForAnim == 3 &&
               task.m_nHeightForPos == 0);
        assert(task.m_nSurfaceType == 9 &&
               task.m_nFallAfterVault == -1);
        assert(task.GetTaskType() == 254);
        g_isPlayer = true;
        task.StartSpeech(reinterpret_cast<CPed*>(ped.b));
        assert(g_sayId == 0x163);
        CTask* clone = task.Clone();
        auto* c = static_cast<CTaskSimpleClimb*>(clone);
        assert(c->m_pClimbEnt ==
               reinterpret_cast<CEntity*>(ent.b));
        assert(Near(c->m_vecHandholdPos.z, 3.0f));
        delete clone;
        // Serialize quirk: saves 254, errors 202 vs 254.
        ResetCounts();
        task.Serialize();
        assert(g_saved.size() == 4);
        assert(Get<int32>(g_saved.data(), 0) == 254);
        assert(g_serializeError[0] == 202 &&
               g_serializeError[1] == 254);
    }
    assert(g_cleanUpRef >= 1);

    // MakeAbortable gate + abort
    {
        CTaskSimpleClimb task(nullptr, CVector(), 0, 0, 2, false);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(
            NewAnim(0x82));
        static void* eventVtable[8];
        static int eventType = 10;
        eventVtable[3] = reinterpret_cast<void*>(
            +[](const void*) { return eventType; });
        Raw event;
        Put<void*>(event.b, 0, eventVtable);
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        eventType = 100;
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        assert(task.m_bIsFinished && !task.m_pAnim);
        assert(Near(Get<CVector>(ped.b, 0x68).z, -0.05f));
    }

    // StartAnim stages
    ResetCounts();
    {
        CTaskSimpleClimb task(nullptr, CVector(), 0, 0, 1, false);
        task.StartAnim(reinterpret_cast<CPed*>(ped.b));
        assert(g_lastBlendId == 0x80 && g_lastBlendDelta == 8.0f);
        assert(task.m_nHeightForPos == 1);
        task.m_nHeightForAnim = 2;
        task.m_nHeightForPos = 0;
        task.StartAnim(reinterpret_cast<CPed*>(ped.b));
        assert(task.m_nHeightForAnim == 3 &&
               task.m_nHeightForPos == 3);
        assert(g_lastBlendId == 0x83);
        assert(!(Get<uint16>(task.m_pAnim, 0x46) & 1));
        task.m_nHeightForAnim = 5;
        Put<uint16>(task.m_pAnim, 0x44, 0x83);
        task.StartAnim(reinterpret_cast<CPed*>(ped.b));
        assert(g_lastBlendId == 0x85 && g_lastBlendDelta == 16.0f);
        assert(task.m_bChangePosition);
        CTaskSimpleClimb::DeleteAnimClimbCB(task.m_pAnim, &task);
        assert(!task.m_pAnim);
    }

    // CreateColModel + Shutdown
    ResetCounts();
    assert(CTaskSimpleClimb::CreateColModel());
    assert(g_sphereSet == 22 + 7 + 6 + 16);
    assert(Near(CTaskSimpleClimb::ms_ClimbColModel.m_sphereBound
                    .m_fRadius,
                2.02f));
    assert(Near(CTaskSimpleClimb::ms_FindEdgeColModel
                    .m_sphereBound.m_vecCentre.y,
                -0.2f));
    CTaskSimpleClimb::Shutdown();
    assert(g_removeVolumes == 4);

    // Scan with empty sectors: nothing found.
    {
        CVector pos;
        float heading = 0;
        uint8 surface = 0;
        assert(!CTaskSimpleClimb::TestForClimb(
            reinterpret_cast<CPed*>(ped.b), pos, heading, surface,
            false));
        CTaskSimpleClimb task(
            reinterpret_cast<CEntity*>(ent.b), CVector(), 0, 0, 3,
            false);
        CVector p(0, 0, 0);
        assert(task.TestForStandUp(
            reinterpret_cast<CPed*>(ped.b), p, 0.0f));
        assert(task.TestForVault(reinterpret_cast<CPed*>(ped.b),
                                 p, 0.0f));
    }

    // Sector list: flat-normal accept, then edge pass.
    {
        struct Node {
            void* ent;
            Node* next;
        };
        Node node{ent.b, nullptr};
        void* listHead = &node;
        std::memset(worldTempColPts, 0, sizeof(worldTempColPts));
        Put<CVector>(worldTempColPts, 0, CVector(0, 1, 2));
        Put<CVector>(worldTempColPts, 0x10, CVector(0, 0, 1));
        Put<uint8>(worldTempColPts, 0x21, 20);
        Put<uint8>(worldTempColPts, 0x23, 33);
        g_processColHits = 2;
        CVector pos(0, 0, 0);
        float heading = 0;
        uint8 surface = 0;
        CEntity* found = CTaskSimpleClimb::ScanToGrabSectorList(
            *reinterpret_cast<CPtrList*>(&listHead),
            reinterpret_cast<CPed*>(ped.b), pos, heading, surface,
            false, false, false);
        assert(found == reinterpret_cast<CEntity*>(ent.b));
        assert(surface == 33 && Near(pos.z, 2.0f));
        assert(g_processColCalls == 2);
        // Blocked piece -> sentinel (CEntity*)1.
        Put<uint16>(ent.b, 0x48, 0);
        Put<uint8>(worldTempColPts, 0x21, 0);
        found = CTaskSimpleClimb::ScanToGrabSectorList(
            *reinterpret_cast<CPtrList*>(&listHead),
            reinterpret_cast<CPed*>(ped.b), pos, heading, surface,
            false, false, false);
        assert(found == reinterpret_cast<CEntity*>(1));
    }

    // ProcessPed: finished, no-ent abort, move-to-target,
    // stand-up completion.
    {
        CTaskSimpleClimb task(nullptr, CVector(), 0, 0, 2, false);
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(task.m_bIsFinished);
    }
    {
        MakePed(ped, pedMat, CVector(0, 0, 0));
        MakeEnt(ent, entMat, 1, CVector(0, 0, 0));
        CTaskSimpleClimb task(
            reinterpret_cast<CEntity*>(ent.b),
            CVector(0, 0.4f, 1.1f), 0.0f, 0, 2, false);
        task.m_nHeightForPos = 2;
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(
            NewAnim(0x82));
        Put<float>(task.m_pAnim, 0x38, 5.0f);
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        // target = handhold + hanging offset (0,0.4-0.4,0)
        assert(Near(Get<CVector>(ped.b, 0x68).y, 0.0f));
        // changedPos at stage 4 finishes with a sound event.
        g_isPlayer = true;
        task.m_nHeightForAnim = 4;
        task.m_bChangePosition = true;
        Put<float>(task.m_pAnim, 0x30, 1.0f);
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(task.m_bIsFinished);
        assert(g_eventAdd == 1);
    }

    // Camera target lerp + stick modifier.
    {
        CTaskSimpleClimb task(
            reinterpret_cast<CEntity*>(ent.b), CVector(0, 0, 0),
            0.0f, 0, 3, false);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(
            NewAnim(0x84));
        CVector out;
        task.GetCameraTargetPos(reinterpret_cast<CPed*>(ped.b),
                                out);
        assert(Near(out.y, 0.15f) && Near(out.z, 1.0f));
        Put<uint16>(task.m_pAnim, 0x44, 0x85);
        task.m_nFallAfterVault = -1;
        g_verticalHit = true;
        g_verticalZ = -2.0f;
        float a = 0.0f, b = 0, c = 0, d = 0;
        task.GetCameraStickModifier(
            reinterpret_cast<CPed*>(ped.b), a, b, c, d);
        assert(task.m_nFallAfterVault >= 0);
        assert(c <= 0.0f);
    }

    // CreateTask from the load buffer (ped ref).
    {
        g_poolEnt = ent.b;
        g_load.clear();
        g_loadPos = 0;
        auto push = [](const void* p, std::size_t n) {
            const char* c = static_cast<const char*>(p);
            g_load.insert(g_load.end(), c, c + n);
        };
        int32 type = 3, ref = 11;
        CVector pos(4, 5, 6);
        float heading = 1.5f;
        uint8 surface = 7;
        int8 height = 2;
        bool force = true;
        push(&type, 4);
        push(&ref, 4);
        push(&pos, sizeof(pos));
        push(&heading, 4);
        push(&surface, 1);
        push(&height, 1);
        push(&force, 1);
        CTask* created = CTaskSimpleClimb::CreateTask();
        auto* task = static_cast<CTaskSimpleClimb*>(created);
        assert(task->m_pClimbEnt ==
               reinterpret_cast<CEntity*>(ent.b));
        assert(Near(task->m_vecHandholdPos.y, 5.0f));
        assert(task->m_bForceClimb);
        delete created;
    }

    std::printf("test_task_simple_climb OK\n");
    return 0;
}
