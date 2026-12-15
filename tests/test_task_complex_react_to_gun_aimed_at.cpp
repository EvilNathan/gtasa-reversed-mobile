// Host tests for CTaskComplexReactToGunAimedAt
// (source/game/Task/TaskComplexReactToGunAimedAt.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std::/global new/delete stubs
// (rand/malloc/free are the real ones; rand is predicted by
// re-seeding), and no stub for this class's vtable/typeinfo;
// subtask vtables are weak externs in the .cpp and stay null
// here, so those vtable pointers read as 0x10. The
// base-class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexReactToGunAimedAt.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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

Raw g_ped, g_aggressor, g_vehicle, g_ptr728, g_sub, g_pedMatrix,
    g_aggMatrix;
void* g_subVtable[16];
int32 g_subType = 0;
int g_subTypeCalls = 0, g_subAbortCalls = 0;
bool g_subAbortResult = true;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -999;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_sayCalls = 0;
void* g_sayPed = nullptr;
int32 g_sayArgs[6] = {};
float g_sayFloat = 0;
float g_angleArgs[4] = {};
float g_angleResult = 2.5f, g_limitArg = 0, g_limitResult = 1.25f;
int g_achieveCalls = 0;
float g_achieveArgs[3] = {};
int g_runAnimCalls = 0, g_runTimedCalls = 0;
int32 g_runAnimInts[3] = {}, g_runTimedInts[4] = {};
float g_runAnimSpeed = 0, g_runTimedFloats[2] = {};
std::string g_runAnimName, g_runTimedName;
bool g_runAnimFlag = true, g_runTimedFlag = true;
int g_leaveCarCalls = 0;
void* g_leaveCarVehicle = nullptr;
int32 g_leaveCarInts[2] = {};
bool g_leaveCarBools[2] = {};
int g_fleeCalls = 0;
void* g_fleeEntity = nullptr;
bool g_fleeBool = true;
float g_fleeFloats[2] = {};
int32 g_fleeInts[2] = {};
float g_nodeArgs[2] = {};
int32 g_nodeResult = 77;
int g_wanderCalls = 0;
int32 g_wanderInts[2] = {};
bool g_wanderBool = false;
float g_wanderRadius = 0;
int g_fenceCalls = 0;
std::vector<int32> g_saved;
int g_poolRefCalls = 0;
void* g_poolRefPed = nullptr;
int32 g_poolRefResult = 4242;
int g_serializeErrorCalls = 0;
int32 g_serializeErrorArgs[2] = {};

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_sayCalls = 0;
    g_achieveCalls = g_runAnimCalls = g_runTimedCalls = 0;
    g_leaveCarCalls = g_fleeCalls = g_wanderCalls = 0;
    g_fenceCalls = 0;
    g_saved.clear();
    g_poolRefCalls = 0;
    g_serializeErrorCalls = 0;
    g_subTypeCalls = g_subAbortCalls = 0;
    g_subAbortResult = true;
    for (Raw* r : {&g_ped, &g_aggressor, &g_vehicle, &g_ptr728,
                   &g_sub, &g_pedMatrix, &g_aggMatrix})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Aggressor() { return reinterpret_cast<CPed*>(g_aggressor.b); }
using Task = CTaskComplexReactToGunAimedAt;
void FreeSub(CTask* task) { std::free(task); }
// Predict the next rand()-scaled duration the .cpp computes.
int32 PredictRand(int32 scale, int32 base) {
    std::srand(12345);
    const int32 expected =
        static_cast<int32>(static_cast<float>(std::rand() & 0xFFFF) *
                           1.52587890625e-05f *
                           static_cast<float>(scale)) +
        base;
    std::srand(12345);
    return expected;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1000;
float headingRate asm(
    "_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
    0.11f;
float headingTol asm(
    "_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") = 0.22f;
float fleeSafe asm(
    "_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE") = 33.0f;
int32 fleeTime asm("_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE") =
    4444;
int32 fleePeriod asm(
    "_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE") =
    555;
float fleeThresh asm(
    "_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE") =
    6.5f;
float wanderRadius asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") =
    7.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void StubSay(void* ped, uint16 a, uint32 b,
                                   float c, uint8 d, uint8 e,
                                   uint8 f)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 a, uint32 b,
                                   float c, uint8 d, uint8 e,
                                   uint8 f) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayArgs[0] = a;
    g_sayArgs[1] = static_cast<int32>(b);
    g_sayFloat = c;
    g_sayArgs[2] = d;
    g_sayArgs[3] = e;
    g_sayArgs[4] = f;
}
__attribute__((weak)) float StubAngle(float x1, float y1, float x2,
                                      float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngle(float x1, float y1, float x2,
                                      float y2) {
    g_angleArgs[0] = x1;
    g_angleArgs[1] = y1;
    g_angleArgs[2] = x2;
    g_angleArgs[3] = y2;
    return g_angleResult;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    g_limitArg = angle;
    return g_limitResult;
}
__attribute__((weak)) int32 StubNodeHeading(float x, float y)
    asm("_ZN8CGeneral24GetNodeHeadingFromVectorEff");
__attribute__((weak)) int32 StubNodeHeading(float x, float y) {
    g_nodeArgs[0] = x;
    g_nodeArgs[1] = y;
    return g_nodeResult;
}
__attribute__((weak)) void StubAchieve(void*, float heading,
                                       float rate, float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
__attribute__((weak)) void StubAchieve(void*, float heading,
                                       float rate, float tolerance) {
    ++g_achieveCalls;
    g_achieveArgs[0] = heading;
    g_achieveArgs[1] = rate;
    g_achieveArgs[2] = tolerance;
}
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
    g_leaveCarInts[0] = a;
    g_leaveCarInts[1] = b;
    g_leaveCarBools[0] = c;
    g_leaveCarBools[1] = d;
}
__attribute__((weak)) void StubFlee(void*, void* entity, bool a,
                                    float safe, int32 fleeTimeArg,
                                    int32 period, float threshold)
    asm("_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif");
__attribute__((weak)) void StubFlee(void*, void* entity, bool a,
                                    float safe, int32 fleeTimeArg,
                                    int32 period, float threshold) {
    ++g_fleeCalls;
    g_fleeEntity = entity;
    g_fleeBool = a;
    g_fleeFloats[0] = safe;
    g_fleeInts[0] = fleeTimeArg;
    g_fleeInts[1] = period;
    g_fleeFloats[1] = threshold;
}
__attribute__((weak)) void StubWander(void*, int32 a, int32 heading,
                                      bool b, float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWander(void*, int32 a, int32 heading,
                                      bool b, float radius) {
    ++g_wanderCalls;
    g_wanderInts[0] = a;
    g_wanderInts[1] = heading;
    g_wanderBool = b;
    g_wanderRadius = radius;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    assert(size == 4);
    g_saved.push_back(*static_cast<int32*>(data));
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubRunAnim(void*, int32 group, int32 anim, float speed,
                 int32 duration, const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnim(void*, int32 group, int32 anim, float speed,
                 int32 duration, const char* name, bool flag) {
    ++g_runAnimCalls;
    g_runAnimInts[0] = group;
    g_runAnimInts[1] = anim;
    g_runAnimSpeed = speed;
    g_runAnimInts[2] = duration;
    g_runAnimName = name;
    g_runAnimFlag = flag;
}
void StubRunTimed(void*, int32 group, int32 anim, float a, float b,
                  int32 duration, int32 type, const char* name,
                  bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId"
        "11AnimationIdffiiPKcb");
void StubRunTimed(void*, int32 group, int32 anim, float a, float b,
                  int32 duration, int32 type, const char* name,
                  bool flag) {
    ++g_runTimedCalls;
    g_runTimedInts[0] = group;
    g_runTimedInts[1] = anim;
    g_runTimedFloats[0] = a;
    g_runTimedFloats[1] = b;
    g_runTimedInts[2] = duration;
    g_runTimedInts[3] = type;
    g_runTimedName = name;
    g_runTimedFlag = flag;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
int32 StubPoolRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubPoolRef(void* ped) {
    ++g_poolRefCalls;
    g_poolRefPed = ped;
    return g_poolRefResult;
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

namespace {
struct Derived : Task {
    explicit Derived(int32 type) : Task(Aggressor()), type(type) {}
    int32 type;
    mutable int typeCalls = 0;
    int32 GetTaskType() const override {
        ++typeCalls;
        return type;
    }
};
} // namespace

int main() {
    // Ctor / dtor / Clone / GetTaskType; timer pad untouched.
    ResetFakes();
    Task* task = new Task(Aggressor());
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
    assert(task->m_pAggressorPed == Aggressor());
    assert(task->m_timer.m_iStartTime == 0 &&
           task->m_timer.m_iDuration == 0 &&
           task->m_timer.m_bIsActive == 0 &&
           task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(task, 0x2A) == 0xAB &&
           Get<uint8>(task, 0x2C) == 0xAB);
    assert(g_registerCalls == 1 &&
           g_registerEntity == g_aggressor.b &&
           g_registerRef ==
               reinterpret_cast<void**>(&task->m_pAggressorPed));
    assert(task->GetTaskType() == 601);
    task->m_timer.m_iStartTime = 99;
    task->m_timer.m_bIsActive = 1;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_pAggressorPed == Aggressor());
    assert(clone->m_timer.m_iStartTime == 0 &&
           clone->m_timer.m_bIsActive == 0);
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2);

    // Null aggressor: no register/cleanup.
    ResetFakes();
    task = new Task(nullptr);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // CreateFirst / 202 pause: duration 0 unless in vehicle.
    ResetFakes();
    task = new Task(Aggressor());
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<int32>(sub, 0x1C) == 0);
    FreeSub(sub);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b); // vehicle, bit0 clear
    sub = task->CreateSubTask(202, Ped());
    assert(Get<int32>(sub, 0x1C) == 0);
    FreeSub(sub);
    Put<uint8>(g_ped.b, 0x585, 1); // in vehicle: rand duration
    const int32 pauseDuration = PredictRand(1000, 1000);
    sub = task->CreateFirstSubTask(Ped());
    assert(Get<int32>(sub, 0x1C) == pauseDuration);
    FreeSub(sub);
    delete task;

    // 412 cower / 413 hands up inline construction.
    ResetFakes();
    task = new Task(Aggressor());
    sub = task->CreateSubTask(412, Ped());
    assert(g_allocSizes.back() == 0x30 && g_runAnimCalls == 1);
    assert(g_runAnimInts[0] == 0 && g_runAnimInts[1] == 143 &&
           g_runAnimSpeed == 4.0f && g_runAnimInts[2] == 412 &&
           g_runAnimName == "Cower" && !g_runAnimFlag);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    FreeSub(sub);
    const int32 handsDuration = PredictRand(2000, 3000);
    sub = task->CreateSubTask(413, Ped());
    assert(g_allocSizes.back() == 0x40 && g_runTimedCalls == 1);
    assert(g_runTimedInts[0] == 0 && g_runTimedInts[1] == 142 &&
           g_runTimedFloats[0] == 4.0f &&
           g_runTimedFloats[1] == -4.0f &&
           g_runTimedInts[2] == handsDuration &&
           g_runTimedInts[3] == 413 &&
           g_runTimedName == "HandsUp" && !g_runTimedFlag);
    FreeSub(sub);
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    assert(task->CreateSubTask(-1, Ped()) == nullptr);
    delete task;

    // 704 leave car, 911 smart flee (statics forwarded).
    ResetFakes();
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    task = new Task(Aggressor());
    sub = task->CreateSubTask(704, Ped());
    assert(g_allocSizes.back() == 0x50 && g_leaveCarCalls == 1);
    assert(g_leaveCarVehicle == g_vehicle.b &&
           g_leaveCarInts[0] == 0 && g_leaveCarInts[1] == 0 &&
           g_leaveCarBools[0] && !g_leaveCarBools[1]);
    FreeSub(sub);
    sub = task->CreateSubTask(911, Ped());
    assert(g_allocSizes.back() == 0x50 && g_fleeCalls == 1);
    assert(g_fleeEntity == g_aggressor.b && !g_fleeBool &&
           g_fleeFloats[0] == 33.0f && g_fleeInts[0] == 4444 &&
           g_fleeInts[1] == 555 && g_fleeFloats[1] == 6.5f);
    FreeSub(sub);
    delete task;

    // 902 achieve heading: aggressor matrix pos minus ped pos.
    ResetFakes();
    Put<void*>(g_aggressor.b, 0x18, g_aggMatrix.b);
    Put<float>(g_aggMatrix.b, 0x30, 10.0f);
    Put<float>(g_aggMatrix.b, 0x34, 3.0f);
    Put<float>(g_ped.b, 0x08, 4.0f);
    Put<float>(g_ped.b, 0x0C, 5.0f);
    task = new Task(Aggressor());
    sub = task->CreateSubTask(902, Ped());
    assert(g_angleArgs[0] == 6.0f && g_angleArgs[1] == -2.0f &&
           g_angleArgs[2] == 0.0f && g_angleArgs[3] == 0.0f);
    assert(g_limitArg == 2.5f);
    assert(Get<float>(g_ped.b, 0x6C8) == 1.25f);
    assert(g_allocSizes.back() == 0x20 && g_achieveCalls == 1);
    assert(g_achieveArgs[0] == 1.25f &&
           g_achieveArgs[1] == 0.11f && g_achieveArgs[2] == 0.22f);
    FreeSub(sub);
    delete task;

    // 912 wander standard: heading away from aggressor, fields
    // zeroed, timer started, m_bIsStopped left as-is (quirk).
    ResetFakes();
    timerMs = 5000;
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<float>(g_pedMatrix.b, 0x30, 1.0f);
    Put<float>(g_pedMatrix.b, 0x34, 2.0f);
    Put<float>(g_aggressor.b, 0x08, 4.0f);
    Put<float>(g_aggressor.b, 0x0C, 6.0f);
    task = new Task(Aggressor());
    task->m_timer.m_bIsStopped = 1;
    sub = task->CreateSubTask(912, Ped());
    assert(g_nodeArgs[0] == -3.0f && g_nodeArgs[1] == -4.0f);
    assert(g_allocSizes.back() == 0x48 && g_wanderCalls == 1);
    assert(g_wanderInts[0] == 4 && g_wanderInts[1] == 77 &&
           g_wanderBool && g_wanderRadius == 7.5f);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<uint64>(sub, 0x34) == 0 &&
           Get<uint16>(sub, 0x3C) == 0 &&
           Get<int32>(sub, 0x40) == 0);
    assert(Get<uint8>(sub, 0x44) == 0xAB); // untouched tail
    assert(task->m_timer.m_bIsActive == 1 &&
           task->m_timer.m_bIsStopped == 1 &&
           task->m_timer.m_iStartTime == 5000 &&
           task->m_timer.m_iDuration == 10000);
    FreeSub(sub);
    delete task;

    // CreateNextSubTask transitions.
    ResetFakes();
    task = new Task(Aggressor());
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 202; // not in vehicle -> 902
    sub = task->CreateNextSubTask(Ped());
    assert(g_achieveCalls == 1);
    FreeSub(sub);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    sub = task->CreateNextSubTask(Ped()); // in vehicle -> 704
    assert(g_leaveCarCalls == 1);
    FreeSub(sub);
    g_subType = 704;
    sub = task->CreateNextSubTask(Ped());
    assert(g_achieveCalls == 2);
    FreeSub(sub);
    g_subType = 902;
    Put<void*>(g_ped.b, 0x728, g_ptr728.b);
    Put<uint8>(g_ptr728.b, 0x30, 0x80); // bit7 -> 412, no Say
    sub = task->CreateNextSubTask(Ped());
    assert(g_runAnimCalls == 1 && g_sayCalls == 0);
    FreeSub(sub);
    Put<uint8>(g_ptr728.b, 0x30, 0x7F); // Say(114) -> 413
    sub = task->CreateNextSubTask(Ped());
    assert(g_runTimedCalls == 1 && g_sayCalls == 1);
    assert(g_sayPed == g_ped.b && g_sayArgs[0] == 114 &&
           g_sayArgs[1] == 0 && g_sayFloat == 1.0f &&
           g_sayArgs[2] == 0 && g_sayArgs[3] == 0 &&
           g_sayArgs[4] == 0);
    FreeSub(sub);
    g_subType = 412; // Say(115) -> 911
    sub = task->CreateNextSubTask(Ped());
    assert(g_fleeCalls == 1 && g_sayCalls == 2 &&
           g_sayArgs[0] == 115);
    FreeSub(sub);
    g_subType = 413; // -> 912
    timerMs = 6000;
    sub = task->CreateNextSubTask(Ped());
    assert(g_wanderCalls == 1 &&
           task->m_timer.m_iStartTime == 6000);
    FreeSub(sub);
    g_subType = 911;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 912;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 999;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // ControlSubTask.
    ResetFakes();
    task = new Task(nullptr); // no aggressor -> nullptr
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 912;
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 0);
    delete task;

    ResetFakes();
    task = new Task(Aggressor());
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 413; // not wander -> returned as-is
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    g_subType = 912; // timer inactive -> returned as-is
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    // Not expired.
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 10000;
    timerMs = 10999;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    // Expired (start+duration == now): abort succeeds -> nullptr.
    timerMs = 11000;
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(g_subAbortCalls == 1 && g_subAbortPed == g_ped.b &&
           g_subAbortPriority == 1 && g_subAbortEvent == nullptr);
    // Abort fails -> subtask kept.
    g_subAbortResult = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    // Stopped timer restarts instead of expiring.
    g_subAbortResult = true;
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    timerMs = 20000;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_timer.m_bIsStopped == 0 &&
           task->m_timer.m_iStartTime == 20000);
    assert(g_subAbortCalls == 2);
    // Unsigned wrap quirk: negative sum compares huge.
    task->m_timer.m_iStartTime = -100;
    task->m_timer.m_iDuration = 50;
    timerMs = 0;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 2);
    delete task;

    // Serialize: type then aggressor pool ref; fence honoured.
    ResetFakes();
    useDataFence = 1;
    task = new Task(Aggressor());
    task->Serialize();
    assert(g_fenceCalls == 2);
    assert(g_saved.size() == 2 && g_saved[0] == 601 &&
           g_saved[1] == 4242);
    assert(g_poolRefCalls == 1 && g_poolRefPed == g_aggressor.b);
    assert(g_serializeErrorCalls == 0);
    delete task;
    ResetFakes();
    useDataFence = 0;
    task = new Task(nullptr);
    task->Serialize();
    assert(g_fenceCalls == 0);
    assert(g_saved.size() == 2 && g_saved[0] == 601 &&
           g_saved[1] == -1);
    assert(g_poolRefCalls == 0);
    delete task;

    // Serialize with a foreign GetTaskType: error path, three
    // virtual calls (quirk); matching type: two calls.
    ResetFakes();
    {
        Derived derived(999);
        derived.Serialize();
        assert(derived.typeCalls == 3);
        assert(g_saved.size() == 1 && g_saved[0] == 999);
        assert(g_serializeErrorCalls == 1 &&
               g_serializeErrorArgs[0] == 601 &&
               g_serializeErrorArgs[1] == 999);
    }
    ResetFakes();
    {
        Derived derived(601);
        derived.Serialize();
        assert(derived.typeCalls == 2);
        assert(g_saved.size() == 2 && g_saved[1] == 4242);
    }

    std::printf("test_task_complex_react_to_gun_aimed_at OK\n");
    return 0;
}
