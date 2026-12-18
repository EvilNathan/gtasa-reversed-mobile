// Host tests for CTaskSimpleJump
// (source/game/Task/TaskSimpleJump.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the rest are strong and live only
// here. No libc/libm/std::/global new/delete stubs; the base
// class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleJump.h"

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

Raw g_matrix, g_clump, g_intelligence, g_modelInfo, g_colModel,
    g_colData, g_spheres, g_ground, g_nodeA, g_nodeB, g_hierarchy;
void* g_modelInfos[16] = {};
Raw g_anims[64];
int g_animCount = 0;
void* g_assoc[256] = {};
void* NewAnim(float blend = 0.0f) {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<float>(anim.b, 0x30, blend);
    return anim.b;
}

bool g_isPlayer = false;
void* g_climbResult = nullptr;
int g_testForClimb = 0;
int g_eventType = 0;
void* g_sphereResult = nullptr;
int g_sphereCalls = 0;
CVector g_spherePos;
float g_sphereRadius = 0;
bool g_sphereBools[6] = {};
bool g_slot14Result = false;
int g_slot14Calls = 0;
CVector g_slot14Pos;
float g_slot14Radius = 0;
float g_fatModifier = 1.0f;
int g_fatCalls = 0;
int g_moveForceCalls = 0;
CVector g_moveForce;
bool g_blood = true;
bool g_steep = false;
bool g_allowed = true;
int g_allowedCalls = 0;
int g_blendCalls = 0;
int g_lastBlendGroup = -1, g_lastBlendId = -1;
float g_lastBlendDelta = 0;
void* g_lastBlendResult = nullptr;
int g_finishCb = 0, g_defaultCb = 0;
void* g_lastFinishFn = nullptr;
void* g_lastFinishData = nullptr;
int g_register = 0, g_cleanup = 0;
int g_eventCtor = 0, g_eventDtor = 0, g_eventAdd = 0;
char g_eventCopy[0x38] = {};
int g_shadowCalls = 0;
CVector g_shadowPos[2];
float g_shadowFloats[2][6] = {};
int g_shadowInts[2][5] = {};
CVector g_footPos[2] = {CVector(1, 2, 3), CVector(4, 5, 6)};
int g_transformCalls = 0;
int g_fence = 0;
std::vector<char> g_saved;
int g_serializeError[2] = {-1, -1};
char g_eventGroup[16] = {};
char g_bloodTex[16] = {};

bool Slot14(const void* ped, bool) {
    ++g_slot14Calls;
    g_slot14Pos = Get<CVector>(g_matrix.b, 0x30);
    g_slot14Radius = Get<float>(g_spheres.b, 0xC);
    (void)ped;
    return g_slot14Result;
}
void* g_pedVTable[16] = {};

void MakePed(Raw& ped) {
    std::memset(ped.b, 0, sizeof(ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    // right (1,0,0), forward (0,1,0), up (0,0,1), pos (10,20,30)
    Put<float>(g_matrix.b, 0x00, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x28, 1.0f);
    Put<CVector>(g_matrix.b, 0x30, CVector(10, 20, 30));
    Put<void*>(ped.b, 0x0, g_pedVTable);
    Put<CVector>(ped.b, 0x8, CVector(10, 20, 30));
    Put<void*>(ped.b, 0x18, g_matrix.b);
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<int16>(ped.b, 0x32, 3);
    Put<void*>(ped.b, 0x538, g_intelligence.b);
    Put<void*>(ped.b, 0x5E0, g_nodeA.b);
    Put<void*>(ped.b, 0x5E8, g_nodeB.b);
    Put<int32>(g_nodeA.b, 0x18, 11);
    Put<int32>(g_nodeB.b, 0x18, 22);
    // modelInfo -> colModel -> colData -> 3 spheres
    std::memset(g_spheres.b, 0, sizeof(g_spheres.b));
    for (int i = 0; i < 3; ++i)
        Put<float>(g_spheres.b, i * 0x14 + 0xC, 0.99f);
    Put<float>(g_spheres.b, 0x30, 0.5f); // sphere2 centre z
    std::memset(g_colData.b, 0, sizeof(g_colData.b));
    Put<int16>(g_colData.b, 0x0, 3);
    Put<void*>(g_colData.b, 0x8, g_spheres.b);
    Put<void*>(g_colModel.b, 0x30, g_colData.b);
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    g_modelInfos[3] = g_modelInfo.b;
}
void Reset() {
    g_isPlayer = false;
    g_climbResult = nullptr;
    g_testForClimb = 0;
    g_eventType = 0;
    g_sphereResult = nullptr;
    g_sphereCalls = 0;
    g_slot14Result = false;
    g_slot14Calls = 0;
    g_fatModifier = 1.0f;
    g_fatCalls = 0;
    g_moveForceCalls = 0;
    g_blood = true;
    g_steep = false;
    g_allowed = true;
    g_allowedCalls = 0;
    g_blendCalls = 0;
    g_finishCb = g_defaultCb = 0;
    g_register = g_cleanup = 0;
    g_eventCtor = g_eventDtor = g_eventAdd = 0;
    g_shadowCalls = 0;
    g_transformCalls = 0;
    g_fence = 0;
    g_saved.clear();
    std::memset(g_assoc, 0, sizeof(g_assoc));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
int32 currArea asm("_ZN5CGame8currAreaE") = 0;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 777;
uint8 useDataFence asm("UseDataFence") = 0;
uint8 cheatsActive[128] asm("_ZN6CCheat15m_aCheatsActiveE") = {};
void** modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE") =
    g_modelInfos;
void* bloodPoolTex asm("gpBloodPoolTex") = g_bloodTex;
char surfaceInfos[64] asm("g_surfaceInfos");
void* eventSoundQuietVTable[8] asm("_ZTV16CEventSoundQuiet");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (not reversed yet / RW / serialize) -----------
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
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fence; }
void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSave(void* data, int32 size) {
    const char* p = static_cast<char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
void* StubGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGetEventGlobalGroup() { return g_eventGroup; }
void* StubHierarchy(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* StubHierarchy(void*) { return g_hierarchy.b; }
int32 StubHAnimIndex(void*, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 StubHAnimIndex(void*, int32 id) { return id; }
void* StubMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* StubMatrixArray(void*) {
    static Raw array;
    return array.b;
}
void StubTransform(CVector* out, const CVector*, int32,
                   const void*)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void StubTransform(CVector* out, const CVector*, int32,
                   const void*) {
    *out = g_footPos[g_transformCalls++ % 2];
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubTestForClimb(
    void*, CVector& pos, float& heading, uint8& surface, bool)
    asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb");
__attribute__((weak)) void* StubTestForClimb(void*, CVector& pos,
                                             float& heading,
                                             uint8& surface,
                                             bool) {
    ++g_testForClimb;
    pos = CVector(1, 2, 3);
    heading = 0.5f;
    surface = 9;
    return g_climbResult;
}
__attribute__((weak)) void StubEventCtor(void*)
    asm("_ZN22CEventEditableResponseC2Ev");
__attribute__((weak)) void StubEventCtor(void* self) {
    ++g_eventCtor;
    std::memset(self, 0, 0x18);
}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN22CEventEditableResponseD2Ev");
__attribute__((weak)) void StubEventDtor(void*) { ++g_eventDtor; }
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void** ref) {
    (void)ref;
    ++g_register;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanup;
}
__attribute__((weak)) void StubEventAdd(void*, void* event, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventAdd(void*, void* event,
                                         bool) {
    ++g_eventAdd;
    std::memcpy(g_eventCopy, event, 0x38);
}
__attribute__((weak)) int32 StubEventType(const void*)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
__attribute__((weak)) int32 StubEventType(const void*) {
    return g_eventType;
}
__attribute__((weak)) void* StubSphere(CVector pos, float radius,
                                       void*, bool a, bool b,
                                       bool c, bool d, bool e,
                                       bool f)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
__attribute__((weak)) void* StubSphere(CVector pos, float radius,
                                       void*, bool a, bool b,
                                       bool c, bool d, bool e,
                                       bool f) {
    ++g_sphereCalls;
    g_spherePos = pos;
    g_sphereRadius = radius;
    g_sphereBools[0] = a; g_sphereBools[1] = b;
    g_sphereBools[2] = c; g_sphereBools[3] = d;
    g_sphereBools[4] = e; g_sphereBools[5] = f;
    return g_sphereResult;
}
__attribute__((weak)) CVector StubMatrixMul(const void* matrix,
                                            const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMatrixMul(const void* matrix,
                                            const CVector& vec) {
    const float* m = static_cast<const float*>(matrix);
    return CVector(m[12] + m[0] * vec.x + m[4] * vec.y +
                       m[8] * vec.z,
                   m[13] + m[1] * vec.x + m[5] * vec.y +
                       m[9] * vec.z,
                   m[14] + m[2] * vec.x + m[6] * vec.y +
                       m[10] * vec.z);
}
__attribute__((weak)) void* StubGetAssoc(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void*, uint32 id) {
    return id < 256 ? g_assoc[id] : nullptr;
}
__attribute__((weak)) float StubFat(int32)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
__attribute__((weak)) float StubFat(int32) {
    ++g_fatCalls;
    return g_fatModifier;
}
__attribute__((weak)) void StubMoveForce(void*, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubMoveForce(void*, CVector force) {
    ++g_moveForceCalls;
    g_moveForce = force;
}
__attribute__((weak)) bool StubBlood()
    asm("_ZN13CLocalisation5BloodEv");
__attribute__((weak)) bool StubBlood() { return g_blood; }
__attribute__((weak)) void StubShadow(uint8 type, void*,
                                       CVector* pos, float a,
                                       float b, float c, float d,
                                       int16 bright, uint8 r,
                                       uint8 g, uint8 bl,
                                       float depth, uint32 dur,
                                       float scale)
    asm("_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf");
__attribute__((weak)) void StubShadow(uint8 type, void*,
                                       CVector* pos, float a,
                                       float b, float c, float d,
                                       int16 bright, uint8 r,
                                       uint8 g, uint8 bl,
                                       float depth, uint32 dur,
                                       float scale) {
    const int i = g_shadowCalls++ % 2;
    g_shadowPos[i] = *pos;
    g_shadowFloats[i][0] = a; g_shadowFloats[i][1] = b;
    g_shadowFloats[i][2] = c; g_shadowFloats[i][3] = d;
    g_shadowFloats[i][4] = depth; g_shadowFloats[i][5] = scale;
    g_shadowInts[i][0] = type; g_shadowInts[i][1] = bright;
    g_shadowInts[i][2] = r; g_shadowInts[i][3] = g;
    g_shadowInts[i][4] = bl;
    assert(dur == 3000);
}
__attribute__((weak)) void* StubBlend(void*, int group, int id,
                                      float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int group, int id,
                                      float delta) {
    ++g_blendCalls;
    g_lastBlendGroup = group;
    g_lastBlendId = id;
    g_lastBlendDelta = delta;
    g_lastBlendResult = NewAnim();
    return g_lastBlendResult;
}
__attribute__((weak)) bool StubSteep(void*, uint32)
    asm("_ZN14SurfaceInfos_c12IsSteepSlopeEj");
__attribute__((weak)) bool StubSteep(void*, uint32) {
    return g_steep;
}
__attribute__((weak)) bool StubAllowed(void*, CVector, float)
    asm("_ZN10CGameLogic34IsPlayerAllowedToGoInThisDirectionEP10CPlayerPed7CVectorf");
__attribute__((weak)) bool StubAllowed(void*, CVector, float) {
    ++g_allowedCalls;
    return g_allowed;
}
__attribute__((weak)) void StubSetFinish(void*, void* fn, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinish(void*, void* fn,
                                          void* data) {
    ++g_finishCb;
    g_lastFinishFn = fn;
    g_lastFinishData = data;
}
__attribute__((weak)) void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
__attribute__((weak)) void StubDefaultCb(void*, void*) {
    ++g_defaultCb;
}
} // extern "C"

int main() {
    g_pedVTable[14] = reinterpret_cast<void*>(&Slot14);
    Raw ped;

    // ctor / statics / type
    {
        Reset();
        CTaskSimpleJump task(true);
        assert(task.m_bForceEdgeSearch);
        assert(!task.m_bUsePlayerLaunchForce);
        assert(!task.m_bIsFinished && !task.m_bHasHitHead);
        assert(!task.m_bFacingWall && !task.m_bHasPedJumped);
        assert(task.m_pClimbEnt == nullptr);
        assert(task.m_pAnim == nullptr);
        assert(task.GetTaskType() == 210);
        assert(Near(CTaskSimpleJump::ms_fMinJumpSpeed, 0.1f));
        assert(Near(CTaskSimpleJump::ms_fRunJumpSpeed, 0.17f));
        assert(Near(CTaskSimpleJump::ms_fSprintJumpSpeed, 0.22f));
        assert(Near(CTaskSimpleJump::ms_fPedJumpForce, 4.5f));
        assert(Near(CTaskSimpleJump::ms_fPlayerPedJumpForce, 8.5f));
    }
    // MakeAbortable
    {
        Reset();
        CTaskSimpleJump task(false);
        assert(task.MakeAbortable(nullptr, 2, nullptr));
        assert(!task.MakeAbortable(nullptr, 1, nullptr));
        void* anim = NewAnim();
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        assert(task.MakeAbortable(nullptr, 2, nullptr));
        assert(Get<uint16>(anim, 0x46) & 0x4);
        assert(Near(Get<float>(anim, 0x34), -4.0f));
        task.m_pAnim = nullptr;
    }
    // FinishAnimLaunchCB + dtor cleanup
    {
        Reset();
        Raw ent;
        {
            CTaskSimpleJump task(false);
            task.m_pAnim =
                static_cast<CAnimBlendAssociation*>(NewAnim());
            CTaskSimpleJump::FinishAnimLaunchCB(task.m_pAnim,
                                                &task);
            assert(task.m_pAnim == nullptr);
            assert(task.m_bIsFinished);
            task.m_pAnim =
                static_cast<CAnimBlendAssociation*>(NewAnim());
            task.m_pClimbEnt =
                reinterpret_cast<CEntity*>(ent.b);
        }
        assert(g_finishCb == 1); // dtor reset to default
        assert(g_cleanup == 1);
    }
    // Clone + Serialize
    {
        Reset();
        CTaskSimpleJump task(true);
        task.m_bUsePlayerLaunchForce = true;
        task.m_bIsFinished = true;
        CTask* clone = task.Clone();
        auto* jump = static_cast<CTaskSimpleJump*>(clone);
        assert(jump->m_bForceEdgeSearch);
        assert(jump->m_bUsePlayerLaunchForce);
        assert(!jump->m_bIsFinished);
        delete clone;
        useDataFence = 1;
        task.Serialize();
        useDataFence = 0;
        assert(g_fence == 2);
        assert(g_saved.size() == 5);
        int32 savedType;
        std::memcpy(&savedType, g_saved.data(), 4);
        assert(savedType == 210);
        assert(g_saved[4] == 1);
    }
    // ProcessPed: not finished, anim playing -> false
    {
        Reset();
        MakePed(ped);
        CTaskSimpleJump task(false);
        task.m_pAnim =
            static_cast<CAnimBlendAssociation*>(NewAnim());
        assert(!task.ProcessPed(
            reinterpret_cast<CPed*>(ped.b)));
        task.m_pAnim = nullptr;
    }
    // ProcessPed: starts launch anim, then finish callback
    {
        Reset();
        MakePed(ped);
        Put<float>(ped.b, 0x6C4, 1.25f);
        CTaskSimpleJump task(false);
        assert(!task.ProcessPed(
            reinterpret_cast<CPed*>(ped.b)));
        assert(task.m_bHasPedJumped);
        assert(g_blendCalls == 1 && g_lastBlendId == 0x74);
        assert(g_lastBlendGroup == 0);
        assert(Near(g_lastBlendDelta, 8.0f));
        assert(g_finishCb == 1);
        assert(g_lastFinishData == &task);
        assert(Near(Get<float>(ped.b, 0x6C8), 1.25f));
        CTaskSimpleJump::FinishAnimLaunchCB(task.m_pAnim, &task);
        assert(task.m_bIsFinished && task.m_pAnim == nullptr);
    }
    // ProcessPed: refused launch (steep, facing uphill dot<0)
    {
        Reset();
        MakePed(ped);
        g_steep = true;
        Put<CVector>(ped.b, 0x6EC, CVector(0, -1, 0));
        CTaskSimpleJump task(false);
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(!task.m_bHasPedJumped);
        assert(Get<int32>(ped.b, 0x698) & 0x8);
        assert(g_blendCalls == 0);
    }
    // ProcessPed finished: player searches edge, then Launch
    {
        Reset();
        MakePed(ped);
        g_isPlayer = true;
        currArea = 0;
        Raw ent;
        g_climbResult = ent.b;
        CTaskSimpleJump task(false);
        task.m_bIsFinished = true;
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_testForClimb == 1);
        assert(task.m_pClimbEnt ==
               reinterpret_cast<CEntity*>(ent.b));
        assert(Near(task.m_vecEdge.x, 1.0f));
        assert(Near(task.m_fEdgeHeading, 0.5f));
        assert(task.m_nEdgeSurfaceType == 9);
        assert(g_moveForceCalls == 1); // Launch ran
        assert(g_blendCalls == 0);     // climb ent: no anim
        task.m_pClimbEnt = nullptr;
    }
    // ProcessPed finished: currArea != 0 skips the search
    {
        Reset();
        MakePed(ped);
        g_isPlayer = true;
        currArea = 1;
        CTaskSimpleJump task(false);
        task.m_bIsFinished = true;
        task.m_bHasHitHead = true;
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_testForClimb == 0);
        assert(g_eventAdd == 1); // player + hit head
        assert(Get<void*>(g_eventCopy, 0) ==
               static_cast<void*>(eventSoundQuietVTable + 2));
        assert(Get<void*>(g_eventCopy, 0x18) ==
               static_cast<void*>(ped.b));
        assert(Near(Get<float>(g_eventCopy, 0x20), 45.0f));
        assert(Get<uint32>(g_eventCopy, 0x24) == 777);
        CVector eventPos = Get<CVector>(g_eventCopy, 0x28);
        assert(Near(eventPos.x, 10.0f) && Near(eventPos.z, 30.0f));
        assert(g_register == 1 && g_cleanup == 1);
        assert(g_eventCtor == 1 && g_eventDtor == 1);
        assert(g_moveForceCalls == 0);
        currArea = 0;
    }
    // ProcessPed finished: non-player, no force, hit head
    {
        Reset();
        MakePed(ped);
        Raw ent;
        CTaskSimpleJump task(false);
        task.m_bIsFinished = true;
        task.m_bHasHitHead = true;
        task.m_pClimbEnt = reinterpret_cast<CEntity*>(ent.b);
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_testForClimb == 0);
        assert(g_eventAdd == 0);
        assert(g_moveForceCalls == 0);
        task.m_pClimbEnt = nullptr;
    }
    // HasPedHitHead early outs
    {
        Reset();
        MakePed(ped);
        CTaskSimpleJump task(false);
        Put<uint8>(ped.b, 0x28, 0x10);
        assert(!task.HasPedHitHead(
            reinterpret_cast<CPed*>(ped.b)));
        assert(g_sphereCalls == 0);
        Put<uint8>(ped.b, 0x28, 0);
        g_eventType = 0x5D;
        assert(!task.HasPedHitHead(
            reinterpret_cast<CPed*>(ped.b)));
        assert(g_sphereCalls == 0);
    }
    // HasPedHitHead full path
    {
        Reset();
        MakePed(ped);
        Raw hit;
        g_sphereResult = hit.b;
        g_slot14Result = true;
        CTaskSimpleJump task(false);
        assert(task.HasPedHitHead(
            reinterpret_cast<CPed*>(ped.b)));
        assert(task.m_bFacingWall && task.m_bHasHitHead);
        // sphere at pos + forward*0.25, z + sphere2centre+0.25
        assert(Near(g_spherePos.x, 10.0f));
        assert(Near(g_spherePos.y, 20.25f));
        assert(Near(g_spherePos.z, 30.75f));
        assert(Near(g_sphereRadius, 0.25f));
        assert(g_sphereBools[0] && g_sphereBools[1] &&
               !g_sphereBools[2] && g_sphereBools[3] &&
               !g_sphereBools[4] && !g_sphereBools[5]);
        // during slot 14: lifted 0.75, radii shrunk to 0.3
        assert(g_slot14Calls == 1);
        assert(Near(g_slot14Pos.z, 30.75f));
        assert(Near(g_slot14Radius, 0.3f));
        // restored: pos back, radii 0.35 (not the original 0.99)
        CVector pos = Get<CVector>(g_matrix.b, 0x30);
        assert(Near(pos.z, 30.0f));
        for (int i = 0; i < 3; ++i)
            assert(Near(Get<float>(g_spheres.b, i * 0x14 + 0xC),
                        0.35f));
    }
    // HasPedHitHead: slot14 false keeps a preset hit-head flag
    {
        Reset();
        MakePed(ped);
        g_slot14Result = false;
        CTaskSimpleJump task(false);
        task.m_bHasHitHead = true;
        assert(task.HasPedHitHead(
            reinterpret_cast<CPed*>(ped.b)));
        assert(!task.m_bFacingWall);
    }
    // Launch: sprint anim, player force, velocity from heading
    {
        Reset();
        MakePed(ped);
        g_isPlayer = true;
        g_assoc[2] = NewAnim(1.0f);
        Put<uint64>(ped.b, 0x584, 0x1);
        CTaskSimpleJump task(false);
        task.Launch(reinterpret_cast<CPed*>(ped.b));
        assert(Near(g_moveForce.z, 8.5f));
        assert(Near(Get<float>(ped.b, 0x68), 0.0f));
        assert(Near(Get<float>(ped.b, 0x6C), 0.22f));
        uint64 flags = Get<uint64>(ped.b, 0x584);
        assert(!(flags & 0x1) && (flags & 0x200));
        assert(g_blendCalls == 1 && g_lastBlendId == 0x76);
    }
    // Launch: run anim, ped force, heading pi/2
    {
        Reset();
        MakePed(ped);
        g_assoc[1] = NewAnim(0.5f);
        Put<float>(ped.b, 0x6C4, 1.5707963f);
        CTaskSimpleJump task(false);
        task.Launch(reinterpret_cast<CPed*>(ped.b));
        assert(Near(g_moveForce.z, 4.5f));
        assert(Near(Get<float>(ped.b, 0x68), -0.135f));
        assert(Near(Get<float>(ped.b, 0x6C), 0.0f));
    }
    // Launch: facing wall zeroes velocity, blends 0x80
    {
        Reset();
        MakePed(ped);
        Put<float>(ped.b, 0x68, 3.0f);
        Put<float>(ped.b, 0x6C, 4.0f);
        CTaskSimpleJump task(false);
        task.m_bFacingWall = true;
        task.Launch(reinterpret_cast<CPed*>(ped.b));
        assert(Near(Get<float>(ped.b, 0x68), 0.0f));
        assert(Near(Get<float>(ped.b, 0x6C), 0.0f));
        assert(g_lastBlendId == 0x80);
        assert(Get<uint16>(g_lastBlendResult, 0x46) & 0x8);
    }
    // Launch: cheat + player, fat modifier fetched twice
    {
        Reset();
        MakePed(ped);
        g_isPlayer = true;
        cheatsActive[0x44] = 1;
        Raw playerData;
        Put<void*>(ped.b, 0x540, playerData.b);
        g_fatModifier = 2.0f;
        CTaskSimpleJump task(false);
        task.Launch(reinterpret_cast<CPed*>(ped.b));
        assert(g_fatCalls == 2);
        assert(Near(g_moveForce.z, 8.5f * 2.0f * 10.0f));
        assert(Near(Get<float>(ped.b, 0x6C), 0.2f)); // 0.1*2
        cheatsActive[0x44] = 0;
    }
    // Launch: fast velocity kept without ground, reset on ground
    {
        Reset();
        MakePed(ped);
        Put<float>(ped.b, 0x68, 1.0f);
        CTaskSimpleJump task(false);
        task.Launch(reinterpret_cast<CPed*>(ped.b));
        assert(Near(Get<float>(ped.b, 0x68), 1.0f));
        std::memset(g_ground.b, 0, sizeof(g_ground.b));
        Put<float>(g_ground.b, 0x68, 0.5f);
        Put<float>(g_ground.b, 0x6C, 0.25f);
        Put<void*>(ped.b, 0x6D8, g_ground.b);
        task.Launch(reinterpret_cast<CPed*>(ped.b));
        assert(Near(Get<float>(ped.b, 0x68), 0.5f));
        assert(Near(Get<float>(ped.b, 0x6C), 0.1f + 0.25f));
    }
    // Launch: bloody footprints + counter
    {
        Reset();
        MakePed(ped);
        Put<uint64>(ped.b, 0x584, uint64(1) << 28);
        Put<uint32>(ped.b, 0x92C, 0x29);
        CTaskSimpleJump task(false);
        task.Launch(reinterpret_cast<CPed*>(ped.b));
        assert(g_shadowCalls == 2);
        // foot (1,2,3) + forward*0.2, z-0.1
        assert(Near(g_shadowPos[0].x, 1.0f));
        assert(Near(g_shadowPos[0].y, 2.2f));
        assert(Near(g_shadowPos[0].z, 2.9f));
        assert(Near(g_shadowPos[1].y, 5.2f));
        assert(Near(g_shadowFloats[0][0], 0.0f));
        assert(Near(g_shadowFloats[0][1], 0.26f));
        assert(Near(g_shadowFloats[0][2], 0.14f));
        assert(Near(g_shadowFloats[0][4], 4.0f));
        assert(g_shadowInts[0][0] == 1 &&
               g_shadowInts[0][1] == 255 &&
               g_shadowInts[0][2] == 255);
        assert(Get<uint32>(ped.b, 0x92C) == 1);
        assert(Get<uint64>(ped.b, 0x584) & (uint64(1) << 28));
        // counter below threshold: zeroed, flag cleared
        Put<uint32>(ped.b, 0x92C, 10);
        task.Launch(reinterpret_cast<CPed*>(ped.b));
        assert(Get<uint32>(ped.b, 0x92C) == 0);
        assert(!(Get<uint64>(ped.b, 0x584) & (uint64(1) << 28)));
    }
    // StartLaunchAnim: jump anim already playing
    {
        Reset();
        MakePed(ped);
        void* anim = NewAnim();
        g_assoc[0x75] = anim;
        CTaskSimpleJump task(false);
        assert(!task.StartLaunchAnim(
            reinterpret_cast<CPed*>(ped.b)));
        assert(task.m_pAnim ==
               static_cast<CAnimBlendAssociation*>(anim));
        task.m_pAnim = nullptr;
    }
    // StartLaunchAnim: player direction refused
    {
        Reset();
        MakePed(ped);
        g_isPlayer = true;
        g_allowed = false;
        CTaskSimpleJump task(false);
        assert(!task.StartLaunchAnim(
            reinterpret_cast<CPed*>(ped.b)));
        assert(g_allowedCalls == 1);
        assert(Get<int32>(ped.b, 0x698) & 0x8);
    }
    // StartLaunchAnim: steep slope with dot>=0 skips direction
    {
        Reset();
        MakePed(ped);
        g_isPlayer = true;
        g_allowed = false;
        g_steep = true;
        Put<CVector>(ped.b, 0x6EC, CVector(0, 1, 0));
        CTaskSimpleJump task(false);
        assert(task.StartLaunchAnim(
            reinterpret_cast<CPed*>(ped.b)));
        assert(g_allowedCalls == 0);
        task.m_pAnim = nullptr;
    }
    // StartLaunchAnim phase selection
    {
        auto phaseAnim = [](float blend, float ratio) {
            void* anim = NewAnim(blend);
            static Raw hierarchy;
            Put<float>(hierarchy.b, 0x18, 2.0f);
            Put<void*>(anim, 0x28, hierarchy.b);
            Put<float>(anim, 0x38, ratio * 2.0f);
            return anim;
        };
        struct Case {
            int assoc;
            float blend, ratio;
            int expect;
        };
        const Case cases[] = {
            {2, 1.0f, 0.2f, 0x75},  // phase 0.567
            {2, 1.0f, 0.1f, 0x74},  // phase 0.467
            {2, 1.0f, 0.8f, 0x74},  // phase wraps to 0.167
            {2, 0.3f, 0.2f, 0x74},  // blend == 0.3: phase 0
            {0, 1.0f, 0.2f, 0x75},
            {0, 0.3f, 0.2f, 0x74},
        };
        for (const Case& c : cases) {
            Reset();
            MakePed(ped);
            g_assoc[c.assoc] = phaseAnim(c.blend, c.ratio);
            CTaskSimpleJump task(false);
            assert(task.StartLaunchAnim(
                reinterpret_cast<CPed*>(ped.b)));
            assert(g_lastBlendId == c.expect);
            task.m_pAnim = nullptr;
        }
        // anim2 weak, anim1 strong: phase from anim1
        Reset();
        MakePed(ped);
        g_assoc[2] = phaseAnim(0.2f, 0.0f);
        g_assoc[1] = phaseAnim(1.0f, 0.2f);
        CTaskSimpleJump task(false);
        assert(task.StartLaunchAnim(
            reinterpret_cast<CPed*>(ped.b)));
        assert(g_lastBlendId == 0x75);
        task.m_pAnim = nullptr;
    }
    // StartLaunchAnim: anim speed from fat modifier
    {
        Reset();
        MakePed(ped);
        Raw playerData;
        Put<void*>(ped.b, 0x540, playerData.b);
        g_fatModifier = 1.5f;
        CTaskSimpleJump task(false);
        assert(task.StartLaunchAnim(
            reinterpret_cast<CPed*>(ped.b)));
        assert(Near(Get<float>(g_lastBlendResult, 0x3C), 1.5f));
        task.m_pAnim = nullptr;
    }

    std::printf("test_task_simple_jump: all passed\n");
    return 0;
}
