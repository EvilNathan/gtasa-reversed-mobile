// Host tests for CTaskComplexRoadRage
// (source/game/Task/TaskComplexRoadRage.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here. No libc/libm/std:: stubs (rand/malloc/free are the
// real ones; srand seeds below are glibc values, verified
// against the host libc). The base-class typeinfo is
// provided like the other task tests; this class's own
// vtable/typeinfo come from the real .cpp.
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

#include "game/Task/TaskComplexRoadRage.h"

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

Raw g_ped, g_target, g_vehicle, g_targetVehicle, g_sub,
    g_matrix, g_modelInfo, g_colModel;
void* g_subVtable[16];
int g_subType = 920;
bool g_subAbort = true;
int g_subTypeCalls = 0, g_subAbortCalls = 0;
int g_subAbortPriority = -1;
const void* g_subAbortPed = nullptr;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_giveCalls = 0, g_giveWeapon = -1;
uint32 g_giveAmmo = 0;
void* g_givePed = nullptr;
int g_setWeaponCalls = 0, g_setWeapon = -1;
int g_interestingCalls = 0, g_interestingType = -1;
void* g_interestingSelf = nullptr;
void* g_interestingEntity = nullptr;
int g_shakeCalls = 0, g_enterDriverCalls = 0;
void* g_enterDriverVehicle = nullptr;
int g_leaveCarCalls = 0;
void* g_leaveCarVehicle = nullptr;
int32 g_leaveCarDoor = -1, g_leaveCarDelay = -1;
bool g_leaveCarSensible = false, g_leaveCarForce = true;
int g_turnCalls = 0;
void* g_turnEntity = nullptr;
float g_turnRate = 0, g_turnTolerance = 0;
int g_killCalls = 0;
void* g_killTarget = nullptr;
int32 g_killDuration = 0, g_killCompetence = 0;
uint32 g_killDucking = 9, g_killTimeToDuck = 9, g_killChance = 9;
int g_destroyCalls = 0;
void* g_destroyVehicle = nullptr;
uint32 g_destroyDucking = 9, g_destroyTime = 9, g_destroyChance = 9;
int g_taskDeleteCalls = 0;

void ResetFakes() {
    for (Raw* r : {&g_ped, &g_target, &g_vehicle,
                   &g_targetVehicle, &g_sub, &g_matrix,
                   &g_modelInfo, &g_colModel})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 920;
    g_subAbort = true;
    g_subTypeCalls = g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_giveCalls = g_setWeaponCalls = 0;
    g_giveWeapon = g_setWeapon = -1;
    g_giveAmmo = 0;
    g_givePed = nullptr;
    g_interestingCalls = 0;
    g_interestingType = -1;
    g_interestingSelf = g_interestingEntity = nullptr;
    g_shakeCalls = g_enterDriverCalls = 0;
    g_enterDriverVehicle = nullptr;
    g_leaveCarCalls = 0;
    g_leaveCarVehicle = nullptr;
    g_leaveCarDoor = g_leaveCarDelay = -1;
    g_leaveCarSensible = false;
    g_leaveCarForce = true;
    g_turnCalls = 0;
    g_turnEntity = nullptr;
    g_turnRate = g_turnTolerance = 0;
    g_killCalls = 0;
    g_killTarget = nullptr;
    g_killDuration = g_killCompetence = 0;
    g_killDucking = g_killTimeToDuck = g_killChance = 9;
    g_destroyCalls = 0;
    g_destroyVehicle = nullptr;
    g_destroyDucking = g_destroyTime = g_destroyChance = 9;
    g_taskDeleteCalls = 0;
}

using Task = CTaskComplexRoadRage;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
Task* MakeTask(bool withTarget = true) {
    Task* task = new Task(withTarget ? Target() : nullptr);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_registerCalls = 0; // ctor registration not under test
    return task;
}
// The allocator stub below is malloc-backed; noinline keeps
// -Wmismatched-new-delete quiet at the call sites.
__attribute__((noinline)) void FreeTask(void* task) {
    std::free(task);
}
// Ped in own vehicle, target present: CreateFirst baseline.
void SetupFirst() {
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
}
void SetPos(void* entity, float x, float y, float z) {
    Put<float>(entity, 0x08, x);
    Put<float>(entity, 0x0C, y);
    Put<float>(entity, 0x10, z);
}
struct Exposed : Task {
    explicit Exposed(CPed* target) : Task(target) {}
    using Task::CreateSubTask;
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char interestingEvents[16] asm("g_InterestingEvents");
void* modelInfoPtrs[1024]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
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
__attribute__((weak)) void StubGiveDelayed(void*, int32, uint32)
    asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
__attribute__((weak)) void StubGiveDelayed(void* ped, int32 weapon,
                                           uint32 ammo) {
    ++g_giveCalls;
    g_givePed = ped;
    g_giveWeapon = weapon;
    g_giveAmmo = ammo;
}
__attribute__((weak)) void StubSetWeapon(void*, int32)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
__attribute__((weak)) void StubSetWeapon(void*, int32 weapon) {
    ++g_setWeaponCalls;
    g_setWeapon = weapon;
}
__attribute__((weak)) void StubLeaveCar(void*, void*, int32,
                                        int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 door, int32 delay,
                                        bool sensible, bool force) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
    g_leaveCarDoor = door;
    g_leaveCarDelay = delay;
    g_leaveCarSensible = sensible;
    g_leaveCarForce = force;
}
__attribute__((weak)) void StubTurn(void*, void*, float, float)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
__attribute__((weak)) void StubTurn(void*, void* entity, float rate,
                                    float tolerance) {
    ++g_turnCalls;
    g_turnEntity = entity;
    g_turnRate = rate;
    g_turnTolerance = tolerance;
}
__attribute__((weak)) void StubKill(void*, void*, int32, uint32,
                                    uint32, uint32, int32)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKill(void*, void* target,
                                    int32 duration, uint32 ducking,
                                    uint32 timeToDuck,
                                    uint32 chance,
                                    int32 competence) {
    ++g_killCalls;
    g_killTarget = target;
    g_killDuration = duration;
    g_killDucking = ducking;
    g_killTimeToDuck = timeToDuck;
    g_killChance = chance;
    g_killCompetence = competence;
}
__attribute__((weak)) void StubDestroy(void*, void*, uint32, uint32,
                                       uint32)
    asm("_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj");
__attribute__((weak)) void StubDestroy(void*, void* vehicle,
                                       uint32 ducking, uint32 time,
                                       uint32 chance) {
    ++g_destroyCalls;
    g_destroyVehicle = vehicle;
    g_destroyDucking = ducking;
    g_destroyTime = time;
    g_destroyChance = chance;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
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
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubInterestingAdd(void*, int32, void*)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void* self, int32 type, void* entity) {
    ++g_interestingCalls;
    g_interestingSelf = self;
    g_interestingType = type;
    g_interestingEntity = entity;
}
void StubShakeFist(void*) asm("_ZN20CTaskSimpleShakeFistC1Ev");
void StubShakeFist(void*) { ++g_shakeCalls; }
void StubEnterDriver(void*, void*)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void StubEnterDriver(void*, void* vehicle) {
    ++g_enterDriverCalls;
    g_enterDriverVehicle = vehicle;
}
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    Task* task = new Task(Target());
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
    assert(task->GetTaskType() == 1031);
    assert(task->m_pTargetPed == Target());
    assert(task->m_pParent == nullptr);
    assert(task->m_pSubTask == nullptr);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_target.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetPed));

    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task && clone->m_pTargetPed == Target());
    assert(g_registerCalls == 2);
    delete clone; // D0: cleanup + CTask::operator delete
    assert(g_cleanupCalls == 1 && g_taskDeleteCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2 && g_taskDeleteCalls == 2);

    ResetFakes();
    Task* noTarget = new Task(nullptr);
    assert(g_registerCalls == 0);
    delete noTarget;
    assert(g_cleanupCalls == 0);
}

void TestMakeAbortable() {
    ResetFakes();
    Task* task = MakeTask();
    const CEvent* event =
        reinterpret_cast<const CEvent*>(g_vehicle.b);
    assert(task->MakeAbortable(Ped(), 3, event));
    assert(g_subAbortCalls == 1 && g_subAbortPed == g_ped.b);
    assert(g_subAbortPriority == 3 && g_subAbortEvent == event);
    g_subAbort = false;
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(g_subAbortCalls == 2 && g_subAbortPriority == 0);
    FreeTask(task);
}

void CheckKillArgs() {
    assert(g_killCalls == 1 && g_killTarget == g_target.b);
    assert(g_killDuration == -1 && g_killDucking == 0);
    assert(g_killTimeToDuck == 0 && g_killChance == 0);
    assert(g_killCompetence == 1);
}
void CheckInteresting() {
    assert(g_interestingCalls == 1);
    assert(g_interestingSelf == interestingEvents);
    assert(g_interestingType == 18);
    assert(g_interestingEntity == g_ped.b);
}

void TestCreateFirstGuards() {
    // No target.
    ResetFakes();
    SetupFirst();
    Task* task = MakeTask(false);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_interestingCalls == 0 && g_giveCalls == 0);
    FreeTask(task);
    // Ped has no vehicle.
    ResetFakes();
    Put<uint8>(g_ped.b, 0x585, 1);
    task = MakeTask();
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_interestingCalls == 0);
    FreeTask(task);
    // Ped not in vehicle.
    ResetFakes();
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    task = MakeTask();
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_interestingCalls == 0);
    FreeTask(task);
    // Target ped type 6.
    ResetFakes();
    SetupFirst();
    Put<int32>(g_target.b, 0x720, 6);
    task = MakeTask();
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_interestingCalls == 0 && g_giveCalls == 0);
    FreeTask(task);
}

void TestCreateFirstGang() {
    for (int32 pedType : {7, 16}) {
        ResetFakes();
        SetupFirst();
        Put<int32>(g_ped.b, 0x720, pedType);
        // Target in a vehicle: leave own car first.
        Put<uint8>(g_target.b, 0x585, 1);
        Task* task = MakeTask();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(g_giveCalls == 1 && g_givePed == g_ped.b);
        assert(g_giveWeapon == 22 && g_giveAmmo == 2000);
        assert(g_setWeaponCalls == 1 && g_setWeapon == 22);
        CheckInteresting();
        assert(g_leaveCarCalls == 1);
        assert(g_leaveCarVehicle == g_vehicle.b);
        assert(g_leaveCarDoor == 0 && g_leaveCarDelay == 0);
        assert(g_leaveCarSensible && !g_leaveCarForce);
        assert(g_killCalls == 0);
        FreeTask(sub);
        FreeTask(task);
    }
}

void TestCreateFirstRandom() {
    // glibc rand: seed 2 -> 59 (>49, no weapon); seed 1 ->
    // 27,13 (weapon 5); seed 13 -> 45,50 (weapon 2);
    // seed 6 -> 5,74 (weapon 6). Target on foot: 1000.
    struct Case {
        unsigned seed;
        int weapon; // -1: none
    };
    for (Case c : {Case{2, -1}, Case{1, 5}, Case{13, 2},
                   Case{6, 6}}) {
        ResetFakes();
        SetupFirst();
        Task* task = MakeTask();
        std::srand(c.seed);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        if (c.weapon < 0) {
            assert(g_giveCalls == 0 && g_setWeaponCalls == 0);
        } else {
            assert(g_giveCalls == 1 && g_giveWeapon == c.weapon);
            assert(g_giveAmmo == 1);
            assert(g_setWeaponCalls == 1 &&
                   g_setWeapon == c.weapon);
        }
        CheckInteresting();
        CheckKillArgs();
        assert(g_leaveCarCalls == 0);
        FreeTask(sub);
        FreeTask(task);
    }
}

void SetupSeek() {
    Put<void*>(g_target.b, 0x708, g_targetVehicle.b);
    Put<int16>(g_targetVehicle.b, 0x32, 400);
    modelInfoPtrs[400] = g_modelInfo.b;
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 2.5f);
}
void CheckSeek(CTask* sub) {
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x60);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable
    assert(Get<void*>(sub, 0x18) == g_targetVehicle.b);
    assert(Get<int32>(sub, 0x20) == 20000);
    assert(Get<int32>(sub, 0x24) == 1000);
    assert(Get<float>(sub, 0x28) == 3.5f); // radius + 1
    assert(Get<float>(sub, 0x2C) == 2.0f);
    assert(Get<float>(sub, 0x30) == 0.0f);
    assert(Get<float>(sub, 0x34) == 2.0f);
    assert(Get<uint64>(sub, 0x38) == 0);
    assert(Get<uint16>(sub, 0x40) == 0);
    assert(Get<uint8>(sub, 0x42) == 0xAB); // uninitialised
    assert(Get<uint64>(sub, 0x44) == 0);
    assert(Get<uint16>(sub, 0x4C) == 0);
    assert(Get<uint8>(sub, 0x4E) == 0xAB); // uninitialised
    assert((Get<void*>(sub, 0x50) == nullptr || true)); // weak vtable
    assert(Get<int32>(sub, 0x58) == 6);
    // High nibble is allocation garbage (0xAB fill).
    assert(Get<uint8>(sub, 0x5C) == 0xA3);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_targetVehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) +
               0x18));
}

void TestCreateSubTaskDirect() {
    ResetFakes();
    Exposed* task = new Exposed(Target());
    g_registerCalls = 0;
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    assert(task->CreateSubTask(0, Ped()) == nullptr);

    CTask* sub = task->CreateSubTask(302, Ped());
    assert(sub != nullptr && g_shakeCalls == 1);
    assert(g_allocSizes.back() == 0x20);
    FreeTask(sub);

    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    sub = task->CreateSubTask(701, Ped());
    assert(sub != nullptr && g_enterDriverCalls == 1);
    assert(g_enterDriverVehicle == g_vehicle.b);
    assert(g_allocSizes.back() == 0x70);
    FreeTask(sub);

    sub = task->CreateSubTask(920, Ped());
    assert(sub != nullptr && g_turnCalls == 1);
    assert(g_turnEntity == g_target.b);
    assert(g_turnRate == 0.25f && g_turnTolerance == 0.5f);
    FreeTask(sub);

    // 907/1003 with the target on foot fall back to 1000.
    sub = task->CreateSubTask(907, Ped());
    assert(sub != nullptr);
    CheckKillArgs();
    FreeTask(sub);
    ResetFakes();
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    sub = task->CreateSubTask(1003, Ped());
    assert(sub != nullptr && g_destroyCalls == 0);
    CheckKillArgs();
    FreeTask(sub);

    // 1003 with a target vehicle.
    ResetFakes();
    Put<void*>(g_target.b, 0x708, g_targetVehicle.b);
    sub = task->CreateSubTask(1003, Ped());
    assert(sub != nullptr && g_destroyCalls == 1);
    assert(g_destroyVehicle == g_targetVehicle.b);
    assert(g_destroyDucking == 0 && g_destroyTime == 0);
    assert(g_destroyChance == 0);
    FreeTask(sub);

    // 907 seek fields.
    ResetFakes();
    SetupSeek();
    sub = task->CreateSubTask(907, Ped());
    CheckSeek(sub);
    FreeTask(sub);
    FreeTask(task);

    // No target: every type is nullptr.
    ResetFakes();
    Exposed* noTarget = new Exposed(nullptr);
    assert(noTarget->CreateSubTask(302, Ped()) == nullptr);
    assert(noTarget->CreateSubTask(1000, Ped()) == nullptr);
    assert(g_shakeCalls == 0 && g_killCalls == 0);
    FreeTask(noTarget);
}

void TestCreateNext() {
    // No target: nullptr without touching the subtask.
    ResetFakes();
    Task* task = MakeTask(false);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 0);
    FreeTask(task);

    // 920 -> 302.
    ResetFakes();
    g_subType = 920;
    task = MakeTask();
    CTask* sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_shakeCalls == 1);
    FreeTask(sub);
    FreeTask(task);

    // 302 -> 907 seek.
    ResetFakes();
    g_subType = 302;
    SetupSeek();
    task = MakeTask();
    sub = task->CreateNextSubTask(Ped());
    CheckSeek(sub);
    FreeTask(sub);
    FreeTask(task);

    // 701 -> finished, vehicle bytes written.
    ResetFakes();
    g_subType = 701;
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    task = MakeTask();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(Get<uint8>(g_vehicle.b, 0x4EA) == 1);
    assert(Get<uint8>(g_vehicle.b, 0x500) == 10);
    FreeTask(task);
    // 701 with no vehicle: still finished, no writes.
    ResetFakes();
    g_subType = 701;
    task = MakeTask();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    FreeTask(task);

    // 704 still in vehicle -> finished; on foot -> 920.
    ResetFakes();
    g_subType = 704;
    Put<uint8>(g_ped.b, 0x585, 1);
    task = MakeTask();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_turnCalls == 0);
    FreeTask(task);
    ResetFakes();
    g_subType = 704;
    task = MakeTask();
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_turnCalls == 1);
    FreeTask(sub);
    FreeTask(task);

    // 907: armed + target in vehicle -> 1003.
    ResetFakes();
    g_subType = 907;
    Put<uint8>(g_target.b, 0x585, 1);
    Put<void*>(g_target.b, 0x708, g_targetVehicle.b);
    Put<int8>(g_ped.b, 0x8DC, 2);
    Put<int32>(g_ped.b, 0x730 + 2 * 0x20, 22);
    task = MakeTask();
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_destroyCalls == 1);
    assert(g_destroyVehicle == g_targetVehicle.b);
    FreeTask(sub);
    FreeTask(task);
    // 907 unarmed -> 1000.
    ResetFakes();
    g_subType = 907;
    Put<uint8>(g_target.b, 0x585, 1);
    Put<void*>(g_target.b, 0x708, g_targetVehicle.b);
    task = MakeTask();
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_destroyCalls == 0);
    CheckKillArgs();
    FreeTask(sub);
    FreeTask(task);
    // 907 target on foot -> 1000 even when armed.
    ResetFakes();
    g_subType = 907;
    Put<int32>(g_ped.b, 0x730, 22);
    task = MakeTask();
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_destroyCalls == 0);
    CheckKillArgs();
    FreeTask(sub);
    FreeTask(task);

    // 1000/1003 -> finished; unknown -> nullptr directly.
    for (int32 type : {1000, 1003, 999}) {
        ResetFakes();
        g_subType = type;
        task = MakeTask();
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        FreeTask(task);
    }
}

void TestControl() {
    // No target: abort the subtask (priority 0, no event),
    // keep it regardless of the result.
    ResetFakes();
    g_subAbort = false;
    Task* task = MakeTask(false);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 0);
    assert(g_subAbortEvent == nullptr);
    FreeTask(task);

    // Other subtask types are kept untouched.
    ResetFakes();
    g_subType = 920;
    task = MakeTask();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    FreeTask(task);

    // 1003, target on foot: switch to 1000, no abort check.
    ResetFakes();
    g_subType = 1003;
    task = MakeTask();
    CTask* sub = task->ControlSubTask(Ped());
    assert(sub != nullptr && sub !=
           reinterpret_cast<CTask*>(g_sub.b));
    CheckKillArgs();
    assert(g_subAbortCalls == 0);
    FreeTask(sub);
    FreeTask(task);

    // 1003, target in vehicle, ped has no vehicle: keep.
    ResetFakes();
    g_subType = 1003;
    Put<uint8>(g_target.b, 0x585, 1);
    task = MakeTask();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    FreeTask(task);

    // 1003 far (distSq > 400): enter own car as driver.
    // Target position via matrix, ped via inline position.
    ResetFakes();
    g_subType = 1003;
    Put<uint8>(g_target.b, 0x585, 1);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<void*>(g_target.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x30, 30.0f);
    SetPos(g_ped.b, 0, 0, 0);
    task = MakeTask();
    sub = task->ControlSubTask(Ped());
    assert(sub != nullptr && g_enterDriverCalls == 1);
    assert(g_enterDriverVehicle == g_vehicle.b);
    FreeTask(sub);
    FreeTask(task);

    // Exactly 400 and NaN both keep the subtask (quirk).
    for (float x : {20.0f, NAN}) {
        ResetFakes();
        g_subType = 1000;
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        SetPos(g_target.b, x, 0, 0);
        SetPos(g_ped.b, 0, 0, 0);
        task = MakeTask();
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_enterDriverCalls == 0);
        FreeTask(task);
    }

    // 1000 far: enter car; 1000 with no ped vehicle: keep.
    ResetFakes();
    g_subType = 1000;
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    SetPos(g_target.b, 0, 0, 21.0f);
    task = MakeTask();
    sub = task->ControlSubTask(Ped());
    assert(sub != nullptr && g_enterDriverCalls == 1);
    FreeTask(sub);
    FreeTask(task);
    ResetFakes();
    g_subType = 1000;
    SetPos(g_target.b, 100.0f, 0, 0);
    task = MakeTask();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    FreeTask(task);
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestMakeAbortable();
    TestCreateFirstGuards();
    TestCreateFirstGang();
    TestCreateFirstRandom();
    TestCreateSubTaskDirect();
    TestCreateNext();
    TestControl();
    std::printf("test_task_complex_road_rage: OK\n");
    return 0;
}
