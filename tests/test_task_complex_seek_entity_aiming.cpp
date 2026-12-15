// Host tests for CTaskComplexSeekEntityAiming
// (source/game/Task/TaskComplexSeekEntityAiming.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the not-yet-reversed base /
// StandStill / save-load helpers are strong and live only
// here. No libc/libm/std::/global new/delete stubs; the
// inline SeekEntity vtables are weak externs in the .cpp and
// stay null here, so those vtable pointers read as 0x10. The
// base-class typeinfo storage is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "game/Task/TaskComplexSeekEntityAiming.h"

namespace {
struct Raw {
    alignas(8) char b[0x600];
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

Raw g_ped, g_target, g_intel, g_sub, g_secondary, g_matrix;
Raw g_poolPed, g_poolVehicle, g_poolObject;
void* g_subVtable[16];
void* g_secondaryVtable[16];
int32 g_subType = 999;
int32 g_secondaryType = 1017;
void* g_secondaryPtr = nullptr;

std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
std::vector<std::pair<void*, void**>> g_registered, g_cleaned;
std::vector<std::string> g_events;
int g_standCalls = 0;
int32 g_standTime = 0;
bool g_standA = true, g_standB = true;
float g_standRadius = 0;
int g_useGunCtorCalls = 0;
void* g_useGunSelf = nullptr;
void* g_useGunTarget = nullptr;
CVector g_useGunCoords;
int32 g_useGunCommand = -1, g_useGunBurst = -1, g_useGunAim = -1;
int g_controlGunCalls = 0;
void* g_controlGunSelf = nullptr;
void* g_controlGunPed = nullptr;
void* g_controlGunTarget = nullptr;
int32 g_controlGunCommand = -1;
int g_getSecondaryCalls = 0, g_setSecondaryCalls = 0;
const void* g_getSecondaryTm = nullptr;
int32 g_getSecondarySlot = -1;
void* g_setSecondaryTm = nullptr;
void* g_setSecondaryTask = nullptr;
int32 g_setSecondarySlot = -1;
int g_subAbortCalls = 0;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;
int g_getPedCalls = 0, g_getVehicleCalls = 0;
int g_getObjectCalls = 0;
int32 g_lastPoolRef = -1;

void ClearRecords() {
    g_allocSizes.clear();
    g_registered.clear();
    g_cleaned.clear();
    g_events.clear();
    g_standCalls = 0;
    g_useGunCtorCalls = 0;
    g_controlGunCalls = 0;
    g_getSecondaryCalls = g_setSecondaryCalls = 0;
    g_subAbortCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_getPedCalls = g_getVehicleCalls = g_getObjectCalls = 0;
    g_taskDeletes = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
}
void ResetFakes() {
    ClearRecords();
    for (Raw* r : {&g_ped, &g_target, &g_intel, &g_sub,
                   &g_secondary, &g_matrix, &g_poolPed,
                   &g_poolVehicle, &g_poolObject})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    for (void*& slot : g_secondaryVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void* ped, int32 priority,
            const void* event) {
            ++g_subAbortCalls;
            g_subAbortPed = ped;
            g_subAbortPriority = priority;
            g_subAbortEvent = event;
            g_events.push_back("abort");
            return true;
        });
    g_secondaryVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_secondaryType; });
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_secondary.b, 0, g_secondaryVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    g_subType = 999;
    g_secondaryType = 1017;
    g_secondaryPtr = nullptr;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Target() {
    return reinterpret_cast<CEntity*>(g_target.b);
}
void SetPos(void* entity, float x, float y, float z) {
    Put<void*>(entity, 0x18, nullptr);
    Put<float>(entity, 0x08, x);
    Put<float>(entity, 0x0C, y);
    Put<float>(entity, 0x10, z);
}
template <typename T>
void AppendLoad(T value, bool fence = false) {
    if (fence) {
        g_load.push_back(0x34);
        g_load.push_back(0x12);
    }
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
template <typename T>
T ReadSave(std::size_t pos) {
    T value;
    std::memcpy(&value, g_save.data() + pos, sizeof(T));
    return value;
}

using Task = CTaskComplexSeekEntityAiming;
Task* MakeTask(CEntity* target = Target(), float seek = 5.0f,
               float aim = 10.0f) {
    auto* task = new Task(target, seek, aim);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void CheckSeek(CTask* seek, CEntity* target, float radius) {
    assert(g_allocSizes == std::vector<std::size_t>{0x60});
    // Weak vtables are null on host: pointers read as 0x10.
    assert(Get<void*>(seek, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<void*>(seek, 0x18) == target);
    assert(Get<int32>(seek, 0x20) == 50000);
    assert(Get<int32>(seek, 0x24) == 1000);
    assert(Get<float>(seek, 0x28) == radius);
    assert(Get<float>(seek, 0x2C) == 2.0f);
    assert(Get<float>(seek, 0x30) == 0.0f);
    assert(Get<float>(seek, 0x34) == 2.0f);
    assert(Get<uint64>(seek, 0x38) == 0);
    assert(Get<uint16>(seek, 0x40) == 0);
    assert(Get<uint64>(seek, 0x44) == 0);
    assert(Get<uint16>(seek, 0x4C) == 0);
    assert(Get<void*>(seek, 0x50) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<int32>(seek, 0x58) == 6);
    assert(Get<uint8>(seek, 0x5C) == 0xA3); // poison high nibble
    assert(g_registered.size() == 1);
    assert(g_registered[0].first == target);
    assert(g_registered[0].second ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(seek)) +
               0x18));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFenceStub asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    g_registered.emplace_back(entity, ref);
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    g_cleaned.emplace_back(entity, ref);
}
__attribute__((weak)) void StubUseGunCtor(void* self,
                                          void* target,
                                          CVector coords,
                                          int8 command,
                                          int16 burst,
                                          uint8 aimImmediate)
    asm("_ZN17CTaskSimpleUseGunC1EP7CEntity7CVectorash");
__attribute__((weak)) void StubUseGunCtor(void* self,
                                          void* target,
                                          CVector coords,
                                          int8 command,
                                          int16 burst,
                                          uint8 aimImmediate) {
    ++g_useGunCtorCalls;
    g_useGunSelf = self;
    g_useGunTarget = target;
    g_useGunCoords = coords;
    g_useGunCommand = command;
    g_useGunBurst = burst;
    g_useGunAim = aimImmediate;
    g_events.push_back("usegun-ctor");
}
__attribute__((weak)) bool StubControlGun(void* self, void* ped,
                                          void* target,
                                          int8 command)
    asm("_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya");
__attribute__((weak)) bool StubControlGun(void* self, void* ped,
                                          void* target,
                                          int8 command) {
    ++g_controlGunCalls;
    g_controlGunSelf = self;
    g_controlGunPed = ped;
    g_controlGunTarget = target;
    g_controlGunCommand = command;
    g_events.push_back("control-gun");
    return true;
}
__attribute__((weak)) void* StubGetSecondary(const void* tm,
                                             int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void* tm,
                                             int32 slot) {
    ++g_getSecondaryCalls;
    g_getSecondaryTm = tm;
    g_getSecondarySlot = slot;
    return g_secondaryPtr;
}
__attribute__((weak)) void StubSetSecondary(void* tm, void* task,
                                            int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void* tm, void* task,
                                            int32 slot) {
    ++g_setSecondaryCalls;
    g_setSecondaryTm = tm;
    g_setSecondaryTask = task;
    g_setSecondarySlot = slot;
    g_events.push_back("set-secondary");
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_lastPoolRef = ref;
    return g_poolPed.b;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_lastPoolRef = ref;
    return g_poolVehicle.b;
}
__attribute__((weak)) void* StubGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    ++g_getObjectCalls;
    g_lastPoolRef = ref;
    return g_poolObject.b;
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
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubBaseAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubBaseAbortable(void*, void*, int32, const void*) {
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
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    ++g_standCalls;
    g_standTime = time;
    g_standA = a;
    g_standB = b;
    g_standRadius = radius;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
int32 StubGettPoolPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGettPoolPedRef(void*) { return 111; }
int32 StubGettPoolVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGettPoolVehicleRef(void*) { return 222; }
int32 StubGettPoolObjRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubGettPoolObjRef(void*) { return 333; }
} // extern "C"

namespace {
struct DerivedWrongType : Task {
    DerivedWrongType() : Task(Target(), 1.0f, 2.0f) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / dtor / GetTaskType / Clone.
    ResetFakes();
    Task* task = MakeTask(Target(), 7.5f, 3.25f);
    assert(g_allocSizes == std::vector<std::size_t>{0x28});
    assert(task->m_pTargetEntity == Target());
    assert(task->m_fSeekRadius == 7.5f);
    assert(task->m_fAimRadius == 3.25f);
    assert(!task->m_pParent);
    assert(task->GetTaskType() == 933);
    assert(g_registered.size() == 1);
    assert(g_registered[0].first == Target());
    assert(g_registered[0].second ==
           reinterpret_cast<void**>(&task->m_pTargetEntity));
    ClearRecords();
    Task* clone = static_cast<Task*>(task->Clone());
    assert(g_allocSizes == std::vector<std::size_t>{0x28});
    assert(clone->m_pTargetEntity == Target());
    assert(clone->m_fSeekRadius == 7.5f);
    assert(clone->m_fAimRadius == 3.25f);
    assert(g_registered.size() == 1);
    delete clone;
    assert(g_cleaned.size() == 1 && g_baseDtorCalls == 1);
    assert(g_taskDeletes == 1);
    delete task;

    ResetFakes();
    task = MakeTask(nullptr, 1.0f, 2.0f);
    assert(g_registered.empty());
    delete task;
    assert(g_cleaned.empty());

    // CreateFirstSubTask: null target ends, else inline seek.
    ResetFakes();
    task = MakeTask(nullptr);
    ClearRecords();
    assert(!task->CreateFirstSubTask(Ped()));
    assert(g_allocSizes.empty());
    delete task;

    ResetFakes();
    task = MakeTask(Target(), 7.5f, 3.0f);
    ClearRecords();
    CTask* seek = task->CreateFirstSubTask(nullptr); // ped unused
    CheckSeek(seek, Target(), 7.5f);
    std::free(seek);
    delete task;

    // CreateNextSubTask alternates 203 -> seek, 907 -> stand
    // still 2000 ms; null target or other types end the task.
    ResetFakes();
    task = MakeTask(Target(), 7.5f, 3.0f);
    g_subType = 203;
    ClearRecords();
    seek = task->CreateNextSubTask(nullptr);
    CheckSeek(seek, Target(), 7.5f);
    std::free(seek);
    g_subType = 907;
    ClearRecords();
    CTask* stand = task->CreateNextSubTask(nullptr);
    assert(g_allocSizes == std::vector<std::size_t>{0x28});
    assert(g_standCalls == 1 && g_standTime == 2000);
    assert(!g_standA && !g_standB && g_standRadius == 8.0f);
    std::free(stand);
    g_subType = 999;
    ClearRecords();
    assert(!task->CreateNextSubTask(Ped()));
    assert(g_allocSizes.empty());
    delete task;

    ResetFakes();
    task = MakeTask(nullptr);
    for (int32 type : {203, 907}) {
        g_subType = type;
        ClearRecords();
        assert(!task->CreateNextSubTask(Ped()));
        assert(g_allocSizes.empty() && g_standCalls == 0);
    }
    delete task;

    // ControlSubTask, standing still (203): 2D distance only
    // (z differs by 200 and is ignored); at exactly seek
    // radius the subtask is aborted (priority 0), after the
    // gun task is commanded 1.
    ResetFakes();
    SetPos(g_ped.b, 0, 0, 100);
    SetPos(g_target.b, 3, 4, -100); // distSq 25
    task = MakeTask(Target(), 5.0f, 10.0f);
    g_subType = 203;
    g_secondaryPtr = g_secondary.b;
    ClearRecords();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_getSecondaryCalls == 1);
    assert(g_getSecondaryTm == g_intel.b + 8);
    assert(g_getSecondarySlot == 0);
    assert(g_controlGunCalls == 1);
    assert(g_controlGunSelf == g_secondary.b);
    assert(g_controlGunPed == Ped());
    assert(g_controlGunTarget == Target());
    assert(g_controlGunCommand == 1);
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPed == Ped() && g_subAbortPriority == 0);
    assert(!g_subAbortEvent);
    assert((g_events ==
            std::vector<std::string>{"control-gun", "abort"}));
    // Inside seek radius: no abort.
    task->m_fSeekRadius = 6.0f;
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_subAbortCalls == 0 && g_controlGunCalls == 1);
    // No secondary / non-gun secondary: no gun command.
    g_secondaryPtr = nullptr;
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 0);
    g_secondaryPtr = g_secondary.b;
    g_secondaryType = 999;
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 0);
    delete task;

    // ControlSubTask, seeking (907) inside aim radius with no
    // secondary: creates the gun task (command 1, burst 1,
    // aimImmediate 0, coords zero) as secondary 0.
    ResetFakes();
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_target.b, 3, 4, 0); // distSq 25 < 36
    task = MakeTask(Target(), 5.0f, 6.0f);
    g_subType = 907;
    ClearRecords();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_allocSizes == std::vector<std::size_t>{0x58});
    assert(g_useGunCtorCalls == 1);
    assert(g_useGunTarget == Target());
    assert(g_useGunCoords.x == 0 && g_useGunCoords.y == 0 &&
           g_useGunCoords.z == 0);
    assert(g_useGunCommand == 1 && g_useGunBurst == 1);
    assert(g_useGunAim == 0);
    assert(g_setSecondaryCalls == 1);
    assert(g_setSecondaryTm == g_intel.b + 8);
    assert(g_setSecondaryTask == g_useGunSelf);
    assert(g_setSecondarySlot == 0);
    assert((g_events == std::vector<std::string>{
                            "usegun-ctor", "set-secondary"}));
    std::free(g_useGunSelf);
    // Inside with a gun secondary: command 1, no creation.
    g_secondaryPtr = g_secondary.b;
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 1 && g_controlGunCommand == 1);
    assert(g_useGunCtorCalls == 0 && g_allocSizes.empty());
    // Inside with a non-gun secondary: nothing happens.
    g_secondaryType = 999;
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 0 && g_useGunCtorCalls == 0);
    // At exactly aim radius: command 6, never creates.
    g_secondaryType = 1017;
    task->m_fAimRadius = 5.0f; // 25 >= 25
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_controlGunCalls == 1 && g_controlGunCommand == 6);
    g_secondaryPtr = nullptr;
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_useGunCtorCalls == 0 && g_allocSizes.empty());
    // Other subtask types: secondary fetched, nothing else.
    g_subType = 999;
    task->m_fAimRadius = 6.0f;
    ClearRecords();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_getSecondaryCalls == 1);
    assert(g_useGunCtorCalls == 0 && g_controlGunCalls == 0);
    assert(g_subAbortCalls == 0);
    delete task;

    // Matrix positions (matrix+0x30) for both ped and target.
    ResetFakes();
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<float>(g_matrix.b, 0x30, 3.0f);
    Put<float>(g_matrix.b, 0x34, 4.0f);
    Put<void*>(g_target.b, 0x18, g_matrix.b);
    SetPos(g_ped.b, 0, 0, 0);
    task = MakeTask(Target(), 5.0f, 10.0f);
    g_subType = 203;
    ClearRecords();
    task->ControlSubTask(Ped()); // distSq 25 >= 25: abort
    assert(g_subAbortCalls == 1);
    delete task;

    // NaN distance (quirk of the original compares): 203 does
    // not abort, 907 takes the inside-aim branch and creates
    // the gun task.
    ResetFakes();
    SetPos(g_ped.b, NAN, 0, 0);
    SetPos(g_target.b, 0, 0, 0);
    task = MakeTask(Target(), 5.0f, 10.0f);
    g_subType = 203;
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_subAbortCalls == 0);
    g_subType = 907;
    ClearRecords();
    task->ControlSubTask(Ped());
    assert(g_useGunCtorCalls == 1);
    std::free(g_useGunSelf);
    delete task;

    // Serialize: type, entity type + pool ref, seek, aim.
    for (auto [typeByte, ref] :
         {std::pair<int, int32>{2, 222}, {3, 111}, {4, 333}}) {
        ResetFakes();
        Put<uint8>(g_target.b, 0x5A, uint8(0xF8 | typeByte));
        task = MakeTask(Target(), 7.5f, 3.25f);
        ClearRecords();
        useDataFenceStub = 0;
        task->Serialize();
        assert(g_save.size() == 20);
        assert(ReadSave<int32>(0) == 933);
        assert(ReadSave<int32>(4) == typeByte);
        assert(ReadSave<int32>(8) == ref);
        assert(ReadSave<float>(12) == 7.5f);
        assert(ReadSave<float>(16) == 3.25f);
        assert(g_fenceCalls == 0 && g_serializeErrors == 0);
        delete task;
    }
    // Null target saves type 0 and no reference; unknown type
    // saves the type but no reference (quirk). Fence on: a
    // fence precedes every value.
    ResetFakes();
    task = MakeTask(nullptr, 7.5f, 3.25f);
    ClearRecords();
    useDataFenceStub = 1;
    task->Serialize();
    useDataFenceStub = 0;
    assert(g_fenceCalls == 4);
    assert(g_save.size() == 4 * 6);
    assert(ReadSave<int32>(2) == 933);
    assert(ReadSave<int32>(8) == 0);
    assert(ReadSave<float>(14) == 7.5f);
    assert(ReadSave<float>(20) == 3.25f);
    delete task;

    ResetFakes();
    Put<uint8>(g_target.b, 0x5A, uint8(5));
    task = MakeTask(Target(), 7.5f, 3.25f);
    ClearRecords();
    task->Serialize();
    assert(g_save.size() == 16);
    assert(ReadSave<int32>(4) == 5);
    assert(ReadSave<float>(8) == 7.5f);
    assert(ReadSave<float>(12) == 3.25f);
    delete task;

    // Serialize with a wrong GetTaskType: saves it, reports
    // the error, saves nothing else.
    ResetFakes();
    auto* derived = new DerivedWrongType();
    ClearRecords();
    derived->Serialize();
    assert(g_save.size() == 4 && ReadSave<int32>(0) == 999);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 933 && g_errorActual == 999);
    delete derived;

    // CreateTask: entity type + ref, then seek, then aim.
    for (auto [type, pool] :
         {std::pair<int32, void*>{2, g_poolVehicle.b},
          {3, g_poolPed.b}, {4, g_poolObject.b}}) {
        ResetFakes();
        AppendLoad<int32>(type);
        AppendLoad<int32>(42);
        AppendLoad<float>(7.5f);
        AppendLoad<float>(3.25f);
        task = static_cast<Task*>(Task::CreateTask());
        assert(g_loadPos == g_load.size());
        assert(g_lastPoolRef == 42);
        assert(task->m_pTargetEntity ==
               reinterpret_cast<CEntity*>(pool));
        assert(task->m_fSeekRadius == 7.5f);
        assert(task->m_fAimRadius == 3.25f);
        assert(g_registered.size() == 1);
        assert(g_registered[0].first == pool);
        delete task;
    }
    // Ref -1 restores a null target without a pool lookup;
    // unknown type consumes no reference value at all.
    ResetFakes();
    AppendLoad<int32>(3);
    AppendLoad<int32>(-1);
    AppendLoad<float>(7.5f);
    AppendLoad<float>(3.25f);
    task = static_cast<Task*>(Task::CreateTask());
    assert(!task->m_pTargetEntity);
    assert(g_getPedCalls == 0 && g_registered.empty());
    assert(g_loadPos == g_load.size());
    delete task;

    ResetFakes();
    AppendLoad<int32>(5);
    AppendLoad<float>(7.5f);
    AppendLoad<float>(3.25f);
    task = static_cast<Task*>(Task::CreateTask());
    assert(!task->m_pTargetEntity);
    assert(task->m_fSeekRadius == 7.5f);
    assert(g_loadPos == g_load.size());
    delete task;

    // CreateTask with fences: each value is preceded by a
    // 2-byte fence and UseDataFence is restored.
    ResetFakes();
    AppendLoad<int32>(2, true);
    AppendLoad<int32>(42, true);
    AppendLoad<float>(7.5f, true);
    AppendLoad<float>(3.25f, true);
    useDataFenceStub = 1;
    task = static_cast<Task*>(Task::CreateTask());
    assert(useDataFenceStub == 1);
    useDataFenceStub = 0;
    assert(g_loadPos == g_load.size());
    assert(task->m_pTargetEntity ==
           reinterpret_cast<CEntity*>(g_poolVehicle.b));
    delete task;

    std::printf("test_task_complex_seek_entity_aiming: OK\n");
    return 0;
}
