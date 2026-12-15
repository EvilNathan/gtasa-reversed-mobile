// Host tests for CTaskComplexDriveFireTruck
// (source/game/Task/TaskComplexDriveFireTruck.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), base symbols with weak inert stubs in
// collision_stubs.cpp are strong here. No
// libc/libm/std::/global new/delete or vtable/typeinfo
// stubs for this class. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Core/Vector.h"
#include "game/Task/TaskComplexDriveFireTruck.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(x) Check((x), #x, __LINE__)

struct Raw {
    alignas(8) char b[0x900];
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
void PutVec(void* p, int offset, float x, float y, float z) {
    Put<float>(p, offset, x);
    Put<float>(p, offset + 4, y);
    Put<float>(p, offset + 8, z);
}

Raw g_ped, g_vehicle, g_colleague, g_matrix, g_sub, g_fire,
    g_fire2;
void* g_subVtable[16];
int g_subType = 710;
int g_subTypeCalls = 0;

int g_taskNew = 0, g_taskDelete = 0, g_complexCtor = 0,
    g_complexDtor = 0;
std::size_t g_lastNewSize = 0;
int g_register = 0, g_cleanup = 0;
void* g_registerEntity[4] = {};
void** g_registerRef[4] = {};
void* g_cleanupEntity[4] = {};
bool g_registerClearsColleague = false;
int g_simpleDrive = 0, g_driveTo = 0, g_wander = 0,
    g_findFire = 0;
void* g_ctorThis = nullptr;
void* g_ctorVehicle = nullptr;
void* g_simpleUtility = nullptr;
bool g_simpleAnyCar = true;
const CVector* g_driveTarget = nullptr;
float g_driveCruise = 0, g_driveRadius = 0;
int32 g_driveMode = -99, g_driveModel = 0, g_driveStyle = -99;
int32 g_wanderStyle = -99;
float g_wanderCruise = 0;
void* g_findThis = nullptr;
CVector g_findPos;
bool g_findIgnoreExt = false, g_findIgnoreScript = false;
void* g_findResult = nullptr;

int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}

void ResetFakes() {
    g_subType = 710;
    g_subTypeCalls = 0;
    g_taskNew = g_taskDelete = g_complexCtor = g_complexDtor = 0;
    g_lastNewSize = 0;
    g_register = g_cleanup = 0;
    g_registerClearsColleague = false;
    g_simpleDrive = g_driveTo = g_wander = g_findFire = 0;
    g_ctorThis = g_ctorVehicle = g_simpleUtility = nullptr;
    g_driveTarget = nullptr;
    g_findThis = nullptr;
    g_findResult = nullptr;
    for (Raw* r : {&g_ped, &g_vehicle, &g_colleague, &g_matrix,
                   &g_sub, &g_fire, &g_fire2})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    // Ped in vehicle, vehicle at (1,2,3) without a matrix.
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    PutVec(g_vehicle.b, 0x8, 1.0f, 2.0f, 3.0f);
    PutVec(g_fire.b, 0x4, 10.0f, 20.0f, 30.0f);
    PutVec(g_fire2.b, 0x4, 40.0f, 50.0f, 60.0f);
    g_findResult = g_fire.b;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Colleague() {
    return reinterpret_cast<CPed*>(g_colleague.b);
}
CFire* Fire() { return reinterpret_cast<CFire*>(g_fire.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
using Self = CTaskComplexDriveFireTruck;
} // namespace

// --- globals (not reversed yet: strong) -------------------------
extern "C" {
char fireManager[16] asm("gFireManager");
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed elsewhere) --------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    if (g_register < 4) {
        g_registerEntity[g_register] = entity;
        g_registerRef[g_register] = ref;
    }
    ++g_register;
    if (g_registerClearsColleague && entity == g_vehicle.b)
        ref[2] = nullptr; // &m_pVehicle + 0x10 == &m_pColleague
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void**) {
    if (g_cleanup < 4)
        g_cleanupEntity[g_cleanup] = entity;
    ++g_cleanup;
}
__attribute__((weak)) void StubSimpleDrive(void* self,
                                           void* vehicle,
                                           void* utility,
                                           bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubSimpleDrive(void* self,
                                           void* vehicle,
                                           void* utility,
                                           bool driveAnyCar) {
    ++g_simpleDrive;
    g_ctorThis = self;
    g_ctorVehicle = vehicle;
    g_simpleUtility = utility;
    g_simpleAnyCar = driveAnyCar;
}
__attribute__((weak)) void StubDriveTo(
    void* self, void* vehicle, const CVector& target,
    float cruiseSpeed, int32 mode, int32 desiredCarModel,
    float targetRadius, int32 drivingStyle)
    asm("_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVector"
        "fiifi");
__attribute__((weak)) void StubDriveTo(
    void* self, void* vehicle, const CVector& target,
    float cruiseSpeed, int32 mode, int32 desiredCarModel,
    float targetRadius, int32 drivingStyle) {
    ++g_driveTo;
    g_ctorThis = self;
    g_ctorVehicle = vehicle;
    g_driveTarget = &target;
    g_driveCruise = cruiseSpeed;
    g_driveMode = mode;
    g_driveModel = desiredCarModel;
    g_driveRadius = targetRadius;
    g_driveStyle = drivingStyle;
}
__attribute__((weak)) void StubWander(void* self, void* vehicle,
                                      int32 drivingStyle,
                                      float cruiseSpeed)
    asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif");
__attribute__((weak)) void StubWander(void* self, void* vehicle,
                                      int32 drivingStyle,
                                      float cruiseSpeed) {
    ++g_wander;
    g_ctorThis = self;
    g_ctorVehicle = vehicle;
    g_wanderStyle = drivingStyle;
    g_wanderCruise = cruiseSpeed;
}
__attribute__((weak)) void* StubFindFire(void* manager,
                                         const CVector& pos,
                                         bool ignoreExtinguishing,
                                         bool ignoreScript)
    asm("_ZN12CFireManager15FindNearestFireERK7CVectorbb");
__attribute__((weak)) void* StubFindFire(void* manager,
                                         const CVector& pos,
                                         bool ignoreExtinguishing,
                                         bool ignoreScript) {
    ++g_findFire;
    g_findThis = manager;
    g_findPos = pos;
    g_findIgnoreExt = ignoreExtinguishing;
    g_findIgnoreScript = ignoreScript;
    return g_findResult;
}
} // extern "C"

// --- strong stubs (base, weak inert in collision_stubs) ---------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNew;
    g_lastNewSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDelete;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtor;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtor; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

namespace {
// Counts virtual CreateFirstSubTask dispatch (quirk paths).
struct CountingTask : Self {
    mutable int firstCalls = 0;
    CountingTask()
        : Self(Vehicle(), Colleague(), true) {}
    CTask* CreateFirstSubTask(CPed*) override {
        ++firstCalls;
        return nullptr;
    }
};
} // namespace

int main() {
    CHECK(sizeof(Self) == 0x38);

    // Ctor registers vehicle then colleague; dtor cleans up
    // in the same order; GetTaskType/Clone (fire not copied).
    ResetFakes();
    {
        Self task(Vehicle(), Colleague(), true);
        CHECK(g_complexCtor == 1);
        CHECK(task.m_pVehicle == Vehicle());
        CHECK(task.m_bIsDriver);
        CHECK(task.m_pColleague == Colleague());
        CHECK(task.m_pNearestFire == nullptr);
        CHECK(g_register == 2);
        CHECK(g_registerEntity[0] == g_vehicle.b);
        CHECK(g_registerRef[0] ==
              reinterpret_cast<void**>(&task.m_pVehicle));
        CHECK(g_registerEntity[1] == g_colleague.b);
        CHECK(g_registerRef[1] ==
              reinterpret_cast<void**>(&task.m_pColleague));
        CHECK(task.GetTaskType() == 107);
        task.m_pNearestFire = Fire();
        CTask* clone = task.Clone();
        CHECK(clone != nullptr);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x38);
        CHECK(g_register == 4); // clone re-registers both
        auto* cloned = static_cast<Self*>(clone);
        CHECK(cloned->m_pVehicle == Vehicle());
        CHECK(cloned->m_pColleague == Colleague());
        CHECK(cloned->m_bIsDriver);
        CHECK(cloned->m_pNearestFire == nullptr); // quirk
        delete clone;
        CHECK(g_cleanup == 2 && g_taskDelete == 1);
    }
    CHECK(g_cleanup == 4);
    CHECK(g_cleanupEntity[2] == g_vehicle.b);
    CHECK(g_cleanupEntity[3] == g_colleague.b);
    CHECK(g_complexDtor == 2);

    // Null vehicle/colleague: no registration or cleanup.
    // Vehicle registration clearing the colleague member
    // skips the colleague registration (reload quirk).
    ResetFakes();
    {
        Self task(nullptr, nullptr, false);
        CHECK(g_register == 0);
        CHECK(!task.m_bIsDriver);
    }
    CHECK(g_cleanup == 0);
    ResetFakes();
    g_registerClearsColleague = true;
    {
        Self task(Vehicle(), Colleague(), true);
        CHECK(g_register == 1);
        CHECK(task.m_pColleague == nullptr);
    }
    CHECK(g_cleanup == 1); // vehicle only

    // CreateSubTask: 109 inline (0x20, fire at +0x18; vptr
    // not asserted, weak vtable), 709/710/711 ctor args,
    // anything else nullptr. Ped is unused.
    ResetFakes();
    {
        Self task(Vehicle(), Colleague(), true);
        task.m_pNearestFire = Fire();
        CTask* sub = task.CreateSubTask(109, nullptr);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x20);
        CHECK(g_complexCtor == 2); // task + inline base
        CHECK(Get<void*>(sub, 0x18) == g_fire.b);
        CHECK(Get<void*>(sub, 0x10) == nullptr);
        std::free(sub);
        sub = task.CreateSubTask(709, nullptr);
        CHECK(g_lastNewSize == 0x78 && g_simpleDrive == 1);
        CHECK(sub == g_ctorThis);
        CHECK(g_ctorVehicle == g_vehicle.b);
        CHECK(g_simpleUtility == nullptr && !g_simpleAnyCar);
        std::free(sub);
        sub = task.CreateSubTask(710, nullptr);
        CHECK(g_lastNewSize == 0x50 && g_driveTo == 1);
        CHECK(g_ctorVehicle == g_vehicle.b);
        CHECK(g_driveTarget ==
              reinterpret_cast<const CVector*>(g_fire.b + 0x4));
        CHECK(g_driveCruise == 30.0f && g_driveMode == 0);
        CHECK(g_driveModel == -1 && g_driveRadius == 25.0f);
        CHECK(g_driveStyle == 2);
        std::free(sub);
        sub = task.CreateSubTask(711, nullptr);
        CHECK(g_lastNewSize == 0x38 && g_wander == 1);
        CHECK(g_ctorVehicle == g_vehicle.b);
        CHECK(g_wanderStyle == 0 && g_wanderCruise == 10.0f);
        std::free(sub);
        CHECK(task.CreateSubTask(1302, Ped()) == nullptr);
        CHECK(task.CreateSubTask(107, Ped()) == nullptr);
        CHECK(g_taskNew == 4);
        // 710 with no fire passes target pointer 0x04 (quirk).
        task.m_pNearestFire = nullptr;
        sub = task.CreateSubTask(710, nullptr);
        CHECK(g_driveTarget ==
              reinterpret_cast<const CVector*>(
                  static_cast<std::uintptr_t>(0x4)));
        std::free(sub);
    }

    // CreateFirstSubTask: not in vehicle -> nullptr (1302);
    // non-driver -> 709 without searching; driver searches
    // from the vehicle position (matrix wins) and builds
    // 710 with a fire, 711 without (fire member overwritten
    // either way).
    ResetFakes();
    {
        Self task(Vehicle(), Colleague(), true);
        Put<uint8>(g_ped.b, 0x585, 0);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        Put<uint8>(g_ped.b, 0x585, 1);
        Put<void*>(g_ped.b, 0x708, nullptr);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_findFire == 0 && g_taskNew == 0);
    }
    ResetFakes();
    {
        Self task(Vehicle(), Colleague(), false);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(g_simpleDrive == 1 && g_findFire == 0);
        std::free(sub);
    }
    ResetFakes();
    {
        PutVec(g_matrix.b, 0x30, 7.0f, 8.0f, 9.0f);
        Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
        Self task(Vehicle(), Colleague(), true);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(g_findFire == 1 && g_findThis == fireManager);
        CHECK(g_findPos.x == 7.0f && g_findPos.y == 8.0f &&
              g_findPos.z == 9.0f);
        CHECK(g_findIgnoreExt && g_findIgnoreScript);
        CHECK(task.m_pNearestFire == Fire());
        CHECK(g_driveTo == 1);
        std::free(sub);
        g_findResult = nullptr;
        sub = task.CreateFirstSubTask(Ped());
        CHECK(task.m_pNearestFire == nullptr);
        CHECK(g_wander == 1);
        std::free(sub);
    }

    // CreateNextSubTask: 710 + in vehicle -> 109; 710/109
    // out of vehicle -> nullptr; 109 in vehicle -> virtual
    // CreateFirstSubTask; other types -> nullptr.
    ResetFakes();
    {
        Self task(Vehicle(), Colleague(), true);
        task.m_pSubTask = Sub();
        task.m_pNearestFire = Fire();
        g_subType = 710;
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_lastNewSize == 0x20);
        CHECK(Get<void*>(sub, 0x18) == g_fire.b);
        std::free(sub);
        Put<uint8>(g_ped.b, 0x585, 0);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        g_subType = 109;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_findFire == 0);
        g_subType = 711;
        Put<uint8>(g_ped.b, 0x585, 1);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
    }
    ResetFakes();
    {
        CountingTask task;
        task.m_pSubTask = Sub();
        g_subType = 109;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(task.firstCalls == 1); // virtual dispatch
    }

    // ControlSubTask: not in vehicle -> virtual
    // CreateFirstSubTask without touching the subtask.
    ResetFakes();
    {
        CountingTask task;
        task.m_pSubTask = Sub();
        Put<uint8>(g_ped.b, 0x585, 0);
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(task.firstCalls == 1 && g_subTypeCalls == 0);
    }

    // Control 710: non-driver or fire not being
    // extinguished -> subtask; extinguished + no new fire
    // -> wander; same fire -> subtask; new fire retargets
    // the subtask target at +0x34 and updates the member.
    ResetFakes();
    {
        Self task(Vehicle(), Colleague(), false);
        task.m_pSubTask = Sub();
        task.m_pNearestFire = Fire();
        g_subType = 710;
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_findFire == 0 && g_subTypeCalls == 1);
    }
    ResetFakes();
    {
        Self task(Vehicle(), Colleague(), true);
        task.m_pSubTask = Sub();
        task.m_pNearestFire = Fire();
        g_subType = 710;
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_findFire == 0); // bit3 clear
        Put<uint8>(g_fire.b, 0, 0x8);
        g_findResult = nullptr;
        CTask* sub = task.ControlSubTask(Ped());
        CHECK(g_findFire == 1 && g_wander == 1);
        CHECK(g_lastNewSize == 0x38);
        std::free(sub);
        g_findResult = g_fire.b; // same fire
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(task.m_pNearestFire == Fire());
        g_findResult = g_fire2.b; // new fire: retarget
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(task.m_pNearestFire ==
              reinterpret_cast<CFire*>(g_fire2.b));
        CHECK(Get<float>(g_sub.b, 0x34) == 40.0f);
        CHECK(Get<float>(g_sub.b, 0x38) == 50.0f);
        CHECK(Get<float>(g_sub.b, 0x3C) == 60.0f);
    }

    // Control non-710: second GetTaskType call; 711 +
    // driver + fire -> virtual CreateFirstSubTask (member
    // left stale); 711 without fire / non-driver / other
    // types -> subtask.
    ResetFakes();
    {
        CountingTask task;
        task.m_pSubTask = Sub();
        task.m_pNearestFire = Fire();
        g_subType = 711;
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(g_subTypeCalls == 2); // quirk
        CHECK(task.firstCalls == 1);
        CHECK(task.m_pNearestFire == Fire()); // stale
        g_findResult = nullptr;
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(task.firstCalls == 1);
    }
    ResetFakes();
    {
        Self task(Vehicle(), Colleague(), false);
        task.m_pSubTask = Sub();
        g_subType = 711;
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_findFire == 0);
        g_subType = 109;
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_findFire == 0);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
