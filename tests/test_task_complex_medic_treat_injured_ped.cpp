// Host tests for CTaskComplexMedicTreatInjuredPed
// (source/game/Task/TaskComplexMedicTreatInjuredPed.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs (the
// inline-constructed vtables are weak externs in the .cpp and
// stay null here, so those vtable pointers read as null); the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexMedicTreatInjuredPed.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_F(a, b) Check((a) == (b), #a " == " #b, __LINE__)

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
void SetPos(void* entity, float x, float y, float z) {
    Put<void*>(entity, 0x18, nullptr);
    Put<float>(entity, 0x8, x);
    Put<float>(entity, 0xC, y);
    Put<float>(entity, 0x10, z);
}

Raw g_ped, g_colleague, g_injured, g_ambulance, g_sub, g_active,
    g_intel, g_colIntel, g_matrix, g_blocker;
CAccident g_accident, g_accident2;
void* g_subVtable[16];
void* g_activeVtable[16];
int g_subType = 999;
int g_activeType = 100;
int32 FakeSubType(const void*) { return g_subType; }
int32 FakeActiveType(const void*) { return g_activeType; }

using Medic = CTaskComplexMedicTreatInjuredPed;
struct TestMedic : Medic {
    using Medic::Medic;
    using Medic::CalcTargetPosWithOffset;
    using Medic::CreateDealWithNextAccidentTask;
    using Medic::CreateSubTask;
    using Medic::GetNearestAccident;
    using Medic::GetNearestAccidentExceptThisOne;
};
struct BadMedic : Medic {
    using Medic::Medic;
    int32 GetTaskType() const override { return 999; }
};

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
int g_registerCalls = 0, g_cleanUpCalls = 0;
std::vector<void*> g_registered;
int g_goToCalls = 0, g_wanderCalls = 0, g_enterDriverCalls = 0,
    g_enterPassengerCalls = 0, g_standStillCalls = 0,
    g_carDriveCalls = 0, g_leaveCarCalls = 0,
    g_driveToPointCalls = 0, g_carDriveWanderCalls = 0;
int32 g_goToMoveState = -1, g_wanderMoveState = -1;
float g_goToRadius = 0, g_goToSlow = 0, g_wanderRadius = 0;
CVector g_goToTarget, g_driveTarget;
bool g_wanderFlag = false;
int g_wanderDir = -1;
int32 g_passengerSeat = -1;
int32 g_standStillTime = -1;
float g_standStillRadius = 0;
void* g_carDriveLineUp = nullptr;
int32 g_leaveA = -1, g_leaveB = -1;
bool g_leaveC = false, g_leaveD = true;
float g_driveA = 0, g_driveD = 0;
int32 g_driveB = 0, g_driveC = 0, g_driveE = 0;
int32 g_wanderMode = -1;
float g_wanderSpeed = 0;
void* g_lastVehicle = nullptr;

void* g_nearest = nullptr;
void* g_nearestExcept = nullptr;
int g_nearestCalls = 0, g_nearestExceptCalls = 0;
CVector g_nearestPos;
bool g_nearestFlag = false;
void* g_exceptArg = nullptr;
int g_interestingCalls = 0;
int32 g_interestingType = -1;
void* g_interestingEntity = nullptr;
bool g_isPassenger = false;
void* g_activeTask = nullptr;
void* g_blockingEntity = nullptr;
int g_blockingCalls = 0;
std::vector<uint16> g_sayPhrases;
float g_boneA[3] = {0, 2, 4};
float g_boneB[3] = {2, 4, 10};
int g_boneCalls = 0;

std::vector<uint8> g_saved;
std::vector<uint8> g_loadData;
std::size_t g_loadPos = 0;
int g_fenceCalls = 0;
int g_serializeErrorCalls = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
int32 g_vehicleRef = 41, g_pedRef = 42;
void* g_vehicleForRef = nullptr;
void* g_pedForRef = nullptr;

void ResetFakes() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_registerCalls = g_cleanUpCalls = 0;
    g_registered.clear();
    g_goToCalls = g_wanderCalls = g_enterDriverCalls =
        g_enterPassengerCalls = g_standStillCalls =
            g_carDriveCalls = g_leaveCarCalls =
                g_driveToPointCalls = g_carDriveWanderCalls = 0;
    g_nearest = g_nearestExcept = nullptr;
    g_nearestCalls = g_nearestExceptCalls = 0;
    g_interestingCalls = 0;
    g_isPassenger = false;
    g_activeTask = nullptr;
    g_blockingEntity = nullptr;
    g_blockingCalls = 0;
    g_sayPhrases.clear();
    g_boneCalls = 0;
    g_saved.clear();
    g_loadData.clear();
    g_loadPos = 0;
    g_fenceCalls = 0;
    g_serializeErrorCalls = 0;
    g_subType = 999;
    g_activeType = 100;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_colleague.b, 0, sizeof(g_colleague.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_active.b, 0, sizeof(g_active.b));
    std::memset(g_intel.b, 0, sizeof(g_intel.b));
    std::memset(g_colIntel.b, 0, sizeof(g_colIntel.b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_active.b, 0, g_activeVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_colleague.b, 0x538, g_colIntel.b);
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_ambulance.b, 0, 0, 0);
    g_accident = CAccident{};
    g_accident2 = CAccident{};
    g_accident.m_pInjuredPed =
        reinterpret_cast<CPed*>(g_injured.b);
    g_accident2.m_pInjuredPed =
        reinterpret_cast<CPed*>(g_injured.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Colleague() {
    return reinterpret_cast<CPed*>(g_colleague.b);
}
CVehicle* Ambulance() {
    return reinterpret_cast<CVehicle*>(g_ambulance.b);
}
void SetInVehicle(bool in) {
    Put<uint8>(g_ped.b, 0x585, in ? 1 : 0);
}
void AttachSub(Medic& task, int type) {
    g_subType = type;
    task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
char interestingEvents[64] asm("g_InterestingEvents");
float goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE") = 7.5f;
float goToTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "16ms_fTargetRadiusE") = 0.5f;
float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 2.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    ++g_registerCalls;
    g_registered.push_back(entity);
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) void StubBone(void*, float* pos, uint32 bone,
                                    bool)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
__attribute__((weak)) void StubBone(void*, float* pos, uint32 bone,
                                    bool) {
    ++g_boneCalls;
    const float* src = bone == 0x29 ? g_boneA : g_boneB;
    pos[0] = src[0];
    pos[1] = src[1];
    pos[2] = src[2];
}
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                   float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                   float, uint8, uint8, uint8) {
    g_sayPhrases.push_back(phrase);
}
__attribute__((weak)) bool StubIsPassenger(const void*,
                                           const void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
__attribute__((weak)) bool StubIsPassenger(const void*,
                                           const void*) {
    return g_isPassenger;
}
__attribute__((weak)) bool StubBlocking(void* entity,
                                        const CVector&, float)
    asm("_ZN20CPedGeometryAnalyser22IsEntityBlockingTarget"
        "EP7CEntityRK7CVectorf");
__attribute__((weak)) bool StubBlocking(void* entity,
                                        const CVector&, float) {
    ++g_blockingCalls;
    return entity == g_blockingEntity;
}
__attribute__((weak)) void* StubGetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
__attribute__((weak)) void* StubGetActiveTask(const void*) {
    return g_activeTask;
}
__attribute__((weak)) void StubWander(void*, int32 moveState,
                                      uint8 dir, bool flag,
                                      float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWander(void*, int32 moveState,
                                      uint8 dir, bool flag,
                                      float radius) {
    ++g_wanderCalls;
    g_wanderMoveState = moveState;
    g_wanderDir = dir;
    g_wanderFlag = flag;
    g_wanderRadius = radius;
}
__attribute__((weak)) void StubCarDrive(void* self, void* vehicle,
                                        void* lineUp, bool)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDrive(void*, void* vehicle,
                                        void* lineUp, bool) {
    ++g_carDriveCalls;
    g_lastVehicle = vehicle;
    g_carDriveLineUp = lineUp;
}
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d) {
    ++g_leaveCarCalls;
    g_lastVehicle = vehicle;
    g_leaveA = a;
    g_leaveB = b;
    g_leaveC = c;
    g_leaveD = d;
}
__attribute__((weak)) void* StubGetVehicle(int32)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32) {
    return g_vehicleForRef;
}
__attribute__((weak)) void* StubGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32) {
    return g_pedForRef;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_loadData.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    g_allocs.push_back(p);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    for (auto it = g_allocs.begin(); it != g_allocs.end(); ++it) {
        if (*it == p) {
            g_allocs.erase(it);
            break;
        }
    }
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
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
bool StubComplexAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}

void* StubGetAccidentManager() asm("_Z18GetAccidentManagerv");
void* StubGetAccidentManager() {
    return reinterpret_cast<void*>(0x1234);
}
void* StubNearest(void*, const CVector& pos, bool flag)
    asm("_ZN16CAccidentManager22GetNearestFreeAccident"
        "ERK7CVectorb");
void* StubNearest(void*, const CVector& pos, bool flag) {
    ++g_nearestCalls;
    g_nearestPos = pos;
    g_nearestFlag = flag;
    return g_nearest;
}
void* StubNearestExcept(void*, const CVector& pos, void* accident,
                        bool flag)
    asm("_ZN16CAccidentManager35GetNearestFreeAccidentExceptThisOne"
        "ERK7CVectorP9CAccidentb");
void* StubNearestExcept(void*, const CVector& pos, void* accident,
                        bool flag) {
    ++g_nearestExceptCalls;
    g_nearestPos = pos;
    g_nearestFlag = flag;
    g_exceptArg = accident;
    return g_nearestExcept;
}
void StubInteresting(void*, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInteresting(void*, int32 type, void* entity) {
    ++g_interestingCalls;
    g_interestingType = type;
    g_interestingEntity = entity;
}
void StubGoTo(void*, int32 moveState, const CVector& target,
              float radius, float slow, bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
void StubGoTo(void*, int32 moveState, const CVector& target,
              float radius, float slow, bool, bool) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToSlow = slow;
}
void StubEnterDriver(void*, void* vehicle)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void StubEnterDriver(void*, void* vehicle) {
    ++g_enterDriverCalls;
    g_lastVehicle = vehicle;
}
void StubEnterPassenger(void*, void* vehicle, int32 seat, bool)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void StubEnterPassenger(void*, void* vehicle, int32 seat, bool) {
    ++g_enterPassengerCalls;
    g_lastVehicle = vehicle;
    g_passengerSeat = seat;
}
void StubStandStill(void*, int32 time, bool, bool, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillRadius = radius;
}
void StubDriveToPoint(void*, void* vehicle, const CVector& target,
                      float a, int32 b, int32 c, float d, int32 e)
    asm("_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVectorfiifi");
void StubDriveToPoint(void*, void* vehicle, const CVector& target,
                      float a, int32 b, int32 c, float d, int32 e) {
    ++g_driveToPointCalls;
    g_lastVehicle = vehicle;
    g_driveTarget = target;
    g_driveA = a;
    g_driveB = b;
    g_driveC = c;
    g_driveD = d;
    g_driveE = e;
}
void StubCarDriveWander(void*, void* vehicle, int32 mode,
                        float speed)
    asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif");
void StubCarDriveWander(void*, void* vehicle, int32 mode,
                        float speed) {
    ++g_carDriveWanderCalls;
    g_lastVehicle = vehicle;
    g_wanderMode = mode;
    g_wanderSpeed = speed;
}
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return g_vehicleRef; }
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return g_pedRef; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_activeVtable[5] = reinterpret_cast<void*>(&FakeActiveType);

    // ctor / dtor / clone / type / statics, untouched target
    ResetFakes();
    CHECK_F(Medic::ms_fDriveDist, 10.0f);
    CHECK_F(Medic::ms_fInjuredPedTargetRadius, 0.125f);
    CHECK_F(Medic::ms_fMaxTreatmentRadius, 1.0f);
    {
        alignas(8) char buf[0x48];
        std::memset(buf, 0xAB, sizeof(buf));
        Medic* task = ::new (buf) Medic(Ambulance(), Colleague(),
                                      true);
        CHECK(task->m_pAmbulance == Ambulance());
        CHECK(task->m_pColleague == Colleague());
        CHECK(task->m_bIsDriver);
        CHECK(task->m_pAccident == nullptr);
        CHECK(!task->m_bLeftAmbulance);
        CHECK(task->GetTaskType() == 100);
        // m_vTarget left as the allocation contained it.
        CHECK(Get<uint32>(buf, 0x38) == 0xABABABAB);
        CHECK(Get<uint32>(buf, 0x40) == 0xABABABAB);
        CHECK(g_registerCalls == 2);
        CHECK(g_registered[0] == g_ambulance.b);
        CHECK(g_registered[1] == g_colleague.b);
        task->m_vTarget = CVector(1, 3, 7);
        CTask* clone = task->Clone();
        CHECK(g_allocSizes.back() == 0x48);
        Medic* cloned = static_cast<Medic*>(clone);
        CHECK(cloned->m_pAmbulance == Ambulance());
        CHECK(cloned->m_bIsDriver);
        CHECK(cloned->m_pAccident == nullptr);
        CHECK(!cloned->m_bLeftAmbulance);
        delete cloned;
        task->m_pAccident = &g_accident;
        g_accident.m_bBeingDealtWith = true;
        task->~Medic();
        CHECK(!g_accident.m_bBeingDealtWith);
    }
    CHECK(g_cleanUpCalls == 4); // clone + placement task
    // dtor: healed or no injured ped keeps the flag
    ResetFakes();
    {
        TestMedic task(nullptr, nullptr, false);
        CHECK(g_registerCalls == 0);
        g_accident.m_bBeingDealtWith = true;
        g_accident.m_bHealed = true;
        task.m_pAccident = &g_accident;
    }
    CHECK(g_accident.m_bBeingDealtWith);
    CHECK(g_cleanUpCalls == 0);

    // CreateFirstSubTask + CreateSubTask table
    ResetFakes();
    {
        TestMedic driver(Ambulance(), Colleague(), true);
        driver.m_vTarget = CVector(1, 3, 7);
        CHECK(driver.CreateFirstSubTask(Ped()) != nullptr);
        CHECK(g_carDriveWanderCalls == 1);
        CHECK(g_wanderMode == 2);
        CHECK_F(g_wanderSpeed, 30.0f);
        CHECK(g_allocSizes.back() == 0x38);
        TestMedic passenger(Ambulance(), Colleague(), false);
        CHECK(passenger.CreateFirstSubTask(Ped()) != nullptr);
        CHECK(g_carDriveCalls == 1);
        CHECK(g_carDriveLineUp == nullptr);
        CHECK(g_allocSizes.back() == 0x78);
        TestMedic noAmb(nullptr, Colleague(), true);
        std::srand(123);
        const int expectedDir = static_cast<int>(
            static_cast<float>(std::rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 8.0f);
        std::srand(123);
        CTask* wander = noAmb.CreateFirstSubTask(Ped());
        CHECK(wander != nullptr);
        CHECK(g_wanderCalls == 1);
        CHECK(g_wanderMoveState == 4);
        CHECK(g_wanderDir == expectedDir);
        CHECK(g_wanderFlag);
        CHECK_F(g_wanderRadius, 2.5f);
        // Weak vtable extern is null in the host test, so
        // SetVTable leaves the pointer null here.
        CHECK(Get<void*>(wander, 0) ==
              nullptr);

        driver.m_pAccident = &g_accident;
        CTask* treat = driver.CreateSubTask(101);
        CHECK(Get<CAccident*>(treat, 0x18) == &g_accident);
        CHECK(Get<void*>(treat, 0) ==
              nullptr);
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(driver.CreateSubTask(203) != nullptr);
        CHECK(g_standStillTime == 10000);
        CHECK_F(g_standStillRadius, 8.0f);
        CHECK(driver.CreateSubTask(700) != nullptr);
        CHECK(g_enterPassengerCalls == 1);
        CHECK(g_passengerSeat == 11);
        CHECK(driver.CreateSubTask(701) != nullptr);
        CHECK(g_enterDriverCalls == 1);
        for (int type : {702, 703, 705, 706, 707, 708, 999, -1})
            CHECK(driver.CreateSubTask(type) == nullptr);
        CHECK(!driver.m_bLeftAmbulance);
        CHECK(driver.CreateSubTask(704) != nullptr);
        CHECK(driver.m_bLeftAmbulance);
        CHECK(g_leaveA == 0 && g_leaveB == 0);
        CHECK(g_leaveC && !g_leaveD);
        CHECK(g_allocSizes.back() == 0x50);
        CHECK(driver.CreateSubTask(710) != nullptr);
        CHECK_F(g_driveA, 30.0f);
        CHECK(g_driveB == 0 && g_driveC == -1 && g_driveE == 2);
        CHECK_F(g_driveD, -1.0f);
        CHECK_F(g_driveTarget.x, 1.0f);
        CHECK(driver.CreateSubTask(903) != nullptr);
        CHECK(g_goToMoveState == 6);
        CHECK_F(g_goToRadius, 0.125f);
        CHECK_F(g_goToSlow, 7.5f);
        CHECK_F(g_goToTarget.z, 7.0f);
    }

    // CalcTargetPosWithOffset ignores the first ped;
    // GetNearestAccident(/Except) store + flag
    ResetFakes();
    {
        TestMedic task(Ambulance(), Colleague(), true);
        task.CalcTargetPosWithOffset(Ped(),
                                     reinterpret_cast<CPed*>(
                                         g_injured.b));
        CHECK_F(task.m_vTarget.x, 1.0f);
        CHECK_F(task.m_vTarget.y, 3.0f);
        CHECK_F(task.m_vTarget.z, 7.0f);
        CHECK(g_boneCalls == 2);
        g_nearest = &g_accident;
        task.GetNearestAccident(CVector(5, 6, 7));
        CHECK(task.m_pAccident == &g_accident);
        CHECK(g_nearestFlag);
        CHECK_F(g_nearestPos.y, 6.0f);
        g_nearestExcept = &g_accident2;
        task.GetNearestAccidentExceptThisOne(CVector(1, 1, 1),
                                             &g_accident);
        CHECK(task.m_pAccident == &g_accident2);
        CHECK(g_exceptArg == &g_accident);
    }

    // CreateNextSubTask
    ResetFakes();
    {
        TestMedic task(Ambulance(), Colleague(), true);
        task.m_vTarget = CVector(0, 0, 0);
        AttachSub(task, 999);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        // 101: nearest found -> mark, aim, go to
        AttachSub(task, 101);
        g_nearest = &g_accident;
        SetPos(g_ped.b, 9, 9, 9);
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_accident.m_bBeingDealtWith);
        CHECK_F(task.m_vTarget.x, 1.0f);
        CHECK(g_goToCalls == 1);
        CHECK_F(g_nearestPos.x, 9.0f);
        // 101: none -> enter as driver; passenger variant
        g_nearest = nullptr;
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_enterDriverCalls == 1);
        TestMedic passenger(Ambulance(), Colleague(), false);
        AttachSub(passenger, 203);
        CHECK(passenger.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_enterPassengerCalls == 1);
        // 700/701: in vehicle -> car drive, else wander medic
        AttachSub(task, 700);
        SetInVehicle(true);
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_carDriveCalls == 1);
        SetInVehicle(false);
        AttachSub(task, 701);
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_wanderCalls == 1);
        // 704 driver, accident already being dealt with
        AttachSub(task, 704);
        task.m_pAccident = &g_accident;
        g_accident.m_bBeingDealtWith = true;
        const int nearestBefore = g_nearestCalls;
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_interestingCalls == 1);
        CHECK(g_interestingType == 12);
        CHECK(g_interestingEntity == g_ped.b);
        CHECK(g_nearestCalls == nearestBefore);
        CHECK(g_goToCalls == 2);
        // 704 driver, accident not being dealt with -> search
        g_accident.m_bBeingDealtWith = false;
        g_nearest = &g_accident2;
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(task.m_pAccident == &g_accident2);
        CHECK(g_accident2.m_bBeingDealtWith);
        // 704 driver, none -> enter as driver
        g_accident2.m_bBeingDealtWith = false;
        g_nearest = nullptr;
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_enterDriverCalls == 2);
        // 704 passenger, none -> stand still
        AttachSub(passenger, 704);
        CHECK(passenger.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_standStillCalls == 1);
        // 903 close -> treat; far in xy or z -> deal with next
        AttachSub(task, 903);
        task.m_pAccident = &g_accident;
        task.m_vTarget = CVector(0, 0, 0);
        SetPos(g_ped.b, 0.5f, 0, 1.5f);
        CTask* treat = task.CreateNextSubTask(Ped());
        CHECK(Get<CAccident*>(treat, 0x18) == &g_accident);
        SetPos(g_ped.b, 2, 0, 0);
        g_nearestExcept = nullptr;
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_enterDriverCalls == 3); // deal: none -> enter
        CHECK(g_exceptArg == &g_accident);
        SetPos(g_ped.b, 0, 0, 3);
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_enterDriverCalls == 4);
    }

    // CreateDealWithNextAccidentTask
    ResetFakes();
    {
        TestMedic task(Ambulance(), Colleague(), false);
        task.m_vTarget = CVector(0, 0, 0);
        // No next accident -> enter as passenger
        CHECK(task.CreateDealWithNextAccidentTask(Ped(),
                                                  &g_accident) !=
              nullptr);
        CHECK(g_enterPassengerCalls == 1);
        // Accident without injured ped: flag untouched
        g_accident2.m_pInjuredPed = nullptr;
        g_nearestExcept = &g_accident2;
        CHECK(task.CreateDealWithNextAccidentTask(Ped(),
                                                  nullptr) !=
              nullptr);
        CHECK(!g_accident2.m_bBeingDealtWith);
        CHECK(task.m_pAccident == &g_accident2);
        // Found + 903 subtask: retarget in place, move state 6
        g_nearestExcept = &g_accident;
        AttachSub(task, 903);
        Put<int32>(g_sub.b, 0x18, 4);
        Put<float>(g_sub.b, 0x1C, 9);
        Put<float>(g_sub.b, 0x20, 9);
        Put<float>(g_sub.b, 0x24, 9);
        Put<float>(g_sub.b, 0x28, 9);
        Put<float>(g_sub.b, 0x2C, 9);
        Put<uint8>(g_sub.b, 0x30, 0);
        CTask* result =
            task.CreateDealWithNextAccidentTask(Ped(), nullptr);
        CHECK(result == reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_accident.m_bBeingDealtWith);
        CHECK(Get<int32>(g_sub.b, 0x18) == 6);
        CHECK_F(Get<float>(g_sub.b, 0x1C), 1.0f);
        CHECK_F(Get<float>(g_sub.b, 0x24), 7.0f);
        CHECK_F(Get<float>(g_sub.b, 0x28), 0.5f);
        CHECK_F(Get<float>(g_sub.b, 0x2C), 7.5f);
        CHECK(Get<uint8>(g_sub.b, 0x30) == 4);
        // Already on target: fields untouched, state still 6
        Put<int32>(g_sub.b, 0x18, 4);
        Put<uint8>(g_sub.b, 0x30, 0);
        CHECK(task.CreateDealWithNextAccidentTask(Ped(),
                                                  nullptr) ==
              result);
        CHECK(Get<int32>(g_sub.b, 0x18) == 6);
        CHECK(Get<uint8>(g_sub.b, 0x30) == 0);
        // Found + other subtask: go-to built, nullptr returned
        AttachSub(task, 203);
        const int goToBefore = g_goToCalls;
        CHECK(task.CreateDealWithNextAccidentTask(Ped(),
                                                  nullptr) ==
              nullptr);
        CHECK(g_goToCalls == goToBefore + 1);
        // Found + no subtask: same quirk
        task.m_pSubTask = nullptr;
        CHECK(task.CreateDealWithNextAccidentTask(Ped(),
                                                  nullptr) ==
              nullptr);
        CHECK(g_goToCalls == goToBefore + 2);
    }

    // ControlSubTask
    ResetFakes();
    {
        TestMedic task(Ambulance(), Colleague(), true);
        task.m_vTarget = CVector(0, 0, 0);
        AttachSub(task, 999);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // 709 driver: colleague passenger -> car drive wander
        AttachSub(task, 709);
        SetInVehicle(true);
        g_isPassenger = true;
        CHECK(task.ControlSubTask(Ped()) !=
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_carDriveWanderCalls == 1);
        g_isPassenger = false;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        SetInVehicle(false);
        g_isPassenger = true;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // 710: no accident -> wander, accident cleared
        AttachSub(task, 710);
        SetInVehicle(true);
        task.m_pAccident = &g_accident;
        g_accident.m_pInjuredPed = nullptr;
        CHECK(task.ControlSubTask(Ped()) !=
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task.m_pAccident == nullptr);
        CHECK(g_carDriveWanderCalls == 2);
        // 710 close -> say + leave; far -> keep subtask
        g_accident.m_pInjuredPed =
            reinterpret_cast<CPed*>(g_injured.b);
        task.m_pAccident = &g_accident;
        SetPos(g_ambulance.b, 3, 4, 0); // distSq 25 < 100
        CHECK(task.ControlSubTask(Ped()) !=
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_sayPhrases.size() == 1);
        CHECK(g_sayPhrases[0] == 231);
        CHECK(g_leaveCarCalls == 1);
        CHECK(task.m_bLeftAmbulance);
        task.m_bLeftAmbulance = false;
        SetPos(g_ambulance.b, 10, 0, 0); // distSq 100, not <
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_leaveCarCalls == 1);
        // 711: find accident -> drive to point; none -> keep
        AttachSub(task, 711);
        g_nearest = &g_accident;
        CHECK(task.ControlSubTask(Ped()) !=
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_driveToPointCalls == 1);
        CHECK(g_accident.m_bBeingDealtWith);
        CHECK_F(task.m_vTarget.x, 1.0f);
        g_nearest = nullptr;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // 903: move state 4 or far away -> keep
        AttachSub(task, 903);
        task.m_pAccident = &g_accident;
        task.m_vTarget = CVector(0, 0, 0);
        Put<int32>(g_sub.b, 0x18, 4);
        SetPos(g_ped.b, 0, 0, 0);
        const int boneBefore = g_boneCalls;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_boneCalls == boneBefore);
        Put<int32>(g_sub.b, 0x18, 6);
        SetPos(g_ped.b, 5, 0, 0); // distSq 25, not <
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // 903 blocked -> deal with next (none -> enter driver)
        SetPos(g_ped.b, 1, 0, 0);
        Put<void*>(g_intel.b, 0x190 + 3 * 8, g_blocker.b);
        g_blockingEntity = g_blocker.b;
        g_nearestExcept = nullptr;
        CHECK(task.ControlSubTask(Ped()) !=
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_enterDriverCalls == 1);
        CHECK(g_exceptArg == nullptr);
        // 903 clear -> retarget, move state 4
        g_blockingEntity = nullptr;
        task.m_pAccident = &g_accident;
        Put<float>(g_sub.b, 0x1C, 9);
        Put<float>(g_sub.b, 0x20, 9);
        Put<float>(g_sub.b, 0x24, 9);
        Put<float>(g_sub.b, 0x2C, 9);
        Put<uint8>(g_sub.b, 0x30, 0);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(Get<int32>(g_sub.b, 0x18) == 4);
        CHECK_F(Get<float>(g_sub.b, 0x1C), 1.0f);
        CHECK(Get<uint8>(g_sub.b, 0x30) == 4);
        // 903 no accident -> deal with next
        task.m_pAccident = nullptr;
        CHECK(task.ControlSubTask(Ped()) !=
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_enterDriverCalls == 2);
    }
    // ControlSubTask 709 passenger / colleague sync
    ResetFakes();
    {
        TestMedic task(Ambulance(), Colleague(), false);
        task.m_vTarget = CVector(0, 0, 0);
        AttachSub(task, 709);
        SetInVehicle(true);
        // No active colleague task -> keep
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        g_activeTask = g_active.b;
        Put<CAccident*>(g_active.b, 0x30, &g_accident);
        Put<float>(g_active.b, 0x38, 3);
        Put<float>(g_active.b, 0x3C, 4);
        Put<float>(g_active.b, 0x40, 0);
        SetPos(g_ambulance.b, 0, 0, 0); // distSq 25 < 100
        CHECK(task.ControlSubTask(Ped()) !=
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK_F(task.m_vTarget.x, 3.0f);
        CHECK(g_leaveCarCalls == 1);
        CHECK(g_sayPhrases.size() == 1);
        // Already left -> no sync
        task.m_vTarget = CVector(0, 0, 0);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK_F(task.m_vTarget.x, 0.0f);
        // Wrong active type -> no sync
        task.m_bLeftAmbulance = false;
        g_activeType = 999;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK_F(task.m_vTarget.x, 0.0f);
        // Far from colleague target -> sync but keep subtask
        g_activeType = 100;
        SetPos(g_ambulance.b, 100, 0, 0);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK_F(task.m_vTarget.x, 3.0f);
        CHECK(g_leaveCarCalls == 1);
    }

    // Serialize / CreateTask round trip, fences, error path
    ResetFakes();
    {
        TestMedic task(Ambulance(), Colleague(), true);
        task.Serialize();
        CHECK(g_saved.size() == 13);
        CHECK(Get<int32>(g_saved.data(), 0) == 100);
        CHECK(Get<int32>(g_saved.data(), 4) == 41);
        CHECK(Get<int32>(g_saved.data(), 8) == 42);
        CHECK(g_saved[12] == 1);
        CHECK(g_fenceCalls == 0);
        g_vehicleForRef = g_ambulance.b;
        g_pedForRef = g_colleague.b;
        // CreateTask's caller already consumed the type int.
        g_loadData.assign(g_saved.begin() + 4, g_saved.end());
        g_loadPos = 0;
        CTask* created = Medic::CreateTask();
        Medic* medic = static_cast<Medic*>(created);
        CHECK(medic->m_pAmbulance == Ambulance());
        CHECK(medic->m_pColleague == Colleague());
        CHECK(medic->m_bIsDriver);
        delete medic;
        // Null refs + fenced load/save; bool byte 2 -> false
        ResetFakes();
        useDataFence = 1;
        TestMedic nullTask(nullptr, nullptr, false);
        nullTask.Serialize();
        CHECK(g_fenceCalls == 4);
        CHECK(Get<int32>(g_saved.data(), 4) == -1);
        CHECK(Get<int32>(g_saved.data(), 8) == -1);
        // Build a fenced load stream: fence word before each
        // field, vehicle -1, ped -1, driver byte 2.
        g_loadData.clear();
        auto push32 = [](int32 v) {
            const uint8* p = reinterpret_cast<const uint8*>(&v);
            g_loadData.insert(g_loadData.end(), p, p + 4);
        };
        auto pushFence = []() {
            g_loadData.push_back(0x34);
            g_loadData.push_back(0x12);
        };
        pushFence();
        push32(-1);
        pushFence();
        push32(-1);
        pushFence();
        g_loadData.push_back(2);
        g_loadPos = 0;
        CTask* created2 = Medic::CreateTask();
        Medic* medic2 = static_cast<Medic*>(created2);
        CHECK(medic2->m_pAmbulance == nullptr);
        CHECK(medic2->m_pColleague == nullptr);
        CHECK(!medic2->m_bIsDriver);
        CHECK(useDataFence == 1);
        delete medic2;
        useDataFence = 0;
        // Wrong type -> serialize error after saving the type
        ResetFakes();
        BadMedic bad(Ambulance(), Colleague(), true);
        bad.Serialize();
        CHECK(g_saved.size() == 4);
        CHECK(Get<int32>(g_saved.data(), 0) == 999);
        CHECK(g_serializeErrorCalls == 1);
        CHECK(g_errorExpected == 100);
        CHECK(g_errorActual == 999);
    }

    ResetFakes();
    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
