// Host tests for CTaskComplexExtinguishFires
// (source/game/Task/TaskComplexExtinguishFires.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), the rest are strong and live only here. No
// libc/libm/std::/global new/delete or this class's
// vtable/typeinfo stubs. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include "game/Task/TaskComplexExtinguishFires.h"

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
    alignas(8) char b[0x1000];
    RawPed() { std::memset(b, 0, sizeof(b)); }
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
void PutVec(void* p, int offset, float x, float y, float z) {
    Put<float>(p, offset, x);
    Put<float>(p, offset + 4, y);
    Put<float>(p, offset + 8, z);
}

RawPed g_ped;
Raw g_matrix, g_sub, g_fire, g_fire2;
void* g_subVtable[16];
int32 g_subTypeSeq[4] = {903, 903, 903, 903};
int g_subTypeCalls = 0;
bool g_abortable = false;
int g_abortableCalls = 0;
void* g_abortablePed = nullptr;
int32 g_abortablePriority = 0;
const void* g_abortableEvent = nullptr;

int g_taskNew = 0, g_taskDelete = 0, g_complexCtor = 0,
    g_complexDtor = 0;
std::size_t g_lastNewSize = 0;
const void* g_watchTask = nullptr;
void* g_watchFireAtNew = nullptr;
int g_gun = 0, g_goTo = 0, g_findFire = 0, g_standStill = 0,
    g_extinguish = 0;
void* g_gunThis = nullptr;
void* g_gunTarget = nullptr;
const CVector* g_gunTargetPos = nullptr;
const CVector* g_gunMoveTarget = nullptr;
int32 g_gunFiring = 0, g_gunBurst = 0, g_gunDuration = 0;
void* g_goToThis = nullptr;
int32 g_goToMove = 0;
const CVector* g_goToTarget = nullptr;
float g_goToRadius = 0.0f, g_goToSlow = 0.0f;
bool g_goToOverShoot = true, g_goToStopExactly = true;
void* g_standThis = nullptr;
int32 g_standTime = 0;
bool g_standFlagA = true, g_standFlagB = true;
float g_standFloat = 0.0f;
void* g_extinguishThis = nullptr;
void* g_findThis = nullptr;
CVector g_findPos;
bool g_findIgnoreExt = true, g_findIgnoreScript = true;
void* g_findResult = nullptr;
void* g_findSeq[4] = {nullptr, nullptr, nullptr, nullptr};
int g_findSeqCount = 0;
bool g_findSetsMatrix = false;
int g_fence = 0, g_serializeError = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saveBytes;

int32 FakeSubType(const void*) {
    const int idx = g_subTypeCalls < 3 ? g_subTypeCalls : 3;
    ++g_subTypeCalls;
    return g_subTypeSeq[idx];
}
bool FakeMakeAbortable(void*, void* ped, int32 priority,
                       const void* event) {
    ++g_abortableCalls;
    g_abortablePed = ped;
    g_abortablePriority = priority;
    g_abortableEvent = event;
    return g_abortable;
}
void SetSubType(int32 type) {
    for (int32& t : g_subTypeSeq)
        t = type;
}
void SetWeapon(int8 slot, int32 type) {
    Put<int8>(g_ped.b, 0x8DC, slot);
    Put<int32>(g_ped.b, 0x730 + slot * 0x20, type);
}

void ResetFakes() {
    SetSubType(903);
    g_subTypeCalls = 0;
    g_abortable = false;
    g_abortableCalls = 0;
    g_abortablePed = nullptr;
    g_abortablePriority = 0;
    g_abortableEvent = nullptr;
    g_taskNew = g_taskDelete = g_complexCtor = g_complexDtor = 0;
    g_lastNewSize = 0;
    g_watchTask = nullptr;
    g_watchFireAtNew = nullptr;
    g_gun = g_goTo = g_findFire = g_standStill = g_extinguish = 0;
    g_gunThis = g_gunTarget = nullptr;
    g_gunTargetPos = g_gunMoveTarget = nullptr;
    g_goToThis = nullptr;
    g_goToTarget = nullptr;
    g_goToOverShoot = g_goToStopExactly = true;
    g_standThis = nullptr;
    g_standFlagA = g_standFlagB = true;
    g_extinguishThis = nullptr;
    g_findThis = nullptr;
    g_findIgnoreExt = g_findIgnoreScript = true;
    g_findResult = nullptr;
    g_findSeqCount = 0;
    g_findSetsMatrix = false;
    g_fence = g_serializeError = 0;
    g_saveBytes.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    for (Raw* r : {&g_matrix, &g_sub, &g_fire, &g_fire2})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] =
        reinterpret_cast<void*>(&FakeMakeAbortable);
    Put<void*>(g_sub.b, 0, g_subVtable);
    // Ped at origin (no matrix); fire at (3,4,0), fire2 at
    // (6,8,0): distSq 25 / 100, inside range 20.
    PutVec(g_fire.b, 0x4, 3.0f, 4.0f, 0.0f);
    PutVec(g_fire2.b, 0x4, 6.0f, 8.0f, 0.0f);
    g_findResult = g_fire.b;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
CFire* Fire() { return reinterpret_cast<CFire*>(g_fire.b); }
CFire* Fire2() { return reinterpret_cast<CFire*>(g_fire2.b); }
} // namespace

// --- globals (not reversed yet: strong) -------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char fireManager[16] asm("gFireManager");
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
float nearbyRange
    asm("_ZN18CNearbyFireScanner19ms_fNearbyFireRangeE") = 20.0f;
} // extern "C"

// --- weak stubs (already reversed elsewhere) --------------------
extern "C" {
__attribute__((weak)) float goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE") = 3.5f;
__attribute__((weak)) void StubGunControl(
    void* self, void* target, const CVector* targetPos,
    const CVector* moveTarget, int8 firingTask, int16 burstLength,
    int32 duration)
    asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi");
__attribute__((weak)) void StubGunControl(
    void* self, void* target, const CVector* targetPos,
    const CVector* moveTarget, int8 firingTask, int16 burstLength,
    int32 duration) {
    ++g_gun;
    g_gunThis = self;
    g_gunTarget = target;
    g_gunTargetPos = targetPos;
    g_gunMoveTarget = moveTarget;
    g_gunFiring = firingTask;
    g_gunBurst = burstLength;
    g_gunDuration = duration;
}
__attribute__((weak)) void StubGoTo(void* self, int32 moveState,
                                    const CVector& target,
                                    float targetRadius,
                                    float slowDownDistance,
                                    bool mustOverShootTarget,
                                    bool stopExactly)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
__attribute__((weak)) void StubGoTo(void* self, int32 moveState,
                                    const CVector& target,
                                    float targetRadius,
                                    float slowDownDistance,
                                    bool mustOverShootTarget,
                                    bool stopExactly) {
    ++g_goTo;
    g_goToThis = self;
    g_goToMove = moveState;
    g_goToTarget = &target;
    g_goToRadius = targetRadius;
    g_goToSlow = slowDownDistance;
    g_goToOverShoot = mustOverShootTarget;
    g_goToStopExactly = stopExactly;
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
    if (g_findSetsMatrix)
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
    if (g_findSeqCount > 0) {
        const int idx = g_findFire - 1 < g_findSeqCount
            ? g_findFire - 1
            : g_findSeqCount - 1;
        return g_findSeq[idx];
    }
    return g_findResult;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saveBytes.insert(g_saveBytes.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNew;
    g_lastNewSize = size;
    if (g_watchTask)
        g_watchFireAtNew = Get<void*>(g_watchTask, 0x18);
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
void StubStandStill(void* self, int32 time, bool flagA, bool flagB,
                    float floatArg)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void* self, int32 time, bool flagA, bool flagB,
                    float floatArg) {
    ++g_standStill;
    g_standThis = self;
    g_standTime = time;
    g_standFlagA = flagA;
    g_standFlagB = flagB;
    g_standFloat = floatArg;
}
void StubExtinguish(void* fire) asm("_ZN5CFire10ExtinguishEv");
void StubExtinguish(void* fire) {
    ++g_extinguish;
    g_extinguishThis = fire;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fence; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeError;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Proves CreateNext/Control tail-call CreateFirstSubTask
// virtually.
struct OverrideFirst : CTaskComplexExtinguishFires {
    int calls = 0;
    CTask* sentinel = nullptr;
    CTask* CreateFirstSubTask(CPed*) override {
        ++calls;
        return sentinel;
    }
};
// Serialize error path needs a GetTaskType that disagrees.
struct LyingTask : CTaskComplexExtinguishFires {
    mutable int calls = 0;
    int32 GetTaskType() const override {
        ++calls;
        return 999;
    }
};
} // namespace

int main() {
    CHECK(sizeof(CTaskComplexExtinguishFires) == 0x20);
    const float nan = std::numeric_limits<float>::quiet_NaN();

    // Ctor / GetTaskType / Clone (m_pFire not copied) / D0.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        CHECK(g_complexCtor == 1);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.m_pFire == nullptr);
        CHECK(task.GetTaskType() == 604);
        task.m_pFire = Fire();
        CTask* clone = task.Clone();
        CHECK(clone != nullptr);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x20);
        CHECK(clone->GetTaskType() == 604);
        CHECK(static_cast<CTaskComplexExtinguishFires*>(clone)
                  ->m_pFire == nullptr);
        delete clone;
        CHECK(g_complexDtor == 1 && g_taskDelete == 1);
    }
    CHECK(g_complexDtor == 2);

    // GetNearestFire: gate is distSq > range^2 rejects, so
    // exactly-at-range and NaN keep the fire; m_pFire and
    // the range static (changed to 5) are honoured.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pFire = Fire2();
        CHECK(task.GetNearestFire(Ped()) == Fire());
        CHECK(g_findThis == fireManager);
        CHECK(g_findPos.x == 0.0f && g_findPos.y == 0.0f &&
              g_findPos.z == 0.0f);
        CHECK(!g_findIgnoreExt && !g_findIgnoreScript);
        CHECK(task.m_pFire == Fire2());
        PutVec(g_fire.b, 0x4, 20.0f, 0.0f, 0.0f);
        CHECK(task.GetNearestFire(Ped()) == Fire());
        PutVec(g_fire.b, 0x4, 21.0f, 0.0f, 0.0f);
        CHECK(task.GetNearestFire(Ped()) == nullptr);
        PutVec(g_fire.b, 0x4, nan, 0.0f, 0.0f);
        CHECK(task.GetNearestFire(Ped()) == Fire());
        g_findResult = nullptr;
        CHECK(task.GetNearestFire(Ped()) == nullptr);
        g_findResult = g_fire.b;
        PutVec(g_fire.b, 0x4, 3.0f, 4.0f, 0.0f);
        nearbyRange = 5.0f;
        CHECK(task.GetNearestFire(Ped()) == Fire());
        PutVec(g_fire.b, 0x4, 6.0f, 0.0f, 0.0f);
        CHECK(task.GetNearestFire(Ped()) == nullptr);
        nearbyRange = 20.0f;
    }

    // CreateFirstSubTask near fire: m_pFire stored before
    // the allocation, go-to (move 6, radius 1.5, slow-down
    // from the static, target pointer is fire+0x04).
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        g_watchTask = &task;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(task.m_pFire == Fire());
        CHECK(g_watchFireAtNew == g_fire.b);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x38);
        CHECK(sub == g_goToThis && g_goTo == 1);
        CHECK(g_goToMove == 6);
        CHECK(g_goToTarget ==
              reinterpret_cast<const CVector*>(g_fire.b + 0x4));
        CHECK(g_goToRadius == 1.5f && g_goToSlow == 3.5f);
        CHECK(!g_goToOverShoot && !g_goToStopExactly);
        std::free(sub);
        // Exactly at range still proceeds.
        PutVec(g_fire.b, 0x4, 20.0f, 0.0f, 0.0f);
        sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && task.m_pFire == Fire());
        std::free(sub);
    }

    // CreateFirstSubTask failures clear m_pFire: far, NaN,
    // no fire.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        PutVec(g_fire.b, 0x4, 21.0f, 0.0f, 0.0f);
        task.m_pFire = Fire2();
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(task.m_pFire == nullptr);
        PutVec(g_fire.b, 0x4, nan, 0.0f, 0.0f);
        task.m_pFire = Fire2();
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(task.m_pFire == nullptr);
        g_findResult = nullptr;
        task.m_pFire = Fire2();
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(task.m_pFire == nullptr);
        CHECK(g_taskNew == 0 && g_goTo == 0);
    }

    // Matrix position wins; position reloaded after search.
    ResetFakes();
    {
        PutVec(g_ped.b, 0x8, 100.0f, 100.0f, 100.0f);
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        PutVec(g_matrix.b, 0x30, 3.0f, 4.0f, 0.0f);
        CTaskComplexExtinguishFires task;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(g_findPos.x == 3.0f && g_findPos.y == 4.0f);
        CHECK(sub != nullptr);
        std::free(sub);
    }
    ResetFakes();
    {
        PutVec(g_ped.b, 0x8, 100.0f, 100.0f, 100.0f);
        PutVec(g_matrix.b, 0x30, 3.0f, 4.0f, 0.0f);
        g_findSetsMatrix = true;
        CTaskComplexExtinguishFires task;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(g_findPos.x == 100.0f); // searched from ped+0x08
        CHECK(sub != nullptr);        // gated on reloaded pos
        std::free(sub);
    }

    // CreateNextSubTask, unknown type: nullptr, no search.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        SetSubType(200);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_subTypeCalls == 1);
        CHECK(g_findFire == 0 && g_taskNew == 0);
    }

    // CreateNextSubTask after 903, same fire, extinguisher
    // in slot 2: gun control aimed at fire+0x04, firing
    // task 5, burst 1, duration -1.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        SetWeapon(0, 7);
        SetWeapon(2, 42);
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x50);
        CHECK(sub == g_gunThis && g_gun == 1);
        CHECK(g_gunTarget == nullptr);
        CHECK(g_gunTargetPos ==
              reinterpret_cast<const CVector*>(g_fire.b + 0x4));
        CHECK(g_gunMoveTarget == nullptr);
        CHECK(g_gunFiring == 5 && g_gunBurst == 1 &&
              g_gunDuration == -1);
        std::free(sub);
        // Signed slot index: -1 reads ped+0x710.
        ResetFakes();
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        SetWeapon(-1, 42);
        sub = task.CreateNextSubTask(Ped());
        CHECK(g_gun == 1 && g_standStill == 0);
        std::free(sub);
    }

    // CreateNextSubTask after 903, same fire, other weapon:
    // stand still 2000/false/false/8.0.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        SetWeapon(1, 41);
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x28);
        CHECK(sub == g_standThis && g_standStill == 1);
        CHECK(g_standTime == 2000);
        CHECK(!g_standFlagA && !g_standFlagB);
        CHECK(g_standFloat == 8.0f);
        CHECK(g_gun == 0);
        std::free(sub);
    }

    // CreateNextSubTask after 903, fire changed: virtual
    // CreateFirstSubTask, no allocation/extinguish.
    ResetFakes();
    {
        OverrideFirst task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire2();
        task.sentinel = Sub();
        CHECK(task.CreateNextSubTask(Ped()) == Sub());
        CHECK(task.calls == 1);
        CHECK(g_taskNew == 0 && g_extinguish == 0);
    }

    // CreateNextSubTask after 903, both fires null: still
    // builds gun control aimed at 0x04 (quirk) / stand
    // still without a weapon.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        g_findResult = nullptr;
        SetWeapon(0, 42);
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_gun == 1);
        CHECK(g_gunTargetPos ==
              reinterpret_cast<const CVector*>(
                  static_cast<std::uintptr_t>(0x4)));
        std::free(sub);
        ResetFakes();
        task.m_pSubTask = Sub();
        g_findResult = nullptr;
        SetWeapon(0, 0);
        sub = task.CreateNextSubTask(Ped());
        CHECK(g_standStill == 1 && g_gun == 0);
        std::free(sub);
    }

    // CreateNextSubTask after 203, same fire: extinguish
    // it, then CreateFirstSubTask searches again (now no
    // fire) and ends the task.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        SetSubType(203);
        g_findSeq[0] = g_fire.b;
        g_findSeq[1] = nullptr;
        g_findSeqCount = 2;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_extinguish == 1 && g_extinguishThis == g_fire.b);
        CHECK(g_findFire == 2);
        CHECK(task.m_pFire == nullptr);
    }

    // CreateNextSubTask after 1020, different fire: no
    // extinguish; CreateFirstSubTask retargets to fire2.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        SetSubType(1020);
        g_findResult = g_fire2.b;
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_extinguish == 0);
        CHECK(g_findFire == 2 && g_goTo == 1);
        CHECK(task.m_pFire == Fire2());
        CHECK(g_goToTarget ==
              reinterpret_cast<const CVector*>(g_fire2.b + 0x4));
        std::free(sub);
    }

    // CreateNextSubTask after 203, both null: Extinguish
    // is called on nullptr (quirk), then CreateFirst.
    // NaN distance also keeps the same fire for extinguish.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        SetSubType(203);
        g_findResult = nullptr;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_extinguish == 1 && g_extinguishThis == nullptr);
        ResetFakes();
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        SetSubType(203);
        PutVec(g_fire.b, 0x4, nan, 0.0f, 0.0f);
        g_findSeq[0] = g_fire.b;
        g_findSeq[1] = nullptr;
        g_findSeqCount = 2;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_extinguish == 1 && g_extinguishThis == g_fire.b);
    }

    // ControlSubTask 1020, same fire: keep subtask, no
    // abortable check, one GetTaskType call.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        SetSubType(1020);
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_subTypeCalls == 1);
        CHECK(g_abortableCalls == 0 && g_findFire == 1);
    }

    // ControlSubTask 1020, fire gone: abortable gate with
    // (ped, 1, nullptr); false keeps, true restarts
    // virtually.
    ResetFakes();
    {
        OverrideFirst task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        task.sentinel = nullptr;
        SetSubType(1020);
        g_findResult = nullptr;
        g_abortable = false;
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_abortableCalls == 1);
        CHECK(g_abortablePed == g_ped.b);
        CHECK(g_abortablePriority == 1);
        CHECK(g_abortableEvent == nullptr);
        CHECK(task.calls == 0);
        g_abortable = true;
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(task.calls == 1);
    }

    // ControlSubTask other type: GetTaskType called twice,
    // subtask kept, no search.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        SetSubType(999);
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_subTypeCalls == 2);
        CHECK(g_findFire == 0);
    }

    // ControlSubTask 903 (reached via the second
    // GetTaskType call), no fire / far / NaN: nullptr,
    // m_pFire untouched.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire2();
        g_subTypeSeq[0] = 999;
        g_subTypeSeq[1] = 903;
        g_findResult = nullptr;
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(g_subTypeCalls == 2);
        CHECK(task.m_pFire == Fire2());
        ResetFakes();
        task.m_pSubTask = Sub();
        task.m_pFire = Fire2();
        PutVec(g_fire.b, 0x4, 21.0f, 0.0f, 0.0f);
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(task.m_pFire == Fire2());
        ResetFakes();
        task.m_pSubTask = Sub();
        task.m_pFire = Fire2();
        PutVec(g_fire.b, 0x4, nan, 0.0f, 0.0f);
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(task.m_pFire == Fire2());
    }

    // ControlSubTask 903, same fire (exactly at range):
    // subtask and its fields untouched.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        PutVec(g_fire.b, 0x4, 20.0f, 0.0f, 0.0f);
        PutVec(g_sub.b, 0x1C, 1.0f, 2.0f, 3.0f);
        Put<float>(g_sub.b, 0x28, 9.9f);
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(Get<float>(g_sub.b, 0x1C) == 1.0f);
        CHECK(Get<float>(g_sub.b, 0x28) == 9.9f);
        CHECK(task.m_pFire == Fire());
    }

    // ControlSubTask 903, new fire: m_pFire updated and
    // the subtask retargeted (target/radius 1.5/slow from
    // static/new-target bit set, other flag bits kept).
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        g_findResult = g_fire2.b;
        PutVec(g_sub.b, 0x1C, 3.0f, 4.0f, 0.0f);
        Put<float>(g_sub.b, 0x28, 9.9f);
        Put<float>(g_sub.b, 0x2C, 9.9f);
        Put<uint8>(g_sub.b, 0x30, 0xA1);
        Put<uint8>(g_sub.b, 0x31, 0x5A);
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(task.m_pFire == Fire2());
        CHECK(Get<float>(g_sub.b, 0x1C) == 6.0f);
        CHECK(Get<float>(g_sub.b, 0x20) == 8.0f);
        CHECK(Get<float>(g_sub.b, 0x24) == 0.0f);
        CHECK(Get<float>(g_sub.b, 0x28) == 1.5f);
        CHECK(Get<float>(g_sub.b, 0x2C) == 3.5f);
        CHECK(Get<uint8>(g_sub.b, 0x30) == 0xA5);
        CHECK(Get<uint8>(g_sub.b, 0x31) == 0x5A);
    }

    // ControlSubTask 903, new fire but target+slow already
    // match: radius/flags untouched, m_pFire still updated.
    // Slow-only difference and NaN target/slow do update.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        g_findResult = g_fire2.b;
        PutVec(g_sub.b, 0x1C, 6.0f, 8.0f, 0.0f);
        Put<float>(g_sub.b, 0x28, 9.9f);
        Put<float>(g_sub.b, 0x2C, 3.5f);
        Put<uint8>(g_sub.b, 0x30, 0xA1);
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(task.m_pFire == Fire2());
        CHECK(Get<float>(g_sub.b, 0x28) == 9.9f);
        CHECK(Get<uint8>(g_sub.b, 0x30) == 0xA1);
        // Slow-only difference.
        task.m_pFire = Fire();
        Put<float>(g_sub.b, 0x2C, 2.0f);
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(Get<float>(g_sub.b, 0x28) == 1.5f);
        CHECK(Get<float>(g_sub.b, 0x2C) == 3.5f);
        CHECK(Get<uint8>(g_sub.b, 0x30) == 0xA5);
        // NaN target component.
        ResetFakes();
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        g_findResult = g_fire2.b;
        PutVec(g_sub.b, 0x1C, nan, 8.0f, 0.0f);
        Put<float>(g_sub.b, 0x2C, 3.5f);
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(Get<float>(g_sub.b, 0x1C) == 6.0f);
        CHECK(Get<uint8>(g_sub.b, 0x30) == 0x04);
        // NaN slow-down.
        ResetFakes();
        task.m_pSubTask = Sub();
        task.m_pFire = Fire();
        g_findResult = g_fire2.b;
        PutVec(g_sub.b, 0x1C, 6.0f, 8.0f, 0.0f);
        Put<float>(g_sub.b, 0x2C, nan);
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(Get<float>(g_sub.b, 0x2C) == 3.5f);
        CHECK(Get<uint8>(g_sub.b, 0x30) == 0x04);
    }

    // Serialize: only the type, fence before the block.
    ResetFakes();
    {
        CTaskComplexExtinguishFires task;
        task.m_pFire = Fire();
        useDataFence = 1;
        task.Serialize();
        CHECK(g_fence == 1 && g_serializeError == 0);
        CHECK(g_saveBytes.size() == sizeof(int32));
        int32 savedType = 0;
        std::memcpy(&savedType, g_saveBytes.data(), sizeof(int32));
        CHECK(savedType == 604);
        useDataFence = 0;
        g_saveBytes.clear();
        task.Serialize();
        CHECK(g_fence == 1);
        CHECK(g_saveBytes.size() == sizeof(int32));
    }

    // Serialize error path: type saved first, then error
    // with a third GetTaskType call.
    ResetFakes();
    {
        LyingTask task;
        task.Serialize();
        CHECK(g_saveBytes.size() == sizeof(int32));
        int32 savedType = 0;
        std::memcpy(&savedType, g_saveBytes.data(), sizeof(int32));
        CHECK(savedType == 999);
        CHECK(g_serializeError == 1 && g_errorExpected == 604 &&
              g_errorActual == 999);
        CHECK(task.calls == 3);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
