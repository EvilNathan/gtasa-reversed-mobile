// Host tests for CTaskSimpleHurtPedWithCar
// (source/game/Task/TaskSimpleHurtPedWithCar.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (including the
// not-yet-reversed CTask/CTaskSimple base, which has weak
// inert stubs in tests/collision_stubs.cpp). No
// libc/libm/std::/global new/delete stubs; the base class
// typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleHurtPedWithCar.h"

using Task = CTaskSimpleHurtPedWithCar;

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

Raw g_ped, g_vehicle, g_pedMatrix, g_vehicleMatrix, g_intelligence;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int32 g_hitSide = 2;
int g_hitSideCalls = 0;
const void* g_hitSidePed = nullptr;
const void* g_hitSidePhysical = nullptr;
int g_calcCtor = 0, g_calcDtor = 0, g_computeCalls = 0;
void* g_calcEntity = nullptr;
float g_calcDamage = -1;
int32 g_calcWeapon = -1, g_calcPiece = -1;
bool g_calcFlag = true;
void* g_computePed = nullptr;
void* g_computeResponse = nullptr;
bool g_computeFlag = false;
uint8 g_computeKilled = 0;
int g_eventCtor = 0, g_eventDtor = 0;
void* g_eventEntity = nullptr;
uint32 g_eventTime = 0;
int32 g_eventWeapon = -1, g_eventPiece = -1;
uint8 g_eventHitDir = 99;
bool g_eventJumped = true, g_eventWitnessed = false;
uint8 g_eventKilledPreset = 0;
bool g_affectsPed = true;
struct GroupAdd {
    void* group;
    bool persistent;
    uint8 eventBytes[0x50];
};
std::vector<GroupAdd> g_groupAdds;
int g_normaliseCalls = 0;
int g_moveForceCalls = 0;
void* g_moveForceSelf = nullptr;
CVector g_moveForce;
int32 g_vehicleRef = 77;
int g_getVehicleCalls = 0;
int32 g_getVehicleArg = -999;
int g_fenceCalls = 0;
int g_errorCalls = 0;
int32 g_errorArgs[2] = {};
std::vector<uint8> g_saved;
std::vector<uint8> g_loadStream;
std::size_t g_loadPos = 0;

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    std::memset(g_pedMatrix.b, 0, sizeof(g_pedMatrix.b));
    std::memset(g_vehicleMatrix.b, 0, sizeof(g_vehicleMatrix.b));
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_hitSide = 2;
    g_hitSideCalls = 0;
    g_hitSidePed = g_hitSidePhysical = nullptr;
    g_calcCtor = g_calcDtor = g_computeCalls = 0;
    g_calcEntity = nullptr;
    g_calcDamage = -1;
    g_calcWeapon = g_calcPiece = -1;
    g_calcFlag = true;
    g_computePed = g_computeResponse = nullptr;
    g_computeFlag = false;
    g_computeKilled = 0;
    g_eventCtor = g_eventDtor = 0;
    g_eventEntity = nullptr;
    g_eventTime = 0;
    g_eventWeapon = g_eventPiece = -1;
    g_eventHitDir = 99;
    g_eventJumped = true;
    g_eventWitnessed = false;
    g_eventKilledPreset = 0;
    g_affectsPed = true;
    g_groupAdds.clear();
    g_normaliseCalls = 0;
    g_moveForceCalls = 0;
    g_moveForceSelf = nullptr;
    g_moveForce = CVector(0, 0, 0);
    g_vehicleRef = 77;
    g_getVehicleCalls = 0;
    g_getVehicleArg = -999;
    g_fenceCalls = 0;
    g_errorCalls = 0;
    g_errorArgs[0] = g_errorArgs[1] = 0;
    g_saved.clear();
    g_loadStream.clear();
    g_loadPos = 0;
}
template <typename T>
T SavedAt(std::size_t off) {
    T value;
    std::memcpy(&value, g_saved.data() + off, sizeof(T));
    return value;
}
template <typename T>
void PushLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_loadStream.insert(g_loadStream.end(), p, p + sizeof(T));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
uint8 useDataFence asm("UseDataFence") = 0;
// Weak: CTimer is already reversed, its strong definition
// wins in the full suite; this copy serves standalone runs.
__attribute__((weak)) uint32 timeData
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 123456;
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
__attribute__((weak)) int32 StubHitSide(const void* ped,
                                        const void* physical)
    asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPed"
        "RK9CPhysical");
__attribute__((weak)) int32 StubHitSide(const void* ped,
                                        const void* physical) {
    ++g_hitSideCalls;
    g_hitSidePed = ped;
    g_hitSidePhysical = physical;
    return g_hitSide;
}
__attribute__((weak)) void StubCalcCtor(void*, const void* entity,
                                        float damage, int32 weapon,
                                        int32 piece, bool flag)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf"
        "11eWeaponType14ePedPieceTypesb");
__attribute__((weak)) void StubCalcCtor(void*, const void* entity,
                                        float damage, int32 weapon,
                                        int32 piece, bool flag) {
    ++g_calcCtor;
    g_calcEntity = const_cast<void*>(entity);
    g_calcDamage = damage;
    g_calcWeapon = weapon;
    g_calcPiece = piece;
    g_calcFlag = flag;
}
__attribute__((weak)) void StubCalcDtor(void*)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
__attribute__((weak)) void StubCalcDtor(void*) { ++g_calcDtor; }
__attribute__((weak)) void StubCompute(void*, void* ped,
                                       void* response, bool flag)
    asm("_ZN28CPedDamageResponseCalculator"
        "21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
__attribute__((weak)) void StubCompute(void*, void* ped,
                                       void* response, bool flag) {
    ++g_computeCalls;
    g_computePed = ped;
    g_computeResponse = response;
    g_computeFlag = flag;
    Put<uint8>(response, 0x08, g_computeKilled); // m_bKilled
    Put<uint8>(response, 0x0A, 1);               // calculated
}
__attribute__((weak)) void StubEventCtor(void* self, void* entity,
                                         uint32 time, int32 weapon,
                                         int32 piece, uint8 hitDir,
                                         bool jumped, bool witnessed)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType"
        "14ePedPieceTypeshbb");
__attribute__((weak)) void StubEventCtor(void* self, void* entity,
                                         uint32 time, int32 weapon,
                                         int32 piece, uint8 hitDir,
                                         bool jumped,
                                         bool witnessed) {
    ++g_eventCtor;
    g_eventEntity = entity;
    g_eventTime = time;
    g_eventWeapon = weapon;
    g_eventPiece = piece;
    g_eventHitDir = hitDir;
    g_eventJumped = jumped;
    g_eventWitnessed = witnessed;
    std::memset(self, 0xAB, 0x50); // poison: patches visible
    Put<uint8>(self, 0x48, g_eventKilledPreset);
}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN12CEventDamageD1Ev");
__attribute__((weak)) void StubEventDtor(void*) { ++g_eventDtor; }
__attribute__((weak)) bool StubAffectsPed(const void*, void*)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
__attribute__((weak)) bool StubAffectsPed(const void*, void*) {
    return g_affectsPed;
}
__attribute__((weak)) void StubGroupAdd(void* group, void* event,
                                        bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubGroupAdd(void* group, void* event,
                                        bool persistent) {
    GroupAdd add;
    add.group = group;
    add.persistent = persistent;
    std::memcpy(add.eventBytes, event, sizeof(add.eventBytes));
    g_groupAdds.push_back(add);
}
__attribute__((weak)) void StubNormalise(CVector* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* self) {
    ++g_normaliseCalls;
    // Real semantics incl. zero-length quirk (Vector.cpp).
    const float magSq =
        self->y * self->y + self->x * self->x + self->z * self->z;
    if (magSq <= 0.0f) {
        self->x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    self->x *= inv;
    self->y *= inv;
    self->z *= inv;
}
__attribute__((weak)) void StubMoveForce(void* self, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubMoveForce(void* self,
                                         CVector force) {
    ++g_moveForceCalls;
    g_moveForceSelf = self;
    g_moveForce = force;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleArg = ref;
    return g_vehicle.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_loadStream.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
} // extern "C"

// --- strong stubs (not yet reversed / base) ---------------------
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) { Put<void*>(self, 0x8, nullptr); }
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return g_vehicleRef; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorArgs[0] = expected;
    g_errorArgs[1] = actual;
}
} // extern "C"

namespace {
struct WrongTask : Task {
    WrongTask() : Task(nullptr, 1.0f) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    assert(Task::ms_fDamage == 30.0f);

    // Ctor / dtor / Clone / GetTaskType / MakeAbortable.
    ResetFakes();
    Task* task = new Task(Vehicle(), 7.5f);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
    assert(task->m_pVehicle == Vehicle());
    assert(task->m_fImpulseMagnitude == 7.5f);
    assert(!task->m_bWillKillPed && !task->WillKillPed());
    assert(Get<uint8>(task, 0x1D) == 0xAB); // tail untouched
    assert(Get<uint8>(task, 0x1F) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pVehicle));
    assert(task->GetTaskType() == 507);
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    task->m_bWillKillPed = true;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_pVehicle == Vehicle());
    assert(clone->m_fImpulseMagnitude == 7.5f);
    assert(!clone->m_bWillKillPed); // not copied (quirk)
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2);

    // Null vehicle: no register/cleanup.
    ResetFakes();
    Task* nullTask = new Task(nullptr, -1.0f);
    assert(g_registerCalls == 0);
    delete nullTask;
    assert(g_cleanupCalls == 0);

    // ProcessPed, will-kill: event added, flags/velocity/force.
    ResetFakes();
    Put<CVector>(g_ped.b, 0x08, CVector(3, 4, 0));
    Put<CVector>(g_vehicle.b, 0x08, CVector(0, 0, 0));
    Put<CVector>(g_vehicle.b, 0x68, CVector(8, -4, 99));
    Put<float>(g_vehicle.b, 0xB0, 700.0f); // ratio 0.5
    Put<uint64>(g_ped.b, 0x584,
                (uint64(1) << 0) | (uint64(1) << 4) |
                    (uint64(1) << 8) | (uint64(1) << 36) |
                    (uint64(1) << 48));
    g_hitSide = 5;
    g_computeKilled = 1;
    task = new Task(Vehicle(), 123.0f); // impulse never read
    assert(task->ProcessPed(Ped()));
    assert(g_hitSideCalls == 1 && g_hitSidePed == g_ped.b &&
           g_hitSidePhysical == g_vehicle.b);
    assert(g_calcCtor == 1 && g_calcEntity == g_vehicle.b);
    assert(g_calcDamage == 30.0f && g_calcWeapon == 49 &&
           g_calcPiece == 3 && !g_calcFlag);
    assert(g_eventCtor == 1 && g_eventEntity == g_vehicle.b);
    assert(g_eventTime == 123456 && g_eventWeapon == 49 &&
           g_eventPiece == 3 && g_eventHitDir == 5 &&
           !g_eventJumped && g_eventWitnessed); // flag bit8
    assert(g_computeCalls == 1 && g_computePed == g_ped.b &&
           g_computeFlag);
    assert(task->m_bWillKillPed && task->WillKillPed());
    assert(g_groupAdds.size() == 1);
    assert(g_groupAdds[0].group == g_intelligence.b + 0xC8);
    assert(!g_groupAdds[0].persistent);
    assert(g_groupAdds[0].eventBytes[0x48] == 1);
    assert(g_groupAdds[0].eventBytes[0x4A] == 1);
    // Bits 0 and 36 cleared, 4/8/48 kept.
    assert(Get<uint64>(g_ped.b, 0x584) ==
           ((uint64(1) << 4) | (uint64(1) << 8) |
            (uint64(1) << 48)));
    assert(VecNear(Get<CVector>(g_ped.b, 0x68), 6, -3, 0));
    assert(g_normaliseCalls == 1 && g_moveForceCalls == 1);
    assert(g_moveForceSelf == g_vehicle.b);
    // Normalised (0.6, 0.8, 0) * (0.5 * -60).
    assert(VecNear(g_moveForce, -18, -24, 0));
    assert(g_eventDtor == 1 && g_calcDtor == 1);
    delete task;

    // ProcessPed, not killed: no event-group add, mass clamp,
    // matrix positions, witnessed bit clear.
    ResetFakes();
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 10));
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<CVector>(g_vehicleMatrix.b, 0x30, CVector(0, 0, 0));
    Put<CVector>(g_vehicle.b, 0x68, CVector(0, 0, 5));
    Put<float>(g_vehicle.b, 0xB0, 2800.0f); // ratio 2 -> clamp
    g_computeKilled = 0;
    task = new Task(Vehicle(), 0.0f);
    task->m_bWillKillPed = true; // overwritten by ProcessPed
    assert(task->ProcessPed(Ped()));
    assert(!task->m_bWillKillPed);
    assert(g_groupAdds.empty());
    assert(!g_eventWitnessed);
    assert(VecNear(Get<CVector>(g_ped.b, 0x68), 0, 0, 0));
    assert(VecNear(g_moveForce, 0, 0, -60));
    delete task;

    // AffectsPed false: no compute, m_bDamageCalculated left
    // poisoned (quirk), will-kill from the ctor preset byte.
    ResetFakes();
    Put<CVector>(g_ped.b, 0x08, CVector(1, 0, 0));
    Put<float>(g_vehicle.b, 0xB0, 1400.0f); // ratio 1, not >1
    g_affectsPed = false;
    g_eventKilledPreset = 1;
    task = new Task(Vehicle(), 0.0f);
    assert(task->ProcessPed(Ped()));
    assert(g_computeCalls == 0);
    assert(task->m_bWillKillPed);
    assert(g_groupAdds.size() == 1);
    assert(g_groupAdds[0].eventBytes[0x4A] == 0xAB);
    assert(VecNear(g_moveForce, -60, 0, 0));
    delete task;

    // Serialize: type, vehicle ref, impulse; no will-kill.
    ResetFakes();
    useDataFence = 0;
    task = new Task(Vehicle(), 2.5f);
    task->m_bWillKillPed = true;
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedAt<int32>(0) == 507);
    assert(SavedAt<int32>(4) == 77);
    assert(SavedAt<float>(8) == 2.5f);
    assert(g_fenceCalls == 0 && g_errorCalls == 0);
    delete task;

    // Serialize null vehicle + data fence.
    ResetFakes();
    useDataFence = 1;
    task = new Task(nullptr, -3.0f);
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedAt<int32>(0) == 507);
    assert(SavedAt<int32>(4) == -1);
    assert(SavedAt<float>(8) == -3.0f);
    assert(g_fenceCalls == 3);
    delete task;
    useDataFence = 0;

    // Serialize wrong type: only the type is written.
    ResetFakes();
    WrongTask wrong;
    wrong.Serialize();
    assert(g_saved.size() == 4);
    assert(SavedAt<int32>(0) == 999);
    assert(g_errorCalls == 1 && g_errorArgs[0] == 507 &&
           g_errorArgs[1] == 999);

    // CreateTask: ref + impulse, will-kill starts false.
    ResetFakes();
    PushLoad<int32>(42);
    PushLoad<float>(9.25f);
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 1 && g_getVehicleArg == 42);
    assert(created->m_pVehicle == Vehicle());
    assert(created->m_fImpulseMagnitude == 9.25f);
    assert(!created->m_bWillKillPed);
    assert(g_registerCalls == 1);
    delete created;

    // CreateTask null ref + data fence load path.
    ResetFakes();
    useDataFence = 1;
    PushLoad<uint16>(0xBEEF);
    PushLoad<int32>(-1);
    PushLoad<uint16>(0xBEEF);
    PushLoad<float>(1.5f);
    created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 0);
    assert(created->m_pVehicle == nullptr);
    assert(created->m_fImpulseMagnitude == 1.5f);
    assert(g_registerCalls == 0);
    delete created;
    useDataFence = 0;

    std::printf("test_task_simple_hurt_ped_with_car: OK\n");
    return 0;
}
