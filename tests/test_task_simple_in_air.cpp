// Host tests for CTaskSimpleInAir
// (source/game/Task/TaskSimpleInAir.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the base/serialize ones are strong and
// live only here. No libc/libm/std::/global new/delete stubs;
// the base class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleInAir.h"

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

Raw g_matrix, g_clump, g_hierarchy, g_climbEnt;
Raw g_anims[64];
int g_animCount = 0;
void* g_assoc[256] = {};
void* NewAnim(int id = 0, float blend = 0.0f) {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<void*>(anim.b, 0x28, g_hierarchy.b);
    Put<float>(anim.b, 0x30, blend);
    Put<uint16>(anim.b, 0x44, static_cast<uint16>(id));
    return anim.b;
}

bool g_isPlayer = false;
int g_sayCalls = 0, g_sayId = -1;
int g_moveForceCalls = 0;
CVector g_moveForce;
int g_blendCalls = 0, g_blendIds[8] = {};
void* g_blendResult = nullptr;
bool g_blendReturnsNull = false;
int g_deleteCb = 0, g_finishCb = 0;
void* g_lastDeleteFn = nullptr;
void* g_lastDeleteData = nullptr;
void* g_lastFinishFn = nullptr;
int g_register = 0, g_cleanup = 0;
bool g_groundHit = true;
float g_colZ = 10.0f;
int g_verticalCalls = 0;
bool g_verticalBools[6] = {};
float g_verticalZ = 0;
void* g_climbResult = nullptr;
float g_climbHeading = 0.5f;
int g_testForClimb = 0;
int g_fence = 0;
std::vector<char> g_saved;
std::vector<char> g_loadQueue;
int g_serializeError[2] = {0, 0};
int g_eventType = 0, g_eventSub = 0;

int EventSlot2(const void*) { return g_eventType; }
int EventSlot3(const void*) { return g_eventSub; }
void* g_eventVTable[8] = {};
int g_parentType = 0;
int ParentSlot5(const void*) { return g_parentType; }
void* g_parentVTable[8] = {};

void Reset() {
    g_animCount = 0;
    std::memset(g_assoc, 0, sizeof(g_assoc));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<float>(g_matrix.b, 0x38, 10.0f); // pos z
    Put<float>(g_hierarchy.b, 0x18, 10.0f); // total time
    g_isPlayer = false;
    g_sayCalls = 0;
    g_sayId = -1;
    g_moveForceCalls = 0;
    g_blendCalls = 0;
    g_blendResult = nullptr;
    g_blendReturnsNull = false;
    g_deleteCb = g_finishCb = 0;
    g_lastDeleteFn = g_lastDeleteData = g_lastFinishFn = nullptr;
    g_register = g_cleanup = 0;
    g_groundHit = true;
    g_colZ = 10.0f;
    g_verticalCalls = 0;
    g_climbResult = nullptr;
    g_climbHeading = 0.5f;
    g_testForClimb = 0;
    g_fence = 0;
    g_saved.clear();
    g_loadQueue.clear();
    g_serializeError[0] = g_serializeError[1] = 0;
    g_eventType = g_eventSub = 0;
    g_parentType = 0;
}

void SetupPed(Raw& ped, float vx, float vy, float vz) {
    std::memset(ped.b, 0, sizeof(ped.b));
    Put<void*>(ped.b, 0x18, g_matrix.b);
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<float>(ped.b, 0x68, vx);
    Put<float>(ped.b, 0x6C, vy);
    Put<float>(ped.b, 0x70, vz);
    Put<float>(ped.b, 0xB0, 2.0f);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
int32 currArea asm("_ZN5CGame8currAreaE") = 0;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 10000;
float timeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (base not reversed yet / serialize) ------------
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
void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoad(void* data, int32 size) {
    char* p = static_cast<char*>(data);
    for (int32 i = 0; i < size; ++i) {
        *p++ = g_loadQueue.empty() ? 0 : g_loadQueue.front();
        if (!g_loadQueue.empty())
            g_loadQueue.erase(g_loadQueue.begin());
    }
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void StubSay(void*, uint16 id, uint32, float,
                                   uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32, float,
                                   uint8, uint8, uint8) {
    ++g_sayCalls;
    g_sayId = id;
}
__attribute__((weak)) void StubMoveForce(void*, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubMoveForce(void*, CVector force) {
    ++g_moveForceCalls;
    g_moveForce = force;
}
__attribute__((weak)) void* StubGetAssoc(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void*, uint32 id) {
    return id < 256 ? g_assoc[id] : nullptr;
}
__attribute__((weak)) void* StubBlend(void*, int, int id, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int, int id, float) {
    if (g_blendCalls < 8)
        g_blendIds[g_blendCalls] = id;
    ++g_blendCalls;
    g_blendResult = g_blendReturnsNull ? nullptr : NewAnim(id);
    return g_blendResult;
}
__attribute__((weak)) void StubSetDelete(void*, void* fn, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDelete(void*, void* fn,
                                         void* data) {
    ++g_deleteCb;
    g_lastDeleteFn = fn;
    g_lastDeleteData = data;
}
__attribute__((weak)) void StubSetFinish(void*, void* fn, void*)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinish(void*, void* fn, void*) {
    ++g_finishCb;
    g_lastFinishFn = fn;
}
__attribute__((weak)) void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
__attribute__((weak)) void StubDefaultCb(void*, void*) {}
__attribute__((weak)) bool StubVerticalLine(
    const CVector&, float z, void* colPoint, void** entity, bool a,
    bool b, bool c, bool d, bool e, bool f, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool StubVerticalLine(
    const CVector&, float z, void* colPoint, void** entity, bool a,
    bool b, bool c, bool d, bool e, bool f, void*) {
    ++g_verticalCalls;
    g_verticalZ = z;
    g_verticalBools[0] = a; g_verticalBools[1] = b;
    g_verticalBools[2] = c; g_verticalBools[3] = d;
    g_verticalBools[4] = e; g_verticalBools[5] = f;
    Put<float>(colPoint, 0x8, g_colZ);
    *entity = nullptr;
    return g_groundHit;
}
__attribute__((weak)) void* StubTestForClimb(
    void*, CVector& pos, float& heading, uint8& surface, bool)
    asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb");
__attribute__((weak)) void* StubTestForClimb(void*, CVector& pos,
                                             float& heading,
                                             uint8& surface, bool) {
    ++g_testForClimb;
    pos = CVector(1, 2, 3);
    heading = g_climbHeading;
    surface = 9;
    return g_climbResult;
}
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
} // extern "C"

int main() {
    g_eventVTable[2] = reinterpret_cast<void*>(&EventSlot2);
    g_eventVTable[3] = reinterpret_cast<void*>(&EventSlot3);
    g_parentVTable[5] = reinterpret_cast<void*>(&ParentSlot5);
    Raw ped;

    // ctor / statics / type / clone
    {
        Reset();
        timerMs = 10000;
        CTaskSimpleInAir task(true, false, true);
        assert(task.m_bIsJumping && !task.m_bIsFallingToDeath &&
               task.m_bTumbleWhilstFalling);
        assert(task.m_pAnim == nullptr);
        assert(task.m_pClimbEnt == nullptr);
        assert(Near(task.m_fFallVel, 0.0f));
        assert(task.m_iNumStuckFrames == 0);
        assert(task.m_FallScreamTimer.m_iStartTime == 10000);
        assert(task.m_FallScreamTimer.m_iDuration == 500);
        assert(task.m_FallScreamTimer.m_bIsActive == 1);
        assert(task.m_FallScreamTimer.m_bIsStopped == 0);
        assert(task.GetTaskType() == 241);
        assert(CTaskSimpleInAir::ms_iNumStuckFallingFramesBeforeQuitting == 10);
        assert(Near(CTaskSimpleInAir::ms_fMaxStuckVelocity, -0.05f));
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(NewAnim(0x79));
        task.m_iNumStuckFrames = 7;
        timerMs = 20000;
        CTask* clone = task.Clone();
        CTaskSimpleInAir* c = static_cast<CTaskSimpleInAir*>(clone);
        assert(c->m_bIsJumping && c->m_bTumbleWhilstFalling);
        assert(c->m_pAnim == nullptr && c->m_iNumStuckFrames == 0);
        assert(c->m_FallScreamTimer.m_iStartTime == 20000);
        delete clone;
        task.m_pAnim = nullptr; // avoid dtor callback noise
    }
    // dtor callbacks
    {
        Reset();
        {
            CTaskSimpleInAir task(false, false, false);
            task.m_pAnim =
                static_cast<CAnimBlendAssociation*>(NewAnim(0x79));
            task.m_pClimbEnt =
                reinterpret_cast<CEntity*>(g_climbEnt.b);
        }
        assert(g_deleteCb == 1);
        assert(g_lastDeleteFn ==
               reinterpret_cast<void*>(&StubDefaultCb));
        assert(g_cleanup == 1);
    }
    // DeleteInAirAnimCB / ApplyRollAndPitch
    {
        Reset();
        CTaskSimpleInAir task(false, false, false);
        void* anim = NewAnim(0x79);
        void* other = NewAnim(0x78);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        CTaskSimpleInAir::DeleteInAirAnimCB(nullptr, &task);
        CTaskSimpleInAir::DeleteInAirAnimCB(
            static_cast<CAnimBlendAssociation*>(anim), nullptr);
        CTaskSimpleInAir::DeleteInAirAnimCB(
            static_cast<CAnimBlendAssociation*>(other), &task);
        assert(task.m_pAnim != nullptr);
        CTaskSimpleInAir::DeleteInAirAnimCB(
            static_cast<CAnimBlendAssociation*>(anim), &task);
        assert(task.m_pAnim == nullptr);
        task.ApplyRollAndPitch(nullptr);
    }
    // Serialize + CreateTask with data fence
    {
        Reset();
        useDataFence = 1;
        CTaskSimpleInAir task(true, false, true);
        task.Serialize();
        assert(g_fence == 4);
        assert(g_saved.size() == 7);
        int32 type;
        std::memcpy(&type, g_saved.data(), 4);
        assert(type == 241);
        assert(g_saved[4] == 1 && g_saved[5] == 0 &&
               g_saved[6] == 1);
        g_loadQueue = {9, 9, 1, 9, 9, 0, 9, 9, 1};
        CTask* created = CTaskSimpleInAir::CreateTask();
        CTaskSimpleInAir* c =
            static_cast<CTaskSimpleInAir*>(created);
        assert(c->m_bIsJumping && !c->m_bIsFallingToDeath &&
               c->m_bTumbleWhilstFalling);
        assert(useDataFence == 1);
        delete created;
        useDataFence = 0;
    }
    // MakeAbortable matrix
    {
        Reset();
        SetupPed(ped, 0, 0, 0);
        CTaskSimpleInAir task(false, false, false);
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 0, nullptr));
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1, nullptr));
        Raw event;
        Put<void*>(event.b, 0, g_eventVTable);
        g_eventType = 32;
        g_eventSub = 71;
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        g_eventType = 93;
        g_eventSub = 0;
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        g_eventType = 1;
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1,
            reinterpret_cast<const CEvent*>(event.b)));
        Put<uint8>(ped.b, 0x58A, 0x8);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1, nullptr));
        Put<uint8>(ped.b, 0x58A, 0);
        void* anim = NewAnim(0x79);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        Put<uint64>(ped.b, 0x584, 0x200);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 2, nullptr));
        assert(task.m_pAnim == nullptr);
        assert(Near(Get<float>(anim, 0x34), -8.0f));
        assert(Get<uint16>(anim, 0x46) & 0x4);
        assert(g_finishCb == 1);
        assert(g_lastFinishFn ==
               reinterpret_cast<void*>(&StubDefaultCb));
        assert((Get<uint64>(ped.b, 0x584) & 0x200) == 0);
    }
    // ProcessPed: scream + ground finish
    {
        Reset();
        timerMs = 10000;
        g_isPlayer = true;
        SetupPed(ped, 0, 0, -1.0f);
        CTaskSimpleInAir task(false, false, false);
        task.m_FallScreamTimer.m_iStartTime = 9000;
        task.m_pAnim =
            static_cast<CAnimBlendAssociation*>(NewAnim(0x79, 1.0f));
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_sayCalls == 1 && g_sayId == 0x166);
        assert(task.m_FallScreamTimer.m_bIsActive == 0);
        assert(Near(task.m_fFallVel, -1.0f));
        assert(g_verticalCalls == 1);
        assert(Near(g_verticalZ, 6.0f));
        assert(g_verticalBools[0] && g_verticalBools[1] &&
               !g_verticalBools[2] && g_verticalBools[3] &&
               !g_verticalBools[4] && !g_verticalBools[5]);
        task.m_pAnim = nullptr;
    }
    // ProcessPed: jumping, assoc playing, climb found
    {
        Reset();
        g_isPlayer = true;
        currArea = 0;
        SetupPed(ped, 1.0f, 0, 1.0f);
        g_assoc[0x76] = NewAnim(0x76, 1.0f);
        g_climbResult = g_climbEnt.b;
        CTaskSimpleInAir task(true, false, false);
        task.m_FallScreamTimer.m_bIsActive = 0;
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(task.m_pAnim ==
               static_cast<CAnimBlendAssociation*>(g_assoc[0x76]));
        assert(g_deleteCb == 1);
        assert(g_lastDeleteData == &task);
        assert(Get<uint64>(ped.b, 0x584) & 0x200);
        assert(g_testForClimb == 1 && g_register == 1);
        assert(task.m_pClimbEnt ==
               reinterpret_cast<CEntity*>(g_climbEnt.b));
        assert(Near(task.m_fEdgeHeading, 0.5f));
        assert(task.m_nEdgeSurfaceType == 9);
        task.m_pAnim = nullptr;
        task.m_pClimbEnt = nullptr;
    }
    // ProcessPed: jumping, blend result discarded (quirk)
    {
        Reset();
        SetupPed(ped, 0, 0, -1.0f);
        CTaskSimpleInAir task(true, false, false);
        task.m_FallScreamTimer.m_bIsActive = 0;
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_blendCalls == 1 && g_blendIds[0] == 0x76);
        assert(task.m_pAnim == nullptr);
        assert(g_deleteCb == 0);
    }
    // ProcessPed: falling to death, stuck frame counted
    {
        Reset();
        SetupPed(ped, 0, 0, -0.01f);
        g_groundHit = false;
        CTaskSimpleInAir task(false, true, false);
        task.m_FallScreamTimer.m_bIsActive = 0;
        task.m_iNumStuckFrames = 9;
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_blendCalls == 1 && g_blendIds[0] == 0x79);
        assert(task.m_pAnim != nullptr);
        assert(Near(Get<float>(task.m_pAnim, 0x30), 1.0f));
        assert(Near(Get<float>(task.m_pAnim, 0x34), 0.5f));
        assert(g_deleteCb == 2);
        assert(task.m_iNumStuckFrames == 10);
        task.m_pAnim = nullptr;
    }
    // ProcessPed: stuck limit quits to ground finish
    {
        Reset();
        SetupPed(ped, 0, 0, -0.01f);
        Put<uint64>(ped.b, 0x584, 0x200);
        g_groundHit = false;
        g_colZ = 0.0f;
        void* anim = NewAnim(0x79, 1.0f);
        CTaskSimpleInAir task(false, true, false);
        task.m_FallScreamTimer.m_bIsActive = 0;
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        task.m_iNumStuckFrames = 10;
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(Get<uint64>(ped.b, 0x584) & 0x1);
        assert((Get<uint64>(ped.b, 0x584) & 0x200) == 0);
        assert(task.m_pAnim == nullptr);
        assert(Near(Get<float>(anim, 0x34), -1000.0f));
        assert(Get<uint16>(anim, 0x46) & 0x4);
        assert(g_finishCb == 1);
    }
    // ProcessPed: neither state, no ground -> blend 0x78
    {
        Reset();
        SetupPed(ped, 0, 0, -1.0f);
        g_groundHit = false;
        CTaskSimpleInAir task(false, false, false);
        task.m_FallScreamTimer.m_bIsActive = 0;
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_blendCalls == 2);
        assert(g_blendIds[0] == 0x79 && g_blendIds[1] == 0x78);
        assert(task.m_pAnim ==
               static_cast<CAnimBlendAssociation*>(g_blendResult));
        task.m_pAnim = nullptr;
    }
    // ProcessPed: anim 0x80 move force
    {
        Reset();
        timeStep = 1.0f;
        SetupPed(ped, 0, 0, 0);
        CTaskSimpleInAir task(false, false, false);
        task.m_FallScreamTimer.m_bIsActive = 0;
        task.m_pAnim =
            static_cast<CAnimBlendAssociation*>(NewAnim(0x80, 1.0f));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_moveForceCalls == 1);
        assert(Near(g_moveForce.x, 0.0f) &&
               Near(g_moveForce.z, 2.0f * 0.0028f));
        task.m_pAnim = nullptr;
    }
    // ProcessPed: moving under parent type 211
    {
        Reset();
        timeStep = 50.0f;
        SetupPed(ped, 0.01f, 0, 1.0f);
        Put<float>(g_matrix.b, 0x10, 1.0f); // column x
        Raw parent, grand;
        Put<void*>(parent.b, 0, g_parentVTable);
        Put<void*>(parent.b, 0x8, grand.b);
        Put<void*>(grand.b, 0, g_parentVTable);
        g_parentType = 211;
        CTaskSimpleInAir task(false, false, false);
        task.m_FallScreamTimer.m_bIsActive = 0;
        task.m_pParent = reinterpret_cast<CTask*>(parent.b);
        task.m_pAnim =
            static_cast<CAnimBlendAssociation*>(NewAnim(0x79, 1.0f));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_moveForceCalls == 1);
        assert(Near(g_moveForce.x, 0.08f));
        assert(task.m_iNumStuckFrames == 1000);
        task.m_pAnim = nullptr;
        timeStep = 1.0f;
    }
    // ProcessPed: climb miss under parent 240, heading sentinel
    {
        Reset();
        g_isPlayer = true;
        currArea = 0;
        SetupPed(ped, 1.0f, 0, 1.0f);
        Raw parent;
        Put<void*>(parent.b, 0, g_parentVTable);
        g_parentType = 240;
        g_climbResult = nullptr;
        g_climbHeading = -2000.0f;
        CTaskSimpleInAir task(true, false, false);
        task.m_FallScreamTimer.m_bIsActive = 0;
        task.m_pParent = reinterpret_cast<CTask*>(parent.b);
        task.m_pAnim =
            static_cast<CAnimBlendAssociation*>(NewAnim(0x76, 1.0f));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_testForClimb == 1);
        assert(Get<uint8>(parent.b, 0x1A) == 1);
        task.m_pAnim = nullptr;
    }

    std::printf("test_task_simple_in_air OK\n");
    return 0;
}
