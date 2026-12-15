// Host tests for CTaskComplexExtinguishFireOnFoot
// (source/game/Task/TaskComplexExtinguishFireOnFoot.cpp).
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

#include "game/Task/TaskComplexExtinguishFireOnFoot.h"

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

Raw g_ped, g_matrix, g_sub, g_fire;
void* g_subVtable[16];
int g_subType = 903;

int g_taskNew = 0, g_taskDelete = 0, g_complexCtor = 0,
    g_complexDtor = 0;
std::size_t g_lastNewSize = 0;
int g_gun = 0, g_goTo = 0, g_findFire = 0;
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
void* g_findThis = nullptr;
CVector g_findPos;
bool g_findIgnoreExt = true, g_findIgnoreScript = false;
void* g_findResult = nullptr;
bool g_findSetsMatrix = false;
int g_fence = 0, g_serializeError = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saveBytes;

int32 FakeSubType(const void*) { return g_subType; }

void ResetFakes() {
    g_subType = 903;
    g_taskNew = g_taskDelete = g_complexCtor = g_complexDtor = 0;
    g_lastNewSize = 0;
    g_gun = g_goTo = g_findFire = 0;
    g_gunThis = g_gunTarget = nullptr;
    g_gunTargetPos = g_gunMoveTarget = nullptr;
    g_goToThis = nullptr;
    g_goToTarget = nullptr;
    g_goToOverShoot = g_goToStopExactly = true;
    g_findThis = nullptr;
    g_findResult = nullptr;
    g_findSetsMatrix = false;
    g_fence = g_serializeError = 0;
    g_saveBytes.clear();
    for (Raw* r : {&g_ped, &g_matrix, &g_sub, &g_fire})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    // Ped at origin (no matrix), fire at (3,4,0): distSq 25.
    PutVec(g_fire.b, 0x4, 3.0f, 4.0f, 0.0f);
    g_findResult = g_fire.b;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
} // namespace

// --- globals (not reversed yet: strong) -------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char fireManager[16] asm("gFireManager");
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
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
// Serialize error path needs a GetTaskType that disagrees.
struct LyingTask : CTaskComplexExtinguishFireOnFoot {
    mutable int calls = 0;
    LyingTask() : CTaskComplexExtinguishFireOnFoot(CVector()) {}
    int32 GetTaskType() const override {
        ++calls;
        return 999;
    }
};
} // namespace

int main() {
    CHECK(sizeof(CTaskComplexExtinguishFireOnFoot) == 0x28);

    // Ctor / GetTaskType / Clone / D0 delete / ControlSubTask.
    ResetFakes();
    {
        CTaskComplexExtinguishFireOnFoot task(CVector(1, 2, 3));
        CHECK(g_complexCtor == 1);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.m_vFirePos.x == 1.0f &&
              task.m_vFirePos.y == 2.0f &&
              task.m_vFirePos.z == 3.0f);
        CHECK(task.GetTaskType() == 110);
        CHECK(task.ControlSubTask(nullptr) == nullptr);
        task.m_pSubTask = Sub();
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CTask* clone = task.Clone();
        CHECK(clone != nullptr);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x28);
        CHECK(clone->GetTaskType() == 110);
        const CVector& clonedPos =
            static_cast<CTaskComplexExtinguishFireOnFoot*>(clone)
                ->m_vFirePos;
        CHECK(clonedPos.x == 1.0f && clonedPos.y == 2.0f &&
              clonedPos.z == 3.0f);
        delete clone;
        CHECK(g_complexDtor == 1 && g_taskDelete == 1);
    }
    CHECK(g_complexDtor == 2);

    // CreateNextSubTask after 903: gun control aimed at
    // &m_vFirePos, firing task 4, burst 1, duration -1.
    ResetFakes();
    {
        CTaskComplexExtinguishFireOnFoot task(CVector(7, 8, 9));
        task.m_pSubTask = Sub();
        g_subType = 903;
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x50);
        CHECK(sub == g_gunThis && g_gun == 1);
        CHECK(g_gunTarget == nullptr);
        CHECK(g_gunTargetPos == &task.m_vFirePos);
        CHECK(g_gunMoveTarget == nullptr);
        CHECK(g_gunFiring == 4 && g_gunBurst == 1 &&
              g_gunDuration == -1);
        std::free(sub);
        // Any other type ends the task without allocating.
        g_subType = 200;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_taskNew == 1 && g_gun == 1 && g_goTo == 0);
    }

    // CreateNextSubTask after 1020 loops to CreateFirstSubTask.
    ResetFakes();
    {
        CTaskComplexExtinguishFireOnFoot task{CVector()};
        task.m_pSubTask = Sub();
        g_subType = 1020;
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_findFire == 1 && g_goTo == 1 && g_gun == 0);
        CHECK(sub == g_goToThis);
        std::free(sub);
    }

    // CreateFirstSubTask near fire: stores fire pos, builds
    // go-to (move 6, radius 2, slow-down from the static,
    // target pointer is the fire's own location).
    ResetFakes();
    {
        CTaskComplexExtinguishFireOnFoot task(CVector(7, 8, 9));
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(g_findThis == fireManager);
        CHECK(g_findPos.x == 0.0f && g_findPos.y == 0.0f &&
              g_findPos.z == 0.0f);
        CHECK(!g_findIgnoreExt && g_findIgnoreScript);
        CHECK(task.m_vFirePos.x == 3.0f &&
              task.m_vFirePos.y == 4.0f &&
              task.m_vFirePos.z == 0.0f);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x38);
        CHECK(sub == g_goToThis && g_goTo == 1);
        CHECK(g_goToMove == 6);
        CHECK(g_goToTarget ==
              reinterpret_cast<const CVector*>(g_fire.b + 0x4));
        CHECK(g_goToRadius == 2.0f && g_goToSlow == 3.5f);
        CHECK(!g_goToOverShoot && !g_goToStopExactly);
        std::free(sub);
    }

    // No fire / exactly at distSq 100: nullptr, pos untouched.
    ResetFakes();
    {
        CTaskComplexExtinguishFireOnFoot task(CVector(7, 8, 9));
        g_findResult = nullptr;
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        g_findResult = g_fire.b;
        PutVec(g_fire.b, 0x4, 10.0f, 0.0f, 0.0f);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_taskNew == 0 && g_goTo == 0);
        CHECK(task.m_vFirePos.x == 7.0f);
    }

    // Matrix position wins over ped+0x08; the position is
    // reloaded after the search (matrix appearing mid-call).
    ResetFakes();
    {
        PutVec(g_ped.b, 0x8, 100.0f, 100.0f, 100.0f);
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        PutVec(g_matrix.b, 0x30, 3.0f, 4.0f, 0.0f);
        CTaskComplexExtinguishFireOnFoot task{CVector()};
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
        CTaskComplexExtinguishFireOnFoot task{CVector()};
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(g_findPos.x == 100.0f); // searched from ped+0x08
        CHECK(sub != nullptr);        // gated on reloaded pos
        std::free(sub);
    }

    // NaN distance proceeds in CreateFirstSubTask (quirk).
    ResetFakes();
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        PutVec(g_fire.b, 0x4, nan, 0.0f, 0.0f);
        CTaskComplexExtinguishFireOnFoot task{CVector()};
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && g_goTo == 1);
        CHECK(std::isnan(task.m_vFirePos.x));
        std::free(sub);
    }

    // FindNearestFire: gate only, m_vFirePos untouched; NaN
    // and exactly-100 yield nullptr.
    ResetFakes();
    {
        CTaskComplexExtinguishFireOnFoot task(CVector(7, 8, 9));
        CHECK(task.FindNearestFire(Ped()) ==
              reinterpret_cast<CFire*>(g_fire.b));
        CHECK(task.m_vFirePos.x == 7.0f);
        PutVec(g_fire.b, 0x4, 10.0f, 0.0f, 0.0f);
        CHECK(task.FindNearestFire(Ped()) == nullptr);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        PutVec(g_fire.b, 0x4, nan, 0.0f, 0.0f);
        CHECK(task.FindNearestFire(Ped()) == nullptr);
        g_findResult = nullptr;
        CHECK(task.FindNearestFire(Ped()) == nullptr);
        CHECK(g_taskNew == 0);
    }

    // Serialize: type then fire pos, fence before each block.
    ResetFakes();
    {
        CTaskComplexExtinguishFireOnFoot task(CVector(1, 2, 3));
        useDataFence = 1;
        task.Serialize();
        CHECK(g_fence == 2 && g_serializeError == 0);
        CHECK(g_saveBytes.size() == sizeof(int32) + sizeof(CVector));
        int32 savedType = 0;
        CVector savedPos;
        std::memcpy(&savedType, g_saveBytes.data(), sizeof(int32));
        std::memcpy(&savedPos, g_saveBytes.data() + sizeof(int32),
                    sizeof(CVector));
        CHECK(savedType == 110);
        CHECK(savedPos.x == 1.0f && savedPos.y == 2.0f &&
              savedPos.z == 3.0f);
        useDataFence = 0;
        g_saveBytes.clear();
        task.Serialize();
        CHECK(g_fence == 2);
        CHECK(g_saveBytes.size() == sizeof(int32) + sizeof(CVector));
    }

    // Serialize error path: type saved first, then error with
    // a third GetTaskType call.
    ResetFakes();
    {
        LyingTask task;
        task.Serialize();
        CHECK(g_saveBytes.size() == sizeof(int32));
        int32 savedType = 0;
        std::memcpy(&savedType, g_saveBytes.data(), sizeof(int32));
        CHECK(savedType == 999);
        CHECK(g_serializeError == 1 && g_errorExpected == 110 &&
              g_errorActual == 999);
        CHECK(task.calls == 3);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
