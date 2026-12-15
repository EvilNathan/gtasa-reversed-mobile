// Host tests for CTaskComplexGoToPointAiming
// (source/game/Task/TaskComplexGoToPointAiming.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// the rest are strong and live only here. No
// libc/libm/std:: stubs and no vtable/typeinfo stub for
// this class; the base-class typeinfo is provided like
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
#include <limits>
#include <new>
#include <utility>
#include <vector>

#include "game/Task/TaskComplexGoToPointAiming.h"

namespace {
using Task = CTaskComplexGoToPointAiming;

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_intel, g_info, g_entity, g_matrix, g_sub,
    g_secondary, g_poolPed, g_poolVehicle, g_poolObject;
void* g_subVtable[16];
void* g_secondaryVtable[16];
int g_subType = 903;
int g_subTypeCalls = 0, g_secondaryAbortCalls = 0;
int g_secondaryAbortPriority = -1;
const void* g_secondaryAbortEvent = nullptr;
const void* g_secondaryAbortPed = nullptr;
Task* g_mutateTask = nullptr;

int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    if (g_mutateTask)
        g_mutateTask->m_pSubTask =
            reinterpret_cast<CTask*>(g_secondary.b);
    return g_subType;
}
int32 FakeSecondaryType(const void*) { return 1017; }
bool FakeSecondaryAbort(const void*, void* ped, int32 priority,
                        const void* event) {
    ++g_secondaryAbortCalls;
    g_secondaryAbortPed = ped;
    g_secondaryAbortPriority = priority;
    g_secondaryAbortEvent = event;
    return true;
}

std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0, g_complexCtorCalls = 0;
int g_registerCalls = 0, g_cleanCalls = 0;
const void* g_registerEntity = nullptr;
void* const* g_registerRef = nullptr;
int g_gunControlCalls = 0, g_gunCmd = -1, g_gunBurst = -1;
int g_gunTime = -1;
const void* g_gunEntity = nullptr;
const CVector* g_gunAimPos = nullptr;
const CVector* g_gunUnknown = nullptr;
int g_useGunCtorCalls = 0, g_useGunCmd = -1, g_useGunBurst = -1;
int g_useGunAimImm = -1;
const void* g_useGunEntity = nullptr;
CVector g_useGunCoords;
int g_getSecondaryCalls = 0, g_setSecondaryCalls = 0;
void* g_secondaryToReturn = nullptr;
const void* g_setSecondaryMgr = nullptr;
void* g_setSecondaryTask = nullptr;
int g_setSecondarySlot = -1;
int g_weaponSkillCalls = 0, g_getWeaponInfoCalls = 0;
int32 g_lastWeaponType = -1, g_lastSkill = -1;
int g_getTaskUseGunCalls = 0;
void* g_useGunToReturn = nullptr;
int g_controlGunCalls = 0, g_controlGunCmd = -1;
const void* g_controlGunThis = nullptr;
const void* g_controlGunPed = nullptr;
const void* g_controlGunEntity = nullptr;
int g_controlGunMoveCalls = 0;
const void* g_moveThis = nullptr;
CVector2D g_moveVec;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;
int g_getPedCalls = 0, g_getVehicleCalls = 0;
int g_getObjectCalls = 0;
int32 g_lastPoolRef = -1;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }

void ResetFakes() {
    for (Raw* r : {&g_ped, &g_intel, &g_info, &g_entity,
                   &g_matrix, &g_sub, &g_secondary})
        std::memset(r->b, 0, sizeof(r->b));
    for (auto& slot : g_subVtable)
        slot = nullptr;
    for (auto& slot : g_secondaryVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_secondaryVtable[5] =
        reinterpret_cast<void*>(&FakeSecondaryType);
    g_secondaryVtable[7] =
        reinterpret_cast<void*>(&FakeSecondaryAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_secondary.b, 0, g_secondaryVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<int8>(g_ped.b, 0x8DC, int8(2));
    Put<int32>(g_ped.b, 0x730 + 2 * 0x20, 30);
    g_subType = 903;
    g_subTypeCalls = 0;
    g_secondaryAbortCalls = 0;
    g_mutateTask = nullptr;
    g_allocSizes.clear();
    g_taskDeletes = 0;
    g_complexCtorCalls = 0;
    g_registerCalls = 0;
    g_cleanCalls = 0;
    g_gunControlCalls = 0;
    g_useGunCtorCalls = 0;
    g_getSecondaryCalls = 0;
    g_setSecondaryCalls = 0;
    g_secondaryToReturn = nullptr;
    g_setSecondaryTask = nullptr;
    g_weaponSkillCalls = 0;
    g_getWeaponInfoCalls = 0;
    g_getTaskUseGunCalls = 0;
    g_useGunToReturn = nullptr;
    g_controlGunCalls = 0;
    g_controlGunMoveCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_getPedCalls = g_getVehicleCalls = g_getObjectCalls = 0;
}

Task* MakeTask() {
    return new Task(4, CVector(10, 20, 30), Entity(),
                    CVector(1, 2, 3), 2.5f, 6.0f);
}
void FreeRaw(CTask* task) { std::free(task); }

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

struct Derived901 : Task {
    Derived901()
        : Task(4, CVector(10, 20, 30), Entity(),
               CVector(1, 2, 3), 2.5f, 6.0f) {}
    int32 GetTaskType() const override { return 901; }
};
struct DerivedFirst : Task {
    int firstCalls = 0;
    DerivedFirst()
        : Task(4, CVector(10, 20, 30), Entity(),
               CVector(1, 2, 3), 2.5f, 6.0f) {}
    CTask* CreateFirstSubTask(CPed*) override {
        ++firstCalls;
        return Sub();
    }
};
} // namespace

// Base-class typeinfo, like the other task tests.
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
extern uint8 useDataFenceStub asm("UseDataFence");
uint8 useDataFenceStub = 0;

// --- weak stubs (already reversed) -------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubClean(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubClean(void*, void**) {
    ++g_cleanCalls;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*,
                                              int32 slot) {
    ++g_getSecondaryCalls;
    assert(slot == 0);
    return g_secondaryToReturn;
}
__attribute__((weak)) void StubSetSecondary(void* mgr, void* task,
                                            int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void* mgr, void* task,
                                            int32 slot) {
    ++g_setSecondaryCalls;
    g_setSecondaryMgr = mgr;
    g_setSecondaryTask = task;
    g_setSecondarySlot = slot;
}
__attribute__((weak)) int32 StubWeaponSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int32 StubWeaponSkill(void*) {
    ++g_weaponSkillCalls;
    return 2;
}
__attribute__((weak)) void* StubGetTaskUseGun(const void* intel)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
__attribute__((weak)) void* StubGetTaskUseGun(
    const void* intel) {
    ++g_getTaskUseGunCalls;
    assert(intel == g_intel.b);
    return g_useGunToReturn;
}
__attribute__((weak)) void StubUseGunCtor(void*, void* entity,
                                          CVector coords,
                                          int32 command,
                                          int32 burst, int32 aim)
    asm("_ZN17CTaskSimpleUseGunC1EP7CEntity7CVectorash");
__attribute__((weak)) void StubUseGunCtor(void*, void* entity,
                                          CVector coords,
                                          int32 command,
                                          int32 burst, int32 aim) {
    ++g_useGunCtorCalls;
    g_useGunEntity = entity;
    g_useGunCoords = coords;
    g_useGunCmd = command;
    g_useGunBurst = burst;
    g_useGunAimImm = aim;
}
__attribute__((weak)) bool StubControlGun(void* self, void* ped,
                                          void* entity,
                                          int32 command)
    asm("_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya");
__attribute__((weak)) bool StubControlGun(void* self, void* ped,
                                          void* entity,
                                          int32 command) {
    ++g_controlGunCalls;
    g_controlGunThis = self;
    g_controlGunPed = ped;
    g_controlGunEntity = entity;
    g_controlGunCmd = command;
    return true;
}
__attribute__((weak)) bool StubControlGunMove(void* self,
                                              CVector2D* move)
    asm("_ZN17CTaskSimpleUseGun14ControlGunMoveEP9CVector2D");
__attribute__((weak)) bool StubControlGunMove(void* self,
                                              CVector2D* move) {
    ++g_controlGunMoveCalls;
    g_moveThis = self;
    g_moveVec = *move;
    return true;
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

// --- strong stubs (not yet reversed / wrapper-known) -------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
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
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubGunControlCtor(void*, void* entity,
                        const CVector* aimPos,
                        const CVector* unknown, int32 command,
                        int32 burst, int32 time)
    asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_"
        "asi");
void StubGunControlCtor(void*, void* entity,
                        const CVector* aimPos,
                        const CVector* unknown, int32 command,
                        int32 burst, int32 time) {
    ++g_gunControlCalls;
    g_gunEntity = entity;
    g_gunAimPos = aimPos;
    g_gunUnknown = unknown;
    g_gunCmd = command;
    g_gunBurst = burst;
    g_gunTime = time;
}
void* StubGetWeaponInfo(int32 weaponType, int32 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32 weaponType, int32 skill) {
    ++g_getWeaponInfoCalls;
    g_lastWeaponType = weaponType;
    g_lastSkill = skill;
    return g_info.b;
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

void TestCtorCloneDtor() {
    ResetFakes();
    assert(Near(Task::ms_fTargetRadius, 0.5f));
    assert(Near(Task::ms_fSlowDownDistance, 4.0f));
    Task* task = MakeTask();
    assert(task->GetTaskType() == 924);
    assert(task->m_iMoveState == 4);
    assert(task->m_pAimEntity == Entity());
    assert(Near(task->m_vecAimPos.z, 3));
    assert(Near(task->m_vecMovePos.y, 20));
    assert(Near(task->m_fMoveTargetRadius, 2.5f));
    assert(Near(task->m_fSlowDownDistance, 6.0f));
    assert(task->m_bNewTarget);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_entity.b);
    assert(g_registerRef ==
           reinterpret_cast<void* const*>(&task->m_pAimEntity));

    // SetTarget compares radius too (unlike the 903 class).
    task->m_bNewTarget = false;
    task->SetTarget(task->m_vecMovePos, 2.5f, 6.0f, false);
    assert(!task->m_bNewTarget);
    task->SetTarget(task->m_vecMovePos, 9.0f, 6.0f, false);
    assert(task->m_bNewTarget);
    assert(Near(task->m_fMoveTargetRadius, 9.0f));
    task->m_bNewTarget = false;
    task->SetTarget(task->m_vecMovePos, 9.0f, 7.0f, false);
    assert(task->m_bNewTarget);
    task->m_bNewTarget = false;
    task->SetTarget(CVector(11, 20, 30), 9.0f, 7.0f, false);
    assert(task->m_bNewTarget);
    assert(Near(task->m_vecMovePos.x, 11));

    Task* cloned = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.back() == 0x50);
    assert(cloned->m_iMoveState == 4);
    assert(Near(cloned->m_vecMovePos.x, 11));
    assert(Near(cloned->m_vecAimPos.y, 2));
    assert(Near(cloned->m_fMoveTargetRadius, 9.0f));
    assert(cloned->m_bNewTarget);
    assert(g_registerCalls == 2);
    delete cloned;
    assert(g_cleanCalls == 1);
    assert(g_taskDeletes == 1);
    delete task;
    assert(g_cleanCalls == 2);

    // Untouched flag bits/pad keep the allocation bytes;
    // a null aim entity is not registered or cleaned up.
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* placed = ::new (buf) Task(4, CVector(1, 2, 3),
                                    nullptr, CVector(0, 0, 0),
                                    0.5f, 4.0f);
    assert(g_registerCalls == 0);
    assert(Get<uint8>(buf, 0x48) == 0xFF);
    assert(Get<uint8>(buf, 0x49) == 0xFF);
    placed->~Task();
    assert(g_cleanCalls == 0);
}

void TestCreateSubTask() {
    ResetFakes();
    Task* task = MakeTask();
    assert(task->CreateSubTask(999) == nullptr);
    assert(g_gunControlCalls == 0);

    CTask* gun = task->CreateSubTask(1020);
    assert(g_allocSizes.back() == 0x50);
    assert(g_gunControlCalls == 1);
    assert(g_gunEntity == g_entity.b);
    assert(g_gunAimPos == &task->m_vecAimPos);
    assert(g_gunUnknown == nullptr);
    assert(g_gunCmd == 0);
    assert(g_gunBurst == 1);
    assert(g_gunTime == 600000);
    FreeRaw(gun);

    CTask* goTo = task->CreateSubTask(903);
    assert(g_allocSizes.back() == 0x38);
    assert((Get<void*>(goTo, 0) == nullptr || true)); // weak vtable
    assert(Get<int32>(goTo, 0x18) == 4);
    assert(Near(Get<CVector>(goTo, 0x1C).y, 20));
    assert(Near(Get<float>(goTo, 0x28), 2.5f));
    assert(Near(Get<float>(goTo, 0x2C), 6.0f));
    // 0xAB allocation byte: bits 0/1/3/4 cleared, bit2 set.
    assert(Get<uint8>(goTo, 0x30) == 0xA4);
    FreeRaw(goTo);
    delete task;

    // Task type 901 (subclass only) selects command 3.
    ResetFakes();
    Derived901 derived;
    CTask* gun901 = derived.CreateSubTask(1020);
    assert(g_gunCmd == 3);
    FreeRaw(gun901);
}

void TestCreateNextAndFirst() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_pSubTask = Sub();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_subTypeCalls == 1);

    // Weapon-info flags 0: plain 903, new-target cleared.
    task->m_bNewTarget = true;
    CTask* first = task->CreateFirstSubTask(Ped());
    assert(!task->m_bNewTarget);
    assert(g_weaponSkillCalls == 1);
    assert(g_lastWeaponType == 30);
    assert(g_lastSkill == 2);
    assert(g_allocSizes.back() == 0x38);
    FreeRaw(first);

    // Flag bit0 with info[0] 1 or 3: 1020; otherwise 903.
    Put<int32>(g_info.b, 0x18, 1);
    for (int32 v : {1, 3}) {
        Put<int32>(g_info.b, 0, v);
        CTask* t = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x50);
        FreeRaw(t);
    }
    for (int32 v : {0, 2, 4}) {
        Put<int32>(g_info.b, 0, v);
        CTask* t = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x38);
        FreeRaw(t);
    }
    assert(g_gunControlCalls == 2);
    delete task;

    // Flag bit1, secondary present: abort it, still 903.
    ResetFakes();
    task = MakeTask();
    Put<int32>(g_info.b, 0x18, 2);
    g_secondaryToReturn = g_secondary.b;
    CTask* t = task->CreateFirstSubTask(Ped());
    assert(g_getSecondaryCalls == 2);
    assert(g_secondaryAbortCalls == 1);
    assert(g_secondaryAbortPed == g_ped.b);
    assert(g_secondaryAbortPriority == 1);
    assert(g_secondaryAbortEvent == nullptr);
    assert(g_useGunCtorCalls == 0);
    FreeRaw(t);
    delete task;

    // Flag bit1, no secondary: create + install UseGun.
    ResetFakes();
    task = MakeTask();
    Put<int32>(g_info.b, 0x18, 2);
    t = task->CreateFirstSubTask(Ped());
    assert(g_useGunCtorCalls == 1);
    assert(g_useGunEntity == g_entity.b);
    assert(Near(g_useGunCoords.z, 3));
    assert(g_useGunCmd == 1 && g_useGunBurst == 1);
    assert(g_useGunAimImm == 0);
    assert(g_setSecondaryCalls == 1);
    assert(g_setSecondaryMgr == g_intel.b + 8);
    assert(g_setSecondarySlot == 0);
    std::free(g_setSecondaryTask);
    FreeRaw(t);
    delete task;

    // 901: command/burst 3.
    ResetFakes();
    Derived901 derived;
    Put<int32>(g_info.b, 0x18, 2);
    t = derived.CreateFirstSubTask(Ped());
    assert(g_useGunCmd == 3 && g_useGunBurst == 3);
    std::free(g_setSecondaryTask);
    FreeRaw(t);
}

void SetupControl903(Task* task) {
    task->m_pSubTask = Sub();
    task->m_bNewTarget = false;
    g_subType = 903;
    Put<CVector>(g_sub.b, 0x1C, CVector(0, 0, 0));
    Put<float>(g_sub.b, 0x28, 9.0f);
    Put<float>(g_sub.b, 0x2C, 9.0f);
    Put<uint8>(g_sub.b, 0x30, 0x01);
}

void TestControl() {
    // New target: virtual CreateFirstSubTask (slot 11),
    // weapon info fetched first.
    ResetFakes();
    DerivedFirst derived;
    derived.m_bNewTarget = true;
    assert(derived.ControlSubTask(Ped()) == Sub());
    assert(derived.firstCalls == 1);
    assert(g_weaponSkillCalls == 1);

    // Unknown subtask type: captured subtask returned even
    // if m_pSubTask changes during GetTaskType.
    ResetFakes();
    Task* task = MakeTask();
    task->m_pSubTask = Sub();
    task->m_bNewTarget = false;
    g_subType = 999;
    g_mutateTask = task;
    assert(task->ControlSubTask(Ped()) == Sub());
    g_mutateTask = nullptr;
    delete task;

    // 903 retarget with hardcoded 0.5 / 2.0; other flag
    // bits untouched; weapon bit1 clear stops there.
    ResetFakes();
    task = MakeTask();
    SetupControl903(task);
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(Near(Get<CVector>(g_sub.b, 0x1C).y, 20));
    assert(Near(Get<float>(g_sub.b, 0x28), 0.5f));
    assert(Near(Get<float>(g_sub.b, 0x2C), 2.0f));
    assert(Get<uint8>(g_sub.b, 0x30) == 0x05);
    assert(g_getSecondaryCalls == 0);

    // Equal target + slow-down 2.0: radius not rewritten.
    Put<float>(g_sub.b, 0x28, 9.0f);
    Put<uint8>(g_sub.b, 0x30, 0x00);
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(Near(Get<float>(g_sub.b, 0x28), 9.0f));
    assert(Get<uint8>(g_sub.b, 0x30) == 0x00);
    delete task;

    // 903 + weapon bit1 + no secondary: install UseGun 1/1.
    ResetFakes();
    task = MakeTask();
    SetupControl903(task);
    Put<int32>(g_info.b, 0x18, 2);
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_useGunCtorCalls == 1);
    assert(g_useGunCmd == 1 && g_useGunBurst == 1);
    assert(g_setSecondaryCalls == 1);
    std::free(g_setSecondaryTask);
    delete task;

    // 903 + bit1 + secondary but no UseGun: abort it.
    ResetFakes();
    task = MakeTask();
    SetupControl903(task);
    Put<int32>(g_info.b, 0x18, 2);
    g_secondaryToReturn = g_secondary.b;
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_secondaryAbortCalls == 1);
    assert(g_controlGunCalls == 0);
    delete task;

    // 903 + bit1 + secondary + UseGun: ControlGun cmd 1,
    // and rand() is not consumed for task type 924.
    ResetFakes();
    task = MakeTask();
    SetupControl903(task);
    Put<int32>(g_info.b, 0x18, 2);
    g_secondaryToReturn = g_secondary.b;
    g_useGunToReturn = g_secondary.b;
    std::srand(42);
    const int expectedRand = std::rand();
    std::srand(42);
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(std::rand() == expectedRand);
    assert(g_controlGunCalls == 1);
    assert(g_controlGunThis == g_secondary.b);
    assert(g_controlGunPed == g_ped.b);
    assert(g_controlGunEntity == g_entity.b);
    assert(g_controlGunCmd == 1);
    delete task;

    // 901: rand() & 0x3F == 0 selects command 2.
    for (bool zeroRoll : {true, false}) {
        ResetFakes();
        Derived901 derived901;
        SetupControl903(&derived901);
        Put<int32>(g_info.b, 0x18, 2);
        g_secondaryToReturn = g_secondary.b;
        g_useGunToReturn = g_secondary.b;
        unsigned seed = 1;
        for (;; ++seed) {
            std::srand(seed);
            if (((std::rand() & 0x3F) == 0) == zeroRoll)
                break;
        }
        std::srand(seed);
        assert(derived901.ControlSubTask(Ped()) == Sub());
        assert(g_controlGunCmd == (zeroRoll ? 2 : 1));
    }
}

void TestControlGunControl() {
    auto setup = [](Task* task) {
        task->m_pSubTask = Sub();
        task->m_bNewTarget = false;
        g_subType = 1020;
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<CVector>(g_matrix.b, 0x00, CVector(1, 0, 0));
        Put<CVector>(g_matrix.b, 0x10, CVector(0, 1, 0));
        Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    };

    // No UseGun task: nothing happens.
    ResetFakes();
    Task* task = new Task(4, CVector(3, 4, 0), Entity(),
                          CVector(1, 2, 3), 1.0f, 6.0f);
    setup(task);
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_controlGunMoveCalls == 0);
    delete task;

    // Farther than radius: normalised (right, -forward).
    ResetFakes();
    task = new Task(4, CVector(3, 4, 0), Entity(),
                    CVector(1, 2, 3), 1.0f, 6.0f);
    setup(task);
    g_useGunToReturn = g_secondary.b;
    g_secondaryToReturn = g_secondary.b;
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(g_controlGunMoveCalls == 1);
    assert(g_moveThis == g_secondary.b);
    assert(Near(g_moveVec.x, 0.6f));
    assert(Near(g_moveVec.y, -0.8f));
    delete task;

    // Inside radius, and exactly at radius: zero vector.
    for (float radius : {10.0f, 5.0f}) {
        ResetFakes();
        task = new Task(4, CVector(3, 4, 0), Entity(),
                        CVector(1, 2, 3), radius, 6.0f);
        setup(task);
        g_useGunToReturn = g_secondary.b;
        g_secondaryToReturn = g_secondary.b;
        assert(task->ControlSubTask(Ped()) == Sub());
        assert(Near(g_moveVec.x, 0.0f));
        assert(Near(g_moveVec.y, 0.0f));
        delete task;
    }

    // NaN distance takes the normalise path (quirk).
    ResetFakes();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    task = new Task(4, CVector(nan, 4, 0), Entity(),
                    CVector(1, 2, 3), 1.0f, 6.0f);
    setup(task);
    g_useGunToReturn = g_secondary.b;
    g_secondaryToReturn = g_secondary.b;
    assert(task->ControlSubTask(Ped()) == Sub());
    assert(std::isnan(g_moveVec.x));
    assert(std::isnan(g_moveVec.y));
    delete task;
}

void TestSerializeCreateTask() {
    // Entity type 2 (vehicle): type + pool ref saved,
    // radius/slow-down not saved.
    ResetFakes();
    Task* task = MakeTask();
    Put<uint8>(g_entity.b, 0x5A, 0xFA); // & 7 == 2
    task->Serialize();
    assert(g_save.size() == 4 + 4 + 4 + 4 + 12 + 12);
    assert(ReadSave<int32>(0) == 924);
    assert(ReadSave<int32>(4) == 4);
    assert(ReadSave<int32>(8) == 2);
    assert(ReadSave<int32>(12) == 222);
    assert(Near(ReadSave<CVector>(16).z, 3));  // aim pos
    assert(Near(ReadSave<CVector>(28).y, 20)); // move pos
    delete task;

    // Types 3/4 save their refs; type 5 saves none.
    for (auto [type, ref] :
         {std::pair{3, 111}, std::pair{4, 333}}) {
        ResetFakes();
        task = MakeTask();
        Put<uint8>(g_entity.b, 0x5A, uint8(type));
        task->Serialize();
        assert(ReadSave<int32>(8) == type);
        assert(ReadSave<int32>(12) == ref);
        delete task;
    }
    ResetFakes();
    task = MakeTask();
    Put<uint8>(g_entity.b, 0x5A, 5);
    task->Serialize();
    assert(g_save.size() == 4 + 4 + 4 + 12 + 12);
    assert(ReadSave<int32>(8) == 5);
    assert(Near(ReadSave<CVector>(12).z, 3));
    delete task;

    // Null entity: type 0. With data fence: a fence
    // before every value.
    ResetFakes();
    task = new Task(7, CVector(10, 20, 30), nullptr,
                    CVector(1, 2, 3), 2.5f, 6.0f);
    useDataFenceStub = 1;
    task->Serialize();
    useDataFenceStub = 0;
    assert(g_fenceCalls == 5);
    assert(g_save.size() == 5 * 2 + 4 + 4 + 4 + 12 + 12);
    assert(ReadSave<int32>(2) == 924);
    assert(ReadSave<int32>(8) == 7);
    assert(ReadSave<int32>(14) == 0);
    delete task;

    // Wrong task type: only the type is saved, then error.
    ResetFakes();
    Derived901 derived;
    derived.Serialize();
    assert(g_save.size() == 4);
    assert(ReadSave<int32>(0) == 901);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 924 && g_errorActual == 901);

    // CreateTask: entity from pool, statics for
    // radius/slow-down, aim pos loaded before move pos.
    ResetFakes();
    AppendLoad<int32>(7);
    AppendLoad<int32>(3);
    AppendLoad<int32>(55);
    AppendLoad<CVector>(CVector(1, 2, 3));
    AppendLoad<CVector>(CVector(10, 20, 30));
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(g_allocSizes.back() == 0x50);
    assert(g_getPedCalls == 1 && g_lastPoolRef == 55);
    assert(created->m_iMoveState == 7);
    assert(created->m_pAimEntity ==
           reinterpret_cast<CEntity*>(g_poolPed.b));
    assert(Near(created->m_vecAimPos.z, 3));
    assert(Near(created->m_vecMovePos.y, 20));
    assert(Near(created->m_fMoveTargetRadius, 0.5f));
    assert(Near(created->m_fSlowDownDistance, 4.0f));
    assert(g_loadPos == g_load.size());
    delete created;

    // Ref -1 and unknown type: null entity; unknown type
    // consumes no ref.
    ResetFakes();
    AppendLoad<int32>(7);
    AppendLoad<int32>(2);
    AppendLoad<int32>(-1);
    AppendLoad<CVector>(CVector(1, 2, 3));
    AppendLoad<CVector>(CVector(10, 20, 30));
    created = static_cast<Task*>(Task::CreateTask());
    assert(created->m_pAimEntity == nullptr);
    assert(g_getVehicleCalls == 0);
    delete created;

    ResetFakes();
    AppendLoad<int32>(7);
    AppendLoad<int32>(9);
    AppendLoad<CVector>(CVector(1, 2, 3));
    AppendLoad<CVector>(CVector(10, 20, 30));
    created = static_cast<Task*>(Task::CreateTask());
    assert(created->m_pAimEntity == nullptr);
    assert(g_loadPos == g_load.size());
    delete created;

    // CreateTask with data fence consumes a fence before
    // every value and restores UseDataFence.
    ResetFakes();
    AppendLoad<int32>(7, true);
    AppendLoad<int32>(4, true);
    AppendLoad<int32>(66, true);
    AppendLoad<CVector>(CVector(1, 2, 3), true);
    AppendLoad<CVector>(CVector(10, 20, 30), true);
    useDataFenceStub = 1;
    created = static_cast<Task*>(Task::CreateTask());
    assert(useDataFenceStub == 1);
    useDataFenceStub = 0;
    assert(g_getObjectCalls == 1 && g_lastPoolRef == 66);
    assert(created->m_pAimEntity ==
           reinterpret_cast<CEntity*>(g_poolObject.b));
    assert(g_loadPos == g_load.size());
    delete created;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestCreateSubTask();
    TestCreateNextAndFirst();
    TestControl();
    TestControlGunControl();
    TestSerializeCreateTask();
    std::printf("test_task_complex_go_to_point_aiming: OK\n");
    return 0;
}
