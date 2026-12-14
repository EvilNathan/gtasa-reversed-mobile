// Host tests for CTaskComplexHitPedWithCar
// (source/game/Task/TaskComplexHitPedWithCar.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here. No
// libc/libm/std::/global new/delete stubs; subtask vtables are
// weak externs in the .cpp and stay null here, so those vtable
// pointers read as 0x10. The base-class typeinfo is provided
// like the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include "game/Task/TaskComplexHitPedWithCar.h"

namespace {
struct Raw {
    alignas(8) char b[0x400];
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
bool VecEq(const CVector& v, float x, float y, float z) {
    return v.x == x && v.y == y && v.z == z;
}

Raw g_ped, g_vehicle, g_matrix, g_sub;
void* g_subVtable[16];
int32 g_subType = 507;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_isPlayer = false;
int g_isPlayerCalls = 0;
int32 g_pedHitSide = 2, g_entityHitSide = 3;
const void* g_pedSideArgs[2] = {};
const void* g_entitySideArgs[2] = {};
int g_fallCalls = 0;
int32 g_fallArgs[3] = {};
int g_runAnimCalls = 0;
int32 g_runAnimInts[3] = {};
float g_runAnimSpeed = 0;
const char* g_runAnimName = nullptr;
bool g_runAnimFlag = true;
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
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_isPlayer = false;
    g_isPlayerCalls = 0;
    g_pedHitSide = 2;
    g_entityHitSide = 3;
    g_pedSideArgs[0] = g_pedSideArgs[1] = nullptr;
    g_entitySideArgs[0] = g_entitySideArgs[1] = nullptr;
    g_fallCalls = 0;
    g_runAnimCalls = 0;
    g_vehicleRef = 77;
    g_getVehicleCalls = 0;
    g_getVehicleArg = -999;
    g_fenceCalls = 0;
    g_errorCalls = 0;
    g_saved.clear();
    g_loadStream.clear();
    g_loadPos = 0;
    for (Raw* r : {&g_ped, &g_vehicle, &g_matrix, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x00, CVector(1, 2, 3));
    Put<CVector>(g_matrix.b, 0x10, CVector(4, 5, 6));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subType = 507;
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
using Task = CTaskComplexHitPedWithCar;
void FreeSub(CTask* task) { std::free(task); }
template <typename T>
void PushLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_loadStream.insert(g_loadStream.end(), p, p + sizeof(T));
}
template <typename T>
T SavedAt(std::size_t off) {
    T value;
    std::memcpy(&value, g_saved.data() + off, sizeof(T));
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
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
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) int32 StubPedHitSide(const void* ped,
                                           const void* physical)
    asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPed"
        "RK9CPhysical");
__attribute__((weak)) int32 StubPedHitSide(const void* ped,
                                           const void* physical) {
    g_pedSideArgs[0] = ped;
    g_pedSideArgs[1] = physical;
    return g_pedHitSide;
}
__attribute__((weak)) int32 StubEntityHitSide(const void* ped,
                                              void* entity)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPed"
        "R7CEntity");
__attribute__((weak)) int32 StubEntityHitSide(const void* ped,
                                              void* entity) {
    g_entitySideArgs[0] = ped;
    g_entitySideArgs[1] = entity;
    return g_entityHitSide;
}
__attribute__((weak)) void StubFallCtor(void*, int32 anim,
                                        int32 group,
                                        int32 downTime)
    asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId"
        "12AssocGroupIdi");
__attribute__((weak)) void StubFallCtor(void*, int32 anim,
                                        int32 group,
                                        int32 downTime) {
    ++g_fallCalls;
    g_fallArgs[0] = anim;
    g_fallArgs[1] = group;
    g_fallArgs[2] = downTime;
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
    return true;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubRunAnimCtor(void*, int32 group, int32 anim, float speed,
                     int32 type, const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnimCtor(void*, int32 group, int32 anim, float speed,
                     int32 type, const char* name, bool flag) {
    ++g_runAnimCalls;
    g_runAnimInts[0] = group;
    g_runAnimInts[1] = anim;
    g_runAnimInts[2] = type;
    g_runAnimSpeed = speed;
    g_runAnimName = name;
    g_runAnimFlag = flag;
}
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
    // Statics (TERAMATI rodata 0x7605C8..0x7605DC).
    assert(Task::ms_iDownTime == 1000.0f);
    assert(Task::ms_fMinDamageImpulse == 6.0f);
    assert(Task::ms_fMinDieImpulse == 12.0f);
    assert(Task::ms_fMinPlayerDamageImpulse == 10.0f);
    assert(Task::ms_fMinPlayerDieImpulse == 20.0f);
    assert(Task::ms_fMinVertDamageImpulse == 3.0f);

    // Ctor / dtor / Clone / GetTaskType / GetVehicle.
    ResetFakes();
    Task* task = new Task(Vehicle(), 7.5f);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
    assert(task->m_pVehicle == Vehicle());
    assert(task->GetVehicle() == Vehicle());
    assert(task->m_fImpulseMagnitude == 7.5f);
    assert(task->m_iDownTime == 1000);
    // Untouched by the ctor: allocation poison survives.
    assert(task->m_iPedHitSide ==
           static_cast<int32>(0xABABABAB));
    assert(Get<uint8>(task, 0x2C) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pVehicle));
    assert(task->GetTaskType() == 505);
    task->m_iPedHitSide = 1;
    task->m_iDownTime = 5;
    task->m_vMoveDir = CVector(9, 9, 9);
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_pVehicle == Vehicle());
    assert(clone->m_fImpulseMagnitude == 7.5f);
    assert(clone->m_iDownTime == 1000); // reset, not copied
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2);

    ResetFakes();
    Task* noVehicle = new Task(nullptr, 1.0f);
    assert(g_registerCalls == 0);
    delete noVehicle;
    assert(g_cleanupCalls == 0);

    // HitKillsPed / HitHurtsPed boundaries.
    ResetFakes();
    Task hit(Vehicle(), 12.0f);
    hit.m_iPedHitSide = 0;
    hit.m_vMoveDir = CVector(0, 0, 0);
    assert(!hit.HitKillsPed(Ped())); // strict >
    hit.m_fImpulseMagnitude = 12.5f;
    assert(hit.HitKillsPed(Ped()));
    g_isPlayer = true;
    assert(!hit.HitKillsPed(Ped())); // player limit 20
    hit.m_fImpulseMagnitude = 20.5f;
    assert(hit.HitKillsPed(Ped()));
    g_isPlayer = false;
    hit.m_fImpulseMagnitude = 6.0f;
    Put<float>(g_ped.b, 0x138, 0.0f);
    assert(!hit.HitHurtsPed(Ped()));
    hit.m_fImpulseMagnitude = 6.5f;
    assert(hit.HitHurtsPed(Ped()));
    g_isPlayer = true;
    assert(!hit.HitHurtsPed(Ped())); // player limit 10
    g_isPlayer = false;
    hit.m_fImpulseMagnitude = 3.0f;
    Put<float>(g_ped.b, 0x138, -1.0f);
    assert(!hit.HitHurtsPed(Ped())); // vert impulse strict >
    hit.m_fImpulseMagnitude = 3.5f;
    assert(hit.HitHurtsPed(Ped())); // vert branch
    Put<float>(g_ped.b, 0x138, -0.8f);
    assert(!hit.HitHurtsPed(Ped())); // vert speed strict <
    Put<float>(g_ped.b, 0x138,
               std::numeric_limits<float>::quiet_NaN());
    assert(!hit.HitHurtsPed(Ped()));
    hit.m_fImpulseMagnitude =
        std::numeric_limits<float>::quiet_NaN();
    assert(!hit.HitKillsPed(Ped()));
    assert(!hit.HitHurtsPed(Ped()));

    // ComputeEvasiveStepMoveDir sides.
    ResetFakes();
    const int32 sides[4] = {0, 1, 2, 3};
    const CVector want[4] = {CVector(4, 5, 6), CVector(-1, -2, -3),
                             CVector(-4, -5, -6), CVector(1, 2, 3)};
    for (int i = 0; i < 4; ++i) {
        g_entityHitSide = sides[i];
        CVector dir =
            Task::ComputeEvasiveStepMoveDir(*Ped(), Vehicle());
        assert(VecEq(dir, want[i].x, want[i].y, want[i].z));
        assert(g_entitySideArgs[0] == g_ped.b);
        assert(g_entitySideArgs[1] == g_vehicle.b);
    }
    g_entityHitSide = 4; // garbage in original; zero deviation
    assert(VecEq(Task::ComputeEvasiveStepMoveDir(*Ped(), Vehicle()),
                 0, 0, 0));
    g_entityHitSide = -1;
    assert(VecEq(Task::ComputeEvasiveStepMoveDir(*Ped(), Vehicle()),
                 0, 0, 0));

    // CreateSubTask: every type plus unknown.
    ResetFakes();
    Task sub(Vehicle(), 8.0f);
    sub.m_iPedHitSide = 2;
    sub.m_vMoveDir = CVector(4, 5, 6);
    CTask* t = sub.CreateSubTask(200);
    assert(g_allocSizes.back() == 0x10);
    assert(Get<void*>(t, 0) ==
           reinterpret_cast<void*>(static_cast<std::size_t>(0x10)));
    FreeSub(t);
    t = sub.CreateSubTask(414);
    assert(g_allocSizes.back() == 0x30);
    assert(g_runAnimCalls == 1);
    assert(g_runAnimInts[0] == 0 && g_runAnimInts[1] == 40 &&
           g_runAnimInts[2] == 414);
    assert(g_runAnimSpeed == 4.0f);
    assert(std::strcmp(g_runAnimName, "HitFromBehind") == 0);
    assert(!g_runAnimFlag);
    FreeSub(t);
    t = sub.CreateSubTask(502);
    assert(g_allocSizes.back() == 0x30);
    assert(VecEq(Get<CVector>(t, 0x18), 4, 5, 6));
    assert(Get<void*>(t, 0x28) == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(static_cast<char*>(
                                        static_cast<void*>(t)) +
                                    0x28));
    FreeSub(t);
    const int beforeRegister = g_registerCalls;
    t = sub.CreateSubTask(506);
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(t, 0x10) == g_vehicle.b);
    assert(Get<float>(t, 0x18) == 8.0f);
    assert(Get<uint8>(t, 0x1C) == 0xAB); // byte untouched (kill)
    assert(g_registerCalls == beforeRegister + 1);
    FreeSub(t);
    t = sub.CreateSubTask(507);
    assert(Get<void*>(t, 0x10) == g_vehicle.b);
    assert(Get<float>(t, 0x18) == 8.0f);
    assert(Get<uint8>(t, 0x1C) == 0); // byte cleared (hurt)
    FreeSub(t);
    // Fall anim table {25,24,27}[side-1], 26 out of range.
    const int32 fallSides[6] = {1, 2, 3, 0, 4, -5};
    const int32 fallAnims[6] = {25, 24, 27, 26, 26, 26};
    for (int i = 0; i < 6; ++i) {
        sub.m_iPedHitSide = fallSides[i];
        sub.m_iDownTime = 4321;
        t = sub.CreateSubTask(208);
        assert(g_allocSizes.back() == 0x28);
        assert(g_fallArgs[0] == fallAnims[i]);
        assert(g_fallArgs[1] == 0 && g_fallArgs[2] == 4321);
        FreeSub(t);
    }
    const std::size_t allocsBefore = g_allocSizes.size();
    assert(sub.CreateSubTask(999) == nullptr);
    assert(sub.CreateSubTask(505) == nullptr);
    assert(g_allocSizes.size() == allocsBefore);

    // CreateSubTask with no vehicle: no registration.
    ResetFakes();
    Task subNoVehicle(nullptr, 8.0f);
    subNoVehicle.m_vMoveDir = CVector(1, 0, 0);
    t = subNoVehicle.CreateSubTask(502);
    assert(Get<void*>(t, 0x28) == nullptr);
    FreeSub(t);
    t = subNoVehicle.CreateSubTask(507);
    assert(Get<void*>(t, 0x10) == nullptr);
    FreeSub(t);
    assert(g_registerCalls == 0);

    // CreateFirstSubTask branches.
    ResetFakes();
    g_pedHitSide = 1;
    Task first(Vehicle(), 13.0f); // kill
    t = first.CreateFirstSubTask(Ped());
    assert(first.m_iPedHitSide == 1);
    assert(g_pedSideArgs[0] == g_ped.b);
    assert(g_pedSideArgs[1] == g_vehicle.b);
    assert(g_allocSizes.back() == 0x20); // 506
    assert(Get<uint8>(t, 0x1C) == 0xAB);
    FreeSub(t);
    first.m_fImpulseMagnitude = 7.0f; // hurt
    t = first.CreateFirstSubTask(Ped());
    assert(Get<uint8>(t, 0x1C) == 0); // 507
    FreeSub(t);
    first.m_fImpulseMagnitude = 4.0f; // vert hurt
    Put<float>(g_ped.b, 0x138, -1.0f);
    t = first.CreateFirstSubTask(Ped());
    assert(Get<uint8>(t, 0x1C) == 0);
    FreeSub(t);
    Put<float>(g_ped.b, 0x138, 0.0f); // evasive
    g_entityHitSide = 1;
    t = first.CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x30); // 502
    assert(VecEq(first.m_vMoveDir, -1, -2, -3));
    assert(VecEq(Get<CVector>(t, 0x18), -1, -2, -3));
    FreeSub(t);
    g_isPlayer = true; // 13 hurts a player, does not kill
    first.m_fImpulseMagnitude = 13.0f;
    t = first.CreateFirstSubTask(Ped());
    assert(Get<uint8>(t, 0x1C) == 0); // 507
    FreeSub(t);

    // ControlSubTask / CreateNextSubTask.
    ResetFakes();
    Task next(Vehicle(), 8.0f);
    next.m_iPedHitSide = 3;
    next.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    assert(next.ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    Put<uint8>(g_sub.b, 0x1C, 0);
    t = next.CreateNextSubTask(Ped()); // 507 done -> fall
    assert(t != nullptr);
    assert(g_fallArgs[0] == 27);
    FreeSub(t);
    Put<uint8>(g_sub.b, 0x1C, 1); // still hurt-flagged
    assert(next.CreateNextSubTask(Ped()) == nullptr);
    Put<uint8>(g_sub.b, 0x1C, 0);
    g_subType = 506;
    assert(next.CreateNextSubTask(Ped()) == nullptr);

    // Serialize / CreateTask round trip shapes.
    ResetFakes();
    useDataFence = 0;
    Task ser(Vehicle(), 9.25f);
    ser.Serialize();
    assert(g_saved.size() == 12);
    assert(SavedAt<int32>(0) == 505);
    assert(SavedAt<int32>(4) == 77);
    assert(SavedAt<float>(8) == 9.25f);
    assert(g_fenceCalls == 0);
    Task serNull(nullptr, 2.0f);
    g_saved.clear();
    serNull.Serialize();
    assert(SavedAt<int32>(4) == -1);
    useDataFence = 1;
    g_saved.clear();
    ser.Serialize();
    assert(g_fenceCalls == 3); // one fence per SaveValue
    useDataFence = 0;

    WrongTask wrong;
    g_saved.clear();
    wrong.Serialize();
    assert(g_saved.size() == 4);
    assert(SavedAt<int32>(0) == 999);
    assert(g_errorCalls == 1);
    assert(g_errorArgs[0] == 505 && g_errorArgs[1] == 999);

    ResetFakes();
    PushLoad<int32>(55);
    PushLoad<float>(3.5f);
    Task* made = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 1 && g_getVehicleArg == 55);
    assert(made->m_pVehicle == Vehicle());
    assert(made->m_fImpulseMagnitude == 3.5f);
    assert(made->m_iDownTime == 1000);
    assert(g_registerCalls == 1);
    delete made;

    ResetFakes();
    PushLoad<int32>(-1);
    PushLoad<float>(1.5f);
    made = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 0);
    assert(made->m_pVehicle == nullptr);
    assert(g_registerCalls == 0);
    delete made;

    // CreateTask with data fences interleaved (2 bytes each).
    ResetFakes();
    useDataFence = 1;
    PushLoad<uint16>(0x1234);
    PushLoad<int32>(-1);
    PushLoad<uint16>(0x5678);
    PushLoad<float>(6.5f);
    made = static_cast<Task*>(Task::CreateTask());
    assert(made->m_fImpulseMagnitude == 6.5f);
    assert(useDataFence == 1); // restored by LoadValue
    useDataFence = 0;
    delete made;

    std::printf("test_task_complex_hit_ped_with_car: OK\n");
    return 0;
}
