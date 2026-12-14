// Host tests for CTaskSimpleAchieveHeading
// (source/game/Task/TaskSimpleAchieveHeading.cpp). Recording
// fakes for every external; the already-reversed
// CGeneral::LimitRadianAngle stub is weak (attribute in
// front), the rest are strong and live only here (base
// CTaskSimple/CTask stubs must beat the weak inert ones in
// tests/collision_stubs.cpp). No libc/libm/std:: stubs; the
// base-class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleAchieveHeading.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

Raw g_ped, g_pad, g_intelligence, g_matrix, g_parent;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
bool g_isLooking = false;
int g_abortCalls = 0;
int32 g_abortTime = -99;
void* g_lookAtEntity = nullptr;
int g_lookAtCalls = 0;
char g_lookAtName[32] = {};
float g_lookAtPos[3] = {};
int32 g_lookAtInts[4] = {};
uint8 g_lookAtBytes[2] = {};
float g_lookAtFloat = 0;
int g_restoreCalls = 0;
int32 g_moveState = -99;
void* g_playerPed = nullptr;
bool g_onScreen = true;
void* g_secondaryTask = nullptr;
int32 g_parentType = 0;
int g_parentTypeCalls = 0;
int g_setMoveAnimCalls = 0;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;

int32 FakeParentGetTaskType(const void*) {
    ++g_parentTypeCalls;
    return g_parentType;
}
void FakeSetMoveAnim(void*) { ++g_setMoveAnimCalls; }
// CTask vtable slot GetTaskType 5; ped slot 24 SetMoveAnim.
void* g_parentVtable[13] = {};
void* g_pedVtable[32] = {};

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_pad.b, 0, sizeof(g_pad.b));
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_parent.b, 0, sizeof(g_parent.b));
    g_parentVtable[5] = reinterpret_cast<void*>(&FakeParentGetTaskType);
    Put<void*>(g_parent.b, 0, g_parentVtable);
    g_pedVtable[24] = reinterpret_cast<void*>(&FakeSetMoveAnim);
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_isLooking = false;
    g_abortCalls = 0;
    g_abortTime = -99;
    g_lookAtEntity = nullptr;
    g_lookAtCalls = 0;
    g_restoreCalls = 0;
    g_moveState = -99;
    g_playerPed = nullptr;
    g_onScreen = true;
    g_secondaryTask = nullptr;
    g_parentType = 0;
    g_parentTypeCalls = 0;
    g_setMoveAnimCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Self = CTaskSimpleAchieveHeading;
} // namespace

extern "C" {
char ikChainMan[64] asm("g_ikChainMan");
uint8 useDataFenceStorage asm("UseDataFence");

void FakeBaseCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void FakeBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 8, nullptr); // m_pParent
}
void FakeBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    return std::malloc(size);
}
void FakeTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    std::free(ptr);
}
bool FakeIsLooking(void*, CPed*) asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
bool FakeIsLooking(void*, CPed*) { return g_isLooking; }
void FakeAbortLookAt(void*, CPed*, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void FakeAbortLookAt(void*, CPed*, int32 time) {
    ++g_abortCalls;
    g_abortTime = time;
}
void* FakeGetLookAtEntity(void*, CPed*)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
void* FakeGetLookAtEntity(void*, CPed*) { return g_lookAtEntity; }
void FakeLookAt(void*, const char* name, CPed*, void*, int32 a,
                int32 b, float* pos, uint8 c, float d, int32 e,
                int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void FakeLookAt(void*, const char* name, CPed*, void*, int32 a,
                int32 b, float* pos, uint8 c, float d, int32 e,
                int32 f, uint8 g) {
    ++g_lookAtCalls;
    std::strncpy(g_lookAtName, name, sizeof(g_lookAtName) - 1);
    g_lookAtPos[0] = pos[0];
    g_lookAtPos[1] = pos[1];
    g_lookAtPos[2] = pos[2];
    g_lookAtInts[0] = a;
    g_lookAtInts[1] = b;
    g_lookAtInts[2] = e;
    g_lookAtInts[3] = f;
    g_lookAtBytes[0] = c;
    g_lookAtBytes[1] = g;
    g_lookAtFloat = d;
}
void FakeRestore(CPed*) asm("_ZN4CPed18RestoreHeadingRateEv");
void FakeRestore(CPed*) { ++g_restoreCalls; }
void FakeSetMoveState(CPed*, int32 s)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void FakeSetMoveState(CPed*, int32 s) { g_moveState = s; }
void* FakeGetPad(int32) asm("_ZN4CPad6GetPadEi");
void* FakeGetPad(int32) { return g_pad.b; }
void* FakeFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FakeFindPlayerPed(int32) { return g_playerPed; }
bool FakeGetIsOnScreen(void*) asm("_ZN7CEntity13GetIsOnScreenEv");
bool FakeGetIsOnScreen(void*) { return g_onScreen; }
void* FakeGetTaskSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* FakeGetTaskSecondary(const void*, int32) {
    return g_secondaryTask;
}
__attribute__((weak)) float FakeLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float FakeLimitRadianAngle(float angle) {
    while (angle > 3.1415927f)
        angle -= 6.2831855f;
    while (angle < -3.1415927f)
        angle += 6.2831855f;
    return angle;
}
void FakeAddDataFence() asm("_Z12AddDataFencev");
void FakeAddDataFence() { ++g_fenceCalls; }
void FakeSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void FakeSaveData(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
void FakeLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void FakeLoadData(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
void FakeSerializeError(int32, int32) asm("_Z19ClassSerializeErrorii");
void FakeSerializeError(int32, int32) { ++g_serializeErrors; }
// Inherited vtable slots (base not reversed yet).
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
} // extern "C"

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone.
    ResetFakes();
    {
        Self task(1.0f, 0.5f, 0.2f);
        assert(g_baseCtorCalls == 1);
        assert(task.m_fDesiredHeading == 1.0f);
        assert(task.m_fHeadingChangeRateFrac == 0.5f);
        assert(task.m_fHeadingTolerance == 0.2f);
        assert(task.m_bDoingIK == 0);
        assert(task.GetTaskType() == 902);
        task.m_bDoingIK = 1;
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        Self* c = static_cast<Self*>(clone);
        assert(c->m_fDesiredHeading == 1.0f);
        assert(c->m_bDoingIK == 0); // not copied (quirk)
        delete clone;
        assert(g_deleteCalls == 1);
    }
    assert(g_baseDtorCalls >= 1);

    // QuitIK: only when doing IK and looking; flag not cleared.
    ResetFakes();
    {
        Self task(0.0f, 0.5f, 0.2f);
        g_isLooking = true;
        task.QuitIK(Ped());
        assert(g_abortCalls == 0);
        task.m_bDoingIK = 1;
        g_isLooking = false;
        task.QuitIK(Ped());
        assert(g_abortCalls == 0);
        g_isLooking = true;
        task.QuitIK(Ped());
        assert(g_abortCalls == 1 && g_abortTime == 250);
        assert(task.m_bDoingIK == 1); // quirk
    }

    // MakeAbortable priority 2 vs other.
    ResetFakes();
    {
        Self task(0.0f, 0.5f, 0.2f);
        Put<float>(g_ped.b, 0x6C4, 1.5f);
        Put<float>(g_ped.b, 0x6C8, 9.0f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_ped.b, 0x6C8) == 1.5f);
        assert(g_restoreCalls == 1);
        assert(task.m_fHeadingTolerance == 0.2f);
        Put<float>(g_ped.b, 0x6C8, 9.0f);
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(Get<float>(g_ped.b, 0x6C8) == 1.5f);
        assert(Near(task.m_fHeadingTolerance, 6.2831855f));
        assert(g_restoreCalls == 1);
    }

    // SetUpIK happy path (placement position, no matrix).
    ResetFakes();
    {
        Self task(0.0f, 0.5f, 0.2f);
        Put<float>(g_ped.b, 0x08, 10.0f);
        Put<float>(g_ped.b, 0x0C, 20.0f);
        Put<float>(g_ped.b, 0x10, 30.0f);
        task.SetUpIK(Ped());
        assert(g_lookAtCalls == 1);
        assert(std::strcmp(g_lookAtName, "TaskAchvHeading") == 0);
        assert(Near(g_lookAtPos[0], 10.0f));
        assert(Near(g_lookAtPos[1], 22.0f));
        assert(Near(g_lookAtPos[2], 30.61f));
        assert(g_lookAtInts[0] == 5000 && g_lookAtInts[1] == -1);
        assert(g_lookAtInts[2] == 500 && g_lookAtInts[3] == 3);
        assert(g_lookAtBytes[0] == 0 && g_lookAtBytes[1] == 0);
        assert(g_lookAtFloat == 0.25f);
        assert(task.m_bDoingIK == 1);
        task.SetUpIK(Ped()); // already doing IK
        assert(g_lookAtCalls == 1);
    }

    // SetUpIK gates.
    ResetFakes();
    {
        Self task(0.0f, 0.5f, 0.2f);
        g_playerPed = g_ped.b; // player, pad+0x110 == 0
        task.SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        Put<uint16>(g_pad.b, 0x110, 1);
        g_onScreen = false;
        task.SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        g_onScreen = true;
        g_lookAtEntity = g_pad.b;
        task.SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        g_lookAtEntity = nullptr;
        g_secondaryTask = g_pad.b;
        task.SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        g_secondaryTask = nullptr;
        task.m_pParent = reinterpret_cast<CTask*>(g_parent.b);
        g_parentType = 917;
        task.SetUpIK(Ped());
        assert(g_lookAtCalls == 0 && g_parentTypeCalls == 1);
        g_parentType = 939;
        task.SetUpIK(Ped());
        assert(g_lookAtCalls == 0 && g_parentTypeCalls == 3);
        g_parentType = 100;
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_matrix.b, 0x30, 1.0f);
        Put<float>(g_matrix.b, 0x34, 2.0f);
        Put<float>(g_matrix.b, 0x38, 3.0f);
        task.SetUpIK(Ped());
        assert(g_lookAtCalls == 1);
        assert(Near(g_lookAtPos[0], 1.0f));
        assert(Near(g_lookAtPos[1], 4.0f));
        assert(Near(g_lookAtPos[2], 3.61f));
    }

    // ProcessPed: flag byte short-circuit.
    ResetFakes();
    {
        Self task(1.0f, 0.5f, 0.2f);
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(task.ProcessPed(Ped()));
        assert(g_restoreCalls == 0 && g_setMoveAnimCalls == 0);
    }

    // ProcessPed: within tolerance -> finished.
    ResetFakes();
    {
        Self task(1.0f, 0.5f, 0.2f);
        Put<float>(g_ped.b, 0x6C4, 1.1f);
        Put<float>(g_ped.b, 0x6CC, 0.4f);
        task.m_bDoingIK = 1;
        g_isLooking = true;
        assert(task.ProcessPed(Ped()));
        assert(g_restoreCalls == 2);
        assert(Near(Get<float>(g_ped.b, 0x6CC), 0.2f));
        assert(g_moveState == 1);
        assert(g_setMoveAnimCalls == 1);
        assert(Get<float>(g_ped.b, 0x6C8) == 1.1f);
        assert(g_abortCalls == 1);
    }

    // ProcessPed: outside tolerance -> SetUpIK, not finished.
    ResetFakes();
    {
        Self task(1.0f, 0.5f, 0.2f);
        Put<float>(g_ped.b, 0x6C4, 0.0f);
        Put<float>(g_ped.b, 0x6CC, 0.4f);
        assert(!task.ProcessPed(Ped()));
        assert(Get<float>(g_ped.b, 0x6C8) == 1.0f);
        assert(g_lookAtCalls == 1);
        assert(task.m_bDoingIK == 1);
    }

    // Serialize / CreateTask round trip.
    ResetFakes();
    {
        Self task(1.25f, 0.5f, 0.2f);
        task.Serialize();
        assert(g_serializeErrors == 0);
        assert(g_save.size() == 16);
        int32 type;
        std::memcpy(&type, g_save.data(), 4);
        assert(type == 902);
        float saved[3];
        std::memcpy(saved, g_save.data() + 4, 12);
        assert(saved[0] == 1.25f && saved[1] == 0.5f &&
               saved[2] == 0.2f);
    }
    ResetFakes();
    {
        float vals[3] = {1.25f, 0.5f, 0.2f};
        g_load.assign(reinterpret_cast<uint8*>(vals),
                      reinterpret_cast<uint8*>(vals) + 12);
        CTask* created = Self::CreateTask();
        Self* c = static_cast<Self*>(created);
        assert(c->m_fDesiredHeading == 1.25f);
        assert(c->m_fHeadingChangeRateFrac == 0.5f);
        assert(c->m_fHeadingTolerance == 0.2f);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        delete created;
    }

    std::printf("test_task_simple_achieve_heading: OK\n");
    return 0;
}
