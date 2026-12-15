// Host tests for CTaskComplexCopInCar
// (source/game/Task/TaskComplexCopInCar.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), the rest are strong and live only here
// (they have weak-inert entries in collision_stubs.cpp).
// No libc/libm/std:: stubs (rand/srand are the real ones,
// seeded to predict directions/missions); the
// WanderCop/PolicePursuit vtables are weak externs in
// the .cpp that stay null here, so those vtable pointers
// read as 0x10. The base-class typeinfo is provided like
// the other task tests. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexCopInCar.h"

namespace {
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
std::vector<void*> g_registered, g_cleaned;
std::vector<int32> g_sdmTypes;
void* g_sdmIntelligence = nullptr;
struct CtorRec {
    int calls = 0;
    void* vehicle = nullptr;
    void* entity = nullptr;
    int32 a = 0, b = 0;
    bool ba = false, bb = false;
    float fa = 0.0f;
};
CtorRec g_carDrive, g_enterPassenger, g_enterDriver,
    g_leaveCar, g_standStill, g_mission, g_wander;
bool g_isPlayer = false;
int32 g_policeSpeed = 42;
int8 g_policeMission = 7;
int g_changeLawCalls = 0;
void* g_changeLawVehicle = nullptr;
uint8 g_changeLawState = 0;
int g_findWantedCalls = 0;
int32 g_findWantedArg = 0;
bool g_canCopJoin = false;
bool g_isDriver = false;
uint8 g_upsideDown = 0, g_onSide = 0;

// Fake subtask/event vtables.
alignas(8) char g_sub[0x40];
void* g_subVtable[16] = {};
int32 g_subType = 709;
int g_subTypeCalls = 0;
std::vector<bool> g_abortResults;
int g_abortCalls = 0;
int32 g_abortPriority = -1;
const void* g_abortEvent = nullptr;
int32 FakeGetTaskType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeMakeAbortable(void*, void*, int32 priority,
                       const void* event) {
    g_abortPriority = priority;
    g_abortEvent = event;
    bool r = g_abortCalls < (int)g_abortResults.size()
                 ? g_abortResults[g_abortCalls]
                 : true;
    ++g_abortCalls;
    return r;
}
alignas(8) char g_event[0x60];
void* g_eventVtable[8] = {};
int32 g_eventType = 9;
int32 FakeEventType(const void*) { return g_eventType; }

// Fake entities (0x800 bytes each).
alignas(8) char g_ped[0x800], g_colleague[0x800],
    g_target[0x800], g_vehicle[0x800], g_targetVehicle[0x800],
    g_wanted[0x100], g_intelligence[0x10], g_handling[0x100];

void SetPos(char* e, float x, float y, float z) {
    Put<void*>(e, 0x18, nullptr);
    Put<float>(e, 0x8, x);
    Put<float>(e, 0xC, y);
    Put<float>(e, 0x10, z);
}
void ClearRecords() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_registered.clear();
    g_cleaned.clear();
    g_sdmTypes.clear();
    g_sdmIntelligence = nullptr;
    g_carDrive = g_enterPassenger = g_enterDriver =
        g_leaveCar = g_standStill = g_mission = g_wander =
            CtorRec{};
    g_changeLawCalls = 0;
    g_findWantedCalls = 0;
    g_subTypeCalls = 0;
    g_abortCalls = 0;
    g_abortResults = {true};
}
void ResetAll() {
    ClearRecords();
    g_isPlayer = false;
    g_policeSpeed = 42;
    g_policeMission = 7;
    g_canCopJoin = false;
    g_isDriver = false;
    g_upsideDown = g_onSide = 0;
    g_eventType = 9;
    for (char* e :
         {g_ped, g_colleague, g_target, g_vehicle,
          g_targetVehicle})
        std::memset(e, 0, 0x800);
    std::memset(g_wanted, 0, sizeof(g_wanted));
    std::memset(g_handling, 0, sizeof(g_handling));
    std::memset(g_sub, 0, sizeof(g_sub));
    std::memset(g_event, 0, sizeof(g_event));
    Put<void*>(g_sub, 0, g_subVtable);
    Put<void*>(g_event, 0, g_eventVtable);
    Put<void*>(g_ped, 0x538, g_intelligence);
    SetPos(g_ped, 0, 0, 0);
    SetPos(g_vehicle, 0, 0, 0);
    SetPos(g_targetVehicle, 0, 0, 0);
    Put<void*>(g_vehicle, 0x4A8, g_handling);
    Put<float>(g_handling, 0x88, 0.5f);
}
using Self = CTaskComplexCopInCar;
Self* Make(bool isDriver = true, bool colleague = true) {
    auto* obj = new Self(
        reinterpret_cast<CVehicle*>(g_vehicle),
        colleague ? reinterpret_cast<CPed*>(g_colleague)
                  : nullptr,
        reinterpret_cast<CPed*>(g_target), isDriver);
    obj->m_pSubTask = reinterpret_cast<CTask*>(g_sub);
    ClearRecords();
    return obj;
}
void FreeTask(CTask* t) { std::free(t); }
uint8 FlagsOf(const Self* o) { return Get<uint8>(o, 0x48); }
void SetFlags(Self* o, uint8 f) { Put<uint8>(o, 0x48, f); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
__attribute__((weak)) float wanderRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 3.25f;
__attribute__((weak)) uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
__attribute__((weak)) float timerStep
    asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* e, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void**) {
    g_registered.push_back(e);
}
__attribute__((weak)) void StubCleanup(void* e, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* e, void** ref) {
    g_cleaned.push_back(e);
    *ref = nullptr;
}
__attribute__((weak)) void StubSdm(void* intel, int32 type)
    asm("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
__attribute__((weak)) void StubSdm(void* intel, int32 type) {
    g_sdmIntelligence = intel;
    g_sdmTypes.push_back(type);
}
__attribute__((weak)) void StubCarDrive(void* s, void* v,
                                        void* e, bool b)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDrive(void*, void* v,
                                        void* e, bool b) {
    ++g_carDrive.calls;
    g_carDrive.vehicle = v;
    g_carDrive.entity = e;
    g_carDrive.ba = b;
}
__attribute__((weak)) void StubLeaveCar(void* s, void* v,
                                        int32 a, int32 b,
                                        bool ba, bool bb)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* v,
                                        int32 a, int32 b,
                                        bool ba, bool bb) {
    ++g_leaveCar.calls;
    g_leaveCar.vehicle = v;
    g_leaveCar.a = a;
    g_leaveCar.b = b;
    g_leaveCar.ba = ba;
    g_leaveCar.bb = bb;
}
__attribute__((weak)) void StubWander(void* s, int32 a,
                                      uint8 dir, bool b,
                                      float f)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWander(void*, int32 a,
                                      uint8 dir, bool b,
                                      float f) {
    ++g_wander.calls;
    g_wander.a = a;
    g_wander.b = dir;
    g_wander.ba = b;
    g_wander.fa = f;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) int32 StubSpeed(void*)
    asm("_ZN6CCarAI32FindPoliceCarSpeedForWantedLevel"
        "EP8CVehicle");
__attribute__((weak)) int32 StubSpeed(void*) {
    return g_policeSpeed;
}
__attribute__((weak)) int8 StubMission()
    asm("_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv");
__attribute__((weak)) int8 StubMission() {
    return g_policeMission;
}
__attribute__((weak)) void StubChangeLaw(void* v, uint8 s)
    asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
__attribute__((weak)) void StubChangeLaw(void* v, uint8 s) {
    ++g_changeLawCalls;
    g_changeLawVehicle = v;
    g_changeLawState = s;
}
__attribute__((weak)) bool StubCanCop(const void*, void*)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");
__attribute__((weak)) bool StubCanCop(const void*, void*) {
    return g_canCopJoin;
}
__attribute__((weak)) bool StubIsDriver(const void*,
                                        const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) bool StubIsDriver(const void*,
                                        const void*) {
    return g_isDriver;
}
__attribute__((weak)) uint8 StubUpside(const void*)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
__attribute__((weak)) uint8 StubUpside(const void*) {
    return g_upsideDown;
}
__attribute__((weak)) uint8 StubSide(const void*)
    asm("_ZNK8CVehicle11IsOnItsSideEv");
__attribute__((weak)) uint8 StubSide(const void*) {
    return g_onSide;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubComplexCtor(void* s) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* s) {
    ++g_complexCtorCalls;
    Put<void*>(s, 0, nullptr);
    Put<void*>(s, 0x8, nullptr);
    Put<void*>(s, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void StubEnterPassenger(void* s, void* v, int32 a, bool b)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicle"
        "ib");
void StubEnterPassenger(void*, void* v, int32 a, bool b) {
    ++g_enterPassenger.calls;
    g_enterPassenger.vehicle = v;
    g_enterPassenger.a = a;
    g_enterPassenger.ba = b;
}
void StubEnterDriver(void* s, void* v)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void StubEnterDriver(void*, void* v) {
    ++g_enterDriver.calls;
    g_enterDriver.vehicle = v;
}
void StubStandStill(void* s, int32 a, bool ba, bool bb,
                    float f)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 a, bool ba, bool bb,
                    float f) {
    ++g_standStill.calls;
    g_standStill.a = a;
    g_standStill.ba = ba;
    g_standStill.bb = bb;
    g_standStill.fa = f;
}
void StubMissionCtor(void* s, void* v, void* e, int32 a,
                     int32 b, float f)
    asm("_ZN27CTaskComplexCarDriveMissionC1EP8CVehicle"
        "P7CEntityiif");
void StubMissionCtor(void*, void* v, void* e, int32 a,
                     int32 b, float f) {
    ++g_mission.calls;
    g_mission.vehicle = v;
    g_mission.entity = e;
    g_mission.a = a;
    g_mission.b = b;
    g_mission.fa = f;
}
void* StubFindWanted(int32 a) asm("_Z16FindPlayerWantedi");
void* StubFindWanted(int32 a) {
    ++g_findWantedCalls;
    g_findWantedArg = a;
    return g_wanted;
}
void* StubGetSubTask(const void* s)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* s) {
    return Get<void*>(s, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* s, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* s, void* sub) {
    Put<void*>(s, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

int main() {
    g_subVtable[5] = reinterpret_cast<void*>(&FakeGetTaskType);
    g_subVtable[7] =
        reinterpret_cast<void*>(&FakeMakeAbortable);
    g_eventVtable[2] =
        reinterpret_cast<void*>(&FakeEventType);
    auto* ped = reinterpret_cast<CPed*>(g_ped);

    // --- ctor / dtor / clone / type ---
    ResetAll();
    {
        auto* o = new Self(
            reinterpret_cast<CVehicle*>(g_vehicle),
            reinterpret_cast<CPed*>(g_colleague),
            reinterpret_cast<CPed*>(g_target), true);
        assert(g_allocSizes.back() == 0x50);
        assert(g_registered.size() == 3);
        assert(g_registered[0] == g_vehicle);
        assert(g_registered[1] == g_colleague);
        assert(g_registered[2] == g_target);
        // Poison 0xAB: (0xAB & 0xFA) | 1 | 4 = 0xAF.
        assert(FlagsOf(o) == 0xAF);
        assert(o->m_DriverGetOutTimer.m_iStartTime == 0);
        assert(o->m_NextPursuitAttemptTimer.m_bIsActive == 0);
        assert(o->GetTaskType() == 1106);
        assert(o->GetTargetPed() ==
               reinterpret_cast<CPed*>(g_target));
        ClearRecords();
        CTask* clone = o->Clone();
        assert(g_registered.size() == 3);
        assert(FlagsOf(static_cast<Self*>(clone)) == 0xAF);
        delete static_cast<Self*>(clone);
        assert(g_cleaned.size() == 3);
        ClearRecords();
        delete o;
        assert(g_cleaned.size() == 3);
        assert(g_cleaned[0] == g_vehicle);
        assert(g_complexDtorCalls == 1);
    }
    ResetAll();
    {
        auto* o = new Self(nullptr, nullptr, nullptr, false);
        assert(g_registered.empty());
        assert(FlagsOf(o) == 0xAE);
        delete o;
        assert(g_cleaned.empty());
    }

    // --- MakeAbortable ---
    ResetAll();
    {
        Self* o = Make();
        o->m_pSubTask = nullptr;
        assert(o->MakeAbortable(ped, 3, nullptr));
        o->m_pSubTask = reinterpret_cast<CTask*>(g_sub);
        g_abortResults = {false};
        assert(!o->MakeAbortable(
            ped, 7, reinterpret_cast<CEvent*>(g_event)));
        assert(g_abortPriority == 7);
        g_abortResults = {true};
        assert(o->MakeAbortable(ped, 1, nullptr));
        // Full event-9 path mutates the vehicle.
        Put<uint8>(g_event, 0x48, 1);
        Put<uint8>(g_event, 0x0D, 1);
        Put<uint8>(g_ped, 0x585, 1);
        Put<void*>(g_ped, 0x708, g_vehicle);
        Put<uint8>(g_vehicle, 0x5A, 0xFF);
        Put<uint8>(g_vehicle, 0x4EA, 9);
        Put<uint8>(g_vehicle, 0x500, 9);
        g_isDriver = true;
        assert(o->MakeAbortable(
            ped, 1, reinterpret_cast<CEvent*>(g_event)));
        assert(Get<uint8>(g_vehicle, 0x5A) == 0x27);
        assert(Get<uint8>(g_vehicle, 0x4EA) == 0);
        assert(Get<uint8>(g_vehicle, 0x500) == 0);
        // Wrong event type: no mutation, still true.
        g_eventType = 8;
        Put<uint8>(g_vehicle, 0x4EA, 9);
        assert(o->MakeAbortable(
            ped, 1, reinterpret_cast<CEvent*>(g_event)));
        assert(Get<uint8>(g_vehicle, 0x4EA) == 9);
        delete o;
    }

    // --- CreateFirstSubTask ---
    ResetAll();
    {
        Self* o = Make(false, false);
        SetFlags(o, 0);
        CTask* t = o->CreateFirstSubTask(ped);
        assert(g_sdmTypes.size() == 1 && g_sdmTypes[0] == 6);
        assert(g_sdmIntelligence == g_intelligence);
        assert(FlagsOf(o) & 1); // promoted to driver
        assert(g_carDrive.calls == 1);
        assert(g_carDrive.vehicle == g_vehicle);
        assert(g_carDrive.entity == nullptr && !g_carDrive.ba);
        assert(g_allocSizes.back() == 0x78);
        FreeTask(t);
        delete o;
    }

    // --- CreateSubTask basics ---
    ResetAll();
    {
        Self* o = Make();
        CTask* t = o->CreateSubTask(203, ped);
        assert(g_standStill.calls == 1);
        assert(g_standStill.a == 1000 && g_standStill.ba &&
               !g_standStill.bb && Near(g_standStill.fa, 8.0f));
        assert(g_allocSizes.back() == 0x28);
        FreeTask(t);
        t = o->CreateSubTask(700, ped);
        assert(g_sdmTypes.back() == 6);
        assert(g_enterPassenger.calls == 1);
        assert(g_enterPassenger.a == 0 &&
               !g_enterPassenger.ba);
        FreeTask(t);
        t = o->CreateSubTask(701, ped);
        assert(g_enterDriver.calls == 1);
        FreeTask(t);
        t = o->CreateSubTask(704, ped);
        assert(g_sdmTypes.back() == 1);
        assert(g_leaveCar.calls == 1 && g_leaveCar.ba &&
               !g_leaveCar.bb);
        assert(g_allocSizes.back() == 0x50);
        FreeTask(t);
        assert(o->CreateSubTask(999, ped) == nullptr);
        // 1103 inline police pursuit.
        t = o->CreateSubTask(1103, ped);
        assert(g_allocSizes.back() == 0x30);
        assert(Get<uint8>(t, 0x18) == 0xAC); // (0xAB&F8)|4
        assert(Get<void*>(t, 0x20) == nullptr);
        assert(Get<void*>(t, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        FreeTask(t);
        // 912 inline wander cop, seeded rand.
        std::srand(42);
        int expectedDir =
            (int)(((std::rand() & 0xFFFF) * (1.0f / 65536.0f)) *
                  8.0f);
        std::srand(42);
        t = o->CreateSubTask(912, ped);
        assert(g_allocSizes.back() == 0x70);
        assert(g_wander.calls == 1 && g_wander.a == 4);
        assert(g_wander.b == expectedDir && g_wander.ba);
        assert(Near(g_wander.fa, 3.25f));
        assert(Get<uint8>(t, 0x38) == 0);
        assert(Get<uint8>(t, 0x48) == 0);
        assert(Get<uint8>(t, 0x4A) == 0xAB); // quirk
        assert(Get<uint8>(t, 0x58) == 0);
        assert(Get<uint8>(t, 0x68) == 0);
        assert(Get<uint8>(t, 0x6A) == 0xAB); // quirk
        assert(Get<void*>(t, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        FreeTask(t);
        delete o;
    }

    // --- CreateSubTask 724 variants ---
    ResetAll();
    {
        Self* o = Make();
        g_isPlayer = true;
        Put<uint8>(g_target, 0x585, 1);
        Put<void*>(g_target, 0x708, g_targetVehicle);
        CTask* t = o->CreateSubTask(724, ped);
        assert(g_mission.calls == 1);
        assert(g_mission.entity == g_targetVehicle);
        assert(g_mission.a == 7 && g_mission.b == 42);
        assert(Near(g_mission.fa, 10.0f));
        assert(g_allocSizes.back() == 0x48);
        FreeTask(t);
        Put<uint8>(g_target, 0x585, 0);
        t = o->CreateSubTask(724, ped);
        assert(g_mission.a == 43);
        assert(g_mission.entity == g_target);
        FreeTask(t);
        g_isPlayer = false;
        t = o->CreateSubTask(724, ped);
        assert(g_mission.a == 55);
        assert(g_mission.b == 27); // 0.5*60*0.9
        FreeTask(t);
        Put<uint8>(g_target, 0x585, 1);
        std::srand(7);
        int expectedMission = (std::rand() & 2) ? 2 : 4;
        std::srand(7);
        t = o->CreateSubTask(724, ped);
        assert(g_mission.a == expectedMission);
        FreeTask(t);
        delete o;
    }

    // --- CreateNextSubTask ---
    ResetAll();
    {
        Self* o = Make();
        Put<int32>(g_target, 0x54C, 55);
        g_subType = 709;
        assert(o->CreateNextSubTask(ped) == nullptr);
        Put<int32>(g_target, 0x54C, 0);
        // 700 with ped in a vehicle -> 724 mission.
        g_subType = 700;
        Put<uint8>(g_ped, 0x585, 1);
        Put<void*>(g_ped, 0x708, g_targetVehicle);
        Put<uint32>(g_target, 0x584, 0x100);
        SetFlags(o, 0xFF);
        CTask* t = o->CreateNextSubTask(ped);
        assert(g_changeLawCalls == 1);
        assert(g_changeLawVehicle == g_targetVehicle);
        assert(g_changeLawState == 1);
        assert(FlagsOf(o) == 0xFB); // (0xFF&F3)|8
        assert(g_mission.calls == 1);
        FreeTask(t);
        // 700 on foot -> police pursuit.
        Put<uint8>(g_ped, 0x585, 0);
        t = o->CreateNextSubTask(ped);
        assert(g_allocSizes.back() == 0x30);
        FreeTask(t);
        // 709 -> leave car, vehicle byte cleared.
        g_subType = 709;
        Put<uint8>(g_vehicle, 0x4EA, 5);
        t = o->CreateNextSubTask(ped);
        assert(g_leaveCar.calls == 1);
        assert(Get<uint8>(g_vehicle, 0x4EA) == 0);
        FreeTask(t);
        // 724 -> arrived + car drive.
        g_subType = 724;
        SetFlags(o, 0);
        t = o->CreateNextSubTask(ped);
        assert(FlagsOf(o) & 2);
        assert(g_carDrive.calls == 1);
        FreeTask(t);
        g_subType = 999;
        assert(o->CreateNextSubTask(ped) == nullptr);
        delete o;
    }
    // CreateNext 1103 branches.
    ResetAll();
    {
        Self* o = Make();
        g_subType = 1103;
        Put<int32>(g_wanted, 0x2C, 0);
        assert(o->CreateNextSubTask(ped) == nullptr);
        assert(g_findWantedArg == -1);
        Put<int32>(g_wanted, 0x2C, 3);
        // Cannot join -> wander + pursuit timer.
        o->m_NextPursuitAttemptTimer.m_bIsStopped = 7;
        CTask* t = o->CreateNextSubTask(ped);
        assert(g_wander.calls == 1);
        assert(o->m_NextPursuitAttemptTimer.m_bIsActive == 1);
        assert(o->m_NextPursuitAttemptTimer.m_iStartTime ==
               (int32)timerMs);
        assert(o->m_NextPursuitAttemptTimer.m_iDuration ==
               3000);
        assert(o->m_NextPursuitAttemptTimer.m_bIsStopped ==
               7); // quirk
        FreeTask(t);
        // Can join, subtask flag set, target in other car,
        // driver, ped on foot, close -> enter as driver.
        g_canCopJoin = true;
        Put<uint8>(g_sub, 0x18, 0x04);
        Put<uint64>(g_target, 0x584, 0x100);
        Put<void*>(g_target, 0x708, g_targetVehicle);
        SetPos(g_vehicle, 1, 0, 0);
        t = o->CreateNextSubTask(ped);
        assert(g_enterDriver.calls == 1);
        FreeTask(t);
        // Far from vehicle -> timer + wander.
        SetPos(g_vehicle, 10, 0, 0);
        t = o->CreateNextSubTask(ped);
        assert(g_wander.calls == 2);
        FreeTask(t);
        // Target flag bit6 -> nullptr.
        Put<uint64>(g_target, 0x58C, 0x40);
        assert(o->CreateNextSubTask(ped) == nullptr);
        delete o;
    }

    // --- ControlSubTask: target gone / promotion ---
    ResetAll();
    {
        Self* o = Make(false);
        Put<int32>(g_target, 0x54C, 55);
        g_abortResults = {true};
        g_abortCalls = 0;
        assert(o->ControlSubTask(ped) == nullptr);
        g_abortResults = {false};
        g_abortCalls = 0;
        assert(o->ControlSubTask(ped) ==
               reinterpret_cast<CTask*>(g_sub));
        Put<int32>(g_target, 0x54C, 0);
        Put<int32>(g_colleague, 0x54C, 55);
        SetFlags(o, 0);
        Put<uint8>(g_vehicle, 0x4EA, 5);
        g_subType = 999;
        assert(o->ControlSubTask(ped) ==
               reinterpret_cast<CTask*>(g_sub));
        assert(FlagsOf(o) & 1); // promoted
        assert(Get<uint8>(g_vehicle, 0x4EA) == 0);
        delete o;
    }
    // Control 724 mismatch / arrived.
    ResetAll();
    {
        Self* o = Make();
        g_subType = 724;
        Put<uint32>(g_target, 0x584, 0x100);
        SetFlags(o, 0);
        g_abortResults = {true};
        CTask* t = o->ControlSubTask(ped);
        assert(FlagsOf(o) & 8);
        assert(g_mission.calls == 1);
        FreeTask(t);
        // Mismatch, abort fails, arrived: asked twice.
        SetFlags(o, 0x02);
        g_abortResults = {false, true};
        g_abortCalls = 0;
        t = o->ControlSubTask(ped);
        assert(g_abortCalls == 2);
        assert(g_carDrive.calls == 1);
        FreeTask(t);
        // Match, not arrived: keep subtask, no abort.
        Put<uint32>(g_target, 0x584, 0);
        SetFlags(o, 0);
        ClearRecords();
        assert(o->ControlSubTask(ped) ==
               reinterpret_cast<CTask*>(g_sub));
        assert(g_abortCalls == 0);
        delete o;
    }
    // Control 912 timer.
    ResetAll();
    {
        Self* o = Make();
        g_subType = 912;
        assert(o->ControlSubTask(ped) ==
               reinterpret_cast<CTask*>(g_sub));
        o->m_NextPursuitAttemptTimer.m_bIsActive = 1;
        o->m_NextPursuitAttemptTimer.m_iStartTime =
            (int32)timerMs;
        o->m_NextPursuitAttemptTimer.m_iDuration = 3000;
        assert(o->ControlSubTask(ped) ==
               reinterpret_cast<CTask*>(g_sub));
        o->m_NextPursuitAttemptTimer.m_iStartTime =
            (int32)timerMs - 3000;
        CTask* t = o->ControlSubTask(ped);
        assert(g_allocSizes.back() == 0x30); // pursuit
        FreeTask(t);
        delete o;
    }
    // Control 1103.
    ResetAll();
    {
        Self* o = Make();
        g_subType = 1103;
        Put<uint8>(g_target, 0x585, 1);
        Put<void*>(g_target, 0x708, g_targetVehicle);
        Put<float>(g_vehicle, 0x634, 100.0f);
        SetPos(g_targetVehicle, 20, 0, 0); // far
        SetPos(g_vehicle, 1, 0, 0);        // close
        CTask* t = o->ControlSubTask(ped);
        assert(g_enterDriver.calls == 1);
        FreeTask(t);
        g_upsideDown = 1;
        assert(o->ControlSubTask(ped) ==
               reinterpret_cast<CTask*>(g_sub));
        g_upsideDown = 0;
        SetPos(g_vehicle, 10, 0, 0); // too far
        assert(o->ControlSubTask(ped) ==
               reinterpret_cast<CTask*>(g_sub));
        delete o;
    }
    // Control 709 non-driver -> virtual CreateNext (leave).
    ResetAll();
    {
        Self* o = Make(false);
        g_subType = 709;
        SetFlags(o, 0x02);
        CTask* t = o->ControlSubTask(ped);
        assert(g_leaveCar.calls == 1);
        assert(!(FlagsOf(o) & 2));
        FreeTask(t);
        delete o;
    }
    // Control 709 driver: start timer, then far target.
    ResetAll();
    {
        Self* o = Make(true);
        g_subType = 709;
        SetFlags(o, 0x07); // driver+arrived+firstTime
        std::srand(11);
        int expectedDur =
            3000 + (int)(2000.0f * ((std::rand() & 0xFFFF) *
                                    (1.0f / 65536.0f)));
        std::srand(11);
        assert(o->ControlSubTask(ped) ==
               reinterpret_cast<CTask*>(g_sub));
        assert(o->m_DriverGetOutTimer.m_bIsActive == 1);
        assert(o->m_DriverGetOutTimer.m_iDuration ==
               expectedDur);
        // Target far away in another car -> abort to 724.
        Put<uint8>(g_target, 0x585, 1);
        Put<void*>(g_target, 0x708, g_targetVehicle);
        Put<uint32>(g_target, 0x584, 0x100);
        SetPos(g_targetVehicle, 20, 0, 0);
        CTask* t = o->ControlSubTask(ped);
        assert(g_mission.calls == 1);
        assert(o->m_DriverGetOutTimer.m_bIsActive == 0);
        assert(FlagsOf(o) == 0x09); // driver + bit3
        FreeTask(t);
        delete o;
    }
    // Control 709 driver: timer expiry -> CreateNext.
    ResetAll();
    {
        Self* o = Make(true);
        g_subType = 709;
        SetFlags(o, 0x03);
        o->m_DriverGetOutTimer.m_bIsActive = 1;
        o->m_DriverGetOutTimer.m_iStartTime =
            (int32)timerMs - 5000;
        o->m_DriverGetOutTimer.m_iDuration = 1000;
        CTask* t = o->ControlSubTask(ped);
        assert(g_leaveCar.calls == 1);
        assert(o->m_DriverGetOutTimer.m_bIsActive == 0);
        assert(!(FlagsOf(o) & 2));
        FreeTask(t);
        delete o;
    }

    std::printf("test_task_complex_cop_in_car: OK\n");
    return 0;
}
