// Host tests for CTaskComplexUseWaterCannon
// (source/game/Task/TaskComplexUseWaterCannon.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in
// front, out-of-line), the rest are strong and live
// only here. No libc/libm/std::/global new/delete or
// this class's vtable/typeinfo stubs. Reversed !=
// verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Task/TaskComplexUseWaterCannon.h"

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
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
struct RawPed {
    alignas(8) char b[0x800];
    RawPed() { std::memset(b, 0, sizeof(b)); }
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

RawPed g_ped;
Raw g_vehicle, g_fire, g_sub;
void* g_subVtable[16];
int32 g_subType = 709;
int g_subTypeCalls = 0;
int g_taskNew = 0, g_taskDelete = 0, g_complexCtor = 0,
    g_complexDtor = 0;
std::size_t g_lastNewSize = 0;
int g_carDriveC1 = 0, g_carDriveC2 = 0, g_fireTruck = 0;
void* g_driveThis = nullptr;
void* g_driveVehicle = nullptr;
void* g_driveUtility = nullptr;
bool g_driveAnyCar = true;
void* g_fireTruckVehicle = nullptr;
void* g_fireTruckFire = nullptr;

int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}

void ResetFakes() {
    g_subType = 709;
    g_subTypeCalls = 0;
    g_taskNew = g_taskDelete = g_complexCtor = g_complexDtor = 0;
    g_lastNewSize = 0;
    g_carDriveC1 = g_carDriveC2 = g_fireTruck = 0;
    g_driveThis = g_driveVehicle = g_driveUtility = nullptr;
    g_driveAnyCar = true;
    g_fireTruckVehicle = g_fireTruckFire = nullptr;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    for (Raw* r : {&g_vehicle, &g_fire, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    // Status 3 (0x18) plus type bits 2: mask keeps 0x18.
    Put<uint8>(g_vehicle.b, 0x5A, 0x1A);
    Put<uint8>(g_fire.b, 0x00, 0x01); // active
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
CFire* Fire() { return reinterpret_cast<CFire*>(g_fire.b); }
} // namespace

// --- globals (not reversed yet: strong) -------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed elsewhere) --------------
extern "C" {
__attribute__((weak)) void StubCarDriveC1(void* self,
                                          void* vehicle,
                                          void* utility,
                                          bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDriveC1(void* self,
                                          void* vehicle,
                                          void* utility,
                                          bool driveAnyCar) {
    ++g_carDriveC1;
    g_driveThis = self;
    g_driveVehicle = vehicle;
    g_driveUtility = utility;
    g_driveAnyCar = driveAnyCar;
}
__attribute__((weak)) void StubCarDriveC2(void* self,
                                          void* vehicle,
                                          void* utility,
                                          bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDriveC2(void* self,
                                          void* vehicle,
                                          void* utility,
                                          bool driveAnyCar) {
    ++g_carDriveC2;
    g_driveThis = self;
    g_driveVehicle = vehicle;
    g_driveUtility = utility;
    g_driveAnyCar = driveAnyCar;
}
__attribute__((weak)) void StubFireTruck(void* vehicle,
                                         void* fire)
    asm("_ZN11CAutomobile16FireTruckControlEP5CFire");
__attribute__((weak)) void StubFireTruck(void* vehicle,
                                         void* fire) {
    ++g_fireTruck;
    g_fireTruckVehicle = vehicle;
    g_fireTruckFire = fire;
}
} // extern "C"

// --- strong stubs (base / not reversed yet) ---------------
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

int main() {
    using Self = CTaskComplexUseWaterCannon;

    // Ctor / type / clone copies the fire.
    ResetFakes();
    {
        Self task(Fire());
        CHECK(g_complexCtor == 1);
        CHECK(task.m_pFire == Fire());
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 109);
        CTask* clone = task.Clone();
        CHECK(clone != nullptr);
        CHECK(g_lastNewSize == 0x20);
        CHECK(Get<void*>(clone, 0x18) ==
              static_cast<void*>(g_fire.b));
        delete clone;
        CHECK(g_taskDelete == 1);
    }
    CHECK(g_complexDtor >= 1);

    // CreateNext: calls subtask GetTaskType, returns null.
    ResetFakes();
    {
        Self task(Fire());
        task.m_pSubTask = Sub();
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_subTypeCalls == 1);
        CHECK(g_taskNew == 0);
    }

    // CreateFirst: 0x78 car drive on ped vehicle.
    ResetFakes();
    {
        Self task(Fire());
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK(g_lastNewSize == 0x78);
        CHECK(g_carDriveC1 == 1 && g_carDriveC2 == 0);
        CHECK(g_driveThis == static_cast<void*>(sub));
        CHECK(g_driveVehicle ==
              static_cast<void*>(g_vehicle.b));
        CHECK(g_driveUtility == nullptr);
        CHECK(g_driveAnyCar == false);
        std::free(sub);
    }

    // Control: non-709 subtask returned untouched.
    ResetFakes();
    g_subType = 203;
    {
        Self task(Fire());
        task.m_pSubTask = Sub();
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_fireTruck == 0 && g_taskNew == 0);
    }

    // Control: 709 + status 3 + active fire -> cannon.
    ResetFakes();
    {
        Self task(Fire());
        task.m_pSubTask = Sub();
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_fireTruck == 1);
        CHECK(g_fireTruckVehicle ==
              static_cast<void*>(g_vehicle.b));
        CHECK(g_fireTruckFire ==
              static_cast<void*>(g_fire.b));
        CHECK(g_taskNew == 0);
    }

    // Control: status mismatch -> timed replacement.
    ResetFakes();
    Put<uint8>(g_vehicle.b, 0x5A, 0x10); // status 2
    {
        Self task(Fire());
        task.m_pSubTask = Sub();
        CTask* sub = task.ControlSubTask(Ped());
        CHECK(sub != nullptr && sub != Sub());
        CHECK(g_lastNewSize == 0x88);
        CHECK(g_carDriveC2 == 1 && g_carDriveC1 == 0);
        CHECK(g_driveVehicle ==
              static_cast<void*>(g_vehicle.b));
        CHECK(g_driveUtility == nullptr);
        CHECK(g_driveAnyCar == false);
        CHECK(g_fireTruck == 0);
        for (int off = 0x74; off < 0x82; ++off)
            CHECK(Get<uint8>(sub, off) == 0);
        // Tail bytes keep allocation garbage (quirk).
        for (int off = 0x82; off < 0x88; ++off)
            CHECK(Get<uint8>(sub, off) == 0xAB);
        std::free(sub);
    }

    // Control: inactive fire -> timed replacement too.
    ResetFakes();
    Put<uint8>(g_fire.b, 0x00, 0xFE); // bit 0 clear
    {
        Self task(Fire());
        task.m_pSubTask = Sub();
        CTask* sub = task.ControlSubTask(Ped());
        CHECK(g_lastNewSize == 0x88);
        CHECK(g_carDriveC2 == 1);
        CHECK(g_fireTruck == 0);
        std::free(sub);
    }

    // ExtinguishFire: ready -> call + false.
    ResetFakes();
    {
        Self task(Fire());
        CHECK(task.ExtinguishFire(Ped()) == false);
        CHECK(g_fireTruck == 1);
        CHECK(g_fireTruckVehicle ==
              static_cast<void*>(g_vehicle.b));
        CHECK(g_fireTruckFire ==
              static_cast<void*>(g_fire.b));
    }

    // ExtinguishFire: status mismatch -> true, no call,
    // fire not consulted (null fire is safe here).
    ResetFakes();
    Put<uint8>(g_vehicle.b, 0x5A, 0x00);
    {
        Self task(nullptr);
        CHECK(task.ExtinguishFire(Ped()) == true);
        CHECK(g_fireTruck == 0);
    }

    // ExtinguishFire: inactive fire -> true, no call.
    ResetFakes();
    Put<uint8>(g_fire.b, 0x00, 0x00);
    {
        Self task(Fire());
        CHECK(task.ExtinguishFire(Ped()) == true);
        CHECK(g_fireTruck == 0);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
