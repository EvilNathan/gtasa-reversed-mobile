// Host tests for CTaskComplexInvestigateDeadPed
// (source/game/Task/TaskComplexInvestigateDeadPed.cpp). Fake
// peds are raw buffers with the fields the .cpp reads by
// offset (position +0x08, matrix +0x18, anim group +0x630);
// fake subtasks carry a hand-built vtable (GetTaskType slot
// 5). Already-reversed externals are stubbed weak (the real
// definition wins when linked); unmapped/wrapper-known ones
// and the CTaskComplex base (weak inert stubs exist in
// tests/collision_stubs.cpp) are stubbed strong. No
// libc/libm/std:: stubs (rand/sqrt are the real ones).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexInvestigateDeadPed.h"

namespace {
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

using Self = CTaskComplexInvestigateDeadPed;

// Fake ped: pool ref +0x100 (test-only).
alignas(8) char g_pedRaw[2][0x700];
alignas(8) char g_matrixRaw[0x40];
CPed* MakePed(int index, float x, float y, float z) {
    void* p = g_pedRaw[index];
    std::memset(p, 0, 0x700);
    Put<float>(p, 0x08, x);
    Put<float>(p, 0x0C, y);
    Put<float>(p, 0x10, z);
    return static_cast<CPed*>(p);
}

// Fake subtask: vtable 0x00, type 0x10, 903 fields at
// 0x1C/0x28/0x2C/0x30.
void* g_fakeVtable[16];
int g_typeCalls = 0;
int32 FakeType(const void* self) {
    ++g_typeCalls;
    return Get<int32>(self, 0x10);
}
CTask* MakeSubTask(int32 type) {
    void* p = std::malloc(0x38);
    std::memset(p, 0, 0x38);
    Put<void*>(p, 0, g_fakeVtable);
    Put<int32>(p, 0x10, type);
    return static_cast<CTask*>(p);
}
int32 TypeOf(CTask* task) {
    assert(task != nullptr);
    return Get<int32>(task, 0x10);
}

// Recorded stub activity.
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
int g_lookCalls = 0;
const char* g_lookName = nullptr;
void* g_lookPed = nullptr;
void* g_lookEntity = nullptr;
int32 g_lookTime = -1, g_lookPriority = -1;
void* g_lookPos = reinterpret_cast<void*>(1);
int32 g_lookFlag = -1, g_lookBlend = -1, g_lookFlags = -1;
int32 g_lookKeep = -1;
float g_lookSpeed = 0;
float g_radianArgs[4] = {0, 0, 0, 0};
int g_standCalls = 0;
int32 g_standTime = -1;
bool g_standFlag1 = true, g_standFlag2 = true;
float g_standRadius = 0;
int g_runCalls = 0;
int32 g_runGroup = -1, g_runAnim = -1;
float g_runSpeed = 0;
bool g_runFlag = true;
int g_goToCalls = 0;
int32 g_goToMove = -1;
CVector g_goToTarget;
float g_goToRadius = 0;
bool g_goToFlag1 = true, g_goToFlag2 = true;
int g_signalCalls = 0;
void* g_signalPed = nullptr;
int32 g_signalFlag = 0, g_signalSignal = -1;
int g_headingCalls = 0;
float g_headingArgs[3] = {0, 0, 0};
int g_goStandCalls = 0;
int32 g_goStandMove = -1;
CVector g_goStandTarget;
float g_goStandRadius = 0, g_goStandSlow = 0;
bool g_goStandFlag1 = true, g_goStandFlag2 = true;
int g_sayCalls = 0;
void* g_sayPed = nullptr;
int32 g_sayPhrase = -1;
float g_sayVolume = 0;
uint8 g_saved[64];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

void ResetRecords() {
    g_registerCalls = g_cleanupCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_lookCalls = g_standCalls = g_runCalls = g_goToCalls = 0;
    g_signalCalls = g_headingCalls = g_goStandCalls = 0;
    g_sayCalls = 0;
    g_typeCalls = 0;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
}
} // namespace

// --- data globals the .cpp reaches by asm label (strong) -------
extern "C" {
int32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
uint8 g_useDataFence asm("UseDataFence") = 0;
char g_ikChainMan[16] asm("g_ikChainMan");
float g_goToTargetRadius asm(
    "_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") = 0.75f;
char g_taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs: already reversed in the ledger ----------------
extern "C" __attribute__((weak)) void StubRegister(void* entity,
                                                   void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void StubRegister(void* entity,
                                                   void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
extern "C" __attribute__((weak)) void StubCleanUp(void* entity,
                                                  void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void StubCleanUp(void* entity,
                                                  void**) {
    ++g_cleanupCalls;
    assert(entity != nullptr);
}
extern "C" __attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) void StubNormalise(void* self) {
    // Real semantics incl. zero-length quirk (x = 1).
    float* v = static_cast<float*>(self);
    const float magSq = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    if (magSq <= 0.0f) {
        v[0] = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
}
extern "C" __attribute__((weak)) void
StubLookAt(void* ik, const char* name, void* ped, void* entity,
           int32 time, int32 priority, void* pos, uint8 flag,
           float speed, int32 blend, int32 flags, uint8 keep)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
extern "C" __attribute__((weak)) void
StubLookAt(void* ik, const char* name, void* ped, void* entity,
           int32 time, int32 priority, void* pos, uint8 flag,
           float speed, int32 blend, int32 flags, uint8 keep) {
    ++g_lookCalls;
    assert(ik == g_ikChainMan);
    g_lookName = name;
    g_lookPed = ped;
    g_lookEntity = entity;
    g_lookTime = time;
    g_lookPriority = priority;
    g_lookPos = pos;
    g_lookFlag = flag;
    g_lookSpeed = speed;
    g_lookBlend = blend;
    g_lookFlags = flags;
    g_lookKeep = keep;
}
extern "C" __attribute__((weak)) float
StubGetRadian(float x1, float y1, float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float
StubGetRadian(float x1, float y1, float x2, float y2) {
    g_radianArgs[0] = x1;
    g_radianArgs[1] = y1;
    g_radianArgs[2] = x2;
    g_radianArgs[3] = y2;
    return 1.25f;
}
extern "C" __attribute__((weak)) void
StubHeadingCtor(void* self, float heading, float rate,
                float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
extern "C" __attribute__((weak)) void
StubHeadingCtor(void* self, float heading, float rate,
                float tolerance) {
    ++g_headingCalls;
    g_headingArgs[0] = heading;
    g_headingArgs[1] = rate;
    g_headingArgs[2] = tolerance;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 902);
}
extern "C" __attribute__((weak)) void StubGoStandCtor(
    void* self, int32 move, const CVector& target, float radius,
    float slow, bool flag1, bool flag2)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
extern "C" __attribute__((weak)) void StubGoStandCtor(
    void* self, int32 move, const CVector& target, float radius,
    float slow, bool flag1, bool flag2) {
    ++g_goStandCalls;
    g_goStandMove = move;
    g_goStandTarget = target;
    g_goStandRadius = radius;
    g_goStandSlow = slow;
    g_goStandFlag1 = flag1;
    g_goStandFlag2 = flag2;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 903);
}
__attribute__((weak)) float g_goStandRadiusStatic asm(
    "_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE") =
    0.5f;
__attribute__((weak)) float g_goStandSlowStatic asm(
    "_ZN34CTaskComplexGoToPointAndStandStill"
    "20ms_fSlowDownDistanceE") = 2.0f;
extern "C" __attribute__((weak)) void
StubSay(void* ped, uint16 phrase, uint32, float volume, uint8,
        uint8, uint8) asm("_ZN4CPed3SayEtjfhhh");
extern "C" __attribute__((weak)) void
StubSay(void* ped, uint16 phrase, uint32, float volume, uint8,
        uint8, uint8) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayPhrase = phrase;
    g_sayVolume = volume;
}
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}

// --- strong stubs (unmapped / wrapper-known / base) ------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubStandStillCtor(void* self, int32 time, bool flag1,
                        bool flag2, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void* self, int32 time, bool flag1,
                        bool flag2, float radius) {
    ++g_standCalls;
    g_standTime = time;
    g_standFlag1 = flag1;
    g_standFlag2 = flag2;
    g_standRadius = radius;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 203);
}
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float speed, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float speed, bool flag) {
    ++g_runCalls;
    g_runGroup = group;
    g_runAnim = anim;
    g_runSpeed = speed;
    g_runFlag = flag;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 400);
}
void StubGoToPointCtor(void* self, int32 move,
                       const CVector& target, float radius,
                       bool flag1, bool flag2)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoToPointCtor(void* self, int32 move,
                       const CVector& target, float radius,
                       bool flag1, bool flag2) {
    ++g_goToCalls;
    g_goToMove = move;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToFlag1 = flag1;
    g_goToFlag2 = flag2;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 900);
}
void StubSignalAtPedCtor(void* self, void* ped, int32 flag,
                         uint8 signal)
    asm("_ZN23CTaskComplexSignalAtPedC1EP4CPedih");
void StubSignalAtPedCtor(void* self, void* ped, int32 flag,
                         uint8 signal) {
    ++g_signalCalls;
    g_signalPed = ped;
    g_signalFlag = flag;
    g_signalSignal = signal;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 1210);
}
int32 StubGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGettPoolPedRef(void* ped) {
    return Get<int32>(ped, 0x100);
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize error path needs a lying GetTaskType.
class BadTask : public Self {
public:
    using Self::Self;
    int32 GetTaskType() const override { return 999; }
};

void CheckLookAt(CPed* ped, CPed* dead, int32 time) {
    assert(std::strcmp(g_lookName, "TaskInvDeadPed") == 0);
    assert(g_lookPed == ped);
    assert(g_lookEntity == dead);
    assert(g_lookTime == time);
    assert(g_lookPriority == 5);
    assert(g_lookPos == nullptr);
    assert(g_lookFlag == 0);
    assert(g_lookSpeed == 0.25f);
    assert(g_lookBlend == 500);
    assert(g_lookFlags == 3);
    assert(g_lookKeep == 0);
}
} // namespace

int main() {
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_useDataFence = 0;
    ResetRecords();

    CPed* ped = MakePed(0, 10.0f, 20.0f, 3.0f);
    CPed* dead = MakePed(1, 13.0f, 24.0f, 1.0f);
    Put<int32>(ped, 0x630, 77);
    Put<int32>(dead, 0x100, 4242);

    // Ctor: zeroed fields, untouched pad, reference registered.
    alignas(8) char raw[0x50];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self(dead);
    assert(g_baseCtorCalls == 1);
    assert(task->m_pDeadPed == dead);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(raw, 0x2A) == 0xAB); // timer pad (quirk)
    assert(Get<uint8>(raw, 0x4C) == 0xAB); // tail pad (quirk)
    assert(task->m_vTargetPos.x == 0 && task->m_vTargetPos.y == 0 &&
           task->m_vTargetPos.z == 0);
    assert(task->m_fTargetHeading == 0);
    assert(task->m_vStartPos.x == 0 && task->m_iLookTime == 0);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == dead);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pDeadPed));
    assert(task->GetTaskType() == 600);
    assert(Self::ms_iMaxSeekTime == 10000);
    assert(Self::ms_iMinLookTime == 5000);
    assert(Self::ms_iMaxLookTime == 7000);

    // ComputeTargetPos: dead + 2 * unit(ped - dead), z of dead.
    CVector out;
    task->ComputeTargetPos(ped, out);
    // dir = (-3,-4,0)/5 = (-0.6,-0.8,0)
    assert(std::fabs(out.x - 11.8f) < 1e-5f);
    assert(std::fabs(out.y - 22.4f) < 1e-5f);
    assert(out.z == 1.0f);
    // Matrix position wins over the +0x08 position.
    std::memset(g_matrixRaw, 0, sizeof(g_matrixRaw));
    Put<float>(g_matrixRaw, 0x30, 13.0f);
    Put<float>(g_matrixRaw, 0x34, 20.0f);
    Put<float>(g_matrixRaw, 0x38, 9.0f);
    Put<void*>(dead, 0x18, g_matrixRaw);
    task->ComputeTargetPos(ped, out);
    assert(out.x == 11.0f && out.y == 20.0f && out.z == 9.0f);
    Put<void*>(dead, 0x18, nullptr);
    // Same xy as dead ped: zero-length Normalise quirk x = 1.
    CPed* same = MakePed(0, 13.0f, 24.0f, 3.0f);
    Put<int32>(same, 0x630, 77);
    task->ComputeTargetPos(same, out);
    assert(out.x == 15.0f && out.y == 24.0f && out.z == 1.0f);
    ped = MakePed(0, 10.0f, 20.0f, 3.0f);
    Put<int32>(ped, 0x630, 77);

    // CreateFirst: start pos, exact look-time roll, 203 +
    // LookAt(1000). Timer is NOT started (quirk).
    std::srand(123);
    const int32 expectedLook =
        5000 + static_cast<int32>(
                   static_cast<float>(std::rand() & 0xFFFF) *
                   1.52587890625e-05f * 2000.0f);
    std::srand(123);
    CTask* sub = task->CreateFirstSubTask(ped);
    assert(TypeOf(sub) == 203);
    assert(g_lastAllocSize == 0x28);
    assert(g_standCalls == 1 && g_standTime == 1000);
    assert(!g_standFlag1 && !g_standFlag2);
    assert(g_standRadius == 8.0f);
    assert(g_lookCalls == 1);
    CheckLookAt(ped, dead, 1000);
    assert(task->m_vStartPos.x == 10.0f &&
           task->m_vStartPos.y == 20.0f &&
           task->m_vStartPos.z == 3.0f);
    assert(task->m_iLookTime == expectedLook);
    assert(task->m_timer.m_bIsActive == 0); // quirk
    std::free(sub);

    // CreateSubTask: every type + unknown/1302 nullptr.
    ResetRecords();
    sub = task->CreateSubTask(203, ped);
    assert(TypeOf(sub) == 203 && g_lastAllocSize == 0x28);
    CheckLookAt(ped, dead, 1000);
    std::free(sub);
    sub = task->CreateSubTask(400, ped);
    assert(TypeOf(sub) == 400 && g_lastAllocSize == 0x30);
    assert(g_runGroup == 77 && g_runAnim == 4);
    assert(g_runSpeed == 4.0f && !g_runFlag);
    std::free(sub);
    sub = task->CreateSubTask(900, ped);
    assert(TypeOf(sub) == 900 && g_lastAllocSize == 0x38);
    assert(g_goToMove == 4);
    assert(g_goToTarget.x == 10.0f && g_goToTarget.y == 20.0f &&
           g_goToTarget.z == 3.0f);
    assert(g_goToRadius == 0.75f);
    assert(!g_goToFlag1 && !g_goToFlag2);
    std::free(sub);
    task->m_fTargetHeading = 2.5f;
    sub = task->CreateSubTask(902, ped);
    assert(TypeOf(sub) == 902 && g_lastAllocSize == 0x20);
    assert(g_headingArgs[0] == 2.5f);
    assert(g_headingArgs[1] == 0.5f && g_headingArgs[2] == 0.2f);
    std::free(sub);
    sub = task->CreateSubTask(903, ped);
    assert(TypeOf(sub) == 903 && g_lastAllocSize == 0x38);
    assert(g_goStandMove == 6);
    assert(std::fabs(g_goStandTarget.x - 11.8f) < 1e-5f);
    assert(std::fabs(g_goStandTarget.y - 22.4f) < 1e-5f);
    assert(g_goStandTarget.z == 1.0f);
    assert(task->m_vTargetPos.x == g_goStandTarget.x);
    assert(g_goStandRadius == 0.5f && g_goStandSlow == 2.0f);
    assert(!g_goStandFlag1 && !g_goStandFlag2);
    std::free(sub);
    sub = task->CreateSubTask(1210, ped);
    assert(TypeOf(sub) == 1210 && g_lastAllocSize == 0x28);
    assert(g_signalPed == dead);
    assert(g_signalFlag == -1 && g_signalSignal == 0);
    std::free(sub);
    assert(task->CreateSubTask(1302, ped) == nullptr);
    assert(task->CreateSubTask(999, ped) == nullptr);
    assert(task->CreateSubTask(-1, ped) == nullptr);

    // CreateNext: full transition chain.
    auto nextFrom = [&](int32 type) {
        CTask* fake = MakeSubTask(type);
        task->m_pSubTask = fake;
        CTask* next = task->CreateNextSubTask(ped);
        std::free(fake);
        task->m_pSubTask = nullptr;
        return next;
    };
    ResetRecords();
    sub = nextFrom(203);
    assert(TypeOf(sub) == 903);
    std::free(sub);
    sub = nextFrom(903);
    assert(TypeOf(sub) == 902);
    assert(g_radianArgs[0] == 13.0f && g_radianArgs[1] == 24.0f);
    assert(g_radianArgs[2] == 10.0f && g_radianArgs[3] == 20.0f);
    assert(task->m_fTargetHeading == 1.25f);
    assert(g_headingArgs[0] == 1.25f);
    std::free(sub);
    task->m_iLookTime = 6543;
    sub = nextFrom(902);
    assert(TypeOf(sub) == 1210);
    assert(g_lookCalls == 1);
    CheckLookAt(ped, dead, 6543);
    std::free(sub);
    sub = nextFrom(1210);
    assert(TypeOf(sub) == 400);
    std::free(sub);
    sub = nextFrom(400);
    assert(TypeOf(sub) == 900);
    std::free(sub);
    assert(nextFrom(900) == nullptr); // via 1302
    assert(nextFrom(202) == nullptr);
    assert(nextFrom(1302) == nullptr);

    // Control: no dead ped -> nullptr even with a subtask.
    CTask* fake = MakeSubTask(400);
    task->m_pSubTask = fake;
    CPed* savedDead = task->m_pDeadPed;
    task->m_pDeadPed = nullptr;
    assert(task->ControlSubTask(ped) == nullptr);
    assert(g_sayCalls == 0);
    task->m_pDeadPed = savedDead;
    // 400: ped says 181, subtask returned, type asked twice.
    ResetRecords();
    assert(task->ControlSubTask(ped) == fake);
    assert(g_sayCalls == 1 && g_sayPed == ped);
    assert(g_sayPhrase == 181 && g_sayVolume == 1.0f);
    assert(g_typeCalls == 2); // quirk
    std::free(fake);
    // Other types: untouched.
    fake = MakeSubTask(203);
    task->m_pSubTask = fake;
    assert(task->ControlSubTask(ped) == fake);
    assert(g_sayCalls == 1);
    std::free(fake);

    // Control 903, target barely moved (distSq <= 1): no
    // retarget. m_vTargetPos currently (11.8, 22.4, 1).
    fake = MakeSubTask(903);
    task->m_pSubTask = fake;
    Put<float>(fake, 0x1C, 11.8f);
    assert(task->ControlSubTask(ped) == fake);
    assert(Get<float>(fake, 0x20) == 0.0f); // untouched
    // Dead ped moved far: retarget writes target/radius/
    // slow-down and sets flag bit2, preserving other bits.
    MakePed(1, 30.0f, 20.0f, 2.0f);
    Put<int32>(dead, 0x100, 4242);
    Put<uint8>(fake, 0x30, 0x01);
    assert(task->ControlSubTask(ped) == fake);
    // dir = (-20,0,0) -> target (28,20,2)
    assert(task->m_vTargetPos.x == 28.0f);
    assert(task->m_vTargetPos.y == 20.0f);
    assert(task->m_vTargetPos.z == 2.0f);
    assert(Get<float>(fake, 0x1C) == 28.0f);
    assert(Get<float>(fake, 0x20) == 20.0f);
    assert(Get<float>(fake, 0x24) == 2.0f);
    assert(Get<float>(fake, 0x28) == 0.5f);
    assert(Get<float>(fake, 0x2C) == 2.0f);
    assert(Get<uint8>(fake, 0x30) == 0x05);
    // Radius-only difference is dropped (quirk): move the
    // dead ped again but pre-sync target+slow-down, with a
    // wrong radius that must survive.
    MakePed(1, 10.0f, 40.0f, 2.0f);
    Put<int32>(dead, 0x100, 4242);
    // new target: dir (0,-20,0) -> (10,38,2); distSq from
    // (28,20,2) is large, so m_vTargetPos updates, but the
    // subtask already matches target+slow-down.
    Put<float>(fake, 0x1C, 10.0f);
    Put<float>(fake, 0x20, 38.0f);
    Put<float>(fake, 0x24, 2.0f);
    Put<float>(fake, 0x28, 9.0f); // wrong radius
    Put<float>(fake, 0x2C, 2.0f);
    Put<uint8>(fake, 0x30, 0x00);
    assert(task->ControlSubTask(ped) == fake);
    assert(task->m_vTargetPos.y == 38.0f);
    assert(Get<float>(fake, 0x28) == 9.0f); // dropped (quirk)
    assert(Get<uint8>(fake, 0x30) == 0x00);
    // Timer: inactive ignores expiry (the normal state,
    // quirk); active+expired returns nullptr; stopped
    // restarts instead of expiring.
    g_timeMs = 100000;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 1;
    task->m_timer.m_bIsActive = 0;
    assert(task->ControlSubTask(ped) == fake);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 0;
    assert(task->ControlSubTask(ped) == nullptr);
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iDuration = 10000;
    assert(task->ControlSubTask(ped) == fake);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 100000);
    task->m_timer.m_bIsActive = 0;
    std::free(fake);
    task->m_pSubTask = nullptr;
    MakePed(1, 13.0f, 24.0f, 1.0f);
    Put<int32>(dead, 0x100, 4242);

    // Clone: only the dead ped carries over (quirk).
    ResetRecords();
    CTask* clone = task->Clone();
    assert(g_lastAllocSize == 0x50);
    assert(g_registerCalls == 1 && g_registerEntity == dead);
    Self* cloneSelf = static_cast<Self*>(clone);
    assert(cloneSelf->m_pDeadPed == dead);
    assert(cloneSelf->m_iLookTime == 0);
    assert(cloneSelf->m_vTargetPos.x == 0);
    assert(cloneSelf->m_fTargetHeading == 0);
    delete cloneSelf;
    assert(g_cleanupCalls == 1 && g_taskDeleteCalls == 1);
    assert(g_baseDtorCalls == 1);

    // Serialize: type + pool ref; fence; null dead ped -1;
    // lying GetTaskType -> error after saving the type.
    ResetRecords();
    task->Serialize();
    assert(g_savedLen == 8);
    assert(Get<int32>(g_saved, 0) == 600);
    assert(Get<int32>(g_saved, 4) == 4242);
    assert(g_fenceCalls == 0);
    g_useDataFence = 1;
    ResetRecords();
    task->Serialize();
    assert(g_fenceCalls == 2 && g_savedLen == 8);
    g_useDataFence = 0;
    task->m_pDeadPed = nullptr;
    ResetRecords();
    task->Serialize();
    assert(Get<int32>(g_saved, 4) == -1);
    task->m_pDeadPed = dead;
    alignas(8) char badRaw[0x50];
    BadTask* bad = ::new (badRaw) BadTask(dead);
    ResetRecords();
    bad->Serialize();
    assert(g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 999);
    assert(g_errorCalls == 1);
    assert(g_errorExpected == 600 && g_errorActual == 999);
    bad->~BadTask();

    // Null dead ped ctor/dtor: no reference calls.
    ResetRecords();
    alignas(8) char nullRaw[0x50];
    Self* nullTask = ::new (nullRaw) Self(nullptr);
    assert(g_registerCalls == 0);
    nullTask->~Self();
    assert(g_cleanupCalls == 0 && g_baseDtorCalls == 1);

    task->~Self();
    assert(g_cleanupCalls == 1);

    std::printf("test_task_complex_investigate_dead_ped: OK\n");
    return 0;
}
