// Host tests for CTaskComplexPassObject
// (source/game/Task/TaskComplexPassObject.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in
// front, out-of-line), the rest are strong and live
// only here (they have weak-inert entries in
// collision_stubs.cpp). g_ikChainMan and the
// AchieveHeading statics are strong data with sentinel
// values (originals 0.5f / 0.2f, not defined by their
// reversed TU). No libc/libm/std:: stubs. The
// base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "game/Task/TaskComplexPassObject.h"

namespace {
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

using Task = CTaskComplexPassObject;

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
int g_isPointingCalls = 0, g_abortArmCalls = 0;
void* g_ikSelf = nullptr;
int32 g_pointingArm = -1, g_abortArm = -1;
void* g_pointingPed = nullptr;
void* g_abortPed = nullptr;
int32 g_abortBlend = -1;
uint8 g_pointingResult = 1;
int g_pointArmCalls = 0;
std::string g_pointName;
int32 g_pointArmArg = -1, g_pointBone = 0, g_pointInt = 0;
void* g_pointPed = nullptr;
void* g_pointEntity = nullptr;
const void* g_pointPos = nullptr;
float g_pointSpeed = 0.0f, g_pointDist = 0.0f;
int g_standStillCalls = 0;
int32 g_standTime = 0;
bool g_standA = true, g_standB = true;
float g_standBlend = 0.0f;
std::vector<const void*> g_isPlayerOrder;
const void* g_playerPed = nullptr;
uint8 g_playerResult = 1;
int g_heldCalls = 0;
void* g_heldArg = nullptr;
void* g_heldResult = nullptr;
int g_turnCalls = 0;
void* g_turnEntity = nullptr;
float g_turnRate = 0.0f, g_turnTolerance = 0.0f;
int g_findCalls = 0;
const void* g_findManager = nullptr;
int32 g_findType = 0;
void* g_findResult = nullptr;
int g_dropCalls = 0;
void* g_dropTask = nullptr;
void* g_dropPed = nullptr;
bool g_dropThrow = true;
int g_holdCtorCalls = 0;
void* g_holdEntity = nullptr;
float g_holdPos[3] = {-1.0f, -1.0f, -1.0f};
uint8 g_holdA = 0, g_holdB = 0;
int32 g_holdAnim = 0, g_holdGroup = -1;
bool g_holdC = false;
int g_setSecondaryCalls = 0;
void* g_setManager = nullptr;
void* g_setTask = nullptr;
int32 g_setSlot = -1;

// Fake peds: position at +0x08 (no matrix), task
// manager pointer at +0x538.
alignas(8) char g_pedBuf[0x600];
alignas(8) char g_otherBuf[0x600];
alignas(8) char g_entityBuf[0x40];
alignas(8) char g_heldBuf[0x40];
alignas(8) char g_holdTaskBuf[0x40];
alignas(8) char g_ownMgrBuf[0x40];
alignas(8) char g_otherMgrBuf[0x40];
alignas(8) char g_matrixBuf[0x40];

CPed* Ped() { return reinterpret_cast<CPed*>(g_pedBuf); }
CPed* Other() {
    return reinterpret_cast<CPed*>(g_otherBuf);
}
void SetPos(char* buf, float x, float y, float z) {
    Put<void*>(buf, 0x18, nullptr);
    Put<float>(buf, 0x8, x);
    Put<float>(buf, 0xC, y);
    Put<float>(buf, 0x10, z);
}

// Fake subtask with a hand-built vtable (slot 5
// GetTaskType).
alignas(8) char g_sub[0x40];
void* g_subVtable[16] = {};
int32 g_subType = 920;
int g_subTypeCalls = 0;
int32 FakeGetTaskType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
CTask* SubTask() {
    std::memset(g_sub, 0, sizeof(g_sub));
    g_subVtable[5] =
        reinterpret_cast<void*>(&FakeGetTaskType);
    Put<void*>(g_sub, 0, g_subVtable);
    return reinterpret_cast<CTask*>(g_sub);
}

void ResetFakes() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_cleanupEntity = nullptr;
    g_isPointingCalls = g_abortArmCalls = 0;
    g_ikSelf = nullptr;
    g_pointingArm = g_abortArm = -1;
    g_pointingPed = g_abortPed = nullptr;
    g_abortBlend = -1;
    g_pointingResult = 1;
    g_pointArmCalls = 0;
    g_pointName.clear();
    g_pointArmArg = -1;
    g_pointBone = g_pointInt = 0;
    g_pointPed = g_pointEntity = nullptr;
    g_pointPos = nullptr;
    g_pointSpeed = g_pointDist = 0.0f;
    g_standStillCalls = 0;
    g_standTime = 0;
    g_standA = g_standB = true;
    g_standBlend = 0.0f;
    g_isPlayerOrder.clear();
    g_playerPed = nullptr;
    g_playerResult = 1;
    g_heldCalls = 0;
    g_heldArg = nullptr;
    g_heldResult = g_entityBuf;
    g_turnCalls = 0;
    g_turnEntity = nullptr;
    g_turnRate = g_turnTolerance = 0.0f;
    g_findCalls = 0;
    g_findManager = nullptr;
    g_findType = 0;
    g_findResult = nullptr;
    g_dropCalls = 0;
    g_dropTask = g_dropPed = nullptr;
    g_dropThrow = true;
    g_holdCtorCalls = 0;
    g_holdEntity = nullptr;
    g_holdPos[0] = g_holdPos[1] = g_holdPos[2] = -1.0f;
    g_holdA = g_holdB = 0;
    g_holdAnim = 0;
    g_holdGroup = -1;
    g_holdC = false;
    g_setSecondaryCalls = 0;
    g_setManager = g_setTask = nullptr;
    g_setSlot = -1;
    g_subType = 920;
    g_subTypeCalls = 0;
    std::memset(g_pedBuf, 0, sizeof(g_pedBuf));
    std::memset(g_otherBuf, 0, sizeof(g_otherBuf));
    std::memset(g_holdTaskBuf, 0, sizeof(g_holdTaskBuf));
    SetPos(g_pedBuf, 0.0f, 0.0f, 0.0f);
    SetPos(g_otherBuf, 1.0f, 0.0f, 0.0f);
    Put<void*>(g_pedBuf, 0x538, g_ownMgrBuf);
    Put<void*>(g_otherBuf, 0x538, g_otherMgrBuf);
    Put<void*>(g_holdTaskBuf, 0x10, g_heldBuf);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char ikChainMan[16] asm("g_ikChainMan");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 1.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE") = 2.5f;
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    *ref = nullptr;
}
__attribute__((weak)) uint8 StubIsPointing(void* ik,
                                           int32 arm,
                                           void* ped)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
__attribute__((weak)) uint8 StubIsPointing(void* ik,
                                           int32 arm,
                                           void* ped) {
    ++g_isPointingCalls;
    g_ikSelf = ik;
    g_pointingArm = arm;
    g_pointingPed = ped;
    return g_pointingResult;
}
__attribute__((weak)) void StubAbortArm(void* ik, int32 arm,
                                        void* ped,
                                        int32 blend)
    asm("_ZN16IKChainManager_c13AbortPointArmEiP4CPedi");
__attribute__((weak)) void StubAbortArm(void* ik, int32 arm,
                                        void* ped,
                                        int32 blend) {
    ++g_abortArmCalls;
    g_ikSelf = ik;
    g_abortArm = arm;
    g_abortPed = ped;
    g_abortBlend = blend;
}
__attribute__((weak)) void StubPointArm(
    void* ik, const char* name, int32 arm, void* ped,
    void* entity, int32 bone, const void* pos, float speed,
    int32 arg, float dist)
    asm("_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntity"
        "iP5RwV3dfif");
__attribute__((weak)) void StubPointArm(
    void* ik, const char* name, int32 arm, void* ped,
    void* entity, int32 bone, const void* pos, float speed,
    int32 arg, float dist) {
    ++g_pointArmCalls;
    g_ikSelf = ik;
    g_pointName = name;
    g_pointArmArg = arm;
    g_pointPed = ped;
    g_pointEntity = entity;
    g_pointBone = bone;
    g_pointPos = pos;
    g_pointSpeed = speed;
    g_pointInt = arg;
    g_pointDist = dist;
}
__attribute__((weak)) uint8 StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) uint8 StubIsPlayer(const void* ped) {
    g_isPlayerOrder.push_back(ped);
    return ped == g_playerPed ? g_playerResult : uint8(0);
}
__attribute__((weak)) void* StubGetHeld(void* ped)
    asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv");
__attribute__((weak)) void* StubGetHeld(void* ped) {
    ++g_heldCalls;
    g_heldArg = ped;
    return g_heldResult;
}
__attribute__((weak)) void StubTurnToFace(void* self,
                                          void* entity,
                                          float rate,
                                          float tolerance)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1"
        "EP7CEntityff");
__attribute__((weak)) void StubTurnToFace(void* self,
                                          void* entity,
                                          float rate,
                                          float tolerance) {
    ++g_turnCalls;
    g_turnEntity = entity;
    g_turnRate = rate;
    g_turnTolerance = tolerance;
    Put<void*>(self, 0, nullptr);
}
__attribute__((weak)) void* StubFindActive(
    const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFindActive(
    const void* manager, int32 type) {
    ++g_findCalls;
    g_findManager = manager;
    g_findType = type;
    return g_findResult;
}
__attribute__((weak)) void StubSetSecondary(void* manager,
                                            void* task,
                                            int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void* manager,
                                            void* task,
                                            int32 slot) {
    ++g_setSecondaryCalls;
    g_setManager = manager;
    g_setTask = task;
    g_setSlot = slot;
}
__attribute__((weak)) void StubDrop(void* task, void* ped,
                                    bool throwIt)
    asm("_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb");
__attribute__((weak)) void StubDrop(void* task, void* ped,
                                    bool throwIt) {
    ++g_dropCalls;
    g_dropTask = task;
    g_dropPed = ped;
    g_dropThrow = throwIt;
    // Mutate the held slot: the caller must have read it
    // before the drop.
    Put<void*>(task, 0x10, nullptr);
}
__attribute__((weak)) void StubHoldCtor(
    void* self, void* entity, const void* pos, uint8 a,
    uint8 b, int32 anim, int32 group, bool c)
    asm("_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVector"
        "hh11AnimationId12AssocGroupIdb");
__attribute__((weak)) void StubHoldCtor(
    void* self, void* entity, const void* pos, uint8 a,
    uint8 b, int32 anim, int32 group, bool c) {
    ++g_holdCtorCalls;
    g_holdEntity = entity;
    std::memcpy(g_holdPos, pos, sizeof(g_holdPos));
    g_holdA = a;
    g_holdB = b;
    g_holdAnim = anim;
    g_holdGroup = group;
    g_holdC = c;
    Put<void*>(self, 0, nullptr);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_complexDtorCalls; }
void StubStandStill(void* self, int32 time, bool a, bool b,
                    float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void* self, int32 time, bool a, bool b,
                    float blend) {
    ++g_standStillCalls;
    g_standTime = time;
    g_standA = a;
    g_standB = b;
    g_standBlend = blend;
    Put<void*>(self, 0, nullptr);
}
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
bool StubBaseMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubBaseMakeAbortable(void*, void*, int32,
                           const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / dtor: other ped stored
    // and registered, timer zeroed, m_targetPos and
    // m_pEntity left as poison (quirk); clone registers
    // again; dtor cleans only m_pPed.
    ResetFakes();
    {
        Task* task = new Task(Other(), 1);
        assert(task->GetTaskType() == 1211);
        assert(task->m_pPed == Other());
        assert(task->m_isPasser == 1);
        assert(task->m_timer.m_iStartTime == 0);
        assert(task->m_timer.m_iDuration == 0);
        assert(task->m_timer.m_bIsActive == 0);
        assert(task->m_timer.m_bIsStopped == 0);
        assert(Get<uint8>(task, 0x24) == 0xAB);
        assert(Get<uint8>(task, 0x40) == 0xAB);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == Other());
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task->m_pPed));
        CTask* clone = task->Clone();
        assert(clone != nullptr);
        assert(g_allocSizes.back() == 0x48);
        assert(g_registerCalls == 2);
        Task* cloneTask = static_cast<Task*>(clone);
        assert(cloneTask->m_pPed == Other());
        assert(cloneTask->m_isPasser == 1);
        cloneTask->m_pEntity =
            reinterpret_cast<CEntity*>(g_entityBuf);
        delete cloneTask;
        assert(g_cleanupCalls == 1);
        assert(g_cleanupEntity == Other());
        delete task;
        assert(g_cleanupCalls == 2);
        assert(g_complexDtorCalls == 2);
    }
    // Null other ped: no registration, no cleanup.
    ResetFakes();
    {
        Task* task = new Task(nullptr, 0);
        assert(g_registerCalls == 0);
        delete task;
        assert(g_cleanupCalls == 0);
    }

    // MakeAbortable / AbortIK: abort arm 0 for 500 ms
    // only when pointing; MakeAbortable always true.
    ResetFakes();
    {
        Task task(Other(), 1);
        assert(task.MakeAbortable(Ped(), 7, nullptr));
        assert(g_isPointingCalls == 1);
        assert(g_ikSelf == ikChainMan);
        assert(g_pointingArm == 0);
        assert(g_pointingPed == Ped());
        assert(g_abortArmCalls == 1);
        assert(g_abortArm == 0);
        assert(g_abortPed == Ped());
        assert(g_abortBlend == 500);
        g_pointingResult = 0;
        task.AbortIK(Ped());
        assert(g_isPointingCalls == 2);
        assert(g_abortArmCalls == 1);
    }

    // CreateNextSubTask after 920: point arm at
    // m_targetPos, then stand still.
    ResetFakes();
    {
        Task task(Other(), 1);
        task.m_pSubTask = SubTask();
        task.m_targetPos = CVector(3.0f, 4.0f, 5.0f);
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub != nullptr);
        assert(g_pointArmCalls == 1);
        assert(g_pointName == "CTaskComplexPassObject");
        assert(g_pointArmArg == 0);
        assert(g_pointPed == Ped());
        assert(g_pointEntity == nullptr);
        assert(g_pointBone == -1);
        assert(g_pointPos == &task.m_targetPos);
        assert(Near(g_pointSpeed, 0.25f));
        assert(g_pointInt == 250);
        assert(Near(g_pointDist, 30.0f));
        assert(g_allocSizes.back() == 0x28);
        assert(g_standStillCalls == 1);
        assert(g_standTime == 999999);
        assert(!g_standA && !g_standB);
        assert(Near(g_standBlend, 8.0f));
        assert(g_abortArmCalls == 0);
        std::free(sub);
    }
    // CreateNextSubTask: other type or no other ped
    // aborts and finishes; subtask untouched when there
    // is no other ped.
    ResetFakes();
    {
        Task task(Other(), 0);
        task.m_pSubTask = SubTask();
        g_subType = 203;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        assert(g_abortArmCalls == 1);
        assert(g_pointArmCalls == 0);
        Task noOther(nullptr, 0);
        noOther.m_pSubTask = nullptr;
        assert(noOther.CreateNextSubTask(Ped()) == nullptr);
        assert(g_subTypeCalls == 1);
        assert(g_abortArmCalls == 2);
    }

    // CreateFirstSubTask failures: no other ped, this
    // ped is player (checked first), other is player.
    ResetFakes();
    {
        Task noOther(nullptr, 1);
        assert(noOther.CreateFirstSubTask(Ped()) ==
               nullptr);
        assert(g_isPlayerOrder.empty());
        assert(g_heldCalls == 0);
        assert(g_abortArmCalls == 1);

        Task task(Other(), 1);
        g_playerPed = Ped();
        assert(task.CreateFirstSubTask(Ped()) == nullptr);
        assert(g_isPlayerOrder.size() == 1);
        assert(g_isPlayerOrder[0] == Ped());
        assert(g_heldCalls == 0);

        g_isPlayerOrder.clear();
        g_playerPed = Other();
        assert(task.CreateFirstSubTask(Ped()) == nullptr);
        assert(g_isPlayerOrder.size() == 2);
        assert(g_isPlayerOrder[0] == Ped());
        assert(g_isPlayerOrder[1] == Other());
        assert(g_heldCalls == 0);
        // Only bit 0 of IsPlayer counts (tbnz).
        g_playerResult = 2;
        timerNow = 1234;
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        std::free(sub);
    }

    // CreateFirstSubTask close, passer: held entity from
    // this ped, timer started (stopped flag kept),
    // target beyond the other ped, face-other subtask.
    ResetFakes();
    {
        Task task(Other(), 1);
        task.m_timer.m_bIsStopped = 1;
        SetPos(g_pedBuf, 0.0f, 0.0f, 0.0f);
        SetPos(g_otherBuf, 1.0f, 2.0f, 0.0f);
        // distSq = 5 > 2.25 would fail; move closer.
        SetPos(g_otherBuf, 1.0f, 1.0f, 0.0f);
        timerNow = 5000;
        const int registersBefore = g_registerCalls;
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(g_heldCalls == 1);
        assert(g_heldArg == Ped());
        assert(task.m_pEntity ==
               reinterpret_cast<CEntity*>(g_entityBuf));
        assert(g_registerCalls == registersBefore + 1);
        assert(g_registerEntity == g_entityBuf);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pEntity));
        assert(task.m_timer.m_bIsActive == 1);
        assert(task.m_timer.m_bIsStopped == 1);
        assert(task.m_timer.m_iStartTime == 5000);
        assert(task.m_timer.m_iDuration == 1000);
        // other + 0.5 * (other - ped) = (1.5, 1.5, 0).
        assert(Near(task.m_targetPos.x, 1.5f));
        assert(Near(task.m_targetPos.y, 1.5f));
        assert(Near(task.m_targetPos.z, 0.0f));
        assert(g_allocSizes.back() == 0x38);
        assert(g_turnCalls == 1);
        assert(g_turnEntity == Other());
        assert(Near(g_turnRate, 1.25f));
        assert(Near(g_turnTolerance, 2.5f));
        assert(g_abortArmCalls == 0);
        std::free(sub);
    }
    // Receiver: held entity from the other ped; matrix
    // position path; boundary distSq == 2.25 is close;
    // null held entity is not registered.
    ResetFakes();
    {
        Task task(Other(), 0);
        g_heldResult = nullptr;
        SetPos(g_pedBuf, 0.0f, 0.0f, 0.0f);
        std::memset(g_matrixBuf, 0, sizeof(g_matrixBuf));
        Put<float>(g_matrixBuf, 0x30, 1.5f);
        Put<float>(g_matrixBuf, 0x34, 0.0f);
        Put<float>(g_matrixBuf, 0x38, 0.0f);
        Put<void*>(g_otherBuf, 0x18, g_matrixBuf);
        const int registersBefore = g_registerCalls;
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(g_heldArg == Other());
        assert(task.m_pEntity == nullptr);
        assert(g_registerCalls == registersBefore);
        assert(Near(task.m_targetPos.x, 2.25f));
        std::free(sub);
    }
    // Far: finishes, but m_pEntity was already recorded
    // and registered (quirk). NaN distance is close.
    ResetFakes();
    {
        Task task(Other(), 1);
        SetPos(g_otherBuf, 2.0f, 0.0f, 0.0f);
        assert(task.CreateFirstSubTask(Ped()) == nullptr);
        assert(g_abortArmCalls == 1);
        assert(task.m_pEntity ==
               reinterpret_cast<CEntity*>(g_entityBuf));
        assert(g_turnCalls == 0);
        assert(task.m_timer.m_bIsActive == 0);

        SetPos(g_otherBuf,
               std::numeric_limits<float>::quiet_NaN(),
               0.0f, 0.0f);
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        std::free(sub);
    }

    // ControlSubTask: no other ped finishes; inactive
    // timer and not-yet-out timer keep the subtask; a
    // stopped timer restarts from now.
    ResetFakes();
    {
        Task noOther(nullptr, 0);
        noOther.m_pSubTask = SubTask();
        assert(noOther.ControlSubTask(Ped()) == nullptr);
        assert(g_abortArmCalls == 1);

        Task task(Other(), 0);
        task.m_pSubTask = SubTask();
        assert(task.ControlSubTask(Ped()) ==
               task.m_pSubTask);
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime = 1000;
        task.m_timer.m_iDuration = 1000;
        timerNow = 1999;
        assert(task.ControlSubTask(Ped()) ==
               task.m_pSubTask);
        task.m_timer.m_bIsStopped = 1;
        timerNow = 5000;
        assert(task.ControlSubTask(Ped()) ==
               task.m_pSubTask);
        assert(task.m_timer.m_bIsStopped == 0);
        assert(task.m_timer.m_iStartTime == 5000);
        assert(g_abortArmCalls == 1);
    }
    // Out of time: passer, missing entity and missing
    // hold task all just finish.
    ResetFakes();
    {
        Task passer(Other(), 1);
        passer.m_pSubTask = SubTask();
        passer.m_pEntity =
            reinterpret_cast<CEntity*>(g_entityBuf);
        passer.m_timer.m_bIsActive = 1;
        passer.m_timer.m_iStartTime = 0;
        passer.m_timer.m_iDuration = 1000;
        timerNow = 1000; // boundary: start+dur <= now
        assert(passer.ControlSubTask(Ped()) == nullptr);
        assert(g_findCalls == 0);
        assert(g_abortArmCalls == 1);

        Task receiver(Other(), 0);
        receiver.m_pSubTask = SubTask();
        receiver.m_pEntity = nullptr;
        receiver.m_timer = passer.m_timer;
        assert(receiver.ControlSubTask(Ped()) == nullptr);
        assert(g_findCalls == 0);

        receiver.m_pEntity =
            reinterpret_cast<CEntity*>(g_entityBuf);
        g_findResult = nullptr;
        assert(receiver.ControlSubTask(Ped()) == nullptr);
        assert(g_findCalls == 1);
        assert(g_findManager ==
               static_cast<const void*>(g_otherMgrBuf + 8));
        assert(g_findType == 307);
        assert(g_dropCalls == 0);
    }
    // Out of time, receiver, hold task present: drop
    // from the other ped, take the entity as secondary
    // hold task slot 4, abort IK, finish. Unsigned
    // wrap: start+duration wraps below now.
    ResetFakes();
    {
        Task task(Other(), 0);
        task.m_pSubTask = SubTask();
        task.m_pEntity =
            reinterpret_cast<CEntity*>(g_entityBuf);
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime =
            static_cast<int32>(0xFFFFFF00u);
        task.m_timer.m_iDuration = 1000;
        timerNow = 2000;
        g_findResult = g_holdTaskBuf;
        assert(task.ControlSubTask(Ped()) == nullptr);
        assert(g_dropCalls == 1);
        assert(g_dropTask == g_holdTaskBuf);
        assert(g_dropPed == Other());
        assert(!g_dropThrow);
        assert(g_allocSizes.back() == 0x58);
        assert(g_holdCtorCalls == 1);
        // Read before DropEntity cleared the slot.
        assert(g_holdEntity == g_heldBuf);
        assert(Near(g_holdPos[0], 0.0f));
        assert(Near(g_holdPos[1], 0.0f));
        assert(Near(g_holdPos[2], 0.0f));
        assert(g_holdA == 6);
        assert(g_holdB == 16);
        assert(g_holdAnim == 191);
        assert(g_holdGroup == 0);
        assert(g_holdC);
        assert(g_setSecondaryCalls == 1);
        assert(g_setManager ==
               static_cast<void*>(g_ownMgrBuf + 8));
        assert(g_setTask != nullptr);
        assert(g_setSlot == 4);
        assert(g_abortArmCalls == 1);
        std::free(g_setTask);
    }

    std::printf("test_task_complex_pass_object OK\n");
    return 0;
}
