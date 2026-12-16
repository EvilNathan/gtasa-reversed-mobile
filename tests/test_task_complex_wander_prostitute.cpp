// Host tests for CTaskComplexWanderProstitute
// (source/game/Task/TaskComplexWanderProstitute.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (they override the
// weak inert stubs in collision_stubs.cpp). No libc/libm/std::
// or vtable/typeinfo stubs for this class (base typeinfo is
// weak); rand/srand are the real libc ones, reseeded to pin the
// random threshold. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

#include "game/Task/TaskComplexWanderProstitute.h"

#define CHECK(x)                                                     \
    do {                                                             \
        if (!(x)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x);  \
            std::exit(1);                                            \
        }                                                            \
    } while (0)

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

Raw g_ped, g_intel, g_other, g_other2, g_playerData, g_vehicle,
    g_vehicle2, g_vehStruct, g_vehStruct2, g_cop;
void* g_subSentinel = reinterpret_cast<void*>(0x5E17);
std::size_t g_allocSizes[16];
int g_allocCount = 0;
int g_wanderCtorCalls = 0, g_wanderDtorCalls = 0;
int g_standardDtorCalls = 0;
int g_createSubCalls = 0;
int32 g_createSubType = -1;
const void* g_createSubPed = nullptr;
int g_updateDirCalls = 0, g_updatePathCalls = 0;
uint8 g_updatePathDirIn = 0;
void* g_updatePathLast = nullptr;
void* g_updatePathNext = nullptr;
void* g_updatePathDirOut = nullptr;
bool g_gang = false, g_chat = false, g_sexy = false;
int g_gangCalls = 0, g_chatCalls = 0, g_sexyCalls = 0;
bool g_isValid = true;
int g_isValidCalls = 0;
void* g_isValidPed = nullptr;
void* g_isValidPunter = nullptr;
int g_eventCtorCalls = 0, g_eventDtorCalls = 0;
void* g_eventCtorPed = nullptr;
int g_eventAddCalls = 0;
void* g_eventGroups[8];
bool g_eventFlags[8];
uint16 g_eventTypes[8];
void* g_swapOnAdd = nullptr; // written to nearby[1] on Add

void Reset() {
    for (Raw* r : {&g_ped, &g_intel, &g_other, &g_other2,
                   &g_playerData, &g_vehicle, &g_vehicle2,
                   &g_vehStruct, &g_vehStruct2, &g_cop})
        std::memset(r->b, 0, sizeof(r->b));
    g_allocCount = 0;
    g_wanderCtorCalls = g_wanderDtorCalls = 0;
    g_standardDtorCalls = 0;
    g_createSubCalls = 0;
    g_createSubType = -1;
    g_createSubPed = nullptr;
    g_updateDirCalls = g_updatePathCalls = 0;
    g_gang = g_chat = g_sexy = false;
    g_gangCalls = g_chatCalls = g_sexyCalls = 0;
    g_isValid = true;
    g_isValidCalls = 0;
    g_isValidPed = g_isValidPunter = nullptr;
    g_eventCtorCalls = g_eventDtorCalls = 0;
    g_eventCtorPed = nullptr;
    g_eventAddCalls = 0;
    g_swapOnAdd = nullptr;
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    // Candidate punter at nearby[0]: player data + vehicle with
    // a value that beats any threshold, at rest.
    Put<void*>(g_intel.b, 0x228, g_other.b);
    Put<void*>(g_other.b, 0x540, g_playerData.b);
    Put<void*>(g_other.b, 0x708, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x4A8, g_vehStruct.b);
    Put<int32>(g_vehStruct.b, 0xD8, 50000);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
uint32& PunterTime(CTaskComplexWanderProstitute& task) {
    return reinterpret_cast<CTaskComplexWanderProstituteTail&>(
               task)
        .m_iTimeToNextScanForPunters;
}
CTaskComplexWanderStandardTail& StdTail(
    CTaskComplexWanderProstitute& task) {
    return reinterpret_cast<CTaskComplexWanderStandardTail&>(
        task);
}
// Make the standard scan inert (timer running, not expired)
// and the punter scan due, so only the punter part acts.
void ArmPunterOnly(CTaskComplexWanderProstitute& task,
                   uint32 now) {
    StdTail(task).m_timer.m_iStartTime =
        static_cast<int32>(now);
    StdTail(task).m_timer.m_iDuration = 50;
    StdTail(task).m_timer.m_bIsActive = 1;
    StdTail(task).m_timer.m_bIsStopped = 0;
    StdTail(task).m_iMinNextScanTime = 0;
    PunterTime(task) = 0;
}
} // namespace

extern "C" {
extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) char wanderTypeInfo[32]
    asm("_ZTI18CTaskComplexWander");
__attribute__((weak)) char wanderStandardTypeInfo[32]
    asm("_ZTI26CTaskComplexWanderStandard");
__attribute__((weak)) extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
__attribute__((weak)) extern const float maxSolicitSpeedSqr
    asm("_ZN29CTaskComplexProstituteSolicit22ms_fMaxSolicitSpeedSqrE") =
    4.0f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius) {
    ++g_wanderCtorCalls;
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, moveState);
    Put<uint8>(self, 0x1C, dir);
    Put<float>(self, 0x20, radius);
    Put<uint16>(self, 0x24, 0xFFFF);
    Put<uint16>(self, 0x28, 0xFFFF);
    Put<int32>(self, 0x2C, 0);
    Put<uint8>(self, 0x30,
               static_cast<uint8>(
                   (Get<uint8>(self, 0x30) & 0xF0) |
                   (sensibly ? 1 : 0)));
}
__attribute__((weak)) void StubWanderDtor(void*)
    asm("_ZN18CTaskComplexWanderD2Ev");
__attribute__((weak)) void StubWanderDtor(void*) {
    ++g_wanderDtorCalls;
}
__attribute__((weak)) void StubStandardDtor(void*)
    asm("_ZN26CTaskComplexWanderStandardD2Ev");
__attribute__((weak)) void StubStandardDtor(void*) {
    ++g_standardDtorCalls;
}
__attribute__((weak)) int32 StubWanderTaskType(const void*)
    asm("_ZNK18CTaskComplexWander11GetTaskTypeEv");
__attribute__((weak)) int32 StubWanderTaskType(const void*) {
    return 912;
}
__attribute__((weak)) void* StubCreateSubTask(void*,
                                              const void* ped,
                                              int32 type)
    asm("_ZN18CTaskComplexWander13CreateSubTaskEPK4CPedi");
__attribute__((weak)) void* StubCreateSubTask(void*,
                                              const void* ped,
                                              int32 type) {
    ++g_createSubCalls;
    g_createSubPed = ped;
    g_createSubType = type;
    return g_subSentinel;
}
__attribute__((weak)) void* StubWanderNext(void*, void*)
    asm("_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderNext(void*, void*) {
    return g_subSentinel;
}
__attribute__((weak)) void* StubWanderControl(void*, void*)
    asm("_ZN18CTaskComplexWander14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderControl(void*, void*) {
    return g_subSentinel;
}
__attribute__((weak)) void StubUpdateDir(void*, const void*)
    asm("_ZN18CTaskComplexWander9UpdateDirEPK4CPed");
__attribute__((weak)) void StubUpdateDir(void*, const void*) {
    ++g_updateDirCalls;
}
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                         uint8 dir, void* last,
                                         void* next,
                                         uint8& dirOut)
    asm("_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh");
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                         uint8 dir, void* last,
                                         void* next,
                                         uint8& dirOut) {
    ++g_updatePathCalls;
    g_updatePathDirIn = dir;
    g_updatePathLast = last;
    g_updatePathNext = next;
    g_updatePathDirOut = &dirOut;
    dirOut = 3;
}
__attribute__((weak)) bool StubLookGang(void*, void*)
    asm("_ZN26CTaskComplexWanderStandard18LookForGangMembersEP4CPed");
__attribute__((weak)) bool StubLookGang(void*, void*) {
    ++g_gangCalls;
    return g_gang;
}
__attribute__((weak)) bool StubLookChat(void*, void*)
    asm("_ZN26CTaskComplexWanderStandard19LookForChatPartnersEP4CPed");
__attribute__((weak)) bool StubLookChat(void*, void*) {
    ++g_chatCalls;
    return g_chat;
}
__attribute__((weak)) bool StubLookSexy(void*, void*)
    asm("_ZN26CTaskComplexWanderStandard15LookForSexyCarsEP4CPed");
__attribute__((weak)) bool StubLookSexy(void*, void*) {
    ++g_sexyCalls;
    return g_sexy;
}
__attribute__((weak)) bool StubIsTaskValid(void* ped,
                                          void* punter)
    asm("_ZN29CTaskComplexProstituteSolicit11IsTaskValidEP4CPedS1_");
__attribute__((weak)) bool StubIsTaskValid(void* ped,
                                          void* punter) {
    ++g_isValidCalls;
    g_isValidPed = ped;
    g_isValidPunter = punter;
    return g_isValid;
}
} // extern "C"

// --- strong fakes (not yet reversed) ----------------------------
extern "C" {
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    g_allocSizes[g_allocCount++] = size;
    return std::malloc(size);
}
void FakeTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* p) { std::free(p); }
void FakeAcquaintanceCtor(void*, void* ped)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
void FakeAcquaintanceCtor(void*, void* ped) {
    ++g_eventCtorCalls;
    g_eventCtorPed = ped;
}
void FakeAcquaintanceDtor(void*)
    asm("_ZN21CEventAcquaintancePedD2Ev");
void FakeAcquaintanceDtor(void*) { ++g_eventDtorCalls; }
void* FakeEventAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* FakeEventAdd(void* group, void* event, bool flag) {
    g_eventGroups[g_eventAddCalls] = group;
    g_eventFlags[g_eventAddCalls] = flag;
    g_eventTypes[g_eventAddCalls] = Get<uint16>(event, 0xE);
    ++g_eventAddCalls;
    if (g_swapOnAdd) {
        Put<void*>(g_intel.b, 0x230, g_swapOnAdd);
        g_swapOnAdd = nullptr;
    }
    return nullptr;
}
// CTask/CTaskComplex vtable slots only.
void FakeSerialize(void*) asm("_ZN5CTask9SerializeEv");
void FakeSerialize(void*) {}
void FakeStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void FakeStopTimer(void*, const void*) {}
void FakeSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void FakeSetSubTask(void*, void*) {}
bool FakeComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool FakeComplexAbort(void*, void*, int32, const void*) {
    return false;
}
void* FakeGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* FakeGetSubTask(const void*) { return nullptr; }
bool FakeIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool FakeIsSimple(const void*) { return false; }
} // extern "C"

int main() {
    // Static + ctor: fresh scan state, pad bytes untouched.
    CHECK(CTaskComplexWanderProstitute::ms_iPunterScanFreq ==
          2000);
    Reset();
    alignas(8) char buf[0x48];
    std::memset(buf, 0xAB, sizeof(buf));
    auto* task = ::new (buf)
        CTaskComplexWanderProstitute(4, 7, true);
    CHECK(g_wanderCtorCalls == 1);
    CHECK(task->m_iMoveState == 4 && task->m_iDir == 7);
    CHECK(task->m_bWanderSensibly == 1);
    CHECK(task->m_targetRadius == 0.5f);
    CHECK(task->m_LastNode.Region == 0xFFFF);
    CHECK(task->m_NextNode.Region == 0xFFFF);
    CHECK(StdTail(*task).m_timer.m_iStartTime == 0);
    CHECK(StdTail(*task).m_timer.m_iDuration == 0);
    CHECK(StdTail(*task).m_timer.m_bIsActive == 0);
    CHECK(StdTail(*task).m_timer.m_bIsStopped == 0);
    CHECK(StdTail(*task).m_iMinNextScanTime == 0);
    CHECK(PunterTime(*task) == 0);
    CHECK(Get<uint8>(buf, 0x3E) == 0xAB); // timer pad quirk
    CHECK(Get<uint8>(buf, 0x31) == 0xAB); // flag pad quirk
    CHECK(task->GetWanderType() == 7);
    CHECK(task->GetTaskType() == 912);
    task->~CTaskComplexWanderProstitute();
    CHECK(g_standardDtorCalls == 1);

    // Clone: fresh state, only move state/dir/sensibly carry.
    Reset();
    CTaskComplexWanderProstitute orig(5, 2, false);
    StdTail(orig).m_iMinNextScanTime = 999;
    PunterTime(orig) = 888;
    orig.m_targetRadius = 9.0f;
    auto* clone = static_cast<CTaskComplexWanderProstitute*>(
        orig.Clone());
    CHECK(g_allocSizes[g_allocCount - 1] == 0x48);
    CHECK(clone->m_iMoveState == 5 && clone->m_iDir == 2);
    CHECK(clone->m_bWanderSensibly == 0);
    CHECK(clone->m_targetRadius == 0.5f);
    CHECK(StdTail(*clone).m_iMinNextScanTime == 0);
    CHECK(PunterTime(*clone) == 0);
    delete clone;

    // CreateFirstSubTask: in vehicle -> 704, no dir update.
    Reset();
    CTaskComplexWanderProstitute task2(4, 1, true);
    Put<uint8>(g_ped.b, 0x585, 1);
    CTask* r = task2.CreateFirstSubTask(Ped());
    CHECK(r == reinterpret_cast<CTask*>(g_subSentinel));
    CHECK(g_createSubType == 704);
    CHECK(g_createSubPed == g_ped.b);
    CHECK(g_updateDirCalls == 0 && g_updatePathCalls == 0);
    // On foot -> UpdateDir + UpdatePathNodes, then 900.
    Reset();
    r = task2.CreateFirstSubTask(Ped());
    CHECK(g_createSubType == 900);
    CHECK(g_updateDirCalls == 1 && g_updatePathCalls == 1);
    CHECK(g_updatePathDirIn == 1);
    CHECK(g_updatePathLast ==
          static_cast<char*>(static_cast<void*>(&task2)) + 0x24);
    CHECK(g_updatePathNext ==
          static_cast<char*>(static_cast<void*>(&task2)) + 0x28);
    CHECK(g_updatePathDirOut ==
          static_cast<char*>(static_cast<void*>(&task2)) + 0x1C);
    CHECK(task2.m_iDir == 3); // written through dirOut

    // ScanForStuff: standard scan then punter scan.
    Reset();
    Put<void*>(g_intel.b, 0x228, nullptr); // no candidates
    CTaskComplexWanderProstitute task3(4, 0, true);
    timerNow = 1000;
    task3.ScanForStuff(Ped());
    CHECK(StdTail(task3).m_timer.m_iStartTime == 1000);
    CHECK(StdTail(task3).m_timer.m_iDuration == 50);
    CHECK(StdTail(task3).m_timer.m_bIsActive == 1);
    // Freshly started timer has not expired: no look yet.
    CHECK(g_gangCalls == 0);
    CHECK(PunterTime(task3) == 3000);
    timerNow = 1049;
    task3.ScanForStuff(Ped());
    CHECK(g_gangCalls == 0);
    // Expired at start+duration: look runs, timer restarts,
    // punter scan still not due.
    timerNow = 1050;
    task3.ScanForStuff(Ped());
    CHECK(g_gangCalls == 1 && g_chatCalls == 1 &&
          g_sexyCalls == 1);
    CHECK(StdTail(task3).m_timer.m_iStartTime == 1050);
    CHECK(PunterTime(task3) == 3000);
    // Punter boundary: now == due time still skips.
    timerNow = 3000;
    task3.ScanForStuff(Ped());
    CHECK(PunterTime(task3) == 3000);
    timerNow = 3001;
    task3.ScanForStuff(Ped());
    CHECK(PunterTime(task3) == 5001);
    // Gang hit skips chat/sexy but not the punter scan.
    Reset();
    Put<void*>(g_intel.b, 0x228, nullptr);
    g_gang = true;
    StdTail(task3).m_timer.m_iStartTime = 9900;
    StdTail(task3).m_timer.m_iDuration = 50;
    StdTail(task3).m_timer.m_bIsActive = 1;
    StdTail(task3).m_timer.m_bIsStopped = 0;
    StdTail(task3).m_iMinNextScanTime = 0;
    PunterTime(task3) = 0;
    timerNow = 10000;
    task3.ScanForStuff(Ped());
    CHECK(g_gangCalls == 1 && g_chatCalls == 0 &&
          g_sexyCalls == 0);
    CHECK(PunterTime(task3) == 12000);
    // Chat hit skips sexy only.
    Reset();
    Put<void*>(g_intel.b, 0x228, nullptr);
    g_chat = true;
    StdTail(task3).m_timer.m_iStartTime = 9900;
    StdTail(task3).m_timer.m_iDuration = 50;
    StdTail(task3).m_timer.m_bIsActive = 1;
    StdTail(task3).m_timer.m_bIsStopped = 0;
    StdTail(task3).m_iMinNextScanTime = 0;
    PunterTime(task3) = 0;
    task3.ScanForStuff(Ped());
    CHECK(g_chatCalls == 1 && g_sexyCalls == 0);
    CHECK(PunterTime(task3) == 12000);
    // minNextScanTime in the future: no look, punter runs.
    Reset();
    Put<void*>(g_intel.b, 0x228, nullptr);
    StdTail(task3).m_timer.m_iStartTime = 9900;
    StdTail(task3).m_timer.m_iDuration = 50;
    StdTail(task3).m_timer.m_bIsActive = 1;
    StdTail(task3).m_timer.m_bIsStopped = 0;
    StdTail(task3).m_iMinNextScanTime = 20000;
    PunterTime(task3) = 0;
    task3.ScanForStuff(Ped());
    CHECK(g_gangCalls == 0);
    CHECK(PunterTime(task3) == 12000);
    // Stopped timer resumes at now, so no look this pass.
    Reset();
    Put<void*>(g_intel.b, 0x228, nullptr);
    StdTail(task3).m_timer.m_iStartTime = 0;
    StdTail(task3).m_timer.m_iDuration = 50;
    StdTail(task3).m_timer.m_bIsActive = 1;
    StdTail(task3).m_timer.m_bIsStopped = 1;
    StdTail(task3).m_iMinNextScanTime = 0;
    PunterTime(task3) = 0;
    task3.ScanForStuff(Ped());
    CHECK(StdTail(task3).m_timer.m_iStartTime == 10000);
    CHECK(StdTail(task3).m_timer.m_bIsStopped == 0);
    CHECK(g_gangCalls == 0);
    CHECK(PunterTime(task3) == 12000);

    // Punter: valid candidate gets the respect event.
    Reset();
    timerNow = 20000;
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_gangCalls == 0); // standard scan inert
    CHECK(g_isValidCalls == 1);
    CHECK(g_isValidPed == g_ped.b);
    CHECK(g_isValidPunter == g_other.b);
    CHECK(g_eventCtorCalls == 1);
    CHECK(g_eventCtorPed == g_other.b);
    CHECK(g_eventAddCalls == 1);
    CHECK(g_eventGroups[0] ==
          static_cast<char*>(static_cast<void*>(g_intel.b)) +
              0xC8);
    CHECK(g_eventFlags[0] == false);
    CHECK(g_eventTypes[0] == 1309);
    CHECK(g_eventDtorCalls == 1);
    CHECK(PunterTime(task3) == 22000);

    // Nearby cop (even in the last slot) aborts everything,
    // but the next-scan time was already pushed out.
    Reset();
    Put<void*>(g_intel.b, 0x228 + 15 * 8, g_cop.b);
    Put<int32>(g_cop.b, 0x720, 6);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 0 && g_isValidCalls == 0);
    CHECK(PunterTime(task3) == 22000);

    // Candidate gates: no player data / no vehicle /
    // player-data ptr back at this ped / IsTaskValid false.
    Reset();
    Put<void*>(g_other.b, 0x540, nullptr);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 0);
    Reset();
    Put<void*>(g_other.b, 0x708, nullptr);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 0);
    Reset();
    Put<void*>(g_playerData.b, 0xD0, g_ped.b);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 0);
    Reset();
    g_isValid = false;
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_isValidCalls == 1 && g_eventAddCalls == 0);

    // Value threshold: 0 never beats it; boundary pinned by
    // reseeding the real rand().
    Reset();
    Put<int32>(g_vehStruct.b, 0xD8, 0);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 0);
    std::srand(42);
    const int32 threshold = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        (1.0f / 65536.0f) * 50000.0f);
    Reset();
    Put<int32>(g_vehStruct.b, 0xD8, threshold);
    std::srand(42);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 0); // must beat, not match
    Reset();
    Put<int32>(g_vehStruct.b, 0xD8, threshold + 1);
    std::srand(42);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 1);

    // Speed gate: (50*0.04)^2 == 4 is not below 4; NaN skips.
    Reset();
    Put<CVector>(g_vehicle.b, 0x68, CVector(0.04f, 0, 0));
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 0);
    Reset();
    Put<CVector>(g_vehicle.b, 0x68, CVector(0.039f, 0, 0));
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 1);
    Reset();
    Put<CVector>(g_vehicle.b, 0x68,
                 CVector(std::nanf(""), 0, 0));
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 0);

    // Candidate in the last slot; two candidates, two events.
    Reset();
    Put<void*>(g_intel.b, 0x228, nullptr);
    Put<void*>(g_intel.b, 0x228 + 15 * 8, g_other.b);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 1);
    Reset();
    Put<void*>(g_intel.b, 0x230, g_other2.b);
    Put<void*>(g_other2.b, 0x540, g_playerData.b);
    Put<void*>(g_other2.b, 0x708, g_vehicle2.b);
    Put<void*>(g_vehicle2.b, 0x4A8, g_vehStruct2.b);
    Put<int32>(g_vehStruct2.b, 0xD8, 50000);
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 2);

    // Entries 1..15 are re-read: swapping nearby[1] during
    // the first Add changes who is processed next.
    Reset();
    Put<void*>(g_other2.b, 0x540, g_playerData.b);
    Put<void*>(g_other2.b, 0x708, g_vehicle2.b);
    Put<void*>(g_vehicle2.b, 0x4A8, g_vehStruct2.b);
    Put<int32>(g_vehStruct2.b, 0xD8, 50000);
    g_swapOnAdd = g_other2.b;
    ArmPunterOnly(task3, timerNow);
    task3.ScanForStuff(Ped());
    CHECK(g_eventAddCalls == 2);
    CHECK(g_isValidPunter == g_other2.b);

    std::printf("test_task_complex_wander_prostitute OK\n");
    return 0;
}
